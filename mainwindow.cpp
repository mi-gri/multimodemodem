#include <chrono>
#include <QScopedValueRollback>
#include "utils/ButtonFeedback.h"
#include "utils/AppIcon.h"
#include "utils/ApplicationIdentity.h"
#include "runtime/SessionDiagnostics.h"
#include "modems/ft8/FtDiagnostics.h"
#include "widgets/CqSpots.h"
#include "modems/ft8/FtDecodeFilter.h"
#include "modems/ft8/FtDecodeColours.h"
#include "widgets/DecodeTableClipboard.h"
#include "widgets/RxNoiseBlankerMenu.h"
#include "callsign/QrzLookupPanel.h"
#include "updates/UpdateController.h"
#include "logbook/AsyncLogbook.h"
#include "runtime/WeakSignalTxPreparer.h"
#include "logbook/CqWwRtty.h"
#include "mainwindow.h"
#include <QScopedValueRollback>
#include "dialogs/AutoModeNoticeDialog.h"
#include "utils/BandPolicy.h"
#include "audio/AudioDeviceCache.h"
#include "utils/StartupTrace.h"
#include "runtime/SstvImageArchive.h"
#include "audio/RadioBandPower.h"
#include "M3BuildInfo.h"
#include "M3Version.h"
#include "ui_mainwindow.h"

#include "dialogs/HelpDialog.h"
#include "dialogs/LogbookDialog.h"
#include "dialogs/SstvImageEditorDialog.h"
#include "modems/sstv/SstvModeDefinition.h"
#include "modems/ft8/Ft8Mode.h"
#include "modems/ft8/FtTimingPolicy.h"
#include "modems/ft8/Ft8RxDecoder.h"
#include "modems/ft8/FtCqDirective.h"
#include "modems/ft8/FtDecodedText.h"
#include "modems/ft8/FtQsoSequencer.h"
#include "modems/ft8/FtStandardMessageSet.h"
#include "modems/sstv/tx/SstvTransmitter.h"
#include "modems/rtty/tx/RttyTransmitter.h"
#include "modems/bpsk31/tx/Bpsk31Transmitter.h"
#include "modems/cw/tx/CwTransmitter.h"
#include "modems/cw/tx/CwSerialTransmitter.h"
#include "modems/mfsk/tx/MfskTransmitter.h"
#include "modems/hell/tx/HellschreiberTransmitter.h"
#include "core/tx/TuneModulator.h"
#include "modems/ft8/tx/Ft8Transmitter.h"
#include "modems/radiotelescope/RadioTelescopeMode.h"
#include "rotator/RotatorPeakSearch.h"
#include "modems/msk144/Msk144Mode.h"
#include "modems/msk144/tx/Msk144Transmitter.h"
#include "modems/js8/Js8Mode.h"
#include "utils/StandardFrequencies.h"
#include "modems/q65/tx/Q65Transmitter.h"
#include "modems/wspr/WsprMode.h"
#include "utils/UiScale.h"
#include "utils/RuntimeI18n.h"
#include "utils/CockpitTheme.h"
#include "utils/SystemResourceManager.h"
#include "modems/weatherfax/tx/WeatherFaxTransmitter.h"
#include "widgets/RttyScopeWidget.h"
#include "dxcc/CtyCountryFile.h"
#include "dxcc/CtyUpdater.h"
#include "network/WavelogPendingLog.h"
#include "utils/ProductName.h"
#include "network/PskReporter.h"
#include "rig/HamlibController.h"
#include "dsp/cpu/CpuFeatures.h"
#include "third_party/decodium_gpl/port/NtpClient.hpp"
#include "audio/WavFileReader.h"
#include "audio/TxLevel.h"
#include "network/QsoUdpBroadcaster.h"
#include "network/WavelogClient.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QMetaType>
#include <QTabWidget>
#include <QTabBar>
#include <QTableView>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QRadioButton>
#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractItemModel>
#include <QAbstractSpinBox>
#include <algorithm>
#include <complex>
#include <vector>
#include <utility>
#include <QByteArray>
#include <QBrush>
#include <QCheckBox>
#include <QCoreApplication>
#include <QDebug>
#include <QIcon>
#include <QColor>
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QDesktopServices>
#include <QUrl>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QFont>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <memory>
#include <limits>
#include <QProgressBar>
#include <QPlainTextEdit>
#include <QLabel>
#include <QLCDNumber>
#include <QImageReader>
#include <QInputDialog>
#include <QGroupBox>
#include <QToolButton>
#include <QIODevice>
#include <QLineEdit>
#include <QRegularExpressionValidator>
#include <QLocale>
#include <QList>
#include <QMessageBox>
#include <QMetaObject>
#include <QMenu>
#include <QMouseEvent>
#include <QWheelEvent>
#include <cmath>
#include <QEvent>
#include <QProgressDialog>
#include <QPixmap>
#include <QPointer>
#include <QThreadPool>
#include <QPainter>
#include <QPair>
#include <QPen>
#include <QPushButton>
#include <QScrollArea>
#include "widgets/CurrentPageStack.h"
#include <QScrollBar>
#include <QScreen>
#include <QSerialPortInfo>
#include <QScopedValueRollback>
#include <QSemaphore>
#include <QSettings>
#include <QStandardPaths>
#include <QStyle>
#include <cmath>
#include <QSignalBlocker>
#include <QUuid>
#include <QSize>
#include <QSizePolicy>
#include <QSlider>
#include <QSpinBox>
#include <QWidgetAction>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextCharFormat>
#include <QTextEdit>
#include <QTextStream>
#include <QRegularExpression>
#include <QJsonArray>
#include <QJsonValue>
#include <QSet>
#include <functional>
#include <QRandomGenerator>
#include <QStringList>
#include <QSplitter>
#include <QSpacerItem>
#include <QStyledItemDelegate>
#include <QThread>
#include <QTemporaryDir>
#include <QTimer>
#include <QVBoxLayout>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QTextBrowser>
#include <QWhatsThis>
#include <QKeySequence>
#include <QtMath>

#include <cstring>

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QAudioDevice>
#include <QMediaDevices>
#else
#include <QAudio>
#include <QAudioDeviceInfo>
#endif

#include "widgets/LedVuMeterWidget.h"
#include "widgets/Ft8SlotClockWidget.h"
#include "MainWindowDetail.h"   // after all includes: its helpers use them
using namespace m3mw;
// Compiled once instead of on every call (several run per decode).

namespace {
}



namespace {

constexpr int kFtGeneratedSignalAllowanceMs = M3FtTiming::generatedSignalAllowanceMs;
// Forward declaration: contest-dupe highlighting is implemented before the
// contest helper definitions later in this translation unit. Keep the helper
// in the shared anonymous namespace but make it visible at the first use.

QIcon makeLogbookPlusIcon()
{
    QIcon icon;
    const QList<int> sizes = {16, 20, 24, 32, 48, 64};
    for (int size : sizes) {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);

        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const qreal margin = qMax<qreal>(1.0, size * 0.10);
        QRectF box(margin, margin, size - 2.0 * margin, size - 2.0 * margin);
        painter.setPen(QPen(QColor(30, 95, 48), qMax<qreal>(1.0, size * 0.055)));
        painter.setBrush(QColor(38, 150, 72));
        painter.drawRoundedRect(box, size * 0.18, size * 0.18);

        painter.setPen(QPen(Qt::white, qMax<qreal>(2.0, size * 0.16), Qt::SolidLine, Qt::RoundCap));
        const qreal cx = size * 0.50;
        const qreal cy = size * 0.50;
        const qreal arm = size * 0.24;
        painter.drawLine(QPointF(cx - arm, cy), QPointF(cx + arm, cy));
        painter.drawLine(QPointF(cx, cy - arm), QPointF(cx, cy + arm));
        painter.end();

        icon.addPixmap(pixmap);
    }
    return icon;
}

/**
 * @brief Builds a shorter display name for long PulseAudio/ALSA device names.
 *
 * Purpose:
 * - Keep combo boxes readable.
 * - Preserve the original backend name in itemData().
 */


/**
 * @brief Minimal parsed WAV stream metadata.
 */
/**
 * @brief User-facing WEFAX station/preset entry.
 */

/**
 * @brief User-facing RTTY preset entry.
 */
/**
 * @brief Returns a single-line hint that cannot grow beyond the useful hover area.
 *
 * The complete explanation remains available through What's This. Tooltips and
 * the status bar are operational hints, not a second copy of the manual.
 */
/**
 * @brief Applies compact hover/status help and preserves full context help.
 */
/**
 * @brief Makes ordinary tooltips available through the old-school What's This help mode too.
 */
bool isFt8ReportToken(const QString &token)
{
    return FtDecodedText::isReport(token);
}



} // namespace


// -----------------------------------------------------------------------------
// Construction
// -----------------------------------------------------------------------------

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    ui(new Ui::MainWindow),
    m_audioEngine(new AudioEngine()),
    m_rxUiAudioDispatcher(new BoundedAudioDispatcher(48)),
    m_audioThread(new QThread(this)),
    m_rxAudioRecorder(new RxAudioRecorder()),
    m_rxAudioRecorderThread(new QThread(this)),
    m_txAudioEngine(new TxAudioEngine(this)),
    m_ftTxWorker(new FtTxWorker()),
    m_ftTxThread(new QThread(this)),
    m_dspEngine(new DspEngine()),
    m_dspAudioDispatcher(new BoundedAudioDispatcher(24)),
    m_dspThread(new QThread(this)),
    m_weatherFaxDecoder(new WeatherFaxDecoder(this)),
    m_sstvDecoder(new SstvDecoder(this)),
    m_rttyDecoder(new RttyDecoder(this)),
    m_rttyMultiDecoder(new RttyMultiDecoder(this)),
    m_bpsk31Decoder(new Bpsk31Decoder(this)),
    m_mfskDecoder(new MfskDecoder(this)),
    m_cwDecoder(new CwDecoder(this)),
    m_hellDecoder(new HellschreiberDecoder(this)),
    m_msk144Decoder(new Msk144Decoder(this)),
    m_ft8RxDecoder(new Ft8RxDecoder()),
    m_ft8RxThread(new QThread(this)),
    m_ftSlotScheduler(new FtSlotScheduler()),
    m_ftSlotThread(new QThread(this)),
    m_ntpClient(new NtpClient(this)),
    m_rigController(new HamlibController()),
    m_rigThread(new QThread(this))
{
    ui->setupUi(this);
    m_txWaveformPreparer = new WeakSignalTxPreparer(this);
    m_catCommand=new AsyncCatCommand(this);
    connect(m_catCommand, &AsyncCatCommand::settled, this, [this] {
        if (!m_pendingRttyQuickReply.isEmpty() && !m_txRunning && !m_txPreparationPending &&
            !m_shutdownInProgress && !m_ftSplitRestoreFailed)
            QTimer::singleShot(0, this, &MainWindow::sendRttyQuickReply);
    });
    connect(m_catCommand,&AsyncCatCommand::compensatedCommand,this,[this](bool recovered){
        m_ftSplitPreparedForTx=!recovered;
        m_ftSplitRestoreFailed=!recovered;
        if(recovered)resumeQsoSignalPeakAfterTransmit();
        else appendLog(QStringLiteral("CAT recovery failed: TX blocked; check PTT and reconnect/restart before transmitting."));
    });
    m_rxDecoderThread=new QThread(this);
    m_rxDecoderWorker=new RxDecoderWorker({m_weatherFaxDecoder,m_sstvDecoder,m_rttyDecoder,m_rttyMultiDecoder,m_bpsk31Decoder,m_mfskDecoder,m_cwDecoder,m_hellDecoder,m_msk144Decoder});
    m_rxDecoderWorker->moveToThread(m_rxDecoderThread);
    connect(m_rxDecoderThread,&QThread::finished,m_rxDecoderWorker,&QObject::deleteLater);
    connect(m_rxDecoderWorker,&RxDecoderWorker::overload,this,[this](int count){
        appendLog(QStringLiteral("RX decoder queue overflow: %1 blocks discarded; decoder continuity reset.").arg(count));
    });
    connect(m_rxDecoderWorker,&RxDecoderWorker::afcToneAdjusted,this,[this](const QString &mode,int tone){
        QSpinBox *spin=mode==Bpsk31Decoder::modeName()?m_spinBpsk31ToneHz:m_spinHellToneHz;
        if(ui->cmbMode->currentText()!=mode || !spin)return;
        const QSignalBlocker blocker(spin);spin->setValue(tone);updateWaterfallMarkers();
    });
    m_rxDecoderThread->start();

    m_logbookIndexThread = new QThread(this);
    m_logbookIndexWorker = new LogbookIndexWorker();
    m_logbookIndexWorker->moveToThread(m_logbookIndexThread);
    connect(m_logbookIndexThread, &QThread::finished, m_logbookIndexWorker, &QObject::deleteLater);
    connect(m_logbookIndexWorker, &LogbookIndexWorker::lookupReady,
            this, &MainWindow::handleLogbookLookupReady, Qt::QueuedConnection);
    connect(m_logbookIndexWorker, &LogbookIndexWorker::ftLookupReady,
            this, &MainWindow::handleFtLogbookLookupReady, Qt::QueuedConnection);
    connect(m_logbookIndexWorker, &LogbookIndexWorker::indexError, this, [](const QString &message) {
        qWarning().noquote() << message;
    }, Qt::QueuedConnection);
    m_logbookIndexThread->start();

    m_textAssistThread = new QThread(this);
    m_textAssistWorker = new TextAssistWorker();
    m_textAssistWorker->moveToThread(m_textAssistThread);
    connect(m_textAssistThread, &QThread::finished, m_textAssistWorker, &QObject::deleteLater);
    connect(m_textAssistWorker, &TextAssistWorker::analysisReady,
            this, &MainWindow::handleTextAssistAnalysisReady, Qt::QueuedConnection);
    m_textAssistThread->start();

    setWindowIcon(M3AppIcon::icon());
    if (ui->txtLog != nullptr) {
        ui->txtLog->setMaximumBlockCount(5000);
    }

    if (m_audioEngine != nullptr && m_audioThread != nullptr) {
        m_audioEngine->moveToThread(m_audioThread);
        connect(m_audioThread, &QThread::finished,
                m_audioEngine, &QObject::deleteLater);
        if (m_rxUiAudioDispatcher != nullptr) {
            m_rxUiAudioDispatcher->moveToThread(m_audioThread);
            connect(m_audioThread, &QThread::finished,
                    m_rxUiAudioDispatcher, &QObject::deleteLater);
        }
        m_audioThread->start();
    }

    if (m_rxAudioRecorder != nullptr && m_rxAudioRecorderThread != nullptr) {
        m_rxAudioRecorder->moveToThread(m_rxAudioRecorderThread);
        connect(m_rxAudioRecorderThread, &QThread::finished,
                m_rxAudioRecorder, &QObject::deleteLater);
        m_rxAudioRecorderThread->start();
    }

    if (m_dspEngine != nullptr && m_dspThread != nullptr) {
        m_dspEngine->moveToThread(m_dspThread);
        connect(m_dspThread, &QThread::finished,
                m_dspEngine, &QObject::deleteLater);
        if (m_dspAudioDispatcher != nullptr) {
            m_dspAudioDispatcher->moveToThread(m_dspThread);
            connect(m_dspThread, &QThread::finished,
                    m_dspAudioDispatcher, &QObject::deleteLater);
            connect(m_dspAudioDispatcher, &BoundedAudioDispatcher::blocksAvailable,
                    m_dspEngine,
                    [dispatcher = m_dspAudioDispatcher, engine = m_dspEngine]() {
                        const QVector<AudioBlock> blocks = dispatcher->takePending(2);
                        for (const AudioBlock &block : blocks) {
                            engine->processAudioBlock(block);
                        }
                    },
                    Qt::QueuedConnection);
        }
        m_dspThread->start();
    }

    // FT4/FT8 transmit audio is isolated in a dedicated worker thread, MSHV-style.
    // The main/UI thread may arm messages and update controls, but it must not build
    // or run time-critical FT TX audio at the slot edge.
    qRegisterMetaType<TxModulator *>("TxModulator*");
    qRegisterMetaType<QVector<float>>("QVector<float>");
    qRegisterMetaType<CwDiagnosticPoint>("CwDiagnosticPoint");
    qRegisterMetaType<QVector<CwDiagnosticPoint>>("QVector<CwDiagnosticPoint>");
    if (m_ftTxWorker != nullptr && m_ftTxThread != nullptr) {
        m_ftTxWorker->moveToThread(m_ftTxThread);
        connect(m_ftTxThread, &QThread::finished,
                m_ftTxWorker, &QObject::deleteLater);
        m_ftTxThread->start();
    }
    // FT4/FT8 RX decode is isolated from MainWindow, closer to WSJT-X's
    // separate jt9 worker/process role.  Audio blocks are queued into this
    // worker object; decoded messages come back through queued signals.
    if (m_ft8RxDecoder != nullptr && m_ft8RxThread != nullptr) {
        m_ft8RxDecoder->moveToThread(m_ft8RxThread);
        connect(m_ft8RxThread, &QThread::finished,
                m_ft8RxDecoder, &QObject::deleteLater);
        m_ft8RxThread->start();
    }

    // FT4/FT8 slot timing is isolated from the UI.  This scheduler is the
    // single UTC-clock authority for RX/TX period phase and pending TX backend
    // pre-arm; MainWindow only receives thread-safe events and updates widgets.
    if (m_ftSlotScheduler != nullptr && m_ftSlotThread != nullptr) {
        m_ftSlotScheduler->moveToThread(m_ftSlotThread);
        connect(m_ftSlotThread, &QThread::finished,
                m_ftSlotScheduler, &QObject::deleteLater);
        connect(m_ftSlotScheduler, &FtSlotScheduler::slotUpdated,
                this, &MainWindow::handleFtSlotUpdated,
                Qt::QueuedConnection);
        connect(m_ftSlotScheduler, &FtSlotScheduler::txPttPrearmDue,
                this, &MainWindow::handleFtScheduledPttPrearmDue,
                Qt::QueuedConnection);
        connect(m_ftSlotScheduler, &FtSlotScheduler::txAudioStartDue,
                this, &MainWindow::handleFtScheduledTxDue,
                Qt::QueuedConnection);
        connect(m_ftSlotScheduler, &FtSlotScheduler::pendingStateChanged,
                this, &MainWindow::handleFtSchedulerPendingChanged,
                Qt::QueuedConnection);
        m_ftSlotThread->start();
        QMetaObject::invokeMethod(m_ftSlotScheduler, "startClock", Qt::QueuedConnection);
    }


    // CAT/Hamlib is isolated in its own worker thread.  No Hamlib call may run
    // in the UI/audio path; requests are queued and results come back via
    // signals.  This keeps FT/RTTY/SSTV/WEFAX audio timing independent of CAT.
    if (m_rigController != nullptr && m_rigThread != nullptr) {
        m_rigController->moveToThread(m_rigThread);
        connect(m_rigThread, &QThread::finished,
                m_rigController, &QObject::deleteLater);
        m_rigThread->start();
    }

    m_settings.load();
    // "CQ retry" means "a CQ series is running" (it turns itself off at the
    // end). A series never survives a restart, and a box that starts checked
    // could only be clicked off, never on.
    m_settings.ft8CqRepeat = false;
    m_rxUiAudioDispatcher->setObjectName("rx-ui");m_dspAudioDispatcher->setObjectName("rx-dsp");
    if(m_settings.sessionDiagnosticsEnabled && !SessionDiagnostics::instance().enabled())SessionDiagnostics::instance().start(m_settings.sessionDiagnosticsFolder);
    SessionDiagnostics::instance().settings(m_settings);
    connect(m_ft8RxDecoder,&Ft8RxDecoder::statusChanged,m_ft8RxDecoder,[](const QString &text){SessionDiagnostics::instance().record("ft.status",{{"message",text}});},Qt::DirectConnection);
    connect(m_ft8RxDecoder,&Ft8RxDecoder::runtimeDiagnostic,m_ft8RxDecoder,[](const QString &text){SessionDiagnostics::instance().record("ft.runtime",{{"message",text}});},Qt::DirectConnection);

    connect(m_rttyDecoder,&RttyDecoder::characterReceived,m_rttyDecoder,[](const QString &text){SessionDiagnostics::instance().record("rx.text",{{"mode","RTTY"},{"text",text}});},Qt::DirectConnection);
    connect(m_bpsk31Decoder,&Bpsk31Decoder::characterReceived,m_bpsk31Decoder,[](const QString &text){SessionDiagnostics::instance().record("rx.text",{{"mode","BPSK"},{"text",text}});},Qt::DirectConnection);
    connect(m_mfskDecoder,&MfskDecoder::characterReceived,m_mfskDecoder,[](const QString &text){SessionDiagnostics::instance().record("rx.text",{{"mode","MFSK"},{"text",text}});},Qt::DirectConnection);
    connect(m_cwDecoder,&CwDecoder::characterReceived,m_cwDecoder,[](const QString &text){SessionDiagnostics::instance().record("rx.text",{{"mode","CW"},{"text",text}});},Qt::DirectConnection);
    connect(m_rttyDecoder,&RttyDecoder::statusChanged,m_rttyDecoder,[](const QString &text){SessionDiagnostics::instance().record("rx.status",{{"mode","RTTY"},{"message",text}});},Qt::DirectConnection);
    connect(m_bpsk31Decoder,&Bpsk31Decoder::statusChanged,m_bpsk31Decoder,[](const QString &text){SessionDiagnostics::instance().record("rx.status",{{"mode","BPSK"},{"message",text}});},Qt::DirectConnection);
    connect(m_mfskDecoder,&MfskDecoder::statusChanged,m_mfskDecoder,[](const QString &text){SessionDiagnostics::instance().record("rx.status",{{"mode","MFSK"},{"message",text}});},Qt::DirectConnection);
    connect(m_cwDecoder,&CwDecoder::statusChanged,m_cwDecoder,[](const QString &text){SessionDiagnostics::instance().record("rx.status",{{"mode","CW"},{"message",text}});},Qt::DirectConnection);
    connect(m_sstvDecoder,&SstvDecoder::statusChanged,m_sstvDecoder,[](const QString &text){SessionDiagnostics::instance().record("rx.status",{{"mode","SSTV"},{"message",text}});},Qt::DirectConnection);
    connect(m_weatherFaxDecoder,&WeatherFaxDecoder::statusChanged,m_weatherFaxDecoder,[](const QString &text){SessionDiagnostics::instance().record("rx.status",{{"mode","WEFAX"},{"message",text}});},Qt::DirectConnection);
    connect(m_hellDecoder,&HellschreiberDecoder::statusChanged,m_hellDecoder,[](const QString &text){SessionDiagnostics::instance().record("rx.status",{{"mode","HELL"},{"message",text}});},Qt::DirectConnection);
    connect(m_msk144Decoder,&Msk144Decoder::statusChanged,m_msk144Decoder,[](const QString &text){SessionDiagnostics::instance().record("rx.status",{{"mode","MSK144"},{"message",text}});},Qt::DirectConnection);
    connect(m_sstvDecoder,&SstvDecoder::imageUpdated,m_sstvDecoder,[](const QImage &image){SessionDiagnostics::instance().record("rx.image.progress",{{"mode","SSTV"},{"width",image.width()},{"height",image.height()}});},Qt::DirectConnection);
    connect(m_weatherFaxDecoder,&WeatherFaxDecoder::imageUpdated,m_weatherFaxDecoder,[](const QImage &image){SessionDiagnostics::instance().record("rx.image.progress",{{"mode","WEFAX"},{"width",image.width()},{"height",image.height()}});},Qt::DirectConnection);
    connect(m_hellDecoder,&HellschreiberDecoder::imageUpdated,m_hellDecoder,[](const QImage &image){SessionDiagnostics::instance().record("rx.image.progress",{{"mode","HELL"},{"width",image.width()},{"height",image.height()}});},Qt::DirectConnection);
    connect(m_cwDecoder,&CwDecoder::priorityTextReceived,m_cwDecoder,[](int receiver,const QString &text){SessionDiagnostics::instance().record("rx.text",{{"mode","CW"},{"receiver",receiver},{"text",text}});},Qt::DirectConnection);
    const QString configuredLogbookPath = m_settings.logbookFilePath.trimmed();
    m_logbook.setFileName(configuredLogbookPath.isEmpty()
                              ? AdifLogbook::defaultPath()
                              : configuredLogbookPath);

    m_logbookStore = new AsyncLogbook(&m_logbook, this);
    m_logbookStore->setResetHandler([this] {
        queueLogbookIndexRebuild();
        refreshLogbookHighlights(true);
        refreshQsoMaps();
    });
    m_logbookStore->reload(m_logbook.fileName(), [this](int count, const QString &error) {
        if (count < 0) appendLog(QStringLiteral("Logbook load failed: ") + error);
        else if (!m_logbook.writeBlockReason().isEmpty()) appendLog(m_logbook.writeBlockReason());
    });

    // Load language before creating dynamic pages/tooltips.
    // A large part of the Mode tab is built in C++ with uiText(), so doing this
    // only after setupUiState() left many labels and tooltips in English until
    // restart or manual refresh.
    loadUiLanguageSetting();
    loadUiTranslationFile(m_uiLanguageCode);
    applyUiAppearanceSettings();

    setupUiState();
    setupCustomWidgets();
    for (QPlainTextEdit *terminal : {m_txtRttyRx, m_txtBpsk31Rx, m_txtMfskRx, m_txtCwRx, m_txtCwRxB}) {
        if (terminal == nullptr || terminal->document() == nullptr) continue;
        m_textTerminalGeneration.insert(terminal, 0);
        connect(terminal->document(), &QTextDocument::contentsChange, this,
                [this, terminal](int, int charsRemoved, int) {
                    if (charsRemoved > 0) {
                        m_textTerminalGeneration[terminal] = m_textTerminalGeneration.value(terminal, 0) + 1;
                    }
                });
    }
    // Do not globally scale the QMainWindow. The v1.45-v1.50 reference-screen
    // scaler was too aggressive for the main workspace: it modified many
    // child minimum/maximum sizes after the UI had already been tuned for
    // Linux 2880x1800, which distorted the FT/side/waterfall proportions on
    // both Linux and Windows. Keep the main window layout native/adaptive;
    // dialog-only scaling remains available for fixed-size utility windows.
    setupHelpTooltips();
    setupProcessingConnections();
    setupUiConnections();
    setupCatRotatorModule();
    setupCatRotatorSideTab();
    setupModeMenu();
    refreshQsoMaps();
    setupLanguageMenu();
    QTimer::singleShot(0, this, &MainWindow::rebuildMenuBar);
    applyUiLanguage();
    M3Ui::polishCockpitWidgetTree(this);

    m_pttTestTimer.setSingleShot(true);
    m_terminalHighlightTimer.setSingleShot(true);
    m_terminalHighlightTimer.setInterval(160);
    connect(&m_terminalHighlightTimer, &QTimer::timeout, this, [this]() {
        const QSet<QPlainTextEdit *> pending = m_pendingTerminalHighlights;
        m_pendingTerminalHighlights.clear();
        for (QPlainTextEdit *terminal : pending) {
            // RX decoders can emit characters continuously for hours.  Live
            // highlighting must therefore be proportional to the newly visible
            // tail, not to the complete terminal history.
            highlightCallsignsInTerminal(terminal, true);
        }
    });
    m_nativeWeakSignalTxTimer.setSingleShot(true);
    m_nativeWeakSignalTxTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_nativeWeakSignalTxTimer, &QTimer::timeout,
            this, &MainWindow::handleNativeWeakSignalPeriodTxDue);
    m_ft8FullAutoCqSelectionTimer.setSingleShot(true);
    connect(&m_ft8FullAutoCqSelectionTimer, &QTimer::timeout,
            this, &MainWindow::processFt8FullAutoCqCandidates);
    m_qsoUtcTimer.setInterval(1000);
    connect(&m_qsoUtcTimer, &QTimer::timeout,
            this, &MainWindow::updateQsoUtcFields);
    m_qsoUtcTimer.start();

    // An entry of the country filter that matches no DXCC entity hides
    // nothing; say so once at start (the filter menu shows it as well).
    QTimer::singleShot(3000, this, [this] {
        QStringList unknown;
        describeCountryFilter(m_settings.ftDecodeFilterCountryList, &unknown);
        if (m_settings.ftDecodeFilterCountries && !unknown.isEmpty())
            appendLog(uiText("ft_filter_country_unknown_log", "FT country filter: %1 is not a DXCC prefix and hides nothing (e.g. UA9 for Asiatic Russia).")
                          .arg(unknown.join(QStringLiteral(", "))));
    });
    m_slotClockTimer.setInterval(100);
    connect(&m_slotClockTimer, &QTimer::timeout, this, &MainWindow::updateSlotModeClock);

    m_bandSchedulerTimer.setInterval(1000);
    connect(&m_bandSchedulerTimer, &QTimer::timeout,
            this, &MainWindow::handleBandSchedulerTick);
    m_bandSchedulerTimer.start();

    if (m_ntpClient != nullptr) {
        m_ntpClient->setRefreshInterval(60000);
        m_ntpClient->setMaxRtt(2000.0);
        m_ntpClient->setEnabled(true);
    }
    updateQsoUtcFields();
    updateFt8SlotStatus();

    refreshDevicesWhenProbed();
    applyPersistentSettingsToRuntime();
    updateWaterfallMarkers();
    updateTxPreview();
    queueLogbookIndexRebuild();

    // Keep mode controls scrollable; FT periods stay at the bottom of Mode.
    auto *modeScroll = new QScrollArea(ui->tabModeSettings);
    modeScroll->setObjectName(QStringLiteral("modeSettingsScroll"));
    modeScroll->setFrameShape(QFrame::NoFrame);
    modeScroll->setWidgetResizable(true);
    modeScroll->setMinimumHeight(120);
    const int modeIndex = ui->modeTabLayout->indexOf(ui->stkModeSettings);
    ui->modeTabLayout->removeWidget(ui->stkModeSettings);
    modeScroll->setWidget(ui->stkModeSettings);
    ui->modeTabLayout->insertWidget(qMax(0, modeIndex), modeScroll, 1);

    // Station information has its own page, leaving the Mode controls their height.
    m_tabQrz = new QWidget(ui->sideTabWidget);
    m_tabQrz->setObjectName(QStringLiteral("tabQrz"));
    auto *qrzLayout = new QVBoxLayout(m_tabQrz);
    qrzLayout->setContentsMargins(6, 6, 6, 6);
    const int rotatorIndex = ui->sideTabWidget->indexOf(m_tabCatRotator);
    ui->sideTabWidget->insertTab(rotatorIndex >= 0 ? rotatorIndex : ui->sideTabWidget->count(),
                                m_tabQrz, uiText("tab_qrz", "QRZ"));
    setupWavelog();
    setupRigReadoutPanel();
    QTimer::singleShot(0, this, [this]() {
        if (!m_settings.bandsConfigured)
            appendLog(uiText("bands_not_configured_log", "Bands not set up (Settings → Bands): every amateur band counts as TX allowed."));
        if (!m_settings.hamlibCatEnabled)
            appendLog(uiText("manual_frequency_needed_log", "CAT is off: enter the dial frequency above the tabs before transmitting."));
    });
    ui->modeTabLayout->addWidget(m_grpRigReadout, 0);
    if (m_grpFt8UtcClock != nullptr) {
        m_pageFt8Settings->layout()->removeWidget(m_grpFt8UtcClock);
        m_grpFt8UtcClock->setParent(ui->tabModeSettings);
        ui->modeTabLayout->addWidget(m_grpFt8UtcClock, 0);
        updateFtUtcClockVisibility(ui->cmbMode->currentText());
    }
    updateRigReadout();
    m_qrzLookupPanel = new QrzLookupPanel(m_tabQrz);
    qrzLayout->addWidget(m_qrzLookupPanel, 1);
    auto refreshStation = [this] { refreshQrzStationPanel(); };
    for (auto *form : {m_rttyQsoForm, m_bpsk31QsoForm, m_mfskQsoForm, m_cwQsoForm, m_hellQsoForm, m_msk144QsoForm, m_q65QsoForm, m_js8QsoForm})
        if (form && form->callsign) connect(form->callsign, &QLineEdit::textChanged, this, [refreshStation](const QString&) { refreshStation(); });
    if (m_editFt8DxCall) connect(m_editFt8DxCall, &QLineEdit::textChanged, this, [refreshStation](const QString&) { refreshStation(); });
    connect(ui->cmbMode, &QComboBox::currentTextChanged, this, [refreshStation](const QString&) { refreshStation(); });
    refreshStation();

    new UpdateController(this, ui->menuHelp, [this] {
        return !m_runtimeShutdownComplete && !m_closeAwaitingLogbook &&
            canApplyScheduledQsyNow() && !m_cwKeyReleaseFailed && !m_cwSerialActive && !m_txPreparationPending &&
            !m_ft8AudioStartRequested && !m_pendingFt8PttPrearmed &&
            !m_nativeWeakSignalTxPending && !m_offlineAnalysisActive &&
            !m_ftSession.cqRepeatActive && !m_radioTelescopeScanActive &&
            !(Ft8Mode::isFamilyMode(ui->cmbMode->currentText()) &&
              m_chkFt8FullAutoQso && m_chkFt8FullAutoQso->isChecked()) &&
            !(m_logbookStore && (m_logbookStore->busy() || m_logbookStore->hasUnsaved()));
    });

    auto *diagnosticHealthTimer=new QTimer(this);
    connect(diagnosticHealthTimer,&QTimer::timeout,this,[this,last=QString()]() mutable {
        auto &log=SessionDiagnostics::instance();QString state=log.error();
        if(log.lost())state+=QString(" Diagnostic events lost: %1; log is incomplete.").arg(log.lost());
        if(!state.isEmpty()&&state!=last){appendLog(state);statusBar()->showMessage(state);}
        last=state;
    });diagnosticHealthTimer->start(1000);
    appendLog("MM started.");
    appendLog(QStringLiteral("%1 %2 | %3 | source %4 | commit %5").arg(ProductName::longName(), QStringLiteral(M3_VERSION_STRING), M3Identity::buildLabel(), QStringLiteral(M3_SOURCE_REVISION), QStringLiteral(M3_BUILD_COMMIT)));
    appendLog("Settings file: " + AppSettings::settingsFilePath());
    if (M3Installation::startupMenuUsed())
        appendLog(uiText("startup_menu_choice_log", "Configuration chosen in the start menu: %1")
                      .arg(M3Installation::startupMenuChoice().isEmpty() ? uiText("cfgchooser_default", "Default configuration")
                                                                           : M3Installation::startupMenuChoice()));
    organizeSidePanel();
    appendLog("Receiver is ready. Use Status → ▶ RX to start live decoding, or analyze a WAV test file from the mode panel.");
    updateMainStateButton();
    restoreLastSession();
}

MainWindow::~MainWindow()
{
    m_terminalHighlightTimer.stop();
    m_ftCqWorkListTimer.stop();
    m_pendingTerminalHighlights.clear();
    shutdownRuntime("destructor");
    delete m_logbookStore; m_logbookStore = nullptr;
    delete m_txWaveformPreparer; m_txWaveformPreparer = nullptr;
    // The form wrappers are plain bookkeeping structs. Their QWidget members
    // remain owned by Qt's parent hierarchy and are destroyed with the UI.
    delete m_rttyQsoForm;
    delete m_bpsk31QsoForm;
    delete m_mfskQsoForm;
    delete m_cwQsoForm;
    delete m_hellQsoForm;
    delete m_msk144QsoForm;
    delete m_q65QsoForm;
    delete m_js8QsoForm;
    m_rttyQsoForm = nullptr;
    m_bpsk31QsoForm = nullptr;
    m_mfskQsoForm = nullptr;
    m_cwQsoForm = nullptr;
    m_hellQsoForm = nullptr;
    m_msk144QsoForm = nullptr;
    m_q65QsoForm = nullptr;
    m_js8QsoForm = nullptr;
    qWarning().noquote() << QStringLiteral("[shutdown] deleting UI");
    delete ui;
    ui = nullptr;
    qWarning().noquote() << QStringLiteral("[shutdown] MainWindow destructor done");
}

// -----------------------------------------------------------------------------
// UI setup
// -----------------------------------------------------------------------------









namespace {
}














































namespace {
}







/**
 * @brief Prepares one text TX editor for live progress highlighting.
 *
 * Purpose:
 * - Reset old color/underline formatting from previous transmissions.
 * - Remember the editor that belongs to the currently active text TX.
 * - Let TX progress paint transmitted characters without moving user text.
 */
/**
 * @brief Clears character formatting in one text TX editor.
 *
 * Purpose:
 * - Restore the active theme's normal, non-underlined input text before TX.
 * - Use bounded document positions to avoid QTextCursor range warnings.
 */
/**
 * @brief Paints already-transmitted text characters in green.
 *
 * Purpose:
 * - Provide a contest-style visual TX progress cue for RTTY/BPSK.
 * - Avoid clearing the text box, so the operator can see what has been sent.
 * - Keep formatting updates idempotent and bounded for Qt cursor safety.
 */
/**
 * @brief Clears the active text TX highlighter state.
 *
 * Purpose:
 * - Detach progress updates after TX stops or errors.
 * - Leave the already-painted text visible for operator review.
 */











// -----------------------------------------------------------------------------
// Log
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// Device enumeration
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// RX control
// -----------------------------------------------------------------------------



// -----------------------------------------------------------------------------
// TX image preparation
// -----------------------------------------------------------------------------






