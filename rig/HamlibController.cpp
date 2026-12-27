#include "../runtime/SessionDiagnostics.h"
#include <QScopeGuard>
#include "HamlibController.h"
#include "../utils/PttMarker.h"
#include "Ftx1Width.h"

#include "../settings/AppSettings.h"
#include "../utils/SerialPortEndpoint.h"

#include <QByteArray>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QTcpSocket>
#include <QDir>
#include <QThread>
#include <QtGlobal>

#include <cmath>
#include <cstdint>

#ifdef M3_WITH_HAMLIB
#include <hamlib/rig.h>
#ifndef RIG_MODEL_FTX1
// Older distribution Hamlib headers (Ubuntu 24.04, Fedora) predate the FTX-1;
// same number as upstream riglist.h. Such builds cannot select it anyway.
#define RIG_MODEL_FTX1 RIG_MAKE_MODEL(RIG_YAESU, 51)
#endif
#include <cstring>
#endif


#ifdef M3_WITH_HAMLIB
namespace {
// P-39/P-40: newer Hamlib (4.7, 5.0) appends the error line to its whole debug buffer in rigerror(), older versions put
// it first. Window and log get the error line alone: rigerror2() where Hamlib has it (checked by CMake), else the first
// line. The full text goes to the runlog once, when the CAT link is reported lost.
QString hamlibErrorDetail(int code) { return QString::fromLocal8Bit(rigerror(code)); }
QString hamlibErrorText(int code)
{
#ifdef M3_HAMLIB_HAS_RIGERROR2
    const QString text = QString::fromLocal8Bit(rigerror2(code)).simplified();
    if (!text.isEmpty()) return text.left(160);
#else
    const QStringList lines = hamlibErrorDetail(code).split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        const QString text = line.simplified();
        if (!text.isEmpty()) return text.left(160);
    }
#endif
    return QStringLiteral("Hamlib error %1").arg(code);
}
// P audit 14.12.: does a mode read back from the rig fit the TX mode setting? usb: USB/LSB; data_pkt: a data/packet mode.
bool modeFitsTxRoute(const QString &route, const QString &modeName)
{
    const QString m = modeName.trimmed().toUpper();
    if (route == QStringLiteral("usb")) return m == QStringLiteral("USB") || m == QStringLiteral("LSB");
    if (route == QStringLiteral("data_pkt"))
        return m.startsWith(QStringLiteral("PKT")) || m.contains(QStringLiteral("-D")) || m.startsWith(QStringLiteral("USBD")) ||
               m.startsWith(QStringLiteral("LSBD"));
    return !m.isEmpty();
}
// P-34: timed CAT I/O of single keying steps (PTT, split preparation) in the runlog, without the full Hamlib trace.
struct CatIoCapture { QElapsedTimer timer; QJsonArray lines; };
thread_local CatIoCapture *g_catIoCapture = nullptr;
int diagnosticHamlibMessage(rig_debug_level_e level,rig_ptr_t,const char *format,va_list args) {
    if (g_catIoCapture != nullptr) {
        // Only the bytes on the wire and the frontend's retries: command text is in the hex dump lines. The format string
        // is checked first, so the many other TRACE/VERBOSE lines of the call are never formatted (P audit 12.12.).
        const char *f = format != nullptr ? format : "";
        if (std::strcmp(f, "%s\n") != 0 && std::strstr(f, "write_block") == nullptr && std::strstr(f, "RX ") == nullptr &&
            std::strstr(f, "retry") == nullptr && std::strstr(f, "cache hit") == nullptr) return 0;
        const QString text=QString::vasprintf(format,args).trimmed();
        const bool io=text.startsWith(QLatin1String("write_block")) || text.contains(QLatin1String("RX ")) ||
                      text.contains(QLatin1String("retry")) || text.contains(QLatin1String("cache hit")) || (text.size()>5 && text.at(0).isDigit() && text.at(4)==QLatin1Char(' '));
        if (io && g_catIoCapture->lines.size()<80)
            g_catIoCapture->lines.append(QStringLiteral("%1 %2").arg(g_catIoCapture->timer.nsecsElapsed()/1e6,0,'f',1).arg(text.left(160)));
        return text.size();
    }
    if (!SessionDiagnostics::instance().recordsAt(M3::LogLevel::Debug)) return 0;
    const QString text=QString::vasprintf(format,args);
    SessionDiagnostics::instance().record("hamlib.trace",{{"level",int(level)},{"message",text}});
    return text.toUtf8().size();
}
void updateHamlibDiagnostics() {
    static std::once_flag install;std::call_once(install,[]{rig_set_debug_callback(diagnosticHamlibMessage,nullptr);});
    static std::atomic<int> current{-1};const int enabled=SessionDiagnostics::instance().recordsAt(M3::LogLevel::Debug) ? 1 : 0;
    if(current.exchange(enabled)!=enabled)rig_set_debug(enabled?RIG_DEBUG_CACHE:RIG_DEBUG_NONE);
}
// Captures the CAT bytes of one operation on this (CAT) thread and records them as one "cat.io" event.
class CatIoTrace {
public:
    explicit CatIoTrace(const char *operation) : m_operation(operation) {
        if (!SessionDiagnostics::instance().enabled() || g_catIoCapture != nullptr) return;
        updateHamlibDiagnostics();
        m_capture.timer.start(); g_catIoCapture = &m_capture; m_active = true;
        rig_set_debug(RIG_DEBUG_TRACE);
    }
    ~CatIoTrace() {
        if (!m_active) return;
        rig_set_debug(SessionDiagnostics::instance().recordsAt(M3::LogLevel::Debug) ? RIG_DEBUG_CACHE : RIG_DEBUG_NONE);
        g_catIoCapture = nullptr;
        SessionDiagnostics::instance().record(QStringLiteral("cat.io"),
            {{"operation",QString::fromLatin1(m_operation)},{"elapsed_ms",m_capture.timer.nsecsElapsed()/1e6},{"lines",m_capture.lines}});
    }
private:
    const char *m_operation; CatIoCapture m_capture; bool m_active = false;
};
}
#else
namespace { void updateHamlibDiagnostics() {} struct CatIoTrace { explicit CatIoTrace(const char *) {} }; }
#endif

namespace {
constexpr int kHamRadioDeluxeModelId = 900001;
constexpr int kHrdDefaultPort = 7809;
constexpr quint32 kHrdMagic1 = 0x1234ABCDu;
constexpr quint32 kHrdMagic2 = 0xABCD1234u;

quint32 readLe32(const char *p)
{
    const auto b0 = static_cast<quint32>(static_cast<unsigned char>(p[0]));
    const auto b1 = static_cast<quint32>(static_cast<unsigned char>(p[1]));
    const auto b2 = static_cast<quint32>(static_cast<unsigned char>(p[2]));
    const auto b3 = static_cast<quint32>(static_cast<unsigned char>(p[3]));
    return b0 | (b1 << 8) | (b2 << 16) | (b3 << 24);
}

void appendLe32(QByteArray *out, quint32 value)
{
    out->append(static_cast<char>(value & 0xffu));
    out->append(static_cast<char>((value >> 8) & 0xffu));
    out->append(static_cast<char>((value >> 16) & 0xffu));
    out->append(static_cast<char>((value >> 24) & 0xffu));
}

QStringList hrdSplitList(QString text)
{
    text = text.trimmed();
    if (text.isEmpty()) {
        return QStringList();
    }
    QStringList parts = text.split(QLatin1Char(','), Qt::SkipEmptyParts);
    for (QString &part : parts) {
        part = part.trimmed();
    }
    return parts;
}

QByteArray portPathForHamlib(QString path)
{
    path = path.trimmed();
#if defined(Q_OS_WIN)
    // WSJT-X style Windows COM path handling: COM10 and above need the \\.\ prefix.
    const QString winComPrefix = QStringLiteral("\\\\.\\");
    if (path.startsWith(QStringLiteral("COM"), Qt::CaseInsensitive) &&
        !path.startsWith(winComPrefix)) {
        bool ok = false;
        const int number = path.mid(3).toInt(&ok);
        if (ok && number >= 10) {
            path = winComPrefix + path;
        }
    }
#endif
    return path.toLocal8Bit();
}

#ifdef M3_WITH_HAMLIB
bool setHamlibConfIfPresent(RIG *rig, const char *name, const QByteArray &value, QString *error = nullptr)
{
    if (rig == nullptr || name == nullptr) {
        return false;
    }
    const auto token = rig_token_lookup(rig, name);
    if (token == RIG_CONF_END) {
        return true;
    }
    const int ret = rig_set_conf(rig, token, value.constData());
    if (ret != RIG_OK) {
        if (error != nullptr) {
            *error = QStringLiteral("%1: %2")
                         .arg(QString::fromLatin1(name), hamlibErrorText(ret));
        }
        return false;
    }
    return true;
}
#endif

bool textMatchesAny(const QString &value, const QStringList &patterns)
{
    const QString simplified = value.simplified().replace(QLatin1Char(' '), QLatin1Char('~'));
    for (const QString &pattern : patterns) {
        if (simplified.compare(pattern, Qt::CaseInsensitive) == 0) {
            return true;
        }
    }
    return false;
}
} // namespace


HamlibController::HamlibController(QObject *parent)
    : QObject(parent)
{
    m_pollTimer = new QTimer(this);
    m_pollTimer->setSingleShot(false);
    connect(m_pollTimer, &QTimer::timeout,
            this, &HamlibController::pollNow);
    m_reconnectTimer = new QTimer(this);
    m_reconnectTimer->setSingleShot(true);
    m_reconnectTimer->setInterval(kCatReconnectMs);
    connect(m_reconnectTimer, &QTimer::timeout, this, &HamlibController::reconnectTick);
    m_pttRecoveryTimer = new QTimer(this);
    m_pttRecoveryTimer->setSingleShot(true);
    m_pttRecoveryTimer->setInterval(2000);
    connect(m_pttRecoveryTimer, &QTimer::timeout, this, &HamlibController::pttRecoveryTick);
    setStatus(QStringLiteral("CAT disabled"));
}

HamlibController::~HamlibController()
{
    disconnectRig();
}

void HamlibController::initializeDiagnosticTrace() {updateHamlibDiagnostics();}

bool HamlibController::isCompiledWithHamlib()
{
#ifdef M3_WITH_HAMLIB
    return true;
#else
    return false;
#endif
}

int HamlibController::hamRadioDeluxeModelId()
{
    return kHamRadioDeluxeModelId;
}

#ifdef M3_WITH_HAMLIB
namespace {
// Direct FTX-1 "SH0;" read on the CAT worker's own handle. Returns the width
// index or -1; never marks CAT disconnected.
int readFtx1WidthIndex(RIG *rig)
{
    const QByteArray cmd = Ftx1Width::readCommand();
    unsigned char reply[32] = {};
    unsigned char terminator[] = {';', 0};
    const int size = rig_send_raw(rig, reinterpret_cast<const unsigned char *>(cmd.constData()), cmd.size(),
                                  reply, static_cast<int>(sizeof(reply)), terminator);
    if (size <= 0 || size >= static_cast<int>(sizeof(reply))) return -1;
    return Ftx1Width::parseAnswer(QByteArray(reinterpret_cast<const char *>(reply), size));
}

int readFtx1DataShiftHz(RIG *rig)
{
    const QByteArray cmd = Ftx1Width::dataShiftReadCommand();
    unsigned char reply[32] = {};
    unsigned char terminator[] = {';', 0};
    const int size = rig_send_raw(rig, reinterpret_cast<const unsigned char *>(cmd.constData()), cmd.size(),
                                  reply, static_cast<int>(sizeof(reply)), terminator);
    if (size <= 0 || size >= static_cast<int>(sizeof(reply))) return -1;
    return Ftx1Width::parseDataShiftAnswer(QByteArray(reinterpret_cast<const char *>(reply), size));
}
} // namespace
#endif

bool HamlibController::isHamRadioDeluxeModel(int rigModel)
{
    return rigModel == kHamRadioDeluxeModelId;
}

namespace {

bool routeRequestsDataPktMode(const HamlibController::Config &cfg)
{
    return cfg.txAudioRoute == QStringLiteral("data_pkt");
}

bool routeRequestsUsbMode(const HamlibController::Config &cfg)
{
    return cfg.txAudioRoute == QStringLiteral("usb");
}

#ifdef M3_WITH_HAMLIB
constexpr pbwidth_t kDigitalWidePassbandHz = 3000;

// WSJT-X does not model the radio as "exactly two physical VFOs".  It asks
// Hamlib which *logical* split family the backend exposes and uses A/B when
// available, otherwise MAIN/SUB.  Those selectors may themselves map to a
// richer physical topology (MAIN_A/MAIN_B/SUB_A/SUB_B, satellite resources,
// slices, etc.); that mapping remains the Hamlib backend's responsibility.
//
// Preserve an already-active split TX selector when the radio reports one.
// Otherwise choose the WSJT-X-style logical opposite of the current RX side.
bool hamlibVfoListContains(const QByteArray &vfoList, vfo_t wanted)
{
    const auto tokens = vfoList.simplified().split(' ');
    for (const QByteArray &token : tokens) {
        if (!token.isEmpty() && rig_parse_vfo(token.constData()) == wanted) {
            return true;
        }
    }
    return false;
}

// IC8TEM: around the TX/RX switch Icom radios refuse a frequency change for a
// moment ("Command rejected by the rig", seen on an IC-7300/IC-7610 with PTT on
// RTS when Fake It restores the RX frequency): try again a few times before
// reporting an error. Other errors are returned at once.
int setFrequencyRetrying(RIG *rig, vfo_t vfo, freq_t frequency)
{
    int ret = RIG_OK;
    for (int attempt = 0; attempt < 3; ++attempt) {
        if (attempt > 0) QThread::msleep(200);
        ret = rig_set_freq(rig, vfo, frequency);
        if (ret == RIG_OK) return ret;
        if (ret != -RIG_ERJCTED && ret != -RIG_ETIMEOUT && ret != -RIG_EPROTO) return ret;
    }
    return ret;
}

// Choose only among VFO selectors that Hamlib publicly reports as usable.
// Never inspect Hamlib's private rig_state: Hamlib 4.7+ deliberately hides it
// from applications.  An already-active split selector is authoritative.  For
// a new split we mirror WSJT-X's A/B or MAIN/SUB policy, but preserve the more
// specific MAIN_A/MAIN_B and SUB_A/SUB_B pairs when the backend reports them.
// If the current VFO is a concrete selector with no unambiguous partner (for
// example VFO C on a multi-VFO radio), fail closed instead of guessing.
vfo_t wsjtLikeFtRigSplitTxVfo(RIG *rig, vfo_t reportedRxVfo,
                               split_t previousSplit, vfo_t previousTxVfo)
{
    if (rig == nullptr) return RIG_VFO_NONE;

    if (previousSplit == RIG_SPLIT_ON &&
        previousTxVfo != RIG_VFO_NONE &&
        previousTxVfo != RIG_VFO_CURR) {
        return previousTxVfo;
    }

    char listBuffer[256] = {};
    if (rig_get_vfo_list(rig, listBuffer, static_cast<int>(sizeof(listBuffer))) != RIG_OK) {
        return RIG_VFO_NONE;
    }
    const QByteArray vfoList(listBuffer);
    const auto has = [&](vfo_t vfo) { return hamlibVfoListContains(vfoList, vfo); };

    const vfo_t current = reportedRxVfo;

    if (current == RIG_VFO_MAIN_A && has(RIG_VFO_MAIN_B)) return RIG_VFO_MAIN_B;
    if (current == RIG_VFO_MAIN_B && has(RIG_VFO_MAIN_A)) return RIG_VFO_MAIN_A;
    if (current == RIG_VFO_SUB_A && has(RIG_VFO_SUB_B)) return RIG_VFO_SUB_B;
    if (current == RIG_VFO_SUB_B && has(RIG_VFO_SUB_A)) return RIG_VFO_SUB_A;
    if (current == RIG_VFO_A && has(RIG_VFO_B)) return RIG_VFO_B;
    if (current == RIG_VFO_B && has(RIG_VFO_A)) return RIG_VFO_A;
    if (current == RIG_VFO_MAIN && has(RIG_VFO_SUB)) return RIG_VFO_SUB;
    if (current == RIG_VFO_SUB && has(RIG_VFO_MAIN)) return RIG_VFO_MAIN;

    // Some radios cannot report which VFO is selected.  This is the same
    // conservative startup assumption used by WSJT-X for that CAT class:
    // receive is A/MAIN, transmit is B/SUB.  We make that assumption only when
    // rig_get_vfo() did not produce a concrete selector.
    if (current == RIG_VFO_NONE || current == RIG_VFO_CURR || current == RIG_VFO_VFO) {
        if (has(RIG_VFO_A) && has(RIG_VFO_B)) return RIG_VFO_B;
        if (has(RIG_VFO_MAIN) && has(RIG_VFO_SUB)) return RIG_VFO_SUB;
    }

    return RIG_VFO_NONE;
}
#endif

} // namespace

void HamlibController::configure(const Config &config)
{
    if (m_cwPortSuspended) {
        emitError(QStringLiteral("CAT settings cannot change while its serial port is reserved for CW KEY.")); return;
    }
    // New CAT settings start a fresh link watch. A reported loss stays until the rig answers (U-027: the settings are
    // applied several times at start, and "restored" must not appear without a connection); only with CAT switched
    // off is it withdrawn, without a "restored" message.
    m_catFailureTimes.clear();
    m_reconnectTimer->stop();
    m_reconnectAttempt = 0;
    m_reconnectAwaitingAnswer = false;
    m_splitTxModeVfo = -1;   // a confirmed split TX mode holds only for these settings
    if (m_catLostReported && !config.catEnabled) { m_catLostReported = false; emit catLinkWatchEnded(); }
    const bool oldHrd = isHamRadioDeluxeModel(m_config.rigModel);
    const bool newHrd = isHamRadioDeluxeModel(config.rigModel);
    const bool needReconnect = (m_config.catEnabled != config.catEnabled) ||
                               (m_config.pttEnabled != config.pttEnabled) ||
                               (m_config.readOnlyTest != config.readOnlyTest) ||
                               (m_config.rigModel != config.rigModel) ||
                               (m_config.rigPath != config.rigPath) ||
                               (m_config.baudRate != config.baudRate) ||
                               (m_config.dataBits != config.dataBits) ||
                               (m_config.stopBits != config.stopBits) ||
                               (m_config.handshake != config.handshake) ||
                               (m_config.forceDtr != config.forceDtr) ||
                               (m_config.forceRts != config.forceRts) ||
                               (m_config.pttMethod != config.pttMethod) ||
                               (m_config.pttPort != config.pttPort) ||
                               (m_config.transmitAudioSource != config.transmitAudioSource) ||
                               (oldHrd != newHrd);

    // Release the old transport with its own PTT configuration before replacing it.
    if (needReconnect) disconnectRig();
    const bool txRouteChanged = m_config.txAudioRoute.trimmed().toLower() != config.txAudioRoute.trimmed().toLower();

    m_config = config;
    m_config.rigModel = qMax(1, m_config.rigModel);
    m_config.baudRate = qMax(300, m_config.baudRate);
    if (m_config.dataBits != 0 && m_config.dataBits != 7 && m_config.dataBits != 8) {
        m_config.dataBits = 0;
    }
    if (m_config.stopBits != 0 && m_config.stopBits != 1 && m_config.stopBits != 2) {
        m_config.stopBits = 0;
    }
    m_config.handshake = m_config.handshake.trimmed().toLower();
    if (m_config.handshake != "default" && m_config.handshake != "none" &&
        m_config.handshake != "xonxoff" && m_config.handshake != "hardware") {
        m_config.handshake = "default";
    }
    m_config.forceDtr = m_config.forceDtr.trimmed().toLower();
    if (m_config.forceDtr != "unchanged" && m_config.forceDtr != "on" && m_config.forceDtr != "off") {
        m_config.forceDtr = "unchanged";
    }
    m_config.forceRts = m_config.forceRts.trimmed().toLower();
    if (m_config.forceRts != "unchanged" && m_config.forceRts != "on" && m_config.forceRts != "off") {
        m_config.forceRts = "unchanged";
    }
    m_config.pttMethod = m_config.pttMethod.trimmed().toLower();
    if (m_config.pttMethod != "none" && m_config.pttMethod != "cat_hamlib" &&
        m_config.pttMethod != "serial_rts" && m_config.pttMethod != "serial_dtr") {
        m_config.pttMethod = "none";
    }
    m_config.pollIntervalMs = qBound(250, m_config.pollIntervalMs, 10000);
    // WSJT-X-like UI exposes only the TX rig mode policy.
    // Legacy v2.59/v2.60 DATA/vendor routes are migrated to Data/Pkt.
    if (m_config.txAudioRoute == "data" ||
        m_config.txAudioRoute == "force_data_usb" ||
        m_config.txAudioRoute == "kenwood_usb" ||
        m_config.txAudioRoute == "kenwood_acc2" ||
        m_config.txAudioRoute == "kenwood_lan") {
        m_config.txAudioRoute = "data_pkt";
    }
    if (m_config.txAudioRoute != "default" &&
        m_config.txAudioRoute != "usb" &&
        m_config.txAudioRoute != "data_pkt") {
        m_config.txAudioRoute = "default";
    }
    m_config.transmitAudioSource = m_config.transmitAudioSource.trimmed().toLower();
    if (m_config.transmitAudioSource == "front" || m_config.transmitAudioSource == "mic" ||
        m_config.transmitAudioSource == "front_mic") {
        m_config.transmitAudioSource = "front_mic";
    } else {
        m_config.transmitAudioSource = "rear_data";
    }

    m_pollTimer->setInterval(m_config.pollIntervalMs);

    if (!m_config.catEnabled && !m_config.pttEnabled) {
        if (!needReconnect) disconnectRig();
        setStatus(QStringLiteral("CAT disabled"));
        return;
    }

    if (isHamRadioDeluxeModel(m_config.rigModel)) {
        if (m_config.catEnabled) {
            connectRig();
        } else {
            setStatus(QStringLiteral("HRD CAT ready for PTT"));
        }
        // R-U-P014: HRD has no start-OFF in connectRig(); release a PTT left unconfirmed by the last session now.
        releasePttPendingFromLastSession();
        return;
    }

    if (!isCompiledWithHamlib()) {
        disconnectRig();
        setStatus(QStringLiteral("Hamlib support not compiled in"));
        emitError(QStringLiteral("Hamlib support is not compiled in this MultiModeModem build."));
        return;
    }

    if (m_config.catEnabled) {
        connectRig();
    } else {
        // R-U-P014: PTT-only cold start after an unconfirmed OFF: open the port and release now, not at the first ON.
        releasePttPendingFromLastSession();
    }
    if (txRouteChanged && !needReconnect && m_rig != nullptr) applyTxModeOnce();
}

bool HamlibController::pttEnabledFromSettings(const AppSettings &settings)
{
    const QString settingsPttMethod = settings.pttMethod.trimmed().toLower();
    const QString settingsPttPort = settings.pttPortName.trimmed();
    const bool pttUsesCatPort = settingsPttPort.isEmpty() ||
                                settingsPttPort.compare(QStringLiteral("CAT"), Qt::CaseInsensitive) == 0 ||
                                M3Serial::samePort(settingsPttPort, settings.hamlibSerialPath);
    return settings.hamlibPttEnabled ||
           ((settingsPttMethod == QStringLiteral("serial_rts") || settingsPttMethod == QStringLiteral("serial_dtr")) && pttUsesCatPort);
}

void HamlibController::configureFromSettings(const AppSettings &settings)
{
    Config cfg;
    cfg.catEnabled = settings.hamlibCatEnabled;
    cfg.pttEnabled = pttEnabledFromSettings(settings);
    cfg.rigModel = settings.hamlibRigModel;
    cfg.rigPath = settings.hamlibRigPath;
    cfg.baudRate = settings.hamlibBaudRate;
    cfg.dataBits = settings.hamlibDataBits;
    cfg.stopBits = settings.hamlibStopBits;
    cfg.handshake = settings.hamlibHandshake;
    cfg.forceDtr = settings.hamlibForceDtr;
    cfg.forceRts = settings.hamlibForceRts;
    cfg.pttMethod = settings.pttMethod;
    cfg.pttPort = settings.pttPortName;
    cfg.pollIntervalMs = settings.hamlibPollIntervalMs;
    cfg.txAudioRoute = settings.hamlibTxAudioRoute;
    cfg.transmitAudioSource = settings.hamlibTransmitAudioSource;
    cfg.releasePttOnConnect = settings.pttReleasePending;
    configure(cfg);
}

bool HamlibController::isConnected() const
{
    return m_backendConnected.load();
}

double HamlibController::freshTxDialHz() const
{
    const QMutexLocker lock(&m_txDialMutex);
    if (!isConnected() || m_txDialHz <= 0.0) return 0.0;
    // While PTT or the FT split is active the frequency is not polled (the dial may show the temporary TX frequency):
    // the value checked before keying stays the reference until the readback after the transmission.
    return m_txDialHold || std::chrono::steady_clock::now() < m_txDialValidUntil ? m_txDialHz : 0.0;
}

std::chrono::milliseconds HamlibController::txDialValidity() const
{
    return std::chrono::milliseconds(qMax(2500, 3 * m_config.pollIntervalMs));
}

void HamlibController::setTxDialReading(double frequencyHz)
{
    const QMutexLocker lock(&m_txDialMutex);
    m_txDialHz = frequencyHz;
    m_txDialNeedsReadback = false;
    m_txDialValidUntil = frequencyHz > 0.0 ? std::chrono::steady_clock::now() + txDialValidity()
                                           : std::chrono::steady_clock::time_point{};
}

void HamlibController::syncTxDialHold()
{
    const bool hold = m_lastPtt || m_ftSplitTxActive;
    const QMutexLocker lock(&m_txDialMutex);
    // End of a transmission: the held value counts for one more validity window; the readback that follows replaces it.
    // It only completes the transmission that ended: a new keying needs a real readback (confirmTxDialForKeying).
    if (m_txDialHold && !hold && m_txDialHz > 0.0) {
        m_txDialValidUntil = std::chrono::steady_clock::now() + txDialValidity();
        m_txDialNeedsReadback = true;
    }
    m_txDialHold = hold;
}

bool HamlibController::confirmTxDialForKeying(double authorizedDial)
{
    if (authorizedDial <= 0.0) return false;
    bool needsReadback = false;
    {
        const QMutexLocker lock(&m_txDialMutex);
        needsReadback = m_txDialNeedsReadback;
    }
    // The value held over from the last transmission is not a measurement: read the rig now (worker thread, before PTT).
    if (needsReadback && !m_lastPtt && !m_ftSplitTxActive && isConnected()) pollNow();
    const QMutexLocker lock(&m_txDialMutex);
    if (m_txDialNeedsReadback) return false;
    if (!isConnected() || m_txDialHz <= 0.0 || m_txDialHz != authorizedDial) return false;
    return m_txDialHold || std::chrono::steady_clock::now() < m_txDialValidUntil;
}

void HamlibController::readBackAfterPttOff()
{
    if (!m_config.catEnabled || m_ftSplitTxActive) return;   // the split restoration reads back itself
    QTimer::singleShot(0, this, [this] {
        if (isConnected() && !m_lastPtt && !m_ftSplitTxActive) pollNow();
    });
}

bool HamlibController::suspendSerialPortForCw(const QString& port)
{
    if (m_cwPortSuspended) return false;
    if (!M3Serial::sameEndpoint(port,m_config.rigPath)) {
        emitError(QStringLiteral("CW KEY CAT handoff port mismatch.")); return false;
    }
    m_cwReconnect = isConnected();
    m_cwPortSuspended = true;
    if (!disconnectRig()) return false;
    setStatus(QStringLiteral("CAT serial port reserved for CW KEY"));
    return true;
}
bool HamlibController::resumeSerialPortAfterCw()
{
    if (!m_cwPortSuspended) return true;
    m_cwPortSuspended = false;
    const bool reconnect = m_cwReconnect; m_cwReconnect = false;
    return !reconnect || connectRig();
}

bool HamlibController::connectRig()
{
    updateHamlibDiagnostics();
    SessionDiagnostics::instance().record("cat.connectRig",{});
    if (m_cwPortSuspended) return false;
    if (isHamRadioDeluxeModel(m_config.rigModel)) {
        return connectHrd();
    }
#ifndef M3_WITH_HAMLIB
    setStatus(QStringLiteral("Hamlib support not compiled in"));
    return false;
#else
    if (m_rig != nullptr) {
        if (m_config.catEnabled && !m_pollTimer->isActive()) {
            m_pollTimer->start();
        }
        return true;
    }

    updateHamlibDiagnostics();

    RIG *rig = rig_init(static_cast<rig_model_t>(m_config.rigModel));
    if (rig == nullptr) {
        emitError(QStringLiteral("Hamlib rig_init failed for model %1.").arg(m_config.rigModel));
        setStatus(QStringLiteral("CAT init failed"));
        return false;
    }

    auto setHamlibConfig = [this, rig](const char *name,
                                        const QByteArray &value,
                                        bool required) -> bool {
        QString error;
        const bool ok = setHamlibConfIfPresent(rig, name, value, &error);
        if (!ok) {
            const QString msg = QStringLiteral("Hamlib configuration '%1' failed: %2")
                                    .arg(QString::fromLatin1(name),
                                         error.isEmpty() ? QStringLiteral("unknown error") : error);
            emitError(msg);
            return !required;
        }
        const auto token = rig_token_lookup(rig, name);
        if (token == RIG_CONF_END && required) {
            emitError(QStringLiteral("Hamlib configuration token '%1' is not supported by this Hamlib build/model.")
                          .arg(QString::fromLatin1(name)));
            return false;
        }
        return true;
    };

    // WSJT-X-derived conservative Hamlib setup: configure only the user-selected
    // port/path, serial speed and (for read-only/audio-only) ptt_type=None
    // before rig_open(). Do not invent client names, RTS/DTR states, serial
    // handshake, ptt_share or fallback TCP endpoints here.
    const QString rigPathText = m_config.rigPath.trimmed();
    if (rigPathText.isEmpty()) {
        rig_cleanup(rig);
        emitError(QStringLiteral("Hamlib CAT path is empty: choose/type a serial port or an explicit TCP/rigctld endpoint."));
        setStatus(QStringLiteral("CAT path empty"));
        return false;
    }

    const QByteArray path = portPathForHamlib(rigPathText);
    if (!setHamlibConfig("rig_pathname", path, true)) {
        rig_cleanup(rig);
        setStatus(QStringLiteral("CAT configuration failed"));
        return false;
    }

    if (m_config.baudRate > 0) {
        const QByteArray speed = QByteArray::number(m_config.baudRate);
        setHamlibConfig("serial_speed", speed, false);
    }

    // WSJT-X style: serial details are applied only when the user explicitly
    // selected non-default values.  Opening/Test CAT never forces RTS/DTR,
    // never sends PTT OFF and never silently changes handshake.
    if (m_config.dataBits == 7 || m_config.dataBits == 8) {
        setHamlibConfig("data_bits", QByteArray::number(m_config.dataBits), false);
    }
    if (m_config.stopBits == 1 || m_config.stopBits == 2) {
        setHamlibConfig("stop_bits", QByteArray::number(m_config.stopBits), false);
    }
    if (m_config.handshake == "none") {
        setHamlibConfig("serial_handshake", QByteArrayLiteral("None"), false);
    } else if (m_config.handshake == "xonxoff") {
        setHamlibConfig("serial_handshake", QByteArrayLiteral("XONXOFF"), false);
    } else if (m_config.handshake == "hardware") {
        setHamlibConfig("serial_handshake", QByteArrayLiteral("Hardware"), false);
    }
    if (m_config.forceDtr == "on" || m_config.forceDtr == "off") {
        setHamlibConfig("dtr_state", m_config.forceDtr == "on" ? QByteArrayLiteral("ON") : QByteArrayLiteral("OFF"), false);
    }
    if ((m_config.forceRts == "on" || m_config.forceRts == "off") && m_config.handshake != "hardware") {
        setHamlibConfig("rts_state", m_config.forceRts == "on" ? QByteArrayLiteral("ON") : QByteArrayLiteral("OFF"), false);
    }

    if (!m_config.readOnlyTest) {
        if (m_config.pttMethod == "cat_hamlib") {
            // Use the rig backend default CAT PTT, exactly like WSJT-X.
        } else if (m_config.pttMethod == "serial_rts" || m_config.pttMethod == "serial_dtr") {
            const QString pttPortText = m_config.pttPort.trimmed();
            // P audit 14.12.: the same device under another name (by-id alias) is the CAT port: never hand it to Hamlib
            // as a second PTT path (Hamlib compares the names as strings).
            const bool separatePttPort = !pttPortText.isEmpty() &&
                                        pttPortText.compare(QStringLiteral("CAT"), Qt::CaseInsensitive) != 0 &&
                                        !M3Serial::samePort(pttPortText, rigPathText);
            if (separatePttPort) {
                setHamlibConfig("ptt_pathname", portPathForHamlib(pttPortText), false);
            }
            setHamlibConfig("ptt_type", m_config.pttMethod == "serial_dtr" ? QByteArrayLiteral("DTR") : QByteArrayLiteral("RTS"), false);
            setHamlibConfig("ptt_share", QByteArrayLiteral("1"), false);
        } else if (m_config.pttMethod == "none") {
            // Audio-only/VOX style. Avoid touching this in read-only CAT tests.
            setHamlibConfig("ptt_type", QByteArrayLiteral("None"), false);
        }
    }

    /*
     * Keep serial CAT opening deliberately conservative.  v1.56-v1.64 tried
     * to make read-only CAT tests extra safe by forcing optional Hamlib
     * configuration tokens such as ptt_type=None, dtr_state=OFF,
     * rts_state=OFF and client=MultiModeModem before rig_open().  Real Hamlib
     * builds/backends are not consistent here: some Kenwood/Icom/Yaesu
     * models either do not expose those tokens or reject them in a way that
     * makes the following rig_open() fail, even though the same radio works
     * correctly with WSJT-X and with older MultiModeModem releases.
     *
     * Therefore CAT open follows the WSJT-X/v1.40-style path: set only the
     * required user-selected path, serial speed and a best-effort ptt_type=None
     * for read-only/audio-only cases, then open the rig.  Read-only safety is
     * enforced by this class itself: readOnlyTest blocks setPtt(true), and the
     * CAT test performs only read operations (frequency and mode). We do not send any PTT command during
     * Test CAT.
     */

    const int openRet = rig_open(rig);
    if (openRet != RIG_OK) {
        const QString err = hamlibErrorText(openRet);
        m_lastCatErrorDetail = hamlibErrorDetail(openRet).left(4000);
        rig_cleanup(rig);
        // P-40: a failed open is reported like a lost link and retried every few seconds; repeated failures of the
        // retries go to the runlog only.
        if (m_reconnectAttempt == 0) emitError(QStringLiteral("Hamlib CAT open failed: %1").arg(err));
        setStatus(QStringLiteral("CAT open failed"));
        if (m_config.catEnabled) {
            reportCatLinkLost(QStringLiteral("%1: %2").arg(rigPathText, err));
            m_reconnectTimer->start();
        }
        return false;
    }

    m_rig = rig;
    ++m_connectionGeneration;   // P audit 14.12.: confirmed TX modes belong to one connection
    m_backendConnected.store(true);
#ifdef HAMLIB_CACHE_ALWAYS
    // Hamlib answers rig_get_freq() from its cache for a while after
    // rig_set_freq(): with the CAT port on the wrong device (ttyS4 instead of
    // the FTX-1, 2026-11-14) a QSY then "read back" the requested frequency
    // although the radio never answered.  m³ polls itself, so every readback
    // must come from the radio.
    rig_set_cache_timeout_ms(rig, HAMLIB_CACHE_FREQ, 0);
#endif
    setStatus(QStringLiteral("CAT connected"));
    // P audit 14.12.: an open port is no proof of a working link. After a loss the reopen counts only with a valid
    // frequency answer (noteCatPollResult); until then a failed poll closes the handle again and the retries go on.
    if (m_reconnectAttempt > 0) {
        SessionDiagnostics::instance().record("cat.reconnect", {{"attempt", m_reconnectAttempt}, {"opened", true}});
        m_reconnectAwaitingAnswer = true;
    }
    m_reconnectTimer->stop();

    // U-030: the last session ended with an unconfirmed PTT OFF: release first, before anything else is sent.
    if (m_config.releasePttOnConnect && m_config.pttEnabled && !m_config.readOnlyTest) {
        releasePttPendingFromLastSession();
        if (m_pttRecoveryActive) return true;
    }

    if (m_config.catEnabled) {
        m_pollTimer->start();
        pollNow();
        applyTxModeOnce();
    }

    return true;
#endif
}

// Betreiberentscheidung 12.12.2026: the radio mode on TX (USB or Data/Pkt) is checked once when CAT connects or the
// setting changes, not at every PTT edge; the radio then stays in that mode (no restore after TX).
void HamlibController::applyTxModeOnce()
{
#ifdef M3_WITH_HAMLIB
    // P audit 14.12.: TX needs the configured TX mode confirmed on this connection; a failed setting blocks TX
    // (txModeForKeying) instead of only being logged.
    m_txModeReady.store(m_config.txAudioRoute == QStringLiteral("default") || isHamRadioDeluxeModel(m_config.rigModel));
    if (m_rig == nullptr || !m_config.catEnabled || m_lastPtt || m_config.readOnlyTest) return;
    if (m_config.txAudioRoute == QStringLiteral("default")) return;
    // P audit 14.12.: no mode write while RX is not certain (unconfirmed PTT OFF, external TX); TX stays blocked
    // (m_txModeReady false) and the mode is set after the confirmed release.
    if (!verifiedIdle()) {
        m_txModeRetryAfterRelease = true;
        SessionDiagnostics::instance().record("cat.txMode", {{"route", m_config.txAudioRoute}, {"deferred", true}});
        return;
    }
    m_txModeRetryAfterRelease = false;
    m_havePreTxMode = false;
    capturePreTxMode();
    const QString before = m_havePreTxMode ? QString::fromLatin1(rig_strrmode(static_cast<rmode_t>(m_preTxMode))) : QStringLiteral("?");
    m_txModeChangedByM3 = false;
    bool ok = m_config.txAudioRoute == QStringLiteral("usb") ? forceUsbMode(false) : forceDataUsbMode(false);
    const bool changed = m_txModeChangedByM3;
    m_txModeChangedByM3 = false;
    if (ok && changed) {   // confirm: the rig may accept the command and stay in the old mode
        m_havePreTxMode = false;
        capturePreTxMode();
        ok = m_havePreTxMode && modeFitsTxRoute(m_config.txAudioRoute, QString::fromLatin1(rig_strrmode(static_cast<rmode_t>(m_preTxMode))));
    }
    m_havePreTxMode = false;          // nothing is restored later
    m_txModeReady.store(ok);
    SessionDiagnostics::instance().record("cat.txMode", {{"route", m_config.txAudioRoute}, {"before", before}, {"changed", changed}, {"ok", ok}});
    if (!ok) emitError(QStringLiteral("CAT: the radio mode for TX could not be set; TX stays blocked until CAT connects again or the TX mode setting changes."));
    if (ok && changed)
        emit infoMessage(QStringLiteral("CAT: radio mode for TX set once to %1 (was %2).")
                             .arg(m_config.txAudioRoute == QStringLiteral("usb") ? QStringLiteral("USB") : QStringLiteral("Data/Pkt"), before));
    else if (ok)
        emit infoMessage(QStringLiteral("CAT: radio already in the TX mode (%1).").arg(before));
#endif
}

bool HamlibController::disconnectRig()
{
    SessionDiagnostics::instance().record("cat.disconnectRig",{});
    setTxDialReading(0.0);
    if (m_pollTimer != nullptr) {
        m_pollTimer->stop();
    }
    if (m_reconnectTimer != nullptr) m_reconnectTimer->stop();
    m_reconnectAttempt = 0;
    m_reconnectAwaitingAnswer = false;

    // Fail safe before releasing either backend.  Never rely on closing the
    // serial/TCP handle to imply PTT OFF: several radios latch TX state.
    const bool backendWasConnected = isConnected();
    const bool pttOffConfirmed = backendWasConnected ? setPtt(false) : m_pttOffConfirmed;
    if (!pttOffConfirmed) {
        emitError(QStringLiteral("CAT disconnect: the radio did not confirm PTT OFF; transmitter state remains unknown after closing the backend"));
    }
    if (pttOffConfirmed && m_ftSplitTxActive && !endFtSplitTx()) {
        emitError(QStringLiteral("CAT disconnect: FT split state could not be fully restored before closing the backend."));
    } else if (!pttOffConfirmed && m_ftSplitTxActive) {
        emitError(QStringLiteral("CAT disconnect: FT split restore was not attempted because PTT OFF was not confirmed; inspect the radio manually."));
    }
    disconnectHrd();
    m_backendConnected.store(false);
    setTxDialReading(0.0);
#ifdef M3_WITH_HAMLIB
    if (m_rig != nullptr) {
        RIG *rig = static_cast<RIG *>(m_rig);
        rig_close(rig);
        rig_cleanup(rig);
        m_rig = nullptr;
    }
#endif
    m_lastFrequencyHz = 0.0;
    m_ts890Filter.reset();
    m_filterContext.clear();
    m_ftx1WidthClock.invalidate();
    m_ftx1WidthHz = 0;
    m_filterRetryClock.invalidate();
    emit receiverFilterChanged(QString(), 0, 0);
    if (!m_lastModeName.isEmpty()) {
        m_lastModeName.clear();
        emit modeChanged(QString());
    }
    // setPtt(false) already published the confirmed transition.  If it failed,
    // deliberately retain the conservative ON/unknown state instead of lying
    // to the UI merely because the transport handle has been closed.
    if (pttOffConfirmed) {
        m_lastPtt = false;
        syncTxDialHold();
    } else if (backendWasConnected) {
        m_lastPtt = true;
        syncTxDialHold();
    }
    txMeteringChanged();
#ifdef M3_WITH_HAMLIB
    m_havePreTxMode = false;
    m_preTxMode = 0;
    m_preTxPassband = 0;
    m_preTxModeVfo = 0;
    m_preTxModeWasSplit = false;
    m_ftSplitRxVfo = 0;
    m_ftSplitTxVfo = 0;
    m_ftSplitPreviousState = 0;
    m_ftSplitPreviousTxVfo = 0;
    m_ftSplitPreviousTxFrequencyHz = 0.0;
#endif
    m_ftSplitTxActive = false;
    syncTxDialHold();
    m_ftSplitTxOperation.clear();
    m_ftSplitRxFrequencyHz = 0.0;
    m_ftSplitTxFrequencyHz = 0.0;
    return pttOffConfirmed;
}

void HamlibController::pollNow()
{
    updateHamlibDiagnostics();
    const auto tracePoll=qScopeGuard([this]{if(SessionDiagnostics::instance().enabled())SessionDiagnostics::instance().record("cat.poll",{{"frequency_hz",m_lastFrequencyHz},{"mode",m_lastModeName},{"ptt",m_lastPtt},{"connected",isConnected()}});});
    if (m_cwPortSuspended) return;
    if (!m_config.catEnabled) {
        return;
    }

    // Split/Fake-It temporarily changes a CAT frequency for TX. Never publish
    // that transient value as the station RX frequency or band selection.
    // During CAT PTT only the TX meters are read.
    if (m_lastPtt) {
        pollTxMeters();
        return;
    }
    if (m_ftSplitTxActive) {
        return;
    }

    if (isHamRadioDeluxeModel(m_config.rigModel)) {
        noteCatPollResult(pollHrd(), QStringLiteral("HRD"));
        return;
    }

#ifndef M3_WITH_HAMLIB
    return;
#else
    if (m_rig == nullptr && !connectRig()) {
        noteCatPollResult(false, QStringLiteral("CAT connection could not be opened"));
        return;
    }
    if (m_rig == nullptr) {
        noteCatPollResult(false, QStringLiteral("CAT connection could not be opened"));
        return;
    }

    RIG *rig = static_cast<RIG *>(m_rig);

    // Always ask the rig which VFO is active before reading the frequency.
    // Hamlib's Kenwood backend can otherwise keep STATE(current_vfo) cached
    // as VFO A after open; on rigs such as the TS-890S, manual changes on
    // the front panel while operating on VFO B would then look like a stale
    // frequency in MultiModeModem.  If the backend cannot report the active VFO we
    // fall back to RIG_VFO_CURR, preserving the old behaviour.
    vfo_t activeVfo = RIG_VFO_CURR;
    const int vfoRet = rig_get_vfo(rig, &activeVfo);
    if (vfoRet != RIG_OK || activeVfo == RIG_VFO_NONE) {
        activeVfo = RIG_VFO_CURR;
    }

    freq_t freq = 0.0;
    int freqRet = rig_get_freq(rig, activeVfo, &freq);
    if (freqRet != RIG_OK && activeVfo != RIG_VFO_CURR) {
        freqRet = rig_get_freq(rig, RIG_VFO_CURR, &freq);
    }

    if (freqRet == RIG_OK && freq > 0.0) {
        const double hz = static_cast<double>(freq);
        setTxDialReading(hz);
        if (qAbs(hz - m_lastFrequencyHz) >= 1.0) {
            m_lastFrequencyHz = hz;
            emit frequencyChanged(hz);
        }
        setStatus(QStringLiteral("CAT connected"));
        noteCatPollResult(true);
    } else {
        setTxDialReading(0.0);
        if (freqRet != RIG_OK) {
            emitError(QStringLiteral("Hamlib get frequency failed: %1")
                          .arg(hamlibErrorText(freqRet)));
        }
        setStatus(QStringLiteral("CAT frequency error"));
        m_lastCatErrorDetail = freqRet != RIG_OK ? hamlibErrorDetail(freqRet).left(4000) : QString();
        noteCatPollResult(false, freqRet != RIG_OK ? hamlibErrorText(freqRet) : QStringLiteral("no frequency"));
    }

    if (m_externalTransmit) pollTxMeters();

    // Poll the active demodulation mode together with frequency.  RTTY uses
    // this only as a polarity prior; no mode-setting command is issued here.
    rmode_t mode = RIG_MODE_NONE;
    pbwidth_t width = 0;
    int modeRet = rig_get_mode(rig, activeVfo, &mode, &width);
    if (modeRet != RIG_OK && activeVfo != RIG_VFO_CURR) {
        modeRet = rig_get_mode(rig, RIG_VFO_CURR, &mode, &width);
    }
    if (modeRet == RIG_OK && mode != RIG_MODE_NONE) {
        const QString modeName = QString::fromLatin1(rig_strrmode(mode)).trimmed().toUpper();
        if (!modeName.isEmpty() && modeName != m_lastModeName) {
            m_lastModeName = modeName;
            emit modeChanged(modeName);
        }
        // The bundled Kenwood backend reports rig_passband_normal() for the
        // TS-890, not the front-panel DSP width. Read its documented controls
        // on this same CAT worker/handle; never open a second serial session.
        if (rig->caps->rig_model == RIG_MODEL_TS890S) {
            const QString context = modeName + QLatin1Char('/') + QString::number(activeVfo);
            if (context != m_filterContext) {
                m_filterContext = context;
                m_ts890Filter.reset();
                m_filterRetryClock.invalidate();
                emit receiverFilterChanged(modeName, 0, 0);
            }
            if (m_filterRetryClock.isValid() && m_filterRetryClock.elapsed() < 30000) return;
            const QByteArray cmd = m_ts890Filter.command(modeName);
            if (cmd.isEmpty()) {
                emit receiverFilterChanged(modeName, 0, 0);
                return;
            }
            unsigned char reply[64] = {};
            unsigned char terminator[] = {';', 0};
            const int size = rig_send_raw(rig,
                reinterpret_cast<const unsigned char *>(cmd.constData()), cmd.size(),
                reply, static_cast<int>(sizeof(reply)), terminator);
            bool complete = false;
            if (size <= 0 || size >= static_cast<int>(sizeof(reply)) ||
                !m_ts890Filter.accept(modeName, QByteArray(reinterpret_cast<const char *>(reply), size), complete)) {
                m_ts890Filter.reset();
                m_filterRetryClock.start();
                emit receiverFilterChanged(modeName, 0, 0);
                // Optional telemetry failure must not mark CAT disconnected,
                // change the mode, or prevent a subsequent PTT OFF.
            } else if (complete) {
                m_filterRetryClock.invalidate();
                emit receiverFilterChanged(modeName, m_ts890Filter.widthHz(), 2);
            }
        } else if (rig->caps->rig_model == RIG_MODEL_FTX1 &&
                   (Ftx1Width::isSsbMode(modeName) || Ftx1Width::isDataMode(modeName))) {
            // Hamlib only knows a nominal width here; read the radio's SH value
            // on mode changes and every 10 s (front-panel changes).
            const QString context = modeName + QLatin1Char('/') + QString::number(activeVfo);
            if (context != m_filterContext || !m_ftx1WidthClock.isValid() || m_ftx1WidthClock.elapsed() >= 10000) {
                m_filterContext = context;
                m_ftx1WidthClock.start();
                m_ftx1WidthHz = Ftx1Width::hzForIndex(modeName, readFtx1WidthIndex(rig));
            }
            emit receiverFilterChanged(modeName, m_ftx1WidthHz, m_ftx1WidthHz > 0 ? 2 : 0);
        } else {
            emit receiverFilterChanged(modeName, width > 0 && width <= 12000 ? static_cast<int>(width) : 0,
                                       width > 0 && width <= 12000 ? 1 : 0);
        }
    } else {
        m_ts890Filter.reset();
        m_filterContext.clear();
        if (!m_lastModeName.isEmpty()) {
            m_lastModeName.clear();
            emit modeChanged(QString());
        }
        emit receiverFilterChanged(QString(), 0, 0);
    }
#endif
}


void HamlibController::setExternalTransmit(bool active)
{
    if (m_externalTransmit == active) return;
    m_externalTransmit = active;
    if (!active) QTimer::singleShot(0, this, &HamlibController::afterVerifiedRelease);
    txMeteringChanged();
}

// Called whenever CAT PTT or external TX changes. Starts or ends one metered
// transmission and publishes its state.
void HamlibController::txMeteringChanged()
{
    const bool transmitting = m_lastPtt || m_externalTransmit;
    if (transmitting == m_txMetering) return;
    m_txMetering = transmitting;
    if (transmitting) {
        m_txWatts = -1.0;
        m_txSwr = -1.0;
        m_txAlc = -1.0;
    }
    emit txMetersChanged(transmitting, m_txWatts, m_txSwr, m_txAlc);
}

// Output power and SWR during TX, read as JTDX does: RFPOWER_METER_WATTS and
// SWR, plus ALC (Hamlib scale 0..1), each only when the backend reports it. A failed read is not a CAT
// error; it must never interfere with PTT.
void HamlibController::pollTxMeters()
{
#ifdef M3_WITH_HAMLIB
    if (!m_txMetering || m_rig == nullptr) return;
    RIG *rig = static_cast<RIG *>(m_rig);
    double watts = -1.0;
    double swr = -1.0;
    double alc = -1.0;
    value_t value;
    if (rig_has_get_level(rig, RIG_LEVEL_RFPOWER_METER_WATTS) &&
        rig_get_level(rig, RIG_VFO_CURR, RIG_LEVEL_RFPOWER_METER_WATTS, &value) == RIG_OK &&
        value.f >= 0.0f && value.f < 10000.0f) {
        watts = value.f;
    }
    if (rig_has_get_level(rig, RIG_LEVEL_SWR) &&
        rig_get_level(rig, RIG_VFO_CURR, RIG_LEVEL_SWR, &value) == RIG_OK &&
        value.f >= 1.0f && value.f < 100.0f) {
        swr = value.f;
    }
    if (rig_has_get_level(rig, RIG_LEVEL_ALC) &&
        rig_get_level(rig, RIG_VFO_CURR, RIG_LEVEL_ALC, &value) == RIG_OK &&
        value.f >= 0.0f && value.f <= 1.0f) {
        alc = value.f;
    }
    if (watts == m_txWatts && swr == m_txSwr && alc == m_txAlc) return;
    m_txWatts = watts;
    m_txSwr = swr;
    m_txAlc = alc;
    emit txMetersChanged(true, watts, swr, alc);
#endif
}

#ifdef M3_WITH_HAMLIB
namespace {
// Modes the rig's Hamlib backend declares in its receive ranges (any rig, no
// model-specific code). 0 = the backend declares none: try and see.
rmode_t declaredRigModes(const RIG *rig)
{
    rmode_t modes = RIG_MODE_NONE;
    if (rig == nullptr || rig->caps == nullptr) return modes;
    for (const freq_range_t *list : {rig->caps->rx_range_list1, rig->caps->rx_range_list2})
        for (int i = 0; i < HAMLIB_FRQRANGESIZ && !RIG_IS_FRNG_END(list[i]); ++i) modes |= list[i].modes;
    return modes;
}

bool isDataSsbMode(rmode_t mode)
{
    if (mode == RIG_MODE_PKTUSB || mode == RIG_MODE_PKTLSB) return true;
#ifdef RIG_MODE_USBD1
    if (mode == RIG_MODE_USBD1 || mode == RIG_MODE_USBD2 || mode == RIG_MODE_USBD3) return true;
#endif
#ifdef RIG_MODE_LSBD1
    if (mode == RIG_MODE_LSBD1 || mode == RIG_MODE_LSBD2 || mode == RIG_MODE_LSBD3) return true;
#endif
    return false;
}

bool isLowerSsbMode(rmode_t mode)
{
    if (mode == RIG_MODE_LSB || mode == RIG_MODE_PKTLSB) return true;
#ifdef RIG_MODE_LSBD1
    if (mode == RIG_MODE_LSBD1 || mode == RIG_MODE_LSBD2 || mode == RIG_MODE_LSBD3) return true;
#endif
    return false;
}

// Data modes of one sideband in order of preference (generic Hamlib names first).
QVector<rmode_t> dataModesFor(bool lower)
{
    QVector<rmode_t> out{lower ? RIG_MODE_PKTLSB : RIG_MODE_PKTUSB};
#ifdef RIG_MODE_USBD1
    if (!lower) out << RIG_MODE_USBD1 << RIG_MODE_USBD2 << RIG_MODE_USBD3;
#endif
#ifdef RIG_MODE_LSBD1
    if (lower) out << RIG_MODE_LSBD1 << RIG_MODE_LSBD2 << RIG_MODE_LSBD3;
#endif
    return out;
}
} // namespace
#endif

bool HamlibController::setDataSideband(bool lower)
{
    SessionDiagnostics::instance().record("cat.setDataSideband", {{"lower", lower}});
    m_lowerSideband = lower;
#ifndef M3_WITH_HAMLIB
    return false;
#else
    if (m_rig == nullptr || m_config.readOnlyTest || m_ftSplitTxActive || m_lastPtt ||
        isHamRadioDeluxeModel(m_config.rigModel)) return false;
    RIG *rig = static_cast<RIG *>(m_rig);
    rmode_t mode = RIG_MODE_NONE;
    pbwidth_t width = 0;
    if (rig_get_mode(rig, RIG_VFO_CURR, &mode, &width) != RIG_OK) return false;
    const bool ssb = mode == RIG_MODE_USB || mode == RIG_MODE_LSB || isDataSsbMode(mode);
    if (!ssb || isLowerSsbMode(mode) == lower) return true;   // CW/FM/AM, or already right

    // Same kind (data or plain SSB) on the other sideband, among the modes the
    // rig's backend declares; plain SSB as the last resort for data.
    const rmode_t declared = declaredRigModes(rig);
    QVector<rmode_t> candidates = isDataSsbMode(mode) ? dataModesFor(lower) : QVector<rmode_t>{};
    candidates << (lower ? RIG_MODE_LSB : RIG_MODE_USB);
    for (const rmode_t target : candidates) {
        if (declared != RIG_MODE_NONE && !(declared & target)) continue;
        if (rig_set_mode(rig, RIG_VFO_CURR, target, RIG_PASSBAND_NOCHANGE) == RIG_OK) {
            m_sidebandUnsupportedReported = false;
            emit infoMessage(QStringLiteral("CAT: sideband %1 (%2).").arg(lower ? QStringLiteral("LSB") : QStringLiteral("USB"),
                                                                           QString::fromLatin1(rig_strrmode(target))));
            pollNow();
            return true;
        }
    }
    if (!m_sidebandUnsupportedReported) {   // once, not on every retry
        m_sidebandUnsupportedReported = true;
        emit infoMessage(QStringLiteral("CAT: this rig (Hamlib model %1) accepted no %2 mode; the sideband stays as it is.")
                             .arg(rig->caps->rig_model).arg(lower ? QStringLiteral("LSB") : QStringLiteral("USB")));
    }
    return false;
#endif
}

bool HamlibController::setDataPassbandHz(int widthHz)
{
    SessionDiagnostics::instance().record("cat.setDataPassbandHz", {{"width_hz", widthHz}});
#ifndef M3_WITH_HAMLIB
    Q_UNUSED(widthHz)
    return false;
#else
    if (widthHz <= 0 || m_rig == nullptr || m_config.readOnlyTest || m_ftSplitTxActive ||
        isHamRadioDeluxeModel(m_config.rigModel)) return false;
    RIG *rig = static_cast<RIG *>(m_rig);
    rmode_t mode = RIG_MODE_NONE;
    pbwidth_t width = 0;
    if (rig_get_mode(rig, RIG_VFO_CURR, &mode, &width) != RIG_OK) return false;
    const bool dataOrSsb = mode == RIG_MODE_USB || mode == RIG_MODE_LSB ||
                           mode == RIG_MODE_PKTUSB || mode == RIG_MODE_PKTLSB;
    const QString modeName = QString::fromLatin1(rig_strrmode(mode)).trimmed().toUpper();
    if (!dataOrSsb) {
        SessionDiagnostics::instance().record("cat.setDataPassbandHz.skipped", {{"mode", modeName}});
        return false;
    }
    if (rig->caps->rig_model == RIG_MODEL_FTX1) {
        // Hamlib 4.7 sends a malformed SH command for the FTX-1; use Table 5.
        const int index = Ftx1Width::indexForHz(modeName, widthHz);
        const QByteArray cmd = Ftx1Width::setCommand(index);
        const int sent = rig_send_raw(rig, reinterpret_cast<const unsigned char *>(cmd.constData()), cmd.size(),
                                      nullptr, 0, nullptr);
        SessionDiagnostics::instance().record("cat.ftx1.setWidth",
            {{"command", QString::fromLatin1(cmd)}, {"index", index},
             {"table_hz", Ftx1Width::hzForIndex(modeName, index)}, {"result", sent}});
        if (sent < 0) {
            emitError(QStringLiteral("FTX-1 could not set the receive width (%1): %2")
                          .arg(QString::fromLatin1(cmd), hamlibErrorText(sent)));
            return false;
        }
        const int readIndex = readFtx1WidthIndex(rig);
        m_ftx1WidthClock.start();
        m_ftx1WidthHz = Ftx1Width::hzForIndex(modeName, readIndex);
        SessionDiagnostics::instance().record("cat.ftx1.readWidth",
            {{"index", readIndex}, {"width_hz", m_ftx1WidthHz}});
        bool shiftOk = true;
        if (Ftx1Width::isDataMode(modeName) && m_ftx1WidthHz > 0) {
            // The DATA filter is centred on DATA SHIFT; move it so the
            // passband runs from 0 Hz to the waterfall's upper edge.
            const int shiftHz = Ftx1Width::dataShiftForWidth(m_ftx1WidthHz);
            const QByteArray shiftCmd = Ftx1Width::dataShiftSetCommand(shiftHz);
            const int shiftSent = rig_send_raw(rig, reinterpret_cast<const unsigned char *>(shiftCmd.constData()),
                                               shiftCmd.size(), nullptr, 0, nullptr);
            const int readShift = shiftSent < 0 ? -1 : readFtx1DataShiftHz(rig);
            shiftOk = readShift == shiftHz;
            SessionDiagnostics::instance().record("cat.ftx1.setDataShift",
                {{"command", QString::fromLatin1(shiftCmd)}, {"shift_hz", shiftHz},
                 {"read_hz", readShift}, {"result", shiftSent}});
            if (readShift >= 0)
                emit infoMessage(QStringLiteral("CAT: FTX-1 DATA SHIFT %1 Hz: passband %2-%3 Hz")
                                       .arg(readShift).arg(qMax(0, readShift - m_ftx1WidthHz / 2))
                                       .arg(readShift + m_ftx1WidthHz / 2));
            else
                emitError(QStringLiteral("FTX-1 DATA SHIFT could not be read back after %1")
                              .arg(QString::fromLatin1(shiftCmd)));
        }
        emit receiverFilterChanged(modeName, m_ftx1WidthHz, m_ftx1WidthHz > 0 ? 2 : 0);
        return readIndex == index && shiftOk;
    }
    const int ret = rig_set_mode(rig, RIG_VFO_CURR, mode, static_cast<pbwidth_t>(widthHz));
    if (ret != RIG_OK) {
        emitError(QStringLiteral("Hamlib could not set the receive passband to %1 Hz: %2")
                      .arg(widthHz).arg(hamlibErrorText(ret)));
        return false;
    }
    rmode_t readMode = RIG_MODE_NONE;
    pbwidth_t readWidth = 0;
    if (rig_get_mode(rig, RIG_VFO_CURR, &readMode, &readWidth) == RIG_OK && readWidth > 0)
        emit receiverFilterChanged(modeName, static_cast<int>(readWidth), 1);
    return true;
#endif
}

bool HamlibController::setFrequencyHz(double frequencyHz)
{
    updateHamlibDiagnostics();
    SessionDiagnostics::instance().record("cat.setFrequencyHz",{{"frequency_hz",frequencyHz}});
    if (frequencyHz <= 0.0) {
        return false;
    }
    if (m_ftSplitTxActive) {
        // Not lost: the frequency is set as soon as the split TX state is
        // restored (endFtSplitTx), e.g. after a mode change during TX.
        m_pendingQsyHz = frequencyHz;
        SessionDiagnostics::instance().record("cat.setFrequencyHz.deferred", {{"frequency_hz", frequencyHz}});
        emit infoMessage(QStringLiteral("CAT: QSY to %1 MHz deferred until the FT split TX state is restored.")
                             .arg(frequencyHz / 1e6, 0, 'f', 6));
        return false;
    }
    m_pendingQsyHz = 0.0;
    setTxDialReading(0.0);

    if (isHamRadioDeluxeModel(m_config.rigModel)) {
        if (m_hrdSocket == nullptr || m_hrdSocket->state() != QTcpSocket::ConnectedState) {
            if (!connectHrd()) {
                return false;
            }
        }
        QString error;
        setTxDialReading(0.0);
        const QString command = QStringLiteral("set frequency %1").arg(QString::number(frequencyHz, 'f', 0));
        if (!hrdSendSimpleCommand(command, &error)) {
            emitError(QStringLiteral("HRD set frequency failed: %1").arg(error));
            return false;
        }
        // A successful write is not a frequency measurement.  Read the radio
        // back immediately and publish that value, so the FT band selector is
        // driven by the actual rig state rather than by the requested QSY.
        m_lastFrequencyHz = 0.0;
        return pollHrd();
    }

#ifndef M3_WITH_HAMLIB
    emitError(QStringLiteral("Hamlib frequency set requested, but Hamlib support is not compiled in."));
    return false;
#else
    if (m_config.readOnlyTest) {
        emitError(QStringLiteral("Frequency set blocked: this controller instance is in read-only CAT-test mode."));
        return false;
    }
    if (m_rig == nullptr && !connectRig()) {
        return false;
    }
    if (m_rig == nullptr) {
        return false;
    }

    RIG *rig = static_cast<RIG *>(m_rig);

    // Tune the VFO that the radio reports as currently active.  This avoids
    // changing VFO A while the operator is actually listening on VFO B, which
    // was reported with the Kenwood TS-890S.
    vfo_t activeVfo = RIG_VFO_CURR;
    const int vfoRet = rig_get_vfo(rig, &activeVfo);
    if (vfoRet != RIG_OK || activeVfo == RIG_VFO_NONE) {
        activeVfo = RIG_VFO_CURR;
    }

    setTxDialReading(0.0);
    int ret = rig_set_freq(rig, activeVfo, static_cast<freq_t>(frequencyHz));
    if (ret != RIG_OK && activeVfo != RIG_VFO_CURR) {
        ret = rig_set_freq(rig, RIG_VFO_CURR, static_cast<freq_t>(frequencyHz));
    }
    if (ret != RIG_OK) {
        emitError(QStringLiteral("Hamlib set frequency failed: %1")
                      .arg(hamlibErrorText(ret)));
        return false;
    }
    // A successful write is not a frequency measurement.  Force an immediate
    // CAT readback; pollNow() emits frequencyChanged only with the value that
    // the active VFO really reports.
    m_lastFrequencyHz = 0.0;
    pollNow();
    if (m_lastFrequencyHz <= 0.0) {
        emitError(QStringLiteral("Hamlib frequency set succeeded, but CAT readback failed."));
        return false;
    }
    return true;
#endif
}

bool HamlibController::beginFtSplitTx(const QString &operation, int rfShiftHz)
{
    SessionDiagnostics::instance().record("cat.beginFtSplitTx",{{"operation",operation},{"shift_hz",rfShiftHz}});
    const CatIoTrace ioTrace("beginFtSplitTx");
    const QString op = operation.trimmed().toLower();
    if (op != QStringLiteral("rig") && op != QStringLiteral("fake_it")) {
        emitError(QStringLiteral("FT split TX requested with an invalid operation mode: %1").arg(operation));
        return false;
    }
    if (m_config.readOnlyTest) {
        emitError(QStringLiteral("FT split TX blocked: this controller instance is in read-only CAT-test mode."));
        return false;
    }
    if (!m_config.catEnabled) {
        emitError(QStringLiteral("FT split TX requires CAT control to be enabled."));
        return false;
    }
    if (m_ftSplitTxActive) {
        emitError(QStringLiteral("FT split TX transaction is already active; refusing a second concurrent owner."));
        return false;
    }

    if (isHamRadioDeluxeModel(m_config.rigModel)) {
        if (op == QStringLiteral("rig")) {
            emitError(QStringLiteral("FT Split Operation/Rig is unavailable through the HRD backend because it does not expose Hamlib's native split-TX VFO abstraction; use Fake It or direct Hamlib CAT."));
            return false;
        }
        if (m_hrdSocket == nullptr || m_hrdSocket->state() != QTcpSocket::ConnectedState) {
            if (!connectHrd()) return false;
        }
        if (!pollHrd()) {
            emitError(QStringLiteral("FT Fake It could not read the current HRD frequency before TX."));
            return false;
        }
        const double rxHz = m_lastFrequencyHz;
        const double txHz = rxHz + static_cast<double>(rfShiftHz);
        if (rxHz <= 0.0 || txHz <= 0.0) {
            emitError(QStringLiteral("FT Fake It calculated an invalid CAT frequency."));
            return false;
        }
        QString error;
        if (rfShiftHz != 0 &&
            !hrdSendSimpleCommand(QStringLiteral("set frequency %1").arg(QString::number(txHz, 'f', 0)), &error)) {
            emitError(QStringLiteral("FT Fake It could not set the temporary HRD TX frequency: %1").arg(error));
            return false;
        }
        m_ftSplitTxOperation = op;
        m_ftSplitRxFrequencyHz = rxHz;
        m_ftSplitTxFrequencyHz = txHz;
        m_ftSplitTxActive = true;
        syncTxDialHold();
        setStatus(QStringLiteral("CAT connected / FT Fake It TX prepared"));
        return true;
    }

#ifndef M3_WITH_HAMLIB
    Q_UNUSED(rfShiftHz);
    emitError(QStringLiteral("FT split TX requested, but Hamlib support is not compiled in."));
    return false;
#else
    if (m_rig == nullptr && !connectRig()) return false;
    if (m_rig == nullptr) return false;

    RIG *rig = static_cast<RIG *>(m_rig);

    // The RX frequency is always the currently selected receive frequency.
    // Rig Split must never retune it.  A concrete VFO identity is only a hint
    // for choosing Hamlib's logical split partner; many valid backends (e.g.
    // IC-9700) intentionally do not implement rig_get_vfo().
    const bool fakeIt = op == QStringLiteral("fake_it");
    vfo_t reportedRxVfo = RIG_VFO_CURR;
    if (!fakeIt) {   // P-34: Fake It retunes RIG_VFO_CURR and never uses the VFO identity (saves VS;, ~75 ms)
        const int vfoRet = rig_get_vfo(rig, &reportedRxVfo);
        if (vfoRet != RIG_OK || reportedRxVfo == RIG_VFO_NONE) {
            reportedRxVfo = RIG_VFO_CURR;
        }
    }

    freq_t rxFrequency = 0.0;
    int ret = RIG_OK;
    // P-34: Fake It takes a dial readback of the last 1.2 s (CAT poll, the same measurement confirmTxDialForKeying
    // accepts) instead of asking again (FA;, ~135 ms before the CQ start). Older, held or unconfirmed: read now.
    double recentDial = 0.0;
    if (fakeIt && !m_lastPtt) {
        const QMutexLocker lock(&m_txDialMutex);
        const auto now = std::chrono::steady_clock::now();
        if (!m_txDialHold && !m_txDialNeedsReadback && m_txDialHz > 0.0 && m_txDialHz == m_lastFrequencyHz &&
            m_txDialValidUntil - txDialValidity() + std::chrono::milliseconds(1200) > now)
            recentDial = m_txDialHz;
    }
    if (recentDial > 0.0) {
        rxFrequency = static_cast<freq_t>(recentDial);
    } else {
        ret = rig_get_freq(rig, RIG_VFO_CURR, &rxFrequency);
        setTxDialReading(ret == RIG_OK && rxFrequency > 0.0 ? static_cast<double>(rxFrequency) : 0.0);
    }
    if (ret != RIG_OK || rxFrequency <= 0.0) {
        emitError(QStringLiteral("FT split TX could not read the current RX frequency: %1")
                      .arg(hamlibErrorText(ret)));
        return false;
    }
    const freq_t targetFrequency = rxFrequency + static_cast<freq_t>(rfShiftHz);
    if (targetFrequency <= 0.0) {
        emitError(QStringLiteral("FT split TX calculated an invalid TX frequency."));
        return false;
    }

    if (op == QStringLiteral("fake_it")) {
        // WSJT-X/JTDX Fake It: deliberately retune the current RX VFO only for
        // the TX interval, then restore the exact RX frequency after PTT OFF.
        if (rfShiftHz != 0) {
            ret = setFrequencyRetrying(rig, RIG_VFO_CURR, targetFrequency); // IC8TEM: retries
            if (ret != RIG_OK) {
                emitError(QStringLiteral("FT Fake It could not set the temporary TX frequency: %1")
                              .arg(hamlibErrorText(ret)));
                return false;
            }
        }
        m_ftSplitTxOperation = op;
        m_ftSplitRxFrequencyHz = static_cast<double>(rxFrequency);
        m_ftSplitTxFrequencyHz = static_cast<double>(targetFrequency);
        m_ftSplitRxVfo = static_cast<qint64>(RIG_VFO_CURR);
        m_ftSplitTxVfo = static_cast<qint64>(RIG_VFO_CURR);
        m_ftSplitTxActive = true;
        syncTxDialHold();
        setStatus(QStringLiteral("CAT connected / FT Fake It TX prepared"));
        return true;
    }

    // Native Rig Split. Preserve the operator's current split assignment.
    // For a new split, select only Hamlib's logical A/B or MAIN/SUB side using
    // the same vfo_list strategy as WSJT-X; Hamlib remains responsible for
    // mapping that selector to the radio's actual VFO/slice/bank topology.
    split_t previousSplit = RIG_SPLIT_OFF;
    vfo_t previousTxVfo = RIG_VFO_NONE;
    ret = rig_get_split_vfo(rig, RIG_VFO_CURR, &previousSplit, &previousTxVfo);
    if (ret != RIG_OK) {
        emitError(QStringLiteral("FT Split Operation/Rig could not snapshot the existing split state: %1")
                      .arg(hamlibErrorText(ret)));
        return false;
    }

    const vfo_t txVfo = wsjtLikeFtRigSplitTxVfo(rig, reportedRxVfo, previousSplit, previousTxVfo);
    if (txVfo == RIG_VFO_NONE || txVfo == RIG_VFO_CURR) {
        emitError(QStringLiteral("FT Split Operation/Rig could not obtain a native split TX VFO from the Hamlib backend. Use Fake It for a single-VFO rig."));
        return false;
    }

    freq_t previousTxFrequency = 0.0;
    if (previousSplit == RIG_SPLIT_ON &&
        (previousTxVfo == RIG_VFO_NONE || previousTxVfo == RIG_VFO_CURR)) {
        emitError(QStringLiteral("FT Split Operation/Rig reported split ON without a concrete Hamlib TX VFO; refusing to overwrite an ambiguous radio state."));
        return false;
    }

    auto restorePreviousSplit = [&]() {
        vfo_t restoreTxVfo = previousTxVfo;
        if (restoreTxVfo == RIG_VFO_NONE || restoreTxVfo == RIG_VFO_CURR) restoreTxVfo = txVfo;

        // If we captured the TX-side frequency, restore it while split is
        // still enabled so the operator's dormant/active TX VFO is not left at
        // MultiModeModem's 500-Hz compensated frequency.
        if (previousTxFrequency > 0.0) {
            const int selectRet = rig_set_split_vfo(rig, RIG_VFO_CURR, RIG_SPLIT_ON, restoreTxVfo);
            if (selectRet == RIG_OK) {
                rig_set_split_freq(rig, RIG_VFO_CURR, previousTxFrequency);
            }
        }
        rig_set_split_vfo(rig, RIG_VFO_CURR, previousSplit, restoreTxVfo);
    };

    // Establish the TX selector through Hamlib's public split API before asking
    // Hamlib to read/write split frequency.  Hamlib itself owns and updates its
    // internal TX-VFO state.  Split is enabled again last because some rigs
    // (notably Kenwood families) may leave split while TX-side state changes.
    ret = rig_set_split_vfo(rig, RIG_VFO_CURR, RIG_SPLIT_ON, txVfo);
    if (ret != RIG_OK) {
        emitError(QStringLiteral("FT Split Operation/Rig could not select the native split TX VFO: %1")
                      .arg(hamlibErrorText(ret)));
        return false;
    }

    // Capture the selected TX-side frequency *after* Hamlib has established
    // the logical split selector but *before* MultiModeModem changes it.  This also
    // preserves a dormant TX VFO when split was originally OFF, so leaving FT
    // operation cannot surprise the operator with a modified secondary VFO.
    ret = rig_get_split_freq(rig, RIG_VFO_CURR, &previousTxFrequency);
    if (ret != RIG_OK || previousTxFrequency <= 0.0) {
        restorePreviousSplit();
        emitError(QStringLiteral("FT Split Operation/Rig could not snapshot the selected split TX frequency: %1")
                      .arg(hamlibErrorText(ret)));
        return false;
    }

    ret = rig_set_split_freq(rig, RIG_VFO_CURR, targetFrequency);
    if (ret != RIG_OK) {
        restorePreviousSplit();
        emitError(QStringLiteral("FT Split Operation/Rig could not set the split TX frequency: %1")
                      .arg(hamlibErrorText(ret)));
        return false;
    }

    ret = rig_set_split_vfo(rig, RIG_VFO_CURR, RIG_SPLIT_ON, txVfo);
    if (ret != RIG_OK) {
        restorePreviousSplit();
        emitError(QStringLiteral("FT Split Operation/Rig could not enable native split after setting the TX frequency: %1")
                      .arg(hamlibErrorText(ret)));
        return false;
    }

    m_ftSplitTxOperation = op;
    m_ftSplitRxFrequencyHz = static_cast<double>(rxFrequency);
    m_ftSplitTxFrequencyHz = static_cast<double>(targetFrequency);
    m_ftSplitRxVfo = static_cast<qint64>(RIG_VFO_CURR);
    m_ftSplitTxVfo = static_cast<qint64>(txVfo);
    m_ftSplitPreviousState = static_cast<int>(previousSplit);
    m_ftSplitPreviousTxVfo = static_cast<qint64>(previousTxVfo);
    m_ftSplitPreviousTxFrequencyHz = static_cast<double>(previousTxFrequency);
    m_ftSplitTxActive = true;
    syncTxDialHold();
    // P audit 14.12. (high): the band check before PTT needs the mode of the split TX VFO, not the RX mode. Read it
    // (and set the configured TX mode) once per connection and TX VFO; unknown or not settable: no TX.
    if (!confirmSplitTxMode(txVfo)) {
        endFtSplitTx();
        return false;
    }
    setStatus(QStringLiteral("CAT connected / FT Rig split TX prepared"));
    return true;
#endif
}

bool HamlibController::endFtSplitTx()
{
    SessionDiagnostics::instance().record("cat.endFtSplitTx",{});
    if (!m_ftSplitTxActive) return true;

    const QString op = m_ftSplitTxOperation;
    bool ok = true;

    if (isHamRadioDeluxeModel(m_config.rigModel)) {
        if (op == QStringLiteral("fake_it")) {
            QString error;
            if (m_ftSplitRxFrequencyHz > 0.0 &&
                !hrdSendSimpleCommand(QStringLiteral("set frequency %1").arg(QString::number(m_ftSplitRxFrequencyHz, 'f', 0)), &error)) {
                emitError(QStringLiteral("FT Fake It could not restore the HRD RX frequency after TX: %1").arg(error));
                ok = false;
            }
        }
        if (!ok) {
            // Keep the transaction snapshot intact so a later confirmed-RX
            // cleanup can retry restoration.  While active, CAT polling stays
            // suppressed and cannot publish the temporary TX dial as RX state.
            return false;
        }
        m_ftSplitTxActive = false;
        syncTxDialHold();
        m_ftSplitTxOperation.clear();
        m_ftSplitTxFrequencyHz = 0.0;
        m_lastFrequencyHz = 0.0;
        if (m_config.catEnabled) pollHrd();
        m_ftSplitRxFrequencyHz = 0.0;
        setStatus(QStringLiteral("CAT connected"));
        applyPendingQsy();
        return true;
    }

#ifndef M3_WITH_HAMLIB
    m_ftSplitTxActive = false;
    syncTxDialHold();
    m_ftSplitTxOperation.clear();
    m_ftSplitRxFrequencyHz = 0.0;
    m_ftSplitTxFrequencyHz = 0.0;
    return false;
#else
    if (m_rig == nullptr) {
        emitError(QStringLiteral("FT split restore failed because the Hamlib connection is no longer open."));
        ok = false;
    } else {
        RIG *rig = static_cast<RIG *>(m_rig);

        if (op == QStringLiteral("fake_it")) {
            // Only undo an own retune: without a dial shift the RX dial was never changed, and writing the old value back
            // would undo a manual change at the rig (P audit 12.12.).
            const bool retuned = m_ftSplitTxFrequencyHz > 0.0 && m_ftSplitTxFrequencyHz != m_ftSplitRxFrequencyHz;
            const int ret = retuned ? setFrequencyRetrying(rig, RIG_VFO_CURR, static_cast<freq_t>(m_ftSplitRxFrequencyHz)) // IC8TEM: retries
                                    : RIG_OK;
            if (ret != RIG_OK) {
                emitError(QStringLiteral("FT Fake It could not restore the RX frequency after TX: %1")
                              .arg(hamlibErrorText(ret)));
                ok = false;
            }
        } else if (op == QStringLiteral("rig")) {
            const vfo_t txVfo = static_cast<vfo_t>(m_ftSplitTxVfo);
            const split_t previousSplit = static_cast<split_t>(m_ftSplitPreviousState);
            vfo_t previousTxVfo = static_cast<vfo_t>(m_ftSplitPreviousTxVfo);
            if (previousTxVfo == RIG_VFO_NONE || previousTxVfo == RIG_VFO_CURR) {
                previousTxVfo = txVfo;
            }

            // Restore the operator's TX-side frequency first, while Hamlib
            // still has a real split TX selector.  This is done for both an
            // originally-active split and an originally-dormant secondary VFO.
            int ret = rig_set_split_vfo(rig, RIG_VFO_CURR, RIG_SPLIT_ON, previousTxVfo);
            if (ret != RIG_OK) {
                emitError(QStringLiteral("FT Split Operation/Rig could not reselect the previous split TX VFO: %1")
                              .arg(hamlibErrorText(ret)));
                ok = false;
            }
            if (ok && m_ftSplitPreviousTxFrequencyHz > 0.0) {
                ret = rig_set_split_freq(rig,
                                         RIG_VFO_CURR,
                                         static_cast<freq_t>(m_ftSplitPreviousTxFrequencyHz));
                if (ret != RIG_OK) {
                    emitError(QStringLiteral("FT Split Operation/Rig could not restore the previous split TX frequency: %1")
                                  .arg(hamlibErrorText(ret)));
                    ok = false;
                }
            }
            if (ok) {
                const int splitRet = rig_set_split_vfo(rig,
                                                       RIG_VFO_CURR,
                                                       previousSplit,
                                                       previousTxVfo);
                if (splitRet != RIG_OK) {
                    emitError(QStringLiteral("FT Split Operation/Rig could not restore the previous split state: %1")
                                  .arg(hamlibErrorText(splitRet)));
                    ok = false;
                }
            }
        }
    }

    if (!ok) {
        // Preserve the snapshot and keep normal CAT polling blocked. This
        // makes restoration retryable and prevents a partially restored or
        // still-temporary TX frequency from becoming the advertised RX state.
        return false;
    }

    m_ftSplitTxActive = false;
    { const QMutexLocker lock(&m_txDialMutex); m_ftSplitTxModeName.clear(); }

    syncTxDialHold();
    m_ftSplitTxOperation.clear();
    m_ftSplitRxFrequencyHz = 0.0;
    m_ftSplitTxFrequencyHz = 0.0;
    m_ftSplitRxVfo = 0;
    m_ftSplitTxVfo = 0;
    m_ftSplitPreviousState = 0;
    m_ftSplitPreviousTxVfo = 0;
    m_ftSplitPreviousTxFrequencyHz = 0.0;
    m_lastFrequencyHz = 0.0;
    if (m_config.catEnabled) pollNow();
    setStatus(QStringLiteral("CAT connected"));
    applyPendingQsy();
    return true;
#endif
}

// P audit 14.12.: work held back while RX was not certain, done once the release is confirmed.
void HamlibController::afterVerifiedRelease()
{
    if (!verifiedIdle()) return;
    if (m_catLostReported && m_rig != nullptr) { closeLostRig(); return; }   // deferred close of a lost link
    if (m_txModeRetryAfterRelease && m_rig != nullptr) applyTxModeOnce();
}

bool HamlibController::verifiedIdle() const
{
    return !m_lastPtt && m_pttOffConfirmed && !m_externalTransmit && !m_ftSplitTxActive;
}

bool HamlibController::txModeForKeying(QString *txMode) const
{
    const QMutexLocker lock(&m_txDialMutex);
    if (txMode != nullptr) *txMode = m_ftSplitTxModeName;
    return m_txModeReady.load();
}

bool HamlibController::confirmSplitTxMode(qint64 txVfo)
{
#ifndef M3_WITH_HAMLIB
    Q_UNUSED(txVfo);
    return false;
#else
    if (m_rig == nullptr) return false;
    if (m_splitTxModeGeneration == m_connectionGeneration && m_splitTxModeVfo == txVfo && !m_splitTxModeName.isEmpty()) {
        const QMutexLocker lock(&m_txDialMutex);
        m_ftSplitTxModeName = m_splitTxModeName;
        return true;
    }
    m_havePreTxMode = false;
    capturePreTxMode();   // split TX mode through rig_get_split_mode (m_ftSplitTxActive is set)
    if (!m_havePreTxMode) {
        emitError(QStringLiteral("FT Split Operation/Rig could not read the mode of the split TX VFO; TX refused."));
        SessionDiagnostics::instance().record("cat.splitTxMode", {{"vfo", txVfo}, {"ok", false}, {"reason", "read"}});
        return false;
    }
    const QString before = QString::fromLatin1(rig_strrmode(static_cast<rmode_t>(m_preTxMode)));
    bool changed = false;
    if (m_config.txAudioRoute != QStringLiteral("default")) {
        m_txModeChangedByM3 = false;
        const bool ok = m_config.txAudioRoute == QStringLiteral("usb") ? forceUsbMode(false) : forceDataUsbMode(false);
        changed = m_txModeChangedByM3;
        m_txModeChangedByM3 = false;
        if (!ok) {
            m_havePreTxMode = false;
            SessionDiagnostics::instance().record("cat.splitTxMode", {{"vfo", txVfo}, {"ok", false}, {"reason", "set"}, {"before", before}});
            return false;   // forceUsbMode/forceDataUsbMode reported the error
        }
        if (changed) {   // confirm what the rig now has on the TX VFO
            m_havePreTxMode = false;
            capturePreTxMode();
            if (!m_havePreTxMode) {
                emitError(QStringLiteral("FT Split Operation/Rig could not read back the mode of the split TX VFO; TX refused."));
                SessionDiagnostics::instance().record("cat.splitTxMode", {{"vfo", txVfo}, {"ok", false}, {"reason", "readback"}});
                return false;
            }
        }
    }
    const QString mode = QString::fromLatin1(rig_strrmode(static_cast<rmode_t>(m_preTxMode))).trimmed().toUpper();
    m_havePreTxMode = false;   // nothing is restored after TX (operator decision 12.12.)
    if (!modeFitsTxRoute(m_config.txAudioRoute, mode)) {
        emitError(QStringLiteral("FT Split Operation/Rig: the split TX VFO is in %1, not in the configured TX mode; TX refused.").arg(mode));
        SessionDiagnostics::instance().record("cat.splitTxMode", {{"vfo", txVfo}, {"ok", false}, {"reason", "mode"}, {"mode", mode}});
        return false;
    }
    m_splitTxModeGeneration = m_connectionGeneration;
    m_splitTxModeVfo = txVfo;
    m_splitTxModeName = mode;
    { const QMutexLocker lock(&m_txDialMutex); m_ftSplitTxModeName = mode; }
    SessionDiagnostics::instance().record("cat.splitTxMode", {{"vfo", txVfo}, {"ok", true}, {"before", before}, {"mode", mode}, {"changed", changed}});
    return !mode.isEmpty();
#endif
}

void HamlibController::applyPendingQsy()
{
    const double hz = m_pendingQsyHz;
    m_pendingQsyHz = 0.0;
    if (hz <= 0.0) return;
    emit infoMessage(QStringLiteral("CAT: applying deferred QSY to %1 MHz.").arg(hz / 1e6, 0, 'f', 6));
    setFrequencyHz(hz);
}

bool HamlibController::setPtt(bool enabled)
{
    // P-62: the marker is there before the radio can key, and goes only with a confirmed OFF (setPttImpl).
    const bool keyable = m_config.pttEnabled && !m_config.readOnlyTest;
    const bool markerBefore = M3PttMarker::isSet(m_pttMarkerPath);
    if (enabled && keyable && !M3PttMarker::set(m_pttMarkerPath) && m_pttMarkerRequired) {
        SessionDiagnostics::instance().record("cat.ptt.on_blocked", {{"marker", "not_writable"}});
        emitError(QStringLiteral("PTT ON refused: the safety file %1 cannot be written (disk full or folder not writable?). "
                                 "Without it a crash while transmitting would go unnoticed.").arg(QDir::toNativeSeparators(m_pttMarkerPath)));
        return false;
    }
    const bool ok = setPttImpl(enabled);
    if (enabled && keyable && !ok && !markerBefore && m_pttOffConfirmed && !m_lastPtt)
        M3PttMarker::clear(m_pttMarkerPath);   // refused before any command was sent
    if (!enabled && keyable && !ok) M3PttMarker::set(m_pttMarkerPath);
    if (!enabled && ok && m_pttRecoveryActive && m_config.pttEnabled && !m_config.readOnlyTest) {
        // R-U-P016 4: an OFF confirmed outside the retry timer (Stop) ends the recovery at once.
        SessionDiagnostics::instance().record("cat.ptt.recovery", {{"attempt", m_pttRecoveryAttempt}, {"reopened", false}, {"ok", true}, {"by", "request"}});
        completePttRecovery();
        return ok;
    }
    if (!enabled && !ok && !m_config.readOnlyTest && m_config.pttEnabled && !m_pttRecoveryActive) {
        // U-030: the rig may still transmit. Say so at once and keep trying to release it (also over a reopened port).
        m_pttRecoveryActive = true;
        m_pttRecoveryAttempt = 0;
        m_pttOffConfirmed = false;
        SessionDiagnostics::instance().record("cat.ptt.release_unconfirmed", {{"last_ptt", m_lastPtt}});
        emit pttReleaseUnconfirmed(QStringLiteral("PTT OFF failed"));
        m_pttRecoveryTimer->start();
    }
    return ok;
}

// U-030/R-U-P014: the last session ended with an unconfirmed PTT OFF. Send OFF as the first PTT command (the
// backend connects for it); without a confirmation the release keeps being retried and every ON stays refused.
void HamlibController::releasePttPendingFromLastSession()
{
    if (!m_config.releasePttOnConnect || !m_config.pttEnabled || m_config.readOnlyTest) return;
    m_config.releasePttOnConnect = false;
    if (m_pttRecoveryActive) return;   // already retrying the release
    m_lastPtt = true;   // treat as possibly transmitting until the OFF is confirmed
    if (setPttImpl(false)) {
        m_pttOffConfirmed = true;
        SessionDiagnostics::instance().record("cat.ptt.release_on_connect", {{"ok", true}});
        emit pttReleaseRecovered(true);
        return;
    }
    SessionDiagnostics::instance().record("cat.ptt.release_on_connect", {{"ok", false}});
    m_pttRecoveryActive = true; m_pttRecoveryAttempt = 0; m_pttOffConfirmed = false;
    emit pttReleaseUnconfirmed(QStringLiteral("PTT OFF at CAT connect failed"));
    m_pttRecoveryTimer->start();
}

bool HamlibController::setPttImpl(bool enabled)
{
    const bool ok = sendPtt(enabled);
    if (!enabled && ok && m_config.pttEnabled && !m_config.readOnlyTest) M3PttMarker::clear(m_pttMarkerPath);
    return ok;
}

bool HamlibController::sendPtt(bool enabled)
{
    updateHamlibDiagnostics();
    SessionDiagnostics::instance().record("cat.setPtt",{{"enabled",enabled}});
    const CatIoTrace ioTrace(enabled ? "setPttOn" : "setPttOff");
    // R-U-P014: no ON while a needed OFF is unconfirmed, on every CAT PTT backend (Hamlib and HRD). A release still
    // pending from the last session is sent first; the ON that triggered it is not sent (a new operator action keys).
    if (enabled && m_config.pttEnabled && !m_config.readOnlyTest) {
        const bool releasePending = m_config.releasePttOnConnect;
        if (releasePending) releasePttPendingFromLastSession();
        if (releasePending || m_pttRecoveryActive) {
            SessionDiagnostics::instance().record("cat.ptt.on_blocked", {{"release_pending", releasePending}, {"recovery", m_pttRecoveryActive}});
            emitError(QStringLiteral("PTT ON refused: PTT OFF of the radio is not confirmed yet."));
            return false;
        }
    }
    if (isHamRadioDeluxeModel(m_config.rigModel)) {
        return setHrdPtt(enabled);
    }
#ifndef M3_WITH_HAMLIB
    emitError(QStringLiteral("Hamlib PTT requested, but Hamlib support is not compiled in."));
    return false;
#else
    if (m_config.readOnlyTest) {
        if (enabled) {
            emitError(QStringLiteral("PTT blocked: this controller instance is in read-only CAT-test mode."));
            return false;
        }
        return true;
    }
    if (!m_config.pttEnabled) {
        return true;
    }
    if (m_rig == nullptr && !connectRig()) {
        return false;
    }
    if (m_rig == nullptr) {
        return false;
    }
    if (enabled && (m_pttRecoveryActive || m_config.releasePttOnConnect)) return false;   // re-check after a late connect

    // The radio mode on TX is checked once at connect (applyTxModeOnce), never at the PTT edge.

    if (!enabled && m_vendorDataPttActive) {
        // Safety cleanup for sessions started by older builds.  New v2.62+ code
        // no longer uses raw vendor DATA SEND commands in the normal path.
        sendRawCatCommand(QByteArrayLiteral("RX;"));
        m_vendorDataPttActive = false;
    }

    if (m_config.pttMethod == QStringLiteral("cat_hamlib")) {
        if (setWsjtLikeCatPtt(enabled)) {
            m_vendorDataPttActive = false;
            return true;
        }
        return false;
    }

    // RTS/DTR PTT is selected through Hamlib ptt_type before rig_open(); the
    // actual keying command remains ordinary ON/OFF.
    if (setHamlibPttMode(enabled, RIG_PTT_ON, QStringLiteral("serial PTT"))) {
        m_vendorDataPttActive = false;
        return true;
    }
    return false;
#endif
}

bool HamlibController::setWsjtLikeCatPtt(bool enabled)
{
#ifndef M3_WITH_HAMLIB
    Q_UNUSED(enabled);
    return false;
#else
    /*
     * WSJT-X-like CAT/PTT policy for MM:
     * - the UI exposes generic concepts only: CAT PTT, radio TX mode, and
     *   transmit audio source Front/Mic vs Rear/Data;
     * - vendor-specific TX1/MS/USB-D commands are not part of the normal path;
     * - when the user asks for Rear/Data audio, prefer Hamlib's DATA PTT if
     *   the backend/header supports it; failure is terminal and never changes
     *   the requested audio route;
     * - when Front/Mic is requested, prefer MIC PTT when available.
     *
     * This keeps the UI close to WSJT-X while still preserving the important
     * Hamlib MIC/DATA distinction for rigs that expose it.
     */
    if (!enabled) {
        return setHamlibPttMode(false, RIG_PTT_ON, QStringLiteral("CAT PTT"));
    }

    const bool rearData = (m_config.transmitAudioSource != QStringLiteral("front_mic"));

    if (rearData) {
        return setHamlibPttMode(true,
                                RIG_PTT_ON_DATA,
                                QStringLiteral("CAT DATA PTT"),
                                true);
    }
    return setHamlibPttMode(true, RIG_PTT_ON, QStringLiteral("CAT PTT"), true);
#endif
}

bool HamlibController::setHamlibPttMode(bool enabled, int onMode, const QString &label, bool reportErrors)
{
#ifndef M3_WITH_HAMLIB
    Q_UNUSED(enabled);
    Q_UNUSED(onMode);
    Q_UNUSED(label);
    return false;
#else
    if (m_rig == nullptr && !connectRig()) {
        return false;
    }
    if (m_rig == nullptr) {
        return false;
    }

    RIG *rig = static_cast<RIG *>(m_rig);
    const ptt_t requested = enabled ? static_cast<ptt_t>(onMode) : RIG_PTT_OFF;
    const int ret = rig_set_ptt(rig, RIG_VFO_CURR, requested);
    m_pttOffConfirmed = !enabled && ret == RIG_OK;
    if (m_pttOffConfirmed) QTimer::singleShot(0, this, &HamlibController::afterVerifiedRelease);
    if (ret != RIG_OK) {
        if (reportErrors) {
            emitError(QStringLiteral("Hamlib %1 %2 failed: %3")
                          .arg(label,
                               enabled ? QStringLiteral("ON") : QStringLiteral("OFF"),
                               hamlibErrorText(ret)));
        }
        return false;
    }

    if (m_lastPtt != enabled) {
        m_lastPtt = enabled;
        syncTxDialHold();
        emit pttChanged(enabled);
        txMeteringChanged();
    }
    if (enabled) {
        setStatus(QStringLiteral("CAT connected / %1 ON").arg(label));
    } else {
        setStatus(QStringLiteral("CAT connected"));
        readBackAfterPttOff();
    }
    return true;
#endif
}

#ifdef M3_WITH_HAMLIB
void HamlibController::capturePreTxMode()
{
    if (m_havePreTxMode) {
        return;
    }
    if (m_rig == nullptr && !connectRig()) {
        return;
    }
    if (m_rig == nullptr) {
        return;
    }

    RIG *rig = static_cast<RIG *>(m_rig);
    const bool splitTx = m_ftSplitTxActive &&
                         m_ftSplitTxOperation == QStringLiteral("rig") &&
                         m_ftSplitTxVfo != 0;
    rmode_t mode = RIG_MODE_NONE;
    pbwidth_t width = 0;
    int ret = RIG_OK;
    if (splitTx) {
        // Query the active split TX mode through Hamlib's public split API.
        // beginFtSplitTx() has already established the TX selector with
        // rig_set_split_vfo(); MultiModeModem never edits Hamlib private state.
        ret = rig_get_split_mode(rig, RIG_VFO_CURR, &mode, &width);
    } else {
        ret = rig_get_mode(rig, RIG_VFO_CURR, &mode, &width);
    }
    if (ret == RIG_OK && mode != RIG_MODE_NONE) {
        m_preTxMode = static_cast<qint64>(mode);
        m_preTxPassband = static_cast<qint64>(width);
        m_preTxModeVfo = static_cast<qint64>(RIG_VFO_CURR);
        m_preTxModeWasSplit = splitTx;
        m_havePreTxMode = true;
    }
}

#endif

bool HamlibController::forceUsbMode(bool required)
{
#ifndef M3_WITH_HAMLIB
    Q_UNUSED(required);
    return true;
#else
    Q_UNUSED(required);
    if (m_rig == nullptr && !connectRig()) {
        return false;
    }
    if (m_rig == nullptr) {
        return false;
    }

    RIG *rig = static_cast<RIG *>(m_rig);
    const bool splitTx = m_ftSplitTxActive &&
                         m_ftSplitTxOperation == QStringLiteral("rig") &&
                         m_ftSplitTxVfo != 0;
    // When MultiModeModem is about to change the real split TX mode, restoration is
    // part of the same transaction.  Do not modify a remote TX-side mode if
    // Hamlib could not first snapshot it.  This check is intentionally limited
    // to opt-in Rig Split; the long-standing None/Fake-It PTT path is unchanged.
    if (splitTx && !m_havePreTxMode) {
        emitError(QStringLiteral("FT Split Operation/Rig could not snapshot the split TX mode/passband before changing the transmit audio route; TX aborted."));
        return false;
    }

    // Already in USB (snapshot just taken): no mode write, no restore. Saves
    // two CAT round trips before PTT and keeps the receive filter untouched.
    const rmode_t voiceMode = m_lowerSideband ? RIG_MODE_LSB : RIG_MODE_USB;
    if (m_havePreTxMode && static_cast<rmode_t>(m_preTxMode) == voiceMode) {
        return true;
    }

    int ret = RIG_OK;
    if (splitTx) {
        ret = rig_set_split_mode(rig, RIG_VFO_CURR, voiceMode, kDigitalWidePassbandHz);
    } else {
        ret = rig_set_mode(rig, RIG_VFO_CURR, voiceMode, kDigitalWidePassbandHz);
    }
    if (ret == RIG_OK) {
        m_txModeChangedByM3 = true;
        return true;
    }

    const QString msg = QStringLiteral("Hamlib could not set USB transmit mode before PTT: %1")
                            .arg(hamlibErrorText(ret));
    emitError(msg + QStringLiteral("; TX aborted because automatic mode fallback is disabled."));
    return false;
#endif
}

bool HamlibController::forceDataUsbMode(bool required)
{
#ifndef M3_WITH_HAMLIB
    Q_UNUSED(required);
    return true;
#else
    Q_UNUSED(required);
    if (m_rig == nullptr && !connectRig()) {
        return false;
    }
    if (m_rig == nullptr) {
        return false;
    }

    RIG *rig = static_cast<RIG *>(m_rig);
    const bool splitTx = m_ftSplitTxActive &&
                         m_ftSplitTxOperation == QStringLiteral("rig") &&
                         m_ftSplitTxVfo != 0;
    // Same transaction rule as USB above: a real split TX mode must be
    // restorable before MultiModeModem is allowed to change it.
    if (splitTx && !m_havePreTxMode) {
        emitError(QStringLiteral("FT Split Operation/Rig could not snapshot the split TX mode/passband before changing the transmit audio route; TX aborted."));
        return false;
    }

    // Lower sideband (SSTV on 80/40 m): the rig's LSB data modes.
    const rmode_t lowerModes[] = { RIG_MODE_PKTLSB,
#ifdef RIG_MODE_LSBD1
        RIG_MODE_LSBD1, RIG_MODE_LSBD2, RIG_MODE_LSBD3,
#endif
    };
    const rmode_t declaredModes = declaredRigModes(rig);
    const rmode_t modes[] = {
        RIG_MODE_PKTUSB,  // Hamlib's generic digital/packet USB mode.
#ifdef RIG_MODE_USBD1
        RIG_MODE_USBD1,   // Some rigs expose explicit USB-D submodes.
#endif
#ifdef RIG_MODE_USBD2
        RIG_MODE_USBD2,
#endif
#ifdef RIG_MODE_USBD3
        RIG_MODE_USBD3,
#endif
    };

    // Already in a Data/Pkt USB mode (snapshot just taken): no mode write, no
    // restore. Saves two CAT round trips before PTT and keeps the receive
    // filter width untouched (a mode write also resets the width).
    const rmode_t *modeBegin = m_lowerSideband ? std::begin(lowerModes) : std::begin(modes);
    const rmode_t *modeEnd = m_lowerSideband ? std::end(lowerModes) : std::end(modes);
    if (m_havePreTxMode) {
        for (const rmode_t *it = modeBegin; it != modeEnd; ++it) {
            const rmode_t mode = *it;
            if (static_cast<rmode_t>(m_preTxMode) == mode) return true;
        }
    }

    QString lastError;
    for (const rmode_t *it = modeBegin; it != modeEnd; ++it) {
        const rmode_t mode = *it;
        // LSB only (new path): skip modes this rig's backend does not offer.
        // The USB path keeps trying every mode, as before, since some
        // backends declare their modes incompletely.
        if (m_lowerSideband && declaredModes != RIG_MODE_NONE && !(declaredModes & mode)) continue;
        int ret = RIG_OK;
        if (splitTx) {
            ret = rig_set_split_mode(rig, RIG_VFO_CURR, mode, kDigitalWidePassbandHz);
        } else {
            ret = rig_set_mode(rig, RIG_VFO_CURR, mode, kDigitalWidePassbandHz);
        }
        if (ret == RIG_OK) {
            m_txModeChangedByM3 = true;
            return true;
        }
        lastError = hamlibErrorText(ret);
    }

    const QString msg = QStringLiteral("Hamlib could not set Data/Pkt transmit mode before PTT: %1")
                            .arg(lastError.isEmpty() ? QStringLiteral("unsupported by backend/model") : lastError);
    emitError(msg + QStringLiteral("; TX aborted because automatic mode fallback is disabled."));
    return false;
#endif
}

bool HamlibController::sendRawCatCommand(const QByteArray &command)
{
    SessionDiagnostics::instance().record("cat.sendRawCatCommand",{{"hex",QString::fromLatin1(command.toHex())}});
#ifndef M3_WITH_HAMLIB
    Q_UNUSED(command);
    return false;
#else
    if (m_rig == nullptr && !connectRig()) {
        return false;
    }
    if (m_rig == nullptr || command.isEmpty()) {
        return false;
    }

    RIG *rig = static_cast<RIG *>(m_rig);
    const int ret = rig_send_raw(rig,
                                 reinterpret_cast<const unsigned char *>(command.constData()),
                                 command.size(),
                                 nullptr,
                                 0,
                                 nullptr);
    if (ret < RIG_OK) {
        emitError(QStringLiteral("Hamlib raw CAT command '%1' failed: %2")
                      .arg(QString::fromLatin1(command), hamlibErrorText(ret)));
        return false;
    }
    return true;
#endif
}

QString HamlibController::hrdEndpoint() const
{
    QString endpoint = m_config.rigPath.trimmed();
    if (endpoint.isEmpty()) {
        return QStringLiteral("localhost:%1").arg(kHrdDefaultPort);
    }
    if (endpoint.startsWith(QStringLiteral("hrd:"), Qt::CaseInsensitive)) {
        endpoint = endpoint.mid(4).trimmed();
    }
    if (endpoint.startsWith(QStringLiteral("tcp:"), Qt::CaseInsensitive)) {
        endpoint = endpoint.mid(4).trimmed();
    }
    if (endpoint.isEmpty()) {
        return QStringLiteral("localhost:%1").arg(kHrdDefaultPort);
    }
    return endpoint;
}

bool HamlibController::connectHrd()
{
    if (m_hrdSocket != nullptr && m_hrdSocket->state() == QTcpSocket::ConnectedState) {
        if (m_config.catEnabled && !m_pollTimer->isActive()) {
            m_pollTimer->start();
        }
        return true;
    }

    if (m_hrdSocket == nullptr) {
        m_hrdSocket = new QTcpSocket(this);
        connect(m_hrdSocket, &QTcpSocket::stateChanged, this, [this](QAbstractSocket::SocketState state) {
            if (state != QAbstractSocket::ConnectedState) {
                m_backendConnected.store(false);
                setTxDialReading(0.0);
            }
        });
    }

    QString endpoint = hrdEndpoint();
    QString host = endpoint;
    quint16 port = kHrdDefaultPort;
    const int colon = endpoint.lastIndexOf(QLatin1Char(':'));
    if (colon > 0 && colon < endpoint.size() - 1) {
        bool ok = false;
        const int parsedPort = endpoint.mid(colon + 1).toInt(&ok);
        if (ok && parsedPort > 0 && parsedPort <= 65535) {
            host = endpoint.left(colon).trimmed();
            port = static_cast<quint16>(parsedPort);
        }
    }
    if (host.isEmpty() || host == QStringLiteral("*")) {
        host = QStringLiteral("localhost");
    }

    m_hrdSocket->abort();
    m_hrdProtocol = 5;
    m_hrdCurrentRadio = 0;
    m_hrdButtons.clear();
    m_hrdPttButton = -1;
    m_hrdAltPttButton = -1;

    m_hrdSocket->connectToHost(host, port);
    if (!m_hrdSocket->waitForConnected(3000)) {
        const QString err = m_hrdSocket->errorString();
        emitError(QStringLiteral("HRD CAT connection failed to %1:%2: %3").arg(host).arg(port).arg(err));
        setStatus(QStringLiteral("HRD CAT open failed"));
        return false;
    }

    QString reply;
    QString error;
    if (!hrdSendCommand(QStringLiteral("get context"), &reply, false, &error)) {
        m_hrdSocket->close();
        if (!m_hrdSocket->waitForDisconnected(500) && m_hrdSocket->state() != QTcpSocket::UnconnectedState) {
            m_hrdSocket->abort();
        }
        m_hrdProtocol = 4;
        m_hrdSocket->connectToHost(host, port);
        if (!m_hrdSocket->waitForConnected(3000) ||
            !hrdSendCommand(QStringLiteral("get context"), &reply, false, &error)) {
            emitError(QStringLiteral("HRD CAT protocol handshake failed at %1:%2: %3")
                          .arg(host).arg(port).arg(error.isEmpty() ? m_hrdSocket->errorString() : error));
            m_hrdSocket->abort();
            setStatus(QStringLiteral("HRD CAT handshake failed"));
            return false;
        }
    }

    QString radiosText;
    if (hrdSendCommand(QStringLiteral("get radios"), &radiosText, false, &error)) {
        const QStringList radios = hrdSplitList(radiosText);
        QString currentName;
        hrdSendCommand(QStringLiteral("get radio"), &currentName, false, nullptr);
        for (const QString &entry : radios) {
            const int sep = entry.indexOf(QLatin1Char(':'));
            if (sep <= 0) {
                continue;
            }
            bool idOk = false;
            const unsigned id = entry.left(sep).trimmed().toUInt(&idOk);
            const QString name = entry.mid(sep + 1).trimmed();
            if (!idOk) {
                continue;
            }
            if (m_hrdCurrentRadio == 0 || (!currentName.trimmed().isEmpty() && name == currentName.trimmed())) {
                m_hrdCurrentRadio = id;
            }
        }
    }
    if (m_hrdCurrentRadio == 0) {
        m_hrdCurrentRadio = 1;
    }

    QString buttonsText;
    if (hrdSendCommand(QStringLiteral("get buttons"), &buttonsText, true, nullptr)) {
        m_hrdButtons = hrdSplitList(buttonsText);
        m_hrdButtons.replaceInStrings(QStringLiteral(" "), QStringLiteral("~"));
        m_hrdPttButton = hrdFindButton(QStringList() << QStringLiteral("TX"));
        m_hrdAltPttButton = hrdFindButton(QStringList() << QStringLiteral("TX~Data") << QStringLiteral("TX~Alt"));
    }

    if (m_hrdSocket->state() != QTcpSocket::ConnectedState) {   // given up by one of the commands above
        emitError(QStringLiteral("HRD CAT handshake failed at %1:%2: no complete answer").arg(host).arg(port));
        setStatus(QStringLiteral("HRD CAT handshake failed"));
        return false;
    }
    m_backendConnected.store(true);
    setStatus(QStringLiteral("HRD CAT connected"));

    if (m_config.catEnabled) {
        m_pollTimer->start();
        // Not with a PTT OFF outstanding: that comes first.
        if (!m_pttRecoveryActive && !m_config.releasePttOnConnect && !m_lastPtt) pollHrd();
    }
    return m_hrdSocket->state() == QTcpSocket::ConnectedState;
}

void HamlibController::disconnectHrd()
{
    if (m_hrdSocket != nullptr) {
        if (m_hrdSocket->state() != QTcpSocket::UnconnectedState) {
            m_hrdSocket->disconnectFromHost();
            if (!m_hrdSocket->waitForDisconnected(300)) {
                m_hrdSocket->abort();
            }
        }
    }
    m_hrdProtocol = 0;
    m_hrdCurrentRadio = 0;
    m_hrdButtons.clear();
    m_hrdPttButton = -1;
    m_hrdAltPttButton = -1;
}

bool HamlibController::pollHrd()
{
    if (m_hrdSocket == nullptr || m_hrdSocket->state() != QTcpSocket::ConnectedState) {
        if (!connectHrd()) {
            return false;
        }
    }

    QString reply;
    QString error;
    if (!hrdSendCommand(QStringLiteral("get frequency"), &reply, true, &error)) {
        setTxDialReading(0.0);
        emitError(QStringLiteral("HRD get frequency failed: %1").arg(error));
        setStatus(QStringLiteral("HRD CAT frequency error"));
        return false;
    }

    bool ok = false;
    const double hz = reply.trimmed().toDouble(&ok);
    if (ok && std::isfinite(hz) && hz > 0.0) {
        setTxDialReading(hz);
        if (qAbs(hz - m_lastFrequencyHz) >= 1.0) {
            m_lastFrequencyHz = hz;
            emit frequencyChanged(hz);
        }
        setStatus(QStringLiteral("HRD CAT connected"));
        return true;
    }

    setTxDialReading(0.0);
    emitError(QStringLiteral("HRD get frequency returned an invalid value: '%1'").arg(reply.trimmed()));
    setStatus(QStringLiteral("HRD CAT frequency error"));
    return false;
}

bool HamlibController::setHrdPtt(bool enabled)
{
    if (m_config.readOnlyTest) {
        if (enabled) {
            emitError(QStringLiteral("PTT blocked: this controller instance is in read-only CAT-test mode."));
            return false;
        }
        return true;
    }
    if (!m_config.pttEnabled) {
        return true;
    }
    if (m_hrdSocket == nullptr || m_hrdSocket->state() != QTcpSocket::ConnectedState) {
        if (!connectHrd()) {
            return false;
        }
    }

    int button = m_hrdPttButton;
    if (button < 0 || button >= m_hrdButtons.size()) {
        emitError(QStringLiteral("HRD CAT PTT button is not available for this HRD radio pane."));
        return false;
    }

    QString error;
    const QString command = QStringLiteral("set button-select %1 %2")
                                .arg(m_hrdButtons.value(button), enabled ? QStringLiteral("1") : QStringLiteral("0"));
    QElapsedTimer sending;
    sending.start();
    bool accepted = hrdSendSimpleCommand(command, &error);
    if (!accepted && !enabled && sending.elapsed() < 1000 && m_hrdSocket->state() != QTcpSocket::ConnectedState && connectHrd()) {
        // The link was given up before OFF was answered (stray data, closed by HRD): once more at once on the new one.
        accepted = m_hrdPttButton == button && hrdSendSimpleCommand(command, &error);
    }
    // P-62: replies carry no reference to their command. OFF counts only if the button also reads back as released.
    if (accepted && !enabled) accepted = hrdConfirmPttOff(m_hrdButtons.value(button), &error);
    m_pttOffConfirmed = !enabled && accepted;
    if (m_pttOffConfirmed) QTimer::singleShot(0, this, &HamlibController::afterVerifiedRelease);
    if (!accepted) {
        emitError(QStringLiteral("HRD CAT PTT %1 failed: %2")
                      .arg(enabled ? QStringLiteral("ON") : QStringLiteral("OFF"), error));
        return false;
    }

    if (m_lastPtt != enabled) {
        m_lastPtt = enabled;
        syncTxDialHold();
        emit pttChanged(enabled);
        txMeteringChanged();
    }
    setStatus(enabled ? QStringLiteral("HRD CAT connected / PTT ON") : QStringLiteral("HRD CAT connected"));
    if (!enabled) readBackAfterPttOff();
    return true;
}

bool HamlibController::hrdSendSimpleCommand(const QString &command, QString *errorMessage)
{
    QString reply;
    if (!hrdSendCommand(command, &reply, true, errorMessage)) {
        return false;
    }
    if (reply.trimmed() != QStringLiteral("OK")) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("unexpected reply '%1'").arg(reply.trimmed());
        }
        return false;
    }
    return true;
}

bool HamlibController::hrdSendCommand(const QString &command,
                                      QString *reply,
                                      bool prependContext,
                                      QString *errorMessage)
{
    if (reply != nullptr) {
        reply->clear();
    }
    if (m_hrdSocket == nullptr || m_hrdSocket->state() != QTcpSocket::ConnectedState) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("socket is not connected");
        }
        return false;
    }

    const QString payload = (prependContext && m_hrdCurrentRadio != 0)
                                ? (QStringLiteral("[") + QString::number(m_hrdCurrentRadio) + QStringLiteral("] ") + command)
                                : command;
    QByteArray frame;
    if (m_hrdProtocol == 4) {
        frame = (payload + QStringLiteral("\r")).toLocal8Bit();
    } else {
        const QByteArray utf16(reinterpret_cast<const char *>(payload.utf16()),
                               static_cast<int>((payload.size() + 1) * sizeof(ushort)));
        const quint32 totalSize = static_cast<quint32>(16 + utf16.size());
        appendLe32(&frame, totalSize);
        appendLe32(&frame, kHrdMagic1);
        appendLe32(&frame, kHrdMagic2);
        appendLe32(&frame, 0u);
        frame.append(utf16);
    }

    // P-62: a reply has no reference to its command. Whatever is there before the command is sent belongs to an earlier
    // one, and after a failure a late reply may still come: in both cases the connection is given up, never read on.
    m_hrdSocket->waitForReadyRead(0);
    const QByteArray stale = m_hrdSocket->readAll();
    QString error;
    if (m_hrdSocket->state() != QTcpSocket::ConnectedState) {
        error = QStringLiteral("HRD closed the connection");
    } else if (m_hrdProtocol == 4 ? !stale.trimmed().isEmpty() : !stale.isEmpty()) {
        error = QStringLiteral("unexpected data from HRD before the command");
    } else if (!hrdWriteAll(frame)) {
        error = m_hrdSocket->errorString();
    } else if (hrdReadResponse(command, reply, &error)) {
        return true;
    }
    if (reply != nullptr) reply->clear();
    hrdDropConnection(command, error);
    if (errorMessage != nullptr) *errorMessage = error;
    return false;
}

void HamlibController::hrdDropConnection(const QString &command, const QString &reason)
{
    SessionDiagnostics::instance().record("cat.hrd.dropped", {{"command", command}, {"reason", reason}});
    m_hrdSocket->abort();   // the next command (also a repeated PTT OFF) connects again
}

// "get button-select" answers 0 or 1, never OK: a stray OK that was taken for the reply to PTT OFF shows up here.
bool HamlibController::hrdConfirmPttOff(const QString &button, QString *errorMessage)
{
    const QString command = QStringLiteral("get button-select %1").arg(button);
    for (int attempt = 0; attempt < 5; ++attempt) {
        if (attempt > 0) QThread::msleep(100);   // the button follows the radio with a delay
        QString reply;
        if (!hrdSendCommand(command, &reply, true, errorMessage)) return false;
        if (reply == QStringLiteral("0")) return true;
        if (reply != QStringLiteral("1")) {
            const QString reason = QStringLiteral("unexpected reply '%1' to %2").arg(reply.left(40), command);
            hrdDropConnection(command, reason);
            if (errorMessage != nullptr) *errorMessage = reason;
            return false;
        }
    }
    if (errorMessage != nullptr) *errorMessage = QStringLiteral("the TX button in HRD is still on");
    return false;
}

bool HamlibController::hrdWriteAll(const QByteArray &data)
{
    qint64 written = 0;
    while (written < data.size()) {
        const qint64 n = m_hrdSocket->write(data.constData() + written, data.size() - written);
        if (n <= 0 || !m_hrdSocket->waitForBytesWritten(1000)) {
            return false;
        }
        written += n;
    }
    return true;
}

bool HamlibController::hrdReadResponse(const QString &command, QString *reply, QString *errorMessage)
{
    Q_UNUSED(command);
    QByteArray buffer;
    const int maxTries = 24;
    for (int i = 0; i < maxTries; ++i) {
        if (m_hrdSocket->bytesAvailable() <= 0 && !m_hrdSocket->waitForReadyRead(250)) {
            if (m_hrdSocket->error() != QAbstractSocket::SocketTimeoutError) {
                if (errorMessage != nullptr) {
                    *errorMessage = m_hrdSocket->errorString();
                }
                return false;
            }
            continue;
        }
        buffer += m_hrdSocket->readAll();
        if (buffer.size() > 1024 * 1024) {
            if (errorMessage != nullptr) {
                *errorMessage = QStringLiteral("HRD reply exceeds the 1 MiB safety limit");
            }
            return false;
        }
        if (m_hrdProtocol == 4) {
            // HRD v4 is a CR/LF-delimited text protocol.  A non-empty TCP
            // fragment is not a complete reply: TCP may split even "OK".
            if (buffer.startsWith('\n')) buffer.remove(0, 1);   // rest of the CR/LF of the last reply
            qsizetype end = 0;
            while (end < buffer.size() && buffer.at(end) != '\r' && buffer.at(end) != '\n') ++end;
            if (end < buffer.size()) {
                if (!buffer.mid(end).trimmed().isEmpty()) {
                    if (errorMessage != nullptr) *errorMessage = QStringLiteral("more than one HRD reply to a command");
                    return false;
                }
                if (reply != nullptr) {
                    *reply = QString::fromLocal8Bit(buffer.left(end)).trimmed();
                }
                return true;
            }
        } else if (buffer.size() >= 16) {
            const quint32 totalSize = readLe32(buffer.constData());
            const quint32 magic1 = readLe32(buffer.constData() + 4);
            const quint32 magic2 = readLe32(buffer.constData() + 8);
            if (totalSize < 16 || totalSize > 1024 * 1024 || magic1 != kHrdMagic1 || magic2 != kHrdMagic2) {
                if (errorMessage != nullptr) {
                    *errorMessage = QStringLiteral("invalid HRD binary reply");
                }
                return false;
            }
            if (static_cast<quint32>(buffer.size()) > totalSize) {
                if (errorMessage != nullptr) *errorMessage = QStringLiteral("more than one HRD reply to a command");
                return false;
            }
            if (static_cast<quint32>(buffer.size()) == totalSize) {
                const QByteArray payloadBytes = buffer.mid(16, static_cast<int>(totalSize) - 16);
                QString text = QString::fromUtf16(reinterpret_cast<const char16_t *>(payloadBytes.constData()),
                                                  payloadBytes.size() / static_cast<int>(sizeof(char16_t)));
                const int nul = text.indexOf(QChar(0));
                if (nul >= 0) {
                    text.truncate(nul);
                }
                if (reply != nullptr) {
                    *reply = text.trimmed();
                }
                return true;
            }
        }
    }

    if (errorMessage != nullptr) {
        *errorMessage = QStringLiteral("timeout waiting for HRD reply");
    }
    return false;
}

int HamlibController::hrdFindButton(const QStringList &patterns) const
{
    for (int i = 0; i < m_hrdButtons.size(); ++i) {
        if (textMatchesAny(m_hrdButtons.value(i), patterns)) {
            return i;
        }
    }
    return -1;
}

// U-019: two failed polls within 60 s report the CAT link as lost, once; 5 s without a failure report it back.
// Not "in a row": Hamlib answers polls from its 1 s frequency cache, so successes alternate with failures while the
// rig is silent, and each failure already waited through Hamlib's timeouts and retries (10-17 s with the FTX-1).
// A single failure stays a log line as before.
void HamlibController::noteCatPollResult(bool ok, const QString &reason)
{
    constexpr qint64 kWindowMs = 60000, kRecoverMs = 5000;
    constexpr int kLostAfterFailures = 2;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (ok && m_reconnectAwaitingAnswer) {
        m_reconnectAwaitingAnswer = false;
        SessionDiagnostics::instance().record("cat.reconnect", {{"attempt", m_reconnectAttempt}, {"ok", true}});
        emit infoMessage(QStringLiteral("CAT: connection works again on %1.").arg(m_config.rigPath.trimmed()));
        m_reconnectAttempt = 0;
    }
    if (!ok && m_catLostReported) {
        // Still lost (reopened handle without an answer, or a new failure): close again and keep retrying.
        QMetaObject::invokeMethod(this, &HamlibController::closeLostRig, Qt::QueuedConnection);
        return;
    }
    if (!ok) {
        m_catFailureTimes.append(now);
        while (!m_catFailureTimes.isEmpty() && now - m_catFailureTimes.first() > kWindowMs) m_catFailureTimes.removeFirst();
        if (m_catFailureTimes.size() >= kLostAfterFailures && !m_catLostReported) {
            reportCatLinkLost(reason);
            // P-38: reopen the port (it may have a new device behind it) instead of polling a dead handle. Queued: the
            // caller (pollNow) may still use the Hamlib handle after this returns.
            QMetaObject::invokeMethod(this, &HamlibController::closeLostRig, Qt::QueuedConnection);
        }
        return;
    }
    if (m_catLostReported && (m_catFailureTimes.isEmpty() || now - m_catFailureTimes.last() >= kRecoverMs)) {
        m_catFailureTimes.clear();
        reportCatLinkRestored();
    }
}

void HamlibController::reportCatLinkLost(const QString &reason)
{
    if (m_catLostReported) return;
    m_catLostReported = true;
    SessionDiagnostics::instance().record("cat.link", {{"state", "lost"}, {"reason", reason}, {"failures", m_catFailureTimes.size()},
                                                      {"hamlib_detail", m_lastCatErrorDetail}});
    emit catLinkLost(reason);
}

void HamlibController::reportCatLinkRestored()
{
    if (!m_catLostReported) return;
    m_catLostReported = false;
    SessionDiagnostics::instance().record("cat.link", {{"state", "restored"}});
    emit catLinkRestored();
}

// P-38: after a lost link the Hamlib handle may point at a device that is gone (USB re-enumeration). Close it without
// the PTT-OFF of disconnectRig(): nothing is transmitting here (polls skip TX and split), and on a dead line that command
// would only hang through Hamlib's timeouts. Then reopen in intervals.
void HamlibController::closeLostRig()
{
#ifdef M3_WITH_HAMLIB
    if (m_rig == nullptr || m_cwPortSuspended || isHamRadioDeluxeModel(m_config.rigModel)) return;
    // P audit 14.12.: skipping the PTT-OFF of disconnectRig() is allowed only from a verified idle state. With PTT on,
    // an unconfirmed OFF, external (serial) TX or an active split the handle stays open for the release path.
    if (!verifiedIdle()) {
        SessionDiagnostics::instance().record("cat.reconnect", {{"state", "close_deferred_not_idle"}, {"ptt", m_lastPtt},
                                                               {"ptt_off_confirmed", m_pttOffConfirmed}, {"external_tx", m_externalTransmit},
                                                               {"split", m_ftSplitTxActive}});
        return;
    }
    closeHandleWithoutPtt();
    SessionDiagnostics::instance().record("cat.reconnect", {{"state", "closed_after_loss"}, {"attempt", m_reconnectAttempt}});
    setStatus(QStringLiteral("CAT connection lost"));
    m_reconnectAwaitingAnswer = false;
    m_reconnectTimer->start();
#endif
}

void HamlibController::closeHandleWithoutPtt()
{
#ifdef M3_WITH_HAMLIB
    m_pollTimer->stop();
    if (m_rig != nullptr) {
        RIG *rig = static_cast<RIG *>(m_rig);
        m_rig = nullptr;
        m_backendConnected.store(false);
        rig_close(rig);
        rig_cleanup(rig);
    }
    m_backendConnected.store(false);
    setTxDialReading(0.0);
    m_lastFrequencyHz = 0.0;
#endif
}

void HamlibController::pttRecoveryTick()
{
    if (!m_pttRecoveryActive) return;
    if (!m_config.pttEnabled || m_config.readOnlyTest) { m_pttRecoveryActive = false; return; }
    ++m_pttRecoveryAttempt;
    bool ok = false;
    bool reopened = false;
    if (isHamRadioDeluxeModel(m_config.rigModel)) {
        ok = setPttImpl(false);
    } else {
#ifdef M3_WITH_HAMLIB
        // First on the open handle; if that fails, the port may have gone (USB re-enumeration): close it without any
        // PTT command, reopen (quietly) and send OFF as the very first command.
        if (m_rig != nullptr) ok = setPttImpl(false);
        if (!ok) {
            closeHandleWithoutPtt();
            m_reconnectAttempt = qMax(1, m_reconnectAttempt);   // repeated open failures only in the runlog
            if (connectRig() && m_rig != nullptr) {
                reopened = true;
                ok = setPttImpl(false);
            }
        }
#endif
    }
    SessionDiagnostics::instance().record("cat.ptt.recovery", {{"attempt", m_pttRecoveryAttempt}, {"reopened", reopened}, {"ok", ok}});
    if (!ok) { m_pttRecoveryTimer->start(); return; }
    completePttRecovery();
}

void HamlibController::completePttRecovery()
{
    m_pttRecoveryTimer->stop();
    m_pttRecoveryActive = false;
    m_pttOffConfirmed = true;
    if (m_lastPtt) {
        m_lastPtt = false;
        syncTxDialHold();
        emit pttChanged(false);
        txMeteringChanged();
    }
    bool splitRestored = true;
    if (m_ftSplitTxActive) splitRestored = endFtSplitTx();   // Fake It / Rig split: back to the RX state
    m_reconnectAttempt = 0;
    if (m_catLostReported && isConnected()) { m_catFailureTimes.clear(); reportCatLinkRestored(); }
    if (m_config.catEnabled && isConnected() && !m_pollTimer->isActive()) m_pollTimer->start();
    emit pttReleaseRecovered(splitRestored);
    afterVerifiedRelease();
}

void HamlibController::reconnectTick()
{
    if (!m_config.catEnabled || m_cwPortSuspended || isConnected() || m_lastPtt || m_ftSplitTxActive || m_pttRecoveryActive) return;
#ifdef M3_WITH_HAMLIB
    if (m_rig != nullptr) return;
    // The handle was closed from verified idle; an external TX started since then must end first.
    if (m_externalTransmit) { m_reconnectTimer->start(); return; }
    ++m_reconnectAttempt;
    if (!connectRig()) {
        SessionDiagnostics::instance().record("cat.reconnect", {{"attempt", m_reconnectAttempt}, {"ok", false},
                                                               {"hamlib_detail", m_lastCatErrorDetail.right(1500)}});
    }
#endif
}

void HamlibController::setStatus(const QString &status)
{
    SessionDiagnostics::instance().record("cat.setStatus",{{"message",status}});
    if (m_lastStatus == status) {
        return;
    }
    m_lastStatus = status;
    emit statusChanged(status);
}

void HamlibController::emitError(const QString &message)
{
    SessionDiagnostics::instance().record("cat.emitError",{{"message",message}});
    emit errorOccurred(message);
}
