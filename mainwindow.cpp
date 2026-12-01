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
#include "MainWindowDetail.h"   // after all includes: its helpers use them
using namespace m3mw;
// Compiled once instead of on every call (several run per decode).

namespace {
const QRegularExpression kRegexNotCallsignChars(QStringLiteral("[^A-Z0-9/]+"));
const QRegularExpression kRegexWhitespaceRun(QStringLiteral("\\s+"));
const QRegularExpression kRegexGridCi(QStringLiteral("^[A-R]{2}[0-9]{2}([A-X]{2})?$"), QRegularExpression::CaseInsensitiveOption);
const QRegularExpression kRegexReport(QStringLiteral("^[+-]\\d{2}$"));
const QRegularExpression kRegexRReport(QStringLiteral("^R[+-]\\d{2}$"));
const QRegularExpression kRegexTrailingRReport(QStringLiteral("\\sR[+-]\\d{2}$"));
}



namespace {

// Waterfall FFT resolution per mode (DspEngine::setTargetBinHz); 0 = default.
double waterfallTargetBinHz(const QString &modeName)
{
    if (modeName == QStringLiteral("FT8")) return 1.5;  // ~JTDX/WSJT-X FT8 wide graph
    if (modeName == QStringLiteral("FT4")) return 3.0;  // shorter symbols, wider tones
    // WSPR: tones 1.46 Hz apart, a signal is about 6 Hz wide; 65536 points at
    // 48 kHz (0.73 Hz) over 600 Hz give a bin per one or two pixels.
    if (WsprMode::isMode(modeName)) return 0.7;
    return 0.0;
}

// T/R period whose starts the waterfall marks with a line and the UTC; 0 = none.
int waterfallPeriodMs(const QString &modeName)
{
    if (modeName == QStringLiteral("FT8")) return 15000;
    if (modeName == QStringLiteral("FT4")) return 7500;
    if (WsprMode::isMode(modeName)) return 120000;
    return 0;
}

constexpr int kFtGeneratedSignalAllowanceMs = M3FtTiming::generatedSignalAllowanceMs;
// Forward declaration: contest-dupe highlighting is implemented before the
// contest helper definitions later in this translation unit. Keep the helper
// in the shared anonymous namespace but make it visible at the first use.

// With the "worked" filter on, a new row stays hidden while its logbook status
// is pending, so it does not flash up and vanish again; after this time it is
// shown anyway (logbook slow or unavailable).
constexpr qint64 kFtLogPendingHideMs = 2500;
constexpr int kFtRxFocusHz = 10;   // lines within this distance of the RX marker pass every view filter (WSJT-X Rx window)

class FtDecodeRowDelegate final : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        QStyledItemDelegate::paint(painter, option, index);
        if (startsNewTimeGroup(index)) {
            // A clear line between the decode periods (the grid line alone is too faint).
            painter->save();
            QColor lineColour = option.palette.color(QPalette::Text);
            lineColour.setAlpha(170);
            painter->setPen(QPen(lineColour, 2));
            const int y = option.rect.top() + 1;
            painter->drawLine(option.rect.left(), y, option.rect.right(), y);
            painter->restore();
        }
        if (!index.data(kFtRowRedOutlineRole).toBool()) {
            return;
        }
        painter->save();
        QPen pen(QColor(220, 0, 0), 2);
        pen.setStyle(Qt::DashLine);
        painter->setPen(pen);
        QRect r = option.rect.adjusted(1, 1, -1, -1);
        painter->drawLine(r.topLeft(), r.topRight());
        painter->drawLine(r.bottomLeft(), r.bottomRight());
        const QAbstractItemModel *model = index.model();
        if (model != nullptr) {
            if (index.column() == 0) {
                painter->drawLine(r.topLeft(), r.bottomLeft());
            }
            if (index.column() == model->columnCount(index.parent()) - 1) {
                painter->drawLine(r.topRight(), r.bottomRight());
            }
        }
        painter->restore();
    }

private:
    static bool isSeparator(const QAbstractItemModel *model, int row)
    {
        return model->index(row, 0).data(kFtSlotSeparatorRole).toBool();
    }

    // True for the first visible row of a new UTC period: a separator row, or
    // a row whose time differs from the visible row above it (rows hidden by
    // the decode filter are skipped).
    bool startsNewTimeGroup(const QModelIndex &index) const
    {
        const QAbstractItemModel *model = index.model();
        if (model == nullptr || index.row() == 0) {
            return false;
        }
        const auto *view = qobject_cast<const QTableView *>(parent());
        int previous = index.row() - 1;
        for (int guard = 0; previous >= 0 && view != nullptr && view->isRowHidden(previous) && guard < 2000; ++guard) {
            --previous;
        }
        if (previous < 0) {
            return false;
        }
        if (isSeparator(model, index.row())) {
            return true;
        }
        if (isSeparator(model, previous)) {
            return false;   // the separator above already draws the line
        }
        const QString time = model->index(index.row(), 0).data(Qt::DisplayRole).toString();
        const QString previousTime = model->index(previous, 0).data(Qt::DisplayRole).toString();
        return !time.isEmpty() && !previousTime.isEmpty() && time != previousTime;
    }
};

QString normalizeFtFilterCall(QString call)
{
    call = call.trimmed().toUpper();
    call.remove(kRegexNotCallsignChars);
    return call;
}

QString ft8StatusColour(const QString &state)
{
    const QString lower = state.toLower();
    if (lower.contains(QStringLiteral("not")) || lower.contains(QStringLiteral("slow")) || lower.contains(QStringLiteral("warning")) || lower.contains(QStringLiteral("unknown"))) {
        return M3Ui::themeColor(M3Ui::ThemeColorRole::Negative).name();
    }
    if (lower.contains(QStringLiteral("synced")) || lower.contains(QStringLiteral("locked")) || lower.contains(QStringLiteral("ok")) || lower.contains(QStringLiteral("none"))) {
        return M3Ui::themeColor(M3Ui::ThemeColorRole::Positive).name();
    }
    return M3Ui::themeColor(M3Ui::ThemeColorRole::MutedText).name();
}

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
QString friendlyAudioName(const QString &backendName)
{
    if (backendName.trimmed().isEmpty()) {
        return "Unknown audio device";
    }

    if (backendName == "default") {
        return "Default";
    }

    QString name = backendName;

    name.replace("alsa_input.", "Input: ");
    name.replace("alsa_output.", "Output: ");
    name.replace("pci-0000_00_1f.3-platform-", "");
    name.replace("platform-", "");
    name.replace("__", " ");
    name.replace("_", " ");
    name.replace(".", " ");
    name.replace("source", "");
    name.replace("sink", "");
    name.replace("hw ", "hw:");

    name = name.simplified();

    if (name.length() > 72) {
        name = name.left(69) + "...";
    }

    return name;
}



/**
 * @brief Minimal parsed WAV stream metadata.
 */
using WavStreamFormat = M3Audio::WavFileFormat;

/**
 * @brief User-facing WEFAX station/preset entry.
 */
struct FaxLinePreset
{
    QString key;
    QString label;
    int lpm = 120;
    int lines = 3000;
    int blackHz = 1500;
    int whiteHz = 2300;
    QString details;
};

QList<FaxLinePreset> weatherFaxLinePresets()
{
    return {
        {
            "CUSTOM",
            "Custom / manual",
            120,
            3000,
            1500,
            2300,
            "Manual station. Set LPM, tone range and RX frequency by hand."
        },
        {
            "DWD_PINNEBERG",
            "Hamburg / Pinneberg - DDH3 DDK3 DDK6",
            120,
            3000,
            1500,
            2300,
            "Germany DWD Pinneberg. Example RF kHz: 3855.0, 7880.0, 13882.5. North Atlantic and Europe weather charts."
        },
        {
            "UK_NORTHWOOD_GYA",
            "Northwood UK - GYA",
            120,
            3000,
            1500,
            2300,
            "UK Northwood. Example RF kHz: 2618.5, 4610.0, 8040.0, 11086.5. Atlantic, British Isles and northern Mediterranean."
        },
        {
            "NOAA_BOSTON_NMF",
            "NOAA / USCG Boston - NMF",
            120,
            3000,
            1500,
            2300,
            "NOAA/USCG Boston. Example RF kHz: 4235.0, 6340.5, 9110.0, 12750.0. Good night-time transatlantic target."
        },
        {
            "NOAA_POINT_REYES_NMC",
            "NOAA / USCG Point Reyes - NMC",
            120,
            3000,
            1500,
            2300,
            "NOAA/USCG Point Reyes. Example RF kHz: 4346.0, 8682.0, 12786.0, 17151.2, 22527.0."
        },
        {
            "JAPAN_JMH",
            "Tokyo Japan - JMH",
            120,
            3000,
            1500,
            2300,
            "Tokyo/JMH. Example RF kHz: 3622.5, 7795.0, 13988.5, 18220.0."
        },
        {
            "AUSTRALIA_VMC",
            "Australia Melbourne - VMC",
            120,
            3000,
            1500,
            2300,
            "Australia VMC. Example RF kHz: 5100.0, 11030.0, 13920.0."
        },
        {
            "AUSTRALIA_VMW",
            "Australia Charleville - VMW",
            120,
            3000,
            1500,
            2300,
            "Australia VMW. Example RF kHz: 5755.0, 7535.0."
        },
        {
            "GENERIC_120LPM",
            "Generic HF WEFAX 120 LPM / IOC 576",
            120,
            3000,
            1500,
            2300,
            "Generic HF radiofax. Decode until end/control tone or end-of-signal timeout."
        },
        {
            "GENERIC_60LPM",
            "Generic slow 60 LPM",
            60,
            3000,
            1500,
            2300,
            "Slow line-rate test preset."
        },
        {
            "GENERIC_240LPM",
            "Generic fast 240 LPM",
            240,
            3000,
            1500,
            2300,
            "Fast line-rate test preset."
        }
    };
}

FaxLinePreset presetByKey(const QString &key)
{
    for (const FaxLinePreset &preset : weatherFaxLinePresets()) {
        if (preset.key == key) {
            return preset;
        }
    }

    return weatherFaxLinePresets().first();
}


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

// The number of a standard message as WSJT-X/JTDX show it: Tx1 locator, Tx2 report, Tx3 R-report, Tx4 RR73, Tx5 73,
// Tx6 CQ (m³'s message index 0 is the CQ).
int ftTxNumber(int messageIndex)
{
    return messageIndex == 0 ? 6 : messageIndex;
}

struct Ft8DecodeDisplayInfo
{
    QString callsign;
    QString locator;
    QString country;
    QString countryDxcc;
    QString countryTooltip;
};

bool ft8GridIsDisplaySafe(const ParsedFt8Message &parsed)
{
    const QString grid = parsed.grid.trimmed().left(4).toUpper();
    if (!FtDecodedText::isGrid(grid) || FtDecodedText::isAckLikeGridTrap(grid)) {
        return false;
    }
    if (parsed.final73 || parsed.rr73 || parsed.rrr || !parsed.report.isEmpty() || parsed.contestAck || parsed.contestExchangeLike) {
        return false;
    }
    return true;
}


Ft8DecodeDisplayInfo makeFt8DecodeDisplayInfo(const ParsedFt8Message &parsed,
                                              const QString &myCall,
                                              const QString &knownLocator)
{
    Ft8DecodeDisplayInfo info;
    info.callsign = ft8PrimaryCallsignForDisplay(parsed, myCall);

    if (ft8GridIsDisplaySafe(parsed)) {
        info.locator = parsed.grid.trimmed().left(4).toUpper();
    } else {
        const QString loc = knownLocator.trimmed().left(4).toUpper();
        if (FtDecodedText::isGrid(loc) && !FtDecodedText::isAckLikeGridTrap(loc)) {
            info.locator = loc;
        }
    }

    if (!info.callsign.isEmpty()) {
        const CtyCountryFile::LookupResult cty = CtyCountryFile::instance().lookupCallsign(info.callsign);
        if (cty.valid) {
            info.country = cty.entity.name;
            info.countryDxcc = cty.entity.dxcc;
            info.countryTooltip = QStringLiteral("DXCC %1 (%6), %2, prefix %3, CQ %4, ITU %5")
                                      .arg(cty.entity.dxcc,
                                           cty.entity.continent,
                                           cty.matchedToken,
                                           QString::number(cty.entity.cqZone),
                                           QString::number(cty.entity.ituZone),
                                           cty.entity.primaryPrefix);
        }
    }

    return info;
}


} // namespace

// Compact UTC period bars, using the scheduler FT8/FT4 slot state.
class Ft8SlotClockWidget : public QWidget
{
public:
    explicit Ft8SlotClockWidget(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setMinimumSize(150, 48);
        setMaximumHeight(48);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    QSize sizeHint() const override
    {
        return QSize(190, 48);
    }

    void setSlotState(double cycleSeconds,
                      bool firstPeriodNow,
                      bool txWindow,
                      double slotLengthSeconds = 15.0,
                      double cycleLengthSeconds = 30.0,
                      const QString &modeLabel = QStringLiteral("FT8"),
                      bool periodChoice = true)
    {
        // periodChoice false (JS8, WSPR): no first/second TX period, so one
        // bar for the running period, coloured TX while transmitting.
        m_periodChoice = periodChoice;
        m_slotLengthSeconds = qMax(0.25, slotLengthSeconds);
        m_cycleLengthSeconds = qMax(m_slotLengthSeconds * 2.0, cycleLengthSeconds);
        double normalized = std::fmod(cycleSeconds, m_cycleLengthSeconds);
        if (normalized < 0.0) {
            normalized += m_cycleLengthSeconds;
        }
        m_cycleSeconds = normalized;
        m_firstPeriodNow = firstPeriodNow;
        m_txWindow = txWindow;
        m_modeLabel = modeLabel.trimmed().isEmpty() ? QStringLiteral("FT") : modeLabel.trimmed().toUpper();
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const double progress = qBound(0.0,
            std::fmod(m_cycleSeconds, m_slotLengthSeconds) / m_slotLengthSeconds, 1.0);
        QFont labelFont = font(); labelFont.setBold(true); painter.setFont(labelFont);
        if (!m_periodChoice) {
            const QRectF bar(2, 2 + (height() - 4.0) / 4.0, width() - 4, (height() - 4.0) / 2.0);
            const QColor colour = m_txWindow ? QColor(194, 66, 66) : QColor(32, 150, 85);
            painter.setPen(QPen(colour, 2));
            painter.setBrush(palette().color(QPalette::Base));
            painter.drawRoundedRect(bar, 3, 3);
            if (progress > 0.0)
                painter.fillRect(QRectF(bar.left()+1, bar.top()+1, (bar.width()-2)*progress, bar.height()-2), colour);
            painter.setPen(palette().color(QPalette::Text));
            painter.drawText(bar.adjusted(6,0,-4,0), Qt::AlignVCenter | Qt::AlignLeft,
                QStringLiteral("%1  %2 / %3 s").arg(m_txWindow ? QStringLiteral("TX") : QStringLiteral("RX"))
                    .arg(m_slotLengthSeconds * progress, 0, 'f', m_slotLengthSeconds >= 60.0 ? 0 : 1)
                    .arg(m_slotLengthSeconds, 0, 'f', 0));
            return;
        }
        const int active = m_firstPeriodNow ? 0 : 1;
        const qreal rowHeight = (height() - 8.0) / 2.0;
        for (int row = 0; row < 2; ++row) {
            const QRectF bar(2, 2 + row * (rowHeight + 4), width() - 4, rowHeight);
            const bool txPeriod = row == (m_txWindow ? active : 1-active);
            const QColor colour = txPeriod ? QColor(194, 66, 66) : QColor(32, 150, 85);
            painter.setPen(QPen(colour, row == active ? 2 : 1));
            painter.setBrush(palette().color(QPalette::Base));
            painter.drawRoundedRect(bar, 3, 3);
            if (row == active && progress > 0.0)
                painter.fillRect(QRectF(bar.left()+1, bar.top()+1,
                    (bar.width()-2)*progress, bar.height()-2), colour);
            painter.setPen(palette().color(QPalette::Text));
            const QString label = (row == 0 ? QStringLiteral("I") : QStringLiteral("II"))
                + (row == active ? QStringLiteral("  >  %1  %2 s")
                    .arg(m_txWindow ? QStringLiteral("TX") : QStringLiteral("RX"))
                    .arg(m_slotLengthSeconds * progress, 0, 'f', 1) : QString());
            painter.drawText(bar.adjusted(6,0,-4,0), Qt::AlignVCenter | Qt::AlignLeft, label);
        }
    }

private:
    double m_cycleSeconds = 0.0;
    double m_slotLengthSeconds = 15.0;
    double m_cycleLengthSeconds = 30.0;
    bool m_firstPeriodNow = true;
    bool m_txWindow = false;
    bool m_periodChoice = true;
    QString m_modeLabel = QStringLiteral("FT8");
};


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









void MainWindow::setupFt8Page()
{
    if (m_mainDisplayStack == nullptr || ui->stkModeSettings == nullptr) {
        return;
    }

    m_ft8DisplayPage = new QWidget(m_mainDisplayStack);
    QVBoxLayout *mainLayout = new QVBoxLayout(m_ft8DisplayPage);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(8);

    QSplitter *splitter = new QSplitter(Qt::Horizontal, m_ft8DisplayPage);

    QGroupBox *rxGroup = new QGroupBox(uiText("received_decodes", "Received decodes"), splitter);
    QVBoxLayout *rxLayout = new QVBoxLayout(rxGroup);
    rxLayout->setContentsMargins(8, 8, 8, 8);

    QHBoxLayout *rxToolsLayout = new QHBoxLayout();
    rxToolsLayout->setContentsMargins(0, 0, 0, 0);
    rxToolsLayout->setSpacing(8);
    m_btnFt8ClearRx = new QPushButton(uiText("ft_clear_decodes", "Clear decodes"), rxGroup);
    m_chkFt8AutoScroll = new QCheckBox(uiText("ft_auto_scroll", "Auto-scroll"), rxGroup);
    m_chkFt8AutoScroll->setChecked(true);
    m_btnFt8ClearRx->setToolTip(uiText("ft_clear_decodes_tooltip", "Clears the visible FT4/FT8 decode list and transient waterfall CQ/reply callouts."));
    m_chkFt8AutoScroll->setToolTip(uiText("ft_auto_scroll_tooltip", "Keep the decode table scrolled to the newest line while receiving."));
    rxToolsLayout->addWidget(m_btnFt8ClearRx);
    rxToolsLayout->addWidget(m_chkFt8AutoScroll);
    // Decode filters (as in JTDX): only CQ calls and QSO ends (RR73/73), and
    // stations already worked - all of them, or only those worked within the
    // last N days. Lines to me and my own TX lines always stay visible.
    m_btnFt8DecodeFilter = new QToolButton(rxGroup);
    m_btnFt8DecodeFilter->setObjectName(QStringLiteral("btnFt8DecodeFilter"));
    m_btnFt8DecodeFilter->setPopupMode(QToolButton::InstantPopup);
    m_btnFt8DecodeFilter->setToolButtonStyle(Qt::ToolButtonTextOnly);
    m_btnFt8DecodeFilter->setToolTip(uiText("ft_filter_tooltip", "Filters for the decode list. Lines to your call and your own transmissions always stay visible."));
    QMenu *filterMenu = new QMenu(m_btnFt8DecodeFilter);
    m_actFt8FilterCqEnd = filterMenu->addAction(uiText("ft_filter_cq_end", "Only CQ/RR73/73"));
    m_actFt8FilterCqEnd->setCheckable(true);
    m_actFt8FilterCqEnd->setChecked(m_settings.ftDecodeFilterCqEnd);
    m_actFt8FilterCqEnd->setToolTip(uiText("ft_filter_cq_end_tooltip", "Shows only decodes that call CQ or end a QSO with RR73 or 73. Lines to your call and your own transmissions stay visible."));
    m_actFt8FilterWorked = filterMenu->addAction(uiText("ft_filter_worked", "Hide worked stations"));
    m_actFt8FilterWorked->setCheckable(true);
    m_actFt8FilterWorked->setChecked(m_settings.ftDecodeFilterWorked);
    m_actFt8FilterWorked->setToolTip(uiText("ft_filter_worked_tooltip", "Hides stations that are already in the logbook (any band and mode). Auto QSO does not call them either."));
    {
        QWidget *daysRow = new QWidget(filterMenu);
        QHBoxLayout *daysLayout = new QHBoxLayout(daysRow);
        daysLayout->setContentsMargins(24, 2, 8, 4);
        daysLayout->setSpacing(6);
        QLabel *daysLabel = new QLabel(uiText("ft_filter_worked_days", "Last QSO within"), daysRow);
        m_spinFt8FilterWorkedDays = new QSpinBox(daysRow);
        m_spinFt8FilterWorkedDays->setObjectName(QStringLiteral("spinFt8FilterWorkedDays"));
        m_spinFt8FilterWorkedDays->setRange(0, 3650);
        m_spinFt8FilterWorkedDays->setSuffix(QStringLiteral(" ") + uiText("ft_filter_days_suffix", "days"));
        m_spinFt8FilterWorkedDays->setSpecialValueText(uiText("ft_filter_worked_all", "all worked"));
        m_spinFt8FilterWorkedDays->setValue(qBound(0, m_settings.ftDecodeFilterWorkedDays, 3650));
        const QString daysTip = uiText("ft_filter_worked_days_tooltip", "Hide a worked station only if its last QSO is at most this many days ago; older contacts are shown again. 0 hides every worked station.");
        daysLabel->setToolTip(daysTip);
        m_spinFt8FilterWorkedDays->setToolTip(daysTip);
        daysLayout->addWidget(daysLabel);
        daysLayout->addWidget(m_spinFt8FilterWorkedDays, 1);
        QWidgetAction *daysAction = new QWidgetAction(filterMenu);
        daysAction->setDefaultWidget(daysRow);
        filterMenu->addAction(daysAction);
    }
    // Menu bar "Filter": the block list (countries/continents) for every automatic mode,
    // and the switches that say how the views and the automation use it.
    m_menuFilter = new QMenu(uiText("ft_filter", "Filter"), this);
    m_menuFilter->setToolTipsVisible(true);
    // JTDX-style country filter: DXCC primary prefixes (cty.dat).
    m_actFt8FilterCountries = m_menuFilter->addAction(uiText("filter_block_countries", "Block countries"));
    m_actFt8FilterCountries->setCheckable(true);
    m_actFt8FilterCountries->setChecked(m_settings.ftDecodeFilterCountries);
    m_actFt8FilterCountries->setToolTip(uiText("filter_block_countries_tooltip", "Stations from the DXCC countries listed below are never answered or called automatically (FT8/FT4 Auto QSO, JS8 auto reply). Stations on the watch list stay allowed."));
    {
        QWidget *countriesRow = new QWidget(filterMenu);
        QHBoxLayout *countriesLayout = new QHBoxLayout(countriesRow);
        countriesLayout->setContentsMargins(24, 2, 8, 4);
        countriesLayout->setSpacing(6);
        m_editFt8FilterCountries = new QLineEdit(countriesRow);
        m_editFt8FilterCountries->setObjectName(QStringLiteral("editFt8FilterCountries"));
        m_editFt8FilterCountries->setMinimumWidth(220);
        m_editFt8FilterCountries->setValidator(new QRegularExpressionValidator(
            QRegularExpression(QStringLiteral("[A-Za-z0-9,/* ]*")), m_editFt8FilterCountries));
        m_editFt8FilterCountries->setText(FtDecodeFilter::countryPrefixList(m_settings.ftDecodeFilterCountryList).join(QLatin1Char(',')));
        m_editFt8FilterCountries->setToolTip(uiText("ft_filter_country_list_tooltip", "Comma separated DXCC prefixes as in cty.dat, e.g. UA,UA9,JA or DL,F,I. The prefix of a station is shown in the tooltip of the Country column."));
        countriesLayout->addWidget(m_editFt8FilterCountries, 1);
        QWidgetAction *countriesAction = new QWidgetAction(filterMenu);
        // What each entry hides (and which entries match no DXCC entity).
        QWidget *resolvedRow = new QWidget(filterMenu);
        QHBoxLayout *resolvedLayout = new QHBoxLayout(resolvedRow);
        resolvedLayout->setContentsMargins(24, 0, 8, 4);
        m_lblFt8FilterCountriesResolved = new QLabel(resolvedRow);
        m_lblFt8FilterCountriesResolved->setWordWrap(true);
        m_lblFt8FilterCountriesResolved->setMaximumWidth(360);
        resolvedLayout->addWidget(m_lblFt8FilterCountriesResolved, 1);
        QWidgetAction *resolvedAction = new QWidgetAction(filterMenu);
        resolvedAction->setDefaultWidget(resolvedRow);
        const auto showResolved = [this](const QString &text) {
            QStringList unknown;
            m_lblFt8FilterCountriesResolved->setText(describeCountryFilter(text, &unknown));
            M3Ui::setSemanticRole(m_lblFt8FilterCountriesResolved, unknown.isEmpty() ? QStringLiteral("muted") : QStringLiteral("negative"));
        };
        showResolved(m_editFt8FilterCountries->text());
        connect(m_editFt8FilterCountries, &QLineEdit::textChanged, this, showResolved);
        countriesAction->setDefaultWidget(countriesRow);
        m_menuFilter->addAction(countriesAction);
        m_menuFilter->addAction(resolvedAction);
        connect(m_editFt8FilterCountries, &QLineEdit::textEdited, this, [this](const QString &text) {
            const int pos = m_editFt8FilterCountries->cursorPosition();
            m_editFt8FilterCountries->setText(text.toUpper());
            m_editFt8FilterCountries->setCursorPosition(pos);
        });
    }
    // JTDX "Hide messages from continents".
    m_menuFt8FilterContinents = m_menuFilter->addMenu(uiText("filter_block_continents", "Block continents"));
    m_menuFt8FilterContinents->setToolTipsVisible(true);
    m_menuFt8FilterContinents->setToolTip(uiText("filter_block_continents_tooltip", "Stations from the ticked continents (cty.dat) are never answered or called automatically. Stations on the watch list stay allowed."));
    {
        const QStringList hiddenContinents = FtDecodeFilter::continentList(m_settings.ftDecodeFilterContinentList);
        const QStringList continentNames = {
            uiText("continent_af", "Africa"), uiText("continent_an", "Antarctica"), uiText("continent_as", "Asia"),
            uiText("continent_eu", "Europe"), uiText("continent_na", "North America"),
            uiText("continent_oc", "Oceania"), uiText("continent_sa", "South America")};
        const QStringList &codes = FtDecodeFilter::continentCodes();
        for (int i = 0; i < codes.size(); ++i) {
            QAction *action = m_menuFt8FilterContinents->addAction(
                QStringLiteral("%1  %2").arg(codes.at(i), continentNames.value(i)));
            action->setCheckable(true);
            action->setData(codes.at(i));
            action->setChecked(hiddenContinents.contains(codes.at(i)));
            m_actFt8FilterContinents << action;
        }
    }
    m_menuFilter->addSeparator();
    m_actFilterHideBlocked = m_menuFilter->addAction(uiText("filter_hide_blocked", "Hide blocked countries and continents in the views"));
    m_actFilterHideBlocked->setCheckable(true);
    m_actFilterHideBlocked->setChecked(m_settings.ftDecodeFilterHideBlocked);
    m_actFilterHideBlocked->setToolTip(uiText("filter_hide_blocked_tooltip", "Decode lists (FT8/FT4, RTTY skimmer) do not show stations from blocked countries and continents. Off: they are shown, but still not answered automatically."));
    m_actFilterKeepMine = m_menuFilter->addAction(uiText("filter_keep_mine", "Always show messages to me"));
    m_actFilterKeepMine->setCheckable(true);
    m_actFilterKeepMine->setChecked(m_settings.ftDecodeFilterKeepMine);
    m_actFilterKeepMine->setToolTip(uiText("filter_keep_mine_tooltip", "Messages addressed to your station (also to a special call shown as <CALL>) stay visible whatever the filters hide. Off: they are filtered like all others."));
    m_actFilterAnswerCalls = m_menuFilter->addAction(uiText("filter_answer_calls", "Answer calls without own CQ"));
    m_actFilterAnswerCalls->setCheckable(true);
    m_actFilterAnswerCalls->setChecked(m_settings.ftAnswerUnsolicited);
    m_actFilterAnswerCalls->setToolTip(uiText("filter_answer_calls_tooltip", "Auto mode answers a station that calls you although you are in standby (no CQ, no QSO). Off: such calls are only shown; answer them yourself (double-click). The station you just worked is always answered (repeated report)."));
    {
        QAction *insertBefore = m_actionAppSettings != nullptr ? m_actionAppSettings : (ui->menuHelp != nullptr ? ui->menuHelp->menuAction() : nullptr);
        if (insertBefore != nullptr && ui->menubar->actions().contains(insertBefore)) ui->menubar->insertMenu(insertBefore, m_menuFilter);
        else ui->menubar->addMenu(m_menuFilter);
    }
    filterMenu->addSeparator();
    filterMenu->addAction(uiText("filter_open_block_menu", "Blocked countries and continents …"), this, [this]() {
        if (m_menuFilter != nullptr) m_menuFilter->popup(QCursor::pos());
    });
    filterMenu->setToolTipsVisible(true);
    m_btnFt8DecodeFilter->setMenu(filterMenu);
    const auto filterChanged = [this]() {
        m_settings.ftDecodeFilterCqEnd = m_actFt8FilterCqEnd->isChecked();
        m_settings.ftDecodeFilterWorked = m_actFt8FilterWorked->isChecked();
        m_settings.ftDecodeFilterHideBlocked = m_actFilterHideBlocked->isChecked();
        m_settings.ftDecodeFilterKeepMine = m_actFilterKeepMine->isChecked();
        m_settings.ftAnswerUnsolicited = m_actFilterAnswerCalls->isChecked();
        m_settings.ftDecodeFilterWorkedDays = m_spinFt8FilterWorkedDays->value();
        m_settings.ftDecodeFilterCountryList =
            FtDecodeFilter::countryPrefixList(m_editFt8FilterCountries->text()).join(QLatin1Char(','));
        // Typing a list switches the filter on, emptying it switches it off (JTDX).
        if (sender() == m_editFt8FilterCountries) {
            const QSignalBlocker block(m_actFt8FilterCountries);
            m_actFt8FilterCountries->setChecked(!m_settings.ftDecodeFilterCountryList.isEmpty());
        }
        m_settings.ftDecodeFilterCountries = m_actFt8FilterCountries->isChecked() &&
                                             !m_settings.ftDecodeFilterCountryList.isEmpty();
        QStringList hiddenContinents;
        for (const QAction *action : std::as_const(m_actFt8FilterContinents)) {
            if (action->isChecked()) hiddenContinents << action->data().toString();
        }
        m_settings.ftDecodeFilterContinentList = hiddenContinents.join(QLatin1Char(','));
        updateFt8DecodeFilterButton();
        applyFt8DecodeFilter();
        renderRttyBrowser();
        m_settings.save();
    };
    connect(m_actFt8FilterCqEnd, &QAction::toggled, this, filterChanged);
    connect(m_actFilterHideBlocked, &QAction::toggled, this, filterChanged);
    connect(m_actFilterKeepMine, &QAction::toggled, this, filterChanged);
    connect(m_actFilterAnswerCalls, &QAction::toggled, this, filterChanged);
    connect(m_actFt8FilterWorked, &QAction::toggled, this, filterChanged);
    connect(m_spinFt8FilterWorkedDays, QOverload<int>::of(&QSpinBox::valueChanged), this, filterChanged);
    connect(m_actFt8FilterCountries, &QAction::toggled, this, filterChanged);
    connect(m_editFt8FilterCountries, &QLineEdit::editingFinished, this, filterChanged);
    for (QAction *action : std::as_const(m_actFt8FilterContinents)) {
        connect(action, &QAction::toggled, this, filterChanged);
    }
    updateFt8DecodeFilterButton();
    rxToolsLayout->addWidget(m_btnFt8DecodeFilter);
    rxToolsLayout->addStretch(1);
    rxLayout->addLayout(rxToolsLayout);

    m_tableFt8Rx = new QTableWidget(0, 9, rxGroup);
    m_tableFt8Rx->viewport()->installEventFilter(this);   // Ctrl + right click: add the station to the queue
    m_tableFt8Rx->setHorizontalHeaderLabels(QStringList()
        << "UTC" << uiText("db", "dB") << uiText("dt", "DT") << QStringLiteral("Hz")
        << uiText("message", "Message") << uiText("callsign", "Call")
        << uiText("locator", "Locator") << uiText("bearing", "Bearing")
        << uiText("country", "Country"));
    m_tableFt8Rx->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableFt8Rx->setSelectionMode(QAbstractItemView::ExtendedSelection);
    M3Ui::installDecodeTableCopy(m_tableFt8Rx);
    m_tableFt8Rx->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableFt8Rx->verticalHeader()->setVisible(false);
    m_tableFt8Rx->horizontalHeader()->setStretchLastSection(true);
    m_tableFt8Rx->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_tableFt8Rx->setColumnWidth(0, 58);  // UTC HHMMSS
    m_tableFt8Rx->setColumnWidth(1, 42);  // dB
    m_tableFt8Rx->setColumnWidth(2, 42);  // DT
    m_tableFt8Rx->setColumnWidth(3, 58);  // Hz
    m_tableFt8Rx->setColumnWidth(4, 260); // Message
    m_tableFt8Rx->setColumnWidth(5, 90);  // Call
    m_tableFt8Rx->setColumnWidth(6, 72);  // Locator
    m_tableFt8Rx->setColumnWidth(7, 66);  // Bearing
    m_tableFt8Rx->setColumnWidth(8, 130); // Country
    m_tableFt8Rx->setAlternatingRowColors(true);
    m_tableFt8Rx->setItemDelegate(new FtDecodeRowDelegate(m_tableFt8Rx));
    applyDecodeTableVisualSettings(m_tableFt8Rx);
    rxLayout->addWidget(m_tableFt8Rx);

    QGroupBox *qsoActivityGroup = new QGroupBox(uiText("ft_qso_activity", "QSO activity / RX frequency"), splitter);
    QVBoxLayout *qsoActivityLayout = new QVBoxLayout(qsoActivityGroup);
    qsoActivityLayout->setContentsMargins(8, 8, 8, 8);
    auto *openLogbook = new QPushButton(uiText("ft_open_logbook", "Open logbook"), qsoActivityGroup);
    openLogbook->setObjectName(QStringLiteral("ftOpenLogbook"));
    connect(openLogbook, &QPushButton::clicked, this, &MainWindow::showLogbookDialog);
    qsoActivityLayout->addWidget(openLogbook, 0, Qt::AlignRight);
    m_tableFt8QsoHistory = new QTableWidget(0, 6, qsoActivityGroup);
    m_tableFt8QsoHistory->setHorizontalHeaderLabels(QStringList()
        << "UTC" << uiText("direction", "Dir") << uiText("db_tag", "dB/Tag")
        << uiText("dt", "DT") << QStringLiteral("Hz") << uiText("message", "Message"));
    m_tableFt8QsoHistory->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableFt8QsoHistory->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableFt8QsoHistory->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableFt8QsoHistory->verticalHeader()->setVisible(false);
    m_tableFt8QsoHistory->horizontalHeader()->setStretchLastSection(true);
    m_tableFt8QsoHistory->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_tableFt8QsoHistory->setColumnWidth(0, 58); // UTC HHMMSS
    m_tableFt8QsoHistory->setColumnWidth(1, 34); // Dir
    m_tableFt8QsoHistory->setColumnWidth(2, 54); // dB/Tag
    m_tableFt8QsoHistory->setColumnWidth(3, 42); // DT
    m_tableFt8QsoHistory->setColumnWidth(4, 58); // Hz
    m_tableFt8QsoHistory->setAlternatingRowColors(false);
    applyDecodeTableVisualSettings(m_tableFt8QsoHistory);
    qsoActivityLayout->addWidget(m_tableFt8QsoHistory);

    splitter->addWidget(rxGroup);
    splitter->addWidget(qsoActivityGroup);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    mainLayout->addWidget(splitter, 1);

    QGroupBox *qsoGroup = new QGroupBox(m_ft8DisplayPage);
    QGridLayout *qsoGrid = new QGridLayout(qsoGroup);
    qsoGrid->setContentsMargins(8, 8, 8, 8);
    qsoGrid->setHorizontalSpacing(8);
    qsoGrid->setVerticalSpacing(6);

    // Station identity is not part of the FT activity page.  My Call and My
    // Locator live only in Settings -> User/QTH; TX is blocked until those
    // station settings are explicitly configured.
    m_editFt8MyCall = nullptr;
    m_editFt8MyGrid = nullptr;

    m_editFt8DxCall = new QLineEdit(qsoGroup);
    m_editFt8DxGrid = new QLineEdit(qsoGroup);

    m_cmbFt8Band = new QComboBox(qsoGroup);
    m_cmbFt8Band->addItems(QStringList() << "160m" << "80m" << "60m" << "40m" << "30m"
                                         << "20m" << "17m" << "15m" << "12m" << "10m"
                                         << "6m" << "2m" << "70cm" << "23cm");
    m_cmbFt8Band->setToolTip(uiText("ft_band_tooltip", "Select a band to QSY the CAT-connected rig to the standard FT4/FT8 frequency. Off-slot operation is allowed and shown in red."));
    m_lblFt8BandStatus = new QLabel(qsoGroup);
    m_lblFt8BandStatus->setWordWrap(true);
    m_lblFt8BandStatus->setStyleSheet(QStringLiteral("font-weight: 500;"));

    m_editFt8DxCall->setPlaceholderText(uiText("dx_callsign", "DX callsign"));
    m_editFt8DxGrid->setPlaceholderText(uiText("dx_grid", "DX grid"));

    m_cmbFt8Band->setMinimumContentsLength(8);
    m_cmbFt8Band->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_cmbFt8Band->setMinimumWidth(150);

    {
        // Band, stored FT frequencies, free entry and the band status live in
        // the Frequency area above the side tabs (with the CAT readout).
        QWidget *page = frequencyTabPage(QStringLiteral("FT"));
        auto *pane = new QWidget(page);
        auto *grid = new QGridLayout(pane);
        grid->setContentsMargins(0, 0, 0, 0);
        grid->setVerticalSpacing(4);
        m_cmbFt8Band->setParent(pane);
        m_lblFt8BandStatus->setParent(pane);
        grid->addWidget(new QLabel(uiText("band", "Band"), pane), 0, 0);
        grid->addWidget(m_cmbFt8Band, 0, 1);
        int frow = addFrequencyPickerRows(grid, 1, pane,
            [this]() {
                const QString mode = ui != nullptr && ui->cmbMode != nullptr ? M3StandardFrequencies::listModeForName(ui->cmbMode->currentText()) : QString();
                return mode == QStringLiteral("FT4") ? mode : QStringLiteral("FT8");
            },
            [this]() { return m_cmbFt8Band != nullptr ? m_cmbFt8Band->currentText() : QString(); });
        grid->addWidget(m_lblFt8BandStatus, frow, 0, 1, 2);
        grid->setColumnStretch(1, 1);
        static_cast<QVBoxLayout *>(page->layout())->insertWidget(0, pane);
        connect(m_cmbFt8Band, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() { refreshFrequencyPickers(); });
    }
    qsoGrid->addWidget(new QLabel(uiText("dx_call", "DX Call"), qsoGroup), 0, 0);
    qsoGrid->addWidget(m_editFt8DxCall, 0, 1);
    qsoGrid->addWidget(new QLabel(uiText("dx_grid", "DX Grid"), qsoGroup), 1, 0);
    qsoGrid->addWidget(m_editFt8DxGrid, 1, 1);
    m_btnFt8GenerateStd = new QPushButton(uiText("ft_reset_messages", "Reset Tx1–Tx6"), qsoGroup);
    m_btnFt8GenerateStd->setToolTip(uiText("ft_reset_messages_help", "Rebuild the six standard messages using your callsign, locator, CQ target and current QSO. Replaces manual message edits; does not start transmission."));
    qsoGrid->addWidget(m_btnFt8GenerateStd, 2, 0, 1, 2);
    qsoGrid->setColumnStretch(1, 1);

    // The FT QSO fields belong in the right-side Mode tab, not in the central
    // activity area.  They are added to settingsLayout below, replacing the old
    // oversized clock block.

    QGroupBox *controlGroup = new QGroupBox(m_ft8DisplayPage);
    QGridLayout *controlGrid = new QGridLayout(controlGroup);
    controlGrid->setContentsMargins(8, 8, 8, 8);
    controlGrid->setHorizontalSpacing(8);
    controlGrid->setVerticalSpacing(6);

    m_radioFt8TxFirst = new QRadioButton(uiText("ft_tx_first_short", "TX I"), controlGroup);
    m_radioFt8TxSecond = new QRadioButton(uiText("ft_tx_second_short", "TX II"), controlGroup);
    m_radioFt8TxFirst->setToolTip(uiText("tx_first_period", "TX first period"));
    m_radioFt8TxSecond->setToolTip(uiText("tx_second_period", "TX second period"));
    m_btnFt8Rx = new QPushButton(uiText("rx", "RX"), controlGroup);
    m_btnFt8Tx = new QPushButton(uiText("tx", "TX"), controlGroup);
    m_btnFt8Stop = new QPushButton(uiText("button.stop", "STOP"), controlGroup);
    m_btnFt8ClearDx = new QPushButton(uiText("ft_clear_dx", "Clear DX"), controlGroup);
    m_btnFt8ClearDx->setObjectName(QStringLiteral("ftClearDx"));
    m_btnFt8ClearDx->setToolTip(uiText("ft_clear_dx_tooltip", "Ends the current QSO (a running transmission for it stops), clears the DX call and grid, resets Tx1–Tx6 and then answers the next station waiting in the caller queue. Automation stays on; the cleared station is not answered automatically for 15 minutes."));
    m_chkFt8AutoSeq = new QCheckBox(uiText("ft8_auto_sequence", "Auto sequence"), controlGroup);
    // Auto-sequence is the normal FT4/FT8 operating model.  Keep the widget as
    // an internal compatibility setting, but do not expose it as an operator
    // toggle in the hot path.
    m_chkFt8CqRepeat = new QCheckBox(uiText("ft8_cq_retry", "CQ retry"), controlGroup);
    m_chkFt8CqRepeat->setToolTip(uiText("ft_cq_repeat_help","Starts a fresh CQ series. The count includes the first call. The no-response limit applies to QSO exchanges. The option turns off when the series finishes."));
    m_chkFt8AutoLog = new QCheckBox(uiText("ft8_auto_log", "Auto log completed QSOs"), controlGroup);
    m_chkFt8CallerQueue = new QCheckBox(uiText("ft8_queue_callers", "Queue stations calling me"), controlGroup);
    m_chkFt8CallerQueue->setToolTip(uiText("ft8_queue_callers_tooltip",
        "Keeps stations that call you directly while another FT QSO is active in a FIFO queue. MM still transmits only one QSO at a time and automatically serves the next caller after completion."));
    m_lblFt8SessionQueue = new QLabel(controlGroup);
    m_lblFt8SessionQueue->setAlignment(Qt::AlignCenter);
    m_lblFt8SessionQueue->setStyleSheet(QStringLiteral("QLabel { font-weight: 600; }"));
    M3Ui::setSemanticRole(m_lblFt8SessionQueue, QStringLiteral("muted"));
    m_lblFt8SessionQueue->setToolTip(uiText("ft8_session_stats_tooltip",
        "Counts completed FT4/FT8 QSOs since MultiModeModem was started and shows callers waiting in the passive FIFO."));
    m_chkFt8FullAutoQso = new QCheckBox(uiText("ft8_auto_qso", "Auto QSO"), controlGroup);
    m_chkFt8FullAutoQso->setToolTip(uiText("ft8_auto_qso_tooltip", "WSJT-Z-style gated automation. Decoded CQs are buffered and prioritized by new country, new grid square, new band, new mode, distance and SNR before answering."));
    // Shown as a real push button beside STOP (orange frame, orange when on); the
    // checkbox stays the model all Auto QSO logic reads.
    m_btnFt8AutoQso = new QPushButton(m_chkFt8FullAutoQso->text(), controlGroup);
    m_btnFt8AutoQso->setObjectName(QStringLiteral("ftAutoQsoButton"));
    m_btnFt8AutoQso->setCheckable(true);
    m_btnFt8AutoQso->setToolTip(m_chkFt8FullAutoQso->toolTip());
    m_btnFt8AutoQso->setStyleSheet(QStringLiteral(
        "QPushButton#ftAutoQsoButton { border: 2px solid #F28C00; border-radius: 4px; padding: 4px 10px; }"
        "QPushButton#ftAutoQsoButton:checked { background-color: #F28C00; color: #1A1A1A; font-weight: bold; }"
        "QPushButton#ftAutoQsoButton:disabled { border-color: palette(mid); color: palette(mid); }"));
    connect(m_btnFt8AutoQso, &QPushButton::toggled, this, [this](bool on) {
        if (m_chkFt8FullAutoQso != nullptr && m_chkFt8FullAutoQso->isChecked() != on) m_chkFt8FullAutoQso->setChecked(on);
    });
    connect(m_chkFt8FullAutoQso, &QCheckBox::toggled, this, [this](bool on) {
        if (m_btnFt8AutoQso == nullptr) return;
        const QSignalBlocker block(m_btnFt8AutoQso);
        m_btnFt8AutoQso->setChecked(on);
    });
    m_chkFt8HoldTxFreq = new QCheckBox(uiText("hold_tx_frequency", "Hold TX frequency"), controlGroup);
    m_chkFt8HoldTxFreq->setToolTip(uiText("hold_tx_frequency_tooltip", "Legacy shortcut: force the red TX marker to stay fixed. The TX strategy selector in the FT settings page is the primary control."));
    m_cmbFt8TxStrategy = new QComboBox(controlGroup);
    m_cmbFt8TxStrategy->addItem(uiText("ft_tx_strategy_auto_free", "TX auto-free slot"), QStringLiteral("auto_free"));
    m_cmbFt8TxStrategy->addItem(uiText("ft_tx_strategy_fixed", "TX fixed/manual marker"), QStringLiteral("fixed"));
    m_cmbFt8TxStrategy->addItem(uiText("ft_tx_strategy_follow_rx", "TX on correspondent frequency"), QStringLiteral("follow_rx"));
    m_cmbFt8TxStrategy->setToolTip(uiText("ft_tx_strategy_tooltip", "Controls the red FT TX marker. Auto-free chooses a clear audio slot with side guards; fixed uses the manual red marker; follow uses the selected/correspondent RX frequency."));
    m_spinFt8CqTimeoutMin = new QSpinBox(controlGroup);
    m_spinFt8CqTimeoutMin->setRange(1, 99);
    m_spinFt8CqTimeoutMin->setSuffix(QStringLiteral(" x"));
    m_spinFt8CqTimeoutMin->setToolTip(uiText("ft8_cq_series_count_tooltip", "Number of CQ transmissions per series (the first one included). After the last unanswered CQ, stage 2 starts a new series; stages 3 and 4 go back to answering."));

    m_spinFt8NoResponseLimit = new QSpinBox(controlGroup);
    m_spinFt8NoResponseLimit->setRange(1, 12);
    m_spinFt8NoResponseLimit->setSuffix(QStringLiteral(" x"));
    m_spinFt8NoResponseLimit->setToolTip(uiText("ft8_no_response_limit_tooltip", "Maximum number of unanswered transmissions for a started FT QSO, including the first call. If the DX does not reply, MM cancels the action and returns to RX standby."));

    // One toggle button instead of two radio buttons; the radios keep the
    // state for the sequencer and settings code and are not shown.
    m_btnFt8TxPeriod = new QPushButton(controlGroup);
    m_btnFt8TxPeriod->setObjectName(QStringLiteral("ftTxPeriodToggle"));
    m_radioFt8TxFirst->hide();
    m_radioFt8TxSecond->hide();
    connect(m_btnFt8TxPeriod, &QPushButton::clicked, this, [this]() {
        if (m_radioFt8TxSecond->isChecked()) m_radioFt8TxFirst->setChecked(true);
        else m_radioFt8TxSecond->setChecked(true);
    });
    connect(m_radioFt8TxFirst, &QRadioButton::toggled, this, [this](bool) { updateFt8TxPeriodButton(); });
    connect(m_radioFt8TxSecond, &QRadioButton::toggled, this, [this](bool) { updateFt8TxPeriodButton(); });
    updateFt8TxPeriodButton();
    // Period toggle as wide as RX/TX; the freed column holds Clear DX.
    controlGrid->addWidget(m_btnFt8TxPeriod, 0, 0);
    controlGrid->addWidget(m_btnFt8Rx, 0, 1);
    controlGrid->addWidget(m_btnFt8Tx, 0, 2);
    controlGrid->addWidget(m_btnFt8ClearDx, 0, 3);
    controlGrid->addWidget(m_btnFt8Stop, 0, 4);
    // Tune: the button beside the frequency display (all modes).
    m_chkFt8AutoSeq->setChecked(true);
    m_chkFt8AutoSeq->hide();
    // The CQ retry box is only the model of the CQ phase now (hidden); the stage selector drives it.
    m_chkFt8CqRepeat->hide();
    m_lblFt8CqTimeout = new QLabel(uiText("ft8_cq_series_count", "CQs per series"), controlGroup);
    m_lblFt8CqTimeout->setToolTip(m_spinFt8CqTimeoutMin->toolTip());
    // CQ series length, no-response limit, wait slots, caller queue and auto log live in the Automodes dialog
    // (buildAutomodesDialog() moves them there); hidden until then.
    for (QWidget *w : {static_cast<QWidget *>(m_lblFt8CqTimeout), static_cast<QWidget *>(m_spinFt8CqTimeoutMin)}) w->hide();
    m_lblFt8NoResponseLimit = new QLabel(uiText("ft8_no_response_limit", "No-response limit"), controlGroup);
    m_lblFt8NoResponseLimit->setToolTip(m_spinFt8NoResponseLimit->toolTip());
    // (moved to the Automodes dialog) no-response limit and auto log
    for (QWidget *w : {static_cast<QWidget *>(m_lblFt8NoResponseLimit), static_cast<QWidget *>(m_spinFt8NoResponseLimit),
                       static_cast<QWidget *>(m_chkFt8AutoLog)}) w->hide();
    controlGrid->addWidget(m_chkFt8HoldTxFreq, 2, 0);
    controlGrid->addWidget(m_cmbFt8TxStrategy, 2, 1, 1, 2);

    // Auto QSO sits directly below Auto log; the caller queue gets its own
    // row laid out like the CQ queue row (checkbox left, list button right).
    // Auto QSO as a button beside STOP (orange when on); same checkbox object underneath.
    m_btnFt8AutoQso->hide();   // replaced by the stage selector below
    m_chkFt8FullAutoQso->hide();
    m_cmbAutoStage = new QComboBox(controlGroup);
    m_cmbAutoStage->setObjectName(QStringLiteral("ftAutoStage"));
    m_cmbAutoStage->addItem(uiText("ft_auto_stage_0", "0 No automatic answers"), 0);
    m_cmbAutoStage->addItem(uiText("ft_auto_stage_1", "1 Respond (CQ/RR73/73)"), 1);
    m_cmbAutoStage->addItem(uiText("ft_auto_stage_2", "2 Call CQ"), 2);
    m_cmbAutoStage->addItem(uiText("ft_auto_stage_3", "3 CQ and respond alternately"), 3);
    m_cmbAutoStage->addItem(uiText("ft_auto_stage_4", "4 CQ if no target"), 4);
    m_cmbAutoStage->setToolTip(uiText("ft_auto_stage_tooltip", "What Auto mode does: 0 answers nothing and calls no CQ by itself (manual QSOs only); 1 answers only CQ, RR73 and 73 of other stations; 2 only calls CQ and works the stations that answer; 3 switches between answering and calling CQ after the set number of QSOs; 4 answers and calls CQ only when no target was there for the set number of slots. Applies when Auto mode is on. After STOP or a mode/band change select the stage again to continue."));
    m_cmbAutoStage->setStyleSheet(QStringLiteral(
        "QComboBox#ftAutoStage { border: 2px solid #F28C00; border-radius: 4px; padding: 3px 6px; }"
        "QComboBox#ftAutoStage:disabled { border-color: palette(mid); }"));
    controlGrid->addWidget(m_cmbAutoStage, 0, 5);
    // The list of stages is wider than the combo in the panel: make the pop-up as wide as its longest entry.
    m_cmbAutoStage->view()->setMinimumWidth(m_cmbAutoStage->view()->sizeHintForColumn(0) + 36);
    m_lblAutoStageStatus = new QLabel(controlGroup);
    m_lblAutoStageStatus->setWordWrap(true);
    M3Ui::setSemanticRole(m_lblAutoStageStatus, QStringLiteral("muted"));
    controlGrid->addWidget(m_lblAutoStageStatus, 1, 0, 1, 6);
    m_spinAutoAlternate = new QSpinBox(controlGroup);
    m_spinAutoAlternate->setRange(1, 20);
    m_spinAutoAlternate->setValue(qBound(1, m_settings.ftAutoAlternateCount, 20));
    m_spinAutoAlternate->setSuffix(QStringLiteral(" QSO"));
    m_spinAutoAlternate->setToolTip(uiText("ft_auto_alternate_tooltip", "Stage 3: number of completed QSOs after which Auto mode switches between answering and calling CQ."));
    m_spinAutoNoTarget = new QSpinBox(controlGroup);
    m_spinAutoNoTarget->setRange(1, 20);
    m_spinAutoNoTarget->setValue(qBound(1, m_settings.ftAutoNoTargetSlots, 20));
    m_spinAutoNoTarget->setSuffix(QStringLiteral(" Slots"));
    m_spinAutoNoTarget->setToolTip(uiText("ft_auto_no_target_tooltip", "Stages 3 and 4: number of slots without a station to answer after which Auto mode calls CQ."));
    m_spinAutoAlternate->hide();   // both live in the Automodes dialog
    m_spinAutoNoTarget->hide();
    {
        const int idx = m_cmbAutoStage->findData(qBound(0, m_settings.ftAutoStage, 4));
        m_cmbAutoStage->setCurrentIndex(idx >= 0 ? idx : 0);
    }
    configureAutoPlanner();
    connect(m_cmbAutoStage, QOverload<int>::of(&QComboBox::activated), this, [this](int) { rearmAutoStage(); });
    connect(m_spinAutoAlternate, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int v) {
        m_settings.ftAutoAlternateCount = v;
        m_settings.save();
        configureAutoPlanner();
        applyAutoPhase();
    });
    connect(m_spinAutoNoTarget, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int v) {
        m_settings.ftAutoNoTargetSlots = v;
        m_settings.save();
        configureAutoPlanner();
        applyAutoPhase();
    });
    m_btnFt8CallerList=new QPushButton(controlGroup);
    m_btnFt8CallerList->setObjectName(QStringLiteral("ftCallerQueueOpen"));
    m_spinFt8CqResumeWait = new QSpinBox(controlGroup);
    m_spinFt8CqResumeWait->setRange(0, 10);
    m_spinFt8CqResumeWait->setValue(qBound(0, m_settings.ft8CqResumeWaitSlots, 10));
    m_spinFt8CqResumeWait->setToolTip(uiText("ft8_cq_resume_wait_tooltip", "Auto mode: after a started QSO got no reply, the CQ series continues after this many slots (0 = in the next own slot)."));
    m_spinFt8CqResumeWait->hide();   // lives in the Automodes dialog
    connect(m_spinFt8CqResumeWait, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int v) {
        m_settings.ft8CqResumeWaitSlots = v;
        m_settings.save();
    });
    m_chkFt8CallerQueue->hide();   // lives in the Automodes dialog; the list button stays here
    controlGrid->addWidget(m_btnFt8CallerList, 3, 3, 1, 3);
    connect(m_btnFt8CallerList,&QPushButton::clicked,this,&MainWindow::showFt8CallerQueue);

    m_btnFtCqAdd = new QPushButton(uiText("ft_queue_add_call", "Add call"), controlGroup);
    m_btnFtCqAdd->setObjectName(QStringLiteral("ftCqWorkListAdd"));
    m_btnFtCqAdd->setToolTip(uiText("ft_queue_add_call_tip", "Adds the sending stations of the lines selected in the decode table, whatever they sent; a station is called as soon as it calls CQ or ends a QSO. Ctrl + right click on a line adds its station directly."));
    m_btnFtCqList = new QPushButton(controlGroup);
    m_btnFtCqList->setObjectName(QStringLiteral("ftCqWorkListOpen"));
    m_chkFtCqQueue = new QCheckBox(uiText("ft_cq_queue_enable", "Manage CQ queue"), controlGroup);
    m_chkFtCqQueue->setObjectName(QStringLiteral("ftCqQueueEnable"));
    m_chkFtCqQueue->setToolTip(uiText("ft_queue_open_tip", "Opens the FT queue. \"Add call\" or Ctrl + right click on a decode line queues a station. A double-click always selects a station for immediate TX."));
    // One queue for callers, Auto CQs and the operator's picks: "Add selected CQs" and "Queue (n)" are all that is left here.
    m_chkFtCqQueue->hide();
    m_btnFtCqList->hide();
    controlGrid->addWidget(m_btnFtCqAdd, 3, 0, 1, 3);
    connect(m_btnFtCqAdd, &QPushButton::clicked, this, &MainWindow::addSelectedFtCqsToWorkList);
    m_ftCqWorkListTimer.setInterval(1000);
    connect(&m_ftCqWorkListTimer, &QTimer::timeout, this, [this]{
        activateNextFt8QueuedCaller();
        updateStopLatchIndicator();
        if(m_ftCqDialog && m_ftCqDialog->isVisible()) refreshFtCqWorkListUi();
    });
    m_ftCqWorkListTimer.start();
    refreshFtCqWorkListUi();
    updateFt8SessionQueueUi();
    updateFt8AutoModeVisibility();

    // Six aligned columns; the live state belongs to the side Mode page.
    for (int c = 0; c < 6; ++c) controlGrid->setColumnStretch(c, 1);
    controlGroup->setObjectName(QStringLiteral("ftOperatorControls"));

    mainLayout->addWidget(controlGroup);

    m_ft8DisplayPage = wrapTextDisplayPageWithMap(m_ft8DisplayPage, uiText("tab_ft_activity", "FT activity"), QStringLiteral("FT8"), &m_ftQsoMapWidget);
    m_mainDisplayStack->addWidget(m_ft8DisplayPage);

    m_pageFt8Settings = new QWidget(ui->stkModeSettings);
    QVBoxLayout *settingsLayout = new QVBoxLayout(m_pageFt8Settings);
    settingsLayout->setContentsMargins(0, 0, 0, 0);
    settingsLayout->setSpacing(8);
    m_lblFt8TxBanner = new QLabel(m_pageFt8Settings);
    m_lblFt8TxBanner->setObjectName(QStringLiteral("ftCompactState"));
    m_lblFt8TxBanner->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_lblFt8TxBanner->setWordWrap(true);
    m_lblFt8TxBanner->setMinimumHeight(58);
    m_lblFt8TxBanner->setMaximumWidth(360);
    m_lblFt8TxBanner->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_lblFt8TxBanner->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_lblFt8TxBanner->setProperty("ftBannerState", QStringLiteral("idle"));
    m_lblFt8TxBanner->setText(uiText("ft_tx_banner_rx", "RX"));


    QGroupBox *clockGroup = new QGroupBox(uiText("ft_period_clock", "FT periods"), m_pageFt8Settings);
    m_grpFt8UtcClock = clockGroup;
    clockGroup->setObjectName(QStringLiteral("ftUtcClockGroup"));
    clockGroup->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    QHBoxLayout *clockLayout = new QHBoxLayout(clockGroup);
    clockLayout->setContentsMargins(8, 8, 8, 8);
    clockLayout->setSpacing(6);
    clockLayout->setSizeConstraint(QLayout::SetMinimumSize);

    m_ft8SlotClock = new Ft8SlotClockWidget(clockGroup);
    m_ft8SlotClock->setObjectName(QStringLiteral("ftSlotClock"));
    m_lcdFt8UtcClock = new QLCDNumber(clockGroup);
    m_lcdFt8UtcClock->setObjectName(QStringLiteral("ftUtcClock"));
    m_lcdFt8UtcClock->setDigitCount(8);
    m_lcdFt8UtcClock->setSegmentStyle(QLCDNumber::Filled);
    m_lcdFt8UtcClock->setMinimumHeight(40);
    m_lcdFt8UtcClock->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_lblFt8WindowStatus = nullptr;
    clockLayout->addWidget(m_ft8SlotClock, 1, Qt::AlignVCenter);
    clockLayout->addWidget(m_lcdFt8UtcClock, 1, Qt::AlignVCenter);
    clockGroup->setMinimumHeight(clockLayout->minimumSize().height());

    // The period bars and TX banner already show the period and selected
    // message. Do not reserve rows above the clock for duplicate labels.
    // Detailed sequencer state is available in the clock tooltip.

    // The old separate "FT8 signal report" box duplicated information already
    // shown by the decode table and the active sequence status.  Keep the
    // pointers null so updateFt8SignalReportUi() becomes a cheap no-op.
    m_lblFt8LastSnr = nullptr;
    m_lblFt8TxReport = nullptr;

    // Keep the compact FT clock with the mode controls, visible only in FT4/FT8.
    m_pageFt8Time = nullptr;
    // The obsolete FT decode diagnostics tab is fully removed from the UI.
    // Keep only the hidden decode-depth combo used by legacy settings loaders.
    m_tabFtDecodeDiagnostics = nullptr;
    m_cmbFtLiveDecodeDepth = new QComboBox(this);
    m_cmbFtLiveDecodeDepth->addItem(uiText("ft_live_decode_unified", "Unified"), QStringLiteral("adaptive"));
    m_cmbFtLiveDecodeDepth->setCurrentIndex(0);
    m_cmbFtLiveDecodeDepth->hide();
    m_grpFt8DecodePerformance = nullptr;
    m_lblFt8DecodePerformance = nullptr;

    // FT WAV analysis is kept as a manual diagnostic tool; bundled auto-tests were removed from production builds.
    m_btnFtDecodeAnalyzeWav = nullptr;

    updateFtUtcClockVisibility(ui != nullptr && ui->cmbMode != nullptr
                                   ? ui->cmbMode->currentText()
                                   : QString());
    updateFt8DecodePerformanceUi();

    QGroupBox *settingsGroup = new QGroupBox(m_pageFt8Settings);
    settingsGroup->setProperty("modeSetup", true);   // -> Parameters tab (organizeSidePanel)
    QGridLayout *settingsGrid = new QGridLayout(settingsGroup);
    settingsGrid->setContentsMargins(8, 8, 8, 8);
    settingsGrid->setHorizontalSpacing(6);
    settingsGrid->setVerticalSpacing(6);

    m_spinFt8RxFreq = new QSpinBox(settingsGroup);
    m_spinFt8TxFreq = new QSpinBox(settingsGroup);
    // v4.10: converge to one operator-facing FT receive engine.  Fast/Deep/Deep Max
    // remain internal pipeline stages and diagnostics only, not UI modes.
    m_lblFt8DecodeEngine = new QLabel(uiText("ft_engine_unified_native", "FT unified adaptive decoder"), settingsGroup);
    m_lblFt8DecodeEngine->setWordWrap(true);
    m_lblFt8DecodeEngine->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_lblFt8DecodeEngine->setToolTip(uiText("ft_engine_tooltip_unified_native", "Single FT decoder path: baseline decode, CRC-valid subtract/residual recovery, and AP/OSD lab attempts on promising candidates."));
    // v2.91: live/offline FT decode stays on the fast single-pass path.  Keep
    // hidden compatibility widgets so older settings/signal code remains safe,
    // but do not expose the former Deep/DSP++ check boxes in the UI.
    m_chkFt8DeepDecode = new QCheckBox(settingsGroup);
    m_chkFt8DeepDecode->setChecked(false);
    m_chkFt8DeepDecode->hide();
    m_chkFt8DspPlusDecode = new QCheckBox(settingsGroup);
    m_chkFt8DspPlusDecode->setChecked(false);
    m_chkFt8DspPlusDecode->hide();
    m_btnFt8AnalyzeWav = nullptr;
    const QList<QSpinBox *> ft8FrequencySpins = {m_spinFt8RxFreq, m_spinFt8TxFreq};
    for (QSpinBox *spin : ft8FrequencySpins) {
        spin->setRange(100, 3000);
        spin->setSingleStep(10);
        spin->setSuffix(" Hz");
    }

    settingsGrid->addWidget(new QLabel(uiText("ft_decode_engine", "FT decoder"), settingsGroup), 0, 0);
    settingsGrid->addWidget(m_lblFt8DecodeEngine, 0, 1);
    settingsGrid->addWidget(new QLabel(uiText("rx_audio_marker", "RX audio marker"), settingsGroup), 1, 0);
    settingsGrid->addWidget(m_spinFt8RxFreq, 1, 1);
    settingsGrid->addWidget(new QLabel(uiText("tx_audio_marker", "TX audio marker"), settingsGroup), 2, 0);
    settingsGrid->addWidget(m_spinFt8TxFreq, 2, 1);
    settingsGrid->setColumnStretch(1, 1);

    QGroupBox *txGroup = new QGroupBox(m_pageFt8Settings);
    QVBoxLayout *txLayout = new QVBoxLayout(txGroup);
    txLayout->setContentsMargins(8, 8, 8, 8);
    txLayout->setSpacing(4);
    auto *cqTargetRow = new QHBoxLayout;
    m_cmbFtCqTarget = new QComboBox(txGroup);
    m_cmbFtCqTarget->setObjectName(QStringLiteral("ftCqTarget"));
    m_cmbFtCqTarget->addItem(uiText("ft_cq_all", "General CQ"), QString());
    for (const QString &target : {QStringLiteral("DX"), QStringLiteral("USA"), QStringLiteral("JA"),
         QStringLiteral("EU"), QStringLiteral("AF"), QStringLiteral("AS"), QStringLiteral("NA"),
         QStringLiteral("SA"), QStringLiteral("OC"), QStringLiteral("VK"), QStringLiteral("ZL")})
        m_cmbFtCqTarget->addItem(QStringLiteral("CQ %1").arg(target), target);
    m_cmbFtCqTarget->setCurrentIndex(qMax(0, m_cmbFtCqTarget->findData(m_settings.ft8CqTarget)));
    m_settings.ft8CqTarget = m_cmbFtCqTarget->currentData().toString();
    m_cmbFtCqTarget->setToolTip(uiText("ft_cq_target_help_tx6", "Saved CQ destination for the FT8/FT4 CQ (Tx6) and CQ repeat. Select General CQ to call everyone."));
    cqTargetRow->addWidget(new QLabel(uiText("ft_cq_target", "CQ destination"), txGroup));
    cqTargetRow->addWidget(m_cmbFtCqTarget, 1);
    txLayout->addLayout(cqTargetRow);
    connect(m_cmbFtCqTarget, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        m_settings.ft8CqTarget = m_cmbFtCqTarget->currentData().toString();
        QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
        settings.setValue(QStringLiteral("FT8/cqTarget"), m_settings.ft8CqTarget);
        refreshFt8StandardMessages();
    });
    m_tableFt8TxMessages = new QTableWidget(6, 3, txGroup);
    QFont ftTxTableFont = m_tableFt8TxMessages->font();
    if (ftTxTableFont.pointSize() > 0) {
        // Autoscale the standard-message table font instead of adding a fixed
        // +2 pt.  That fixed bump looked fine on some Windows DPI settings but
        // became oversized on Linux themes such as Mint/Cinnamon.
#if defined(Q_OS_LINUX)
        const int targetPointSize = qBound(8, QApplication::font().pointSize(), 10);
#else
        const int targetPointSize = qBound(9, QApplication::font().pointSize() + 1, 12);
#endif
        ftTxTableFont.setPointSize(targetPointSize);
        m_tableFt8TxMessages->setFont(ftTxTableFont);
        m_tableFt8TxMessages->horizontalHeader()->setFont(ftTxTableFont);
    }
    m_tableFt8TxMessages->setHorizontalHeaderLabels(QStringList() << QString() << uiText("tx", "Tx") << uiText("message", "Message"));
    m_tableFt8TxMessages->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableFt8TxMessages->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableFt8TxMessages->verticalHeader()->setVisible(false);
    m_tableFt8TxMessages->horizontalHeader()->setStretchLastSection(true);
    m_tableFt8TxMessages->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    m_tableFt8TxMessages->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_tableFt8TxMessages->setColumnWidth(0, 28);
    m_tableFt8TxMessages->setColumnWidth(1, 34); // v1.89: TX label column reduced by about 50%.
    m_tableFt8TxMessages->setAlternatingRowColors(true);
    m_tableFt8TxMessages->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    for (int i = 0; i < 6; ++i) {
        QTableWidgetItem *arrow = new QTableWidgetItem(QString());
        arrow->setTextAlignment(Qt::AlignCenter);
        arrow->setFlags(arrow->flags() & ~Qt::ItemIsEditable);
        QTableWidgetItem *label = new QTableWidgetItem(QString("Tx %1").arg(ftTxNumber(i)));
        label->setFlags(label->flags() & ~Qt::ItemIsEditable);
        QTableWidgetItem *message = new QTableWidgetItem(QString());
        m_tableFt8TxMessages->setItem(i, 0, arrow);
        m_tableFt8TxMessages->setItem(i, 1, label);
        m_tableFt8TxMessages->setItem(i, 2, message);
    }
    m_tableFt8TxMessages->setToolTip(uiText("ft_tx_arrow_tooltip", "The arrow marks the standard message currently selected or armed by the FT auto-sequencer."));
    // As WSJT-X/JTDX: Tx1 locator ... Tx5 73, Tx6 CQ at the bottom. Only the view moves the CQ row: every row index in
    // the code (selection, arrow, sequencer, plans) stays the message index of FtStandardMessageSet.
    m_tableFt8TxMessages->verticalHeader()->moveSection(m_tableFt8TxMessages->verticalHeader()->visualIndex(FtStandardMessageSet::Tx1Cq),
                                                        FtStandardMessageSet::RowCount - 1);
    m_tableFt8TxMessages->selectRow(0);
    m_tableFt8TxMessages->viewport()->installEventFilter(this);   // Ctrl+click on Tx1 (locator): skip it
    connect(m_tableFt8TxMessages->horizontalHeader(), &QHeaderView::geometriesChanged, this, [this]() {
        QTimer::singleShot(0, this, [this]() { fitFt8TxTableHeight(); });
    });
    updateFt8SkipLocatorRowStyle();
    setFt8ActiveTxRow(0);
    applyDecodeTableVisualSettings(m_tableFt8TxMessages);
    txLayout->addWidget(m_tableFt8TxMessages);

    settingsLayout->addWidget(settingsGroup);
    settingsLayout->addWidget(txGroup);
    settingsLayout->addWidget(qsoGroup);
    settingsLayout->addStretch(1);
    settingsLayout->addWidget(m_lblFt8TxBanner);
    settingsLayout->addWidget(m_lblFt8SessionQueue);
    settingsLayout->addWidget(clockGroup);
    ui->stkModeSettings->addWidget(m_pageFt8Settings);

    loadFt8SettingsToUi();
    refreshFt8StandardMessages();
    updateFt8SlotStatus();
    updateFt8SignalReportUi();
    updateFt8TxBannerUi();
}

void MainWindow::loadFt8SettingsToUi()
{
    if (m_editFt8DxCall == nullptr || m_editFt8DxGrid == nullptr ||
        m_cmbFt8Band == nullptr || m_spinFt8RxFreq == nullptr ||
        m_spinFt8TxFreq == nullptr || m_lblFt8DecodeEngine == nullptr ||
        m_radioFt8TxFirst == nullptr ||
        m_radioFt8TxSecond == nullptr || m_chkFt8AutoSeq == nullptr ||
        m_chkFt8CqRepeat == nullptr || m_chkFt8AutoLog == nullptr ||
        m_chkFt8HoldTxFreq == nullptr || m_spinFt8CqTimeoutMin == nullptr ||
        m_spinFt8NoResponseLimit == nullptr ||
        m_cmbFtLiveDecodeDepth == nullptr) {
        return;
    }

    const QSignalBlocker blockDxCall(m_editFt8DxCall);
    const QSignalBlocker blockDxGrid(m_editFt8DxGrid);
    const QSignalBlocker blockBand(m_cmbFt8Band);
    const QSignalBlocker blockRx(m_spinFt8RxFreq);
    const QSignalBlocker blockTx(m_spinFt8TxFreq);
    const QSignalBlocker blockEngine(m_lblFt8DecodeEngine);
    const QSignalBlocker blockFirst(m_radioFt8TxFirst);
    const QSignalBlocker blockSecond(m_radioFt8TxSecond);
    const QSignalBlocker blockAutoSeq(m_chkFt8AutoSeq);
    const QSignalBlocker blockCqRepeat(m_chkFt8CqRepeat);
    const QSignalBlocker blockAutoLog(m_chkFt8AutoLog);
    const QSignalBlocker blockCallerQueue(m_chkFt8CallerQueue);
    const QSignalBlocker blockFullAuto(m_chkFt8FullAutoQso);
    const QSignalBlocker blockHoldTx(m_chkFt8HoldTxFreq);
    const QSignalBlocker blockTxStrategy(m_cmbFt8TxStrategy);
    const QSignalBlocker blockDeepDecode(m_chkFt8DeepDecode);
    const QSignalBlocker blockDspPlusDecode(m_chkFt8DspPlusDecode);
    const QSignalBlocker blockCqTimeout(m_spinFt8CqTimeoutMin);
    const QSignalBlocker blockNoResponseLimit(m_spinFt8NoResponseLimit);
    const QSignalBlocker blockLiveDecodeDepth(m_cmbFtLiveDecodeDepth);

    m_editFt8DxCall->setText(m_settings.ft8DxCallsign);
    m_editFt8DxGrid->setText(m_settings.ft8DxGrid);
    const int bandIndex = m_cmbFt8Band->findText(m_settings.ft8Band);
    m_cmbFt8Band->setCurrentIndex(bandIndex >= 0 ? bandIndex : m_cmbFt8Band->findText("20m"));
    m_spinFt8RxFreq->setValue(qBound(100, m_settings.ft8RxFrequencyHz, 3000));
    m_spinFt8TxFreq->setValue(qBound(100, m_settings.ft8TxFrequencyHz, 3000));
    m_settings.ft8DecodeEngine = QStringLiteral("mshv");
    m_lblFt8DecodeEngine->setText(uiText("ft_engine_unified_native", "FT unified adaptive decoder"));
    m_radioFt8TxFirst->setChecked(m_settings.ft8TxFirstPeriod);
    m_radioFt8TxSecond->setChecked(!m_settings.ft8TxFirstPeriod);
    updateFt8TxPeriodButton();
    m_settings.ft8AutoSequence = true;
    m_chkFt8AutoSeq->setChecked(true);
    m_chkFt8AutoSeq->hide();
    m_chkFt8CqRepeat->setChecked(m_settings.ft8CqRepeat);
    m_chkFt8AutoLog->setChecked(m_settings.ft8AutoLog);
    if (m_chkFt8CallerQueue != nullptr) {
        m_chkFt8CallerQueue->setChecked(m_settings.ft8QueueCallers);
    }
    updateFt8SessionQueueUi();
    if (m_chkFt8FullAutoQso != nullptr) {
        m_chkFt8FullAutoQso->setChecked(false);
    }
    // Auto mode (Auto QSO) only after it was enabled in Settings with the notice.
    m_ft8AutoModeEnabled = m_settings.ftAutoModeEnabled;
    updateFt8AutoModeVisibility();
    syncAutoModeUi();
    m_chkFt8HoldTxFreq->setChecked(m_settings.ft8TxFrequencyStrategy == QStringLiteral("fixed") || m_settings.ft8HoldTxFrequency);
    const int strategyIndex = m_cmbFt8TxStrategy->findData(m_settings.ft8TxFrequencyStrategy);
    m_cmbFt8TxStrategy->setCurrentIndex(strategyIndex >= 0 ? strategyIndex : m_cmbFt8TxStrategy->findData(QStringLiteral("auto_free")));
    const QString liveDepth = QStringLiteral("adaptive");
    const int depthIndex = m_cmbFtLiveDecodeDepth->findData(liveDepth);
    m_cmbFtLiveDecodeDepth->setCurrentIndex(depthIndex >= 0 ? depthIndex : 0);
    m_settings.ft8LiveDecodeDepth = liveDepth;
    m_settings.ft8DeepDecode = true;
    m_settings.ft8DspPlusDecode = true;
    if (m_chkFt8DeepDecode != nullptr) {
        m_chkFt8DeepDecode->setChecked(m_settings.ft8DeepDecode);
    }
    if (m_chkFt8DspPlusDecode != nullptr) {
        m_chkFt8DspPlusDecode->setChecked(m_settings.ft8DspPlusDecode);
    }
    m_spinFt8CqTimeoutMin->setValue(qBound(1, m_settings.ft8CqRepeatCount, 99));
    m_spinFt8NoResponseLimit->setValue(qBound(1, m_settings.ft8NoResponseRetryCount, 12));
    updateFtBandFrequencyUi();
    updateFt8SequencerUi();
}



void MainWindow::setupLanguageMenu()
{
    if (ui->menubar == nullptr || m_menuLanguage != nullptr) {
        return;
    }

    m_menuLanguage = new QMenu("Language", this);
    hardenPopupMenuForFullscreen(m_menuLanguage);
    m_languageActionGroup = new QActionGroup(this);
    m_languageActionGroup->setExclusive(true);

    struct LanguageEntry { QString code; QString label; QString iconPath; };
    const QList<LanguageEntry> languages = {
        {QStringLiteral("en"), QStringLiteral("English"), QStringLiteral(":/icons/flag_en.png")},
        {QStringLiteral("it"), QStringLiteral("Italiano"), QStringLiteral(":/icons/flag_it.png")},
        {QStringLiteral("fr"), QStringLiteral("Français"), QStringLiteral(":/icons/flag_fr.png")},
        {QStringLiteral("de"), QStringLiteral("Deutsch"), QStringLiteral(":/icons/flag_de.png")},
        {QStringLiteral("no"), QStringLiteral("Norsk"), QStringLiteral(":/icons/flag_no.png")},
        {QStringLiteral("cs"), QStringLiteral("Cecoslovacco"), QStringLiteral(":/icons/flag_cs.png")}
    };

    for (const LanguageEntry &entry : languages) {
        QAction *action = new QAction(QIcon(entry.iconPath), entry.label, this);
        action->setCheckable(true);
        action->setData(entry.code);
        m_languageActionGroup->addAction(action);
        m_menuLanguage->addAction(action);
    }

    connect(m_languageActionGroup, &QActionGroup::triggered,
            this, &MainWindow::setUiLanguageFromAction);

    ui->menubar->insertMenu(ui->menuHelp->menuAction(), m_menuLanguage);
}



void MainWindow::loadUiLanguageSetting()
{
    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    m_uiLanguageCode = settings.value(QStringLiteral("UI/language"), QStringLiteral("en")).toString();
    if (m_uiLanguageCode.trimmed().isEmpty()) {
        m_uiLanguageCode = QStringLiteral("en");
    }
}

void MainWindow::saveUiLanguageSetting() const
{
    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QStringLiteral("UI/language"), m_uiLanguageCode);
}

void MainWindow::loadUiTranslationFile(const QString &languageCode)
{
    M3I18n::setLanguageCode(languageCode);
    m_uiTranslations.clear();

    const QString resourcePath = QStringLiteral(":/translations/ui_%1.ini").arg(languageCode);
    QFile file(resourcePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    QTextStream stream(&file);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    stream.setCodec("UTF-8");
#endif
    while (!stream.atEnd()) {
        QString line = stream.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#') || line.startsWith('[')) {
            continue;
        }
        const int eq = line.indexOf('=');
        if (eq <= 0) {
            continue;
        }
        const QString key = line.left(eq).trimmed();
        QString value = line.mid(eq + 1).trimmed();
        value.replace(QStringLiteral("\\n"), QStringLiteral("\n"));
        m_uiTranslations.insert(key, ProductName::brand(value));
    }
}

QString MainWindow::uiText(const QString &key, const QString &fallback) const
{
    const auto it = m_uiTranslations.constFind(key);
    return it != m_uiTranslations.constEnd() ? it.value() : ProductName::brand(fallback);
}

QString MainWindow::uiTextFromSource(const QString &prefix, const QString &source) const
{
    // Symbols only ("-", "+", "→"): nothing to translate.  Their normalized
    // key would be "empty", whose catalogue value is "...".
    if (std::none_of(source.cbegin(), source.cend(), [](QChar c) { return c.isLetterOrNumber(); }))
        return source;
    QString normalized;
    normalized.reserve(source.size());

    for (const QChar ch : source) {
        if (ch.isLetterOrNumber()) {
            normalized.append(ch.toLower());
        } else {
            if (!normalized.endsWith(QLatin1Char('_'))) {
                normalized.append(QLatin1Char('_'));
            }
        }
    }

    while (normalized.startsWith(QLatin1Char('_'))) normalized.remove(0, 1);
    while (normalized.endsWith(QLatin1Char('_'))) normalized.chop(1);
    if (normalized.isEmpty()) normalized = QStringLiteral("empty");
    if (normalized.size() > 90) normalized = normalized.left(90);

    // Some widgets are created from explicit uiText("key", "fallback") calls and
    // are then visited by the generic object-tree translator.  Older generated
    // dictionaries contained entries such as text.reset_view=reset_view, which
    // made visible labels regress to marker names.  Resolve direct keys first and
    // refuse marker-like generated values.
    const QString trimmed = source.trimmed();
    if (m_uiTranslations.contains(trimmed)) {
        return m_uiTranslations.value(trimmed);
    }
    if (m_uiTranslations.contains(normalized)) {
        return m_uiTranslations.value(normalized);
    }

    const QString generatedKey = prefix + QStringLiteral(".") + normalized;
    const QString translated = m_uiTranslations.value(generatedKey, QString());
    if (!translated.isEmpty()) {
        const QString t = translated.trimmed();
        const bool looksLikeMarker =
            (t == normalized) ||
            (t == trimmed && t.contains(QLatin1Char('_'))) ||
            (t.contains(QLatin1Char('_')) && !t.contains(QLatin1Char(' ')) && t.toLower() == t);
        const bool looksLikeSourceFile =
            t.endsWith(QStringLiteral(".h"), Qt::CaseInsensitive) ||
            t.endsWith(QStringLiteral(".cpp"), Qt::CaseInsensitive) ||
            t.endsWith(QStringLiteral(".moc"), Qt::CaseInsensitive) ||
            t.contains(QStringLiteral("../")) ||
            t.contains(QStringLiteral("/"));
        if (!looksLikeMarker && !looksLikeSourceFile) {
            return translated;
        }
    }

    // Captions set with uiText("key", "English") have no text.* entry; their
    // English source leads to the key's translation.
    return ProductName::brand(M3I18n::fromEnglish(source));
}

QString MainWindow::localizedRuntimeText(const QString &prefix, const QString &message) const
{
    const QString source = message.trimmed();
    if (source.isEmpty()) {
        return message;
    }

    // 1) Exact message match. This covers static appendLog()/QMessageBox text
    //    without forcing every call site to be rewritten immediately.
    QString translated = uiTextFromSource(prefix, source);
    // A filled-in line ("...: 1 CQ transmission(s).") can normalize to the key
    // of its own template ("...: %1 ..."); that match would show "%1".
    static const QRegularExpression placeholder(QStringLiteral("%[1-9]"));
    if (translated != source && (source.contains(QLatin1Char('%')) || !translated.contains(placeholder))) {
        return translated;
    }

    // 2) Common runtime log pattern: "Caption: value".  Translate only the
    //    caption and preserve the dynamic value verbatim (device names, paths,
    //    callsigns, frequencies, error strings).
    const int colon = source.indexOf(QLatin1Char(':'));
    if (colon > 0 && colon <= 64) {
        const QString caption = source.left(colon).trimmed();
        const QString translatedCaption = uiTextFromSource(QStringLiteral("text"), caption);
        if (translatedCaption != caption) {
            QString out = message;
            const int start = message.indexOf(caption);
            if (start >= 0) {
                out.replace(start, caption.size(), translatedCaption);
                return out;
            }
        }
    }

    // 3) Common runtime log pattern: "Prefix — details".  Translate only the
    //    stable prefix and keep the details/path intact.
    const int dash = source.indexOf(QStringLiteral(" — "));
    if (dash > 0 && dash <= 96) {
        const QString caption = source.left(dash).trimmed();
        const QString translatedCaption = uiTextFromSource(prefix, caption);
        if (translatedCaption != caption) {
            QString out = message;
            const int start = message.indexOf(caption);
            if (start >= 0) {
                out.replace(start, caption.size(), translatedCaption);
                return out;
            }
        }
    }

    return message;
}

void MainWindow::translateObjectTree(QObject *object)
{
    if (object == nullptr) {
        return;
    }

    // Fixed protocol labels (dB, SNR?, CQ ...) keep their text; children
    // are still translated.
    if (object->property("i18nSkipSelf").toBool()) {
        // The caption is protocol text, but its tooltip is ordinary UI copy.
        if (QWidget *widget = qobject_cast<QWidget *>(object)) {
            const QString helpSource = widget->property("i18nHelpSource").toString();
            if (!helpSource.isEmpty()) {
                const QString translated = M3I18n::text(helpSource);
                widget->setToolTip(compactHelpHint(translated));
                widget->setStatusTip(compactHelpHint(translated));
                widget->setWhatsThis(translated);
            } else {
                const QString toolSource = widget->property("i18nSourceToolTip").toString().isEmpty()
                                              ? M3I18n::sourceText(widget->toolTip())
                                              : widget->property("i18nSourceToolTip").toString();
                if (!toolSource.trimmed().isEmpty()) {
                    widget->setProperty("i18nSourceToolTip", toolSource);
                    widget->setToolTip(uiTextFromSource("text", toolSource));
                }
            }
        }
        const QList<QObject *> children = object->children();
        for (QObject *child : children) translateObjectTree(child);
        return;
    }

    if (QAction *action = qobject_cast<QAction *>(object)) {
        const QString source = action->property("i18nSourceText").toString().isEmpty()
                                   ? M3I18n::sourceText(action->text())
                                   : action->property("i18nSourceText").toString();
        if (!source.trimmed().isEmpty()) {
            action->setProperty("i18nSourceText", source);
            action->setText(uiTextFromSource("text", source));
        }

        const QString toolSource = action->property("i18nSourceToolTip").toString().isEmpty()
                                      ? M3I18n::sourceText(action->toolTip())
                                      : action->property("i18nSourceToolTip").toString();
        if (!toolSource.trimmed().isEmpty()) {
            action->setProperty("i18nSourceToolTip", toolSource);
            action->setToolTip(uiTextFromSource("text", toolSource));
        }

        const QString statusSource = action->property("i18nSourceStatusTip").toString().isEmpty()
                                        ? M3I18n::sourceText(action->statusTip())
                                        : action->property("i18nSourceStatusTip").toString();
        if (!statusSource.trimmed().isEmpty()) {
            action->setProperty("i18nSourceStatusTip", statusSource);
            action->setStatusTip(uiTextFromSource("text", statusSource));
        }
    }

    if (QWidget *widget = qobject_cast<QWidget *>(object)) {
        // The main application title is the product/version identifier, not UI copy.
        // It must never be harvested or translated; otherwise language switching can
        // corrupt or duplicate it in localized builds.  Dialog window titles are
        // still translated below.
        if (widget != this) {
            const QString source = widget->property("i18nSourceWindowTitle").toString().isEmpty()
                                       ? M3I18n::sourceText(widget->windowTitle())
                                       : widget->property("i18nSourceWindowTitle").toString();
            if (!source.trimmed().isEmpty()) {
                widget->setProperty("i18nSourceWindowTitle", source);
                widget->setWindowTitle(uiTextFromSource("text", source));
            }
        }

        const QString helpSource = widget->property("i18nHelpSource").toString();
        if (!helpSource.isEmpty()) {
            // setHelpText(): tooltip and status are the shortened help.
            const QString translated = M3I18n::text(helpSource);
            widget->setToolTip(compactHelpHint(translated));
            widget->setStatusTip(compactHelpHint(translated));
            widget->setWhatsThis(translated);
        } else {
        const QString toolSource = widget->property("i18nSourceToolTip").toString().isEmpty()
                                      ? M3I18n::sourceText(widget->toolTip())
                                      : widget->property("i18nSourceToolTip").toString();
        if (!toolSource.trimmed().isEmpty()) {
            widget->setProperty("i18nSourceToolTip", toolSource);
            widget->setToolTip(uiTextFromSource("text", toolSource));
        }

        const QString statusSource = widget->property("i18nSourceStatusTip").toString().isEmpty()
                                        ? M3I18n::sourceText(widget->statusTip())
                                        : widget->property("i18nSourceStatusTip").toString();
        if (!statusSource.trimmed().isEmpty()) {
            widget->setProperty("i18nSourceStatusTip", statusSource);
            widget->setStatusTip(uiTextFromSource("text", statusSource));
        }
        }
    }

    if (QMenu *menu = qobject_cast<QMenu *>(object)) {
        const QString source = menu->property("i18nSourceTitle").toString().isEmpty()
                                   ? M3I18n::sourceText(menu->title())
                                   : menu->property("i18nSourceTitle").toString();
        if (!source.trimmed().isEmpty()) {
            menu->setProperty("i18nSourceTitle", source);
            menu->setTitle(uiTextFromSource("text", source));
        }
    } else if (QGroupBox *group = qobject_cast<QGroupBox *>(object)) {
        const QString source = group->property("i18nSourceTitle").toString().isEmpty()
                                   ? M3I18n::sourceText(group->title())
                                   : group->property("i18nSourceTitle").toString();
        if (!source.trimmed().isEmpty()) {
            group->setProperty("i18nSourceTitle", source);
            group->setTitle(uiTextFromSource("text", source));
        }
    } else if (QLabel *label = qobject_cast<QLabel *>(object)) {
        const QString source = label->property("i18nSourceText").toString().isEmpty()
                                   ? M3I18n::sourceText(label->text())
                                   : label->property("i18nSourceText").toString();
        if (!source.trimmed().isEmpty() && !source.startsWith("<")) {
            label->setProperty("i18nSourceText", source);
            label->setText(uiTextFromSource("text", source));
        }
    } else if (QAbstractButton *button = qobject_cast<QAbstractButton *>(object)) {
        const QString source = button->property("i18nSourceText").toString().isEmpty()
                                   ? M3I18n::sourceText(button->text())
                                   : button->property("i18nSourceText").toString();
        if (!source.trimmed().isEmpty()) {
            button->setProperty("i18nSourceText", source);
            button->setText(uiTextFromSource("text", source));
        }
    } else if (QLineEdit *edit = qobject_cast<QLineEdit *>(object)) {
        const QString source = edit->property("i18nSourcePlaceholder").toString().isEmpty()
                                   ? M3I18n::sourceText(edit->placeholderText())
                                   : edit->property("i18nSourcePlaceholder").toString();
        if (!source.trimmed().isEmpty()) {
            edit->setProperty("i18nSourcePlaceholder", source);
            edit->setPlaceholderText(uiTextFromSource("placeholder", source));
        }
    } else if (QPlainTextEdit *edit = qobject_cast<QPlainTextEdit *>(object)) {
        const QString source = edit->property("i18nSourcePlaceholder").toString().isEmpty()
                                   ? M3I18n::sourceText(edit->placeholderText())
                                   : edit->property("i18nSourcePlaceholder").toString();
        if (!source.trimmed().isEmpty()) {
            edit->setProperty("i18nSourcePlaceholder", source);
            edit->setPlaceholderText(uiTextFromSource("placeholder", source));
        }
    }

    if (QTabWidget *tabs = qobject_cast<QTabWidget *>(object)) {
        for (int i = 0; i < tabs->count(); ++i) {
            const QString propertyName = QStringLiteral("i18nTab%1").arg(i);
            const QString source = tabs->property(propertyName.toUtf8().constData()).toString().isEmpty()
                                       ? M3I18n::sourceText(tabs->tabText(i))
                                       : tabs->property(propertyName.toUtf8().constData()).toString();
            if (!source.trimmed().isEmpty()) {
                tabs->setProperty(propertyName.toUtf8().constData(), source);
                tabs->setTabText(i, uiTextFromSource("text", source));
            }
        }
    }

    if (QComboBox *combo = qobject_cast<QComboBox *>(object)) {
        if (combo->property("i18nSkipComboItems").toBool()) {
            return;
        }
        constexpr int SourceTextRole = Qt::UserRole + 913;
        for (int i = 0; i < combo->count(); ++i) {
            const QString source = combo->itemData(i, SourceTextRole).toString().isEmpty()
                                       ? M3I18n::sourceText(combo->itemText(i))
                                       : combo->itemData(i, SourceTextRole).toString();
            if (!source.trimmed().isEmpty()) {
                combo->setItemData(i, source, SourceTextRole);
                combo->setItemText(i, uiTextFromSource("text", source));
            }
        }
    }

    if (QTableWidget *table = qobject_cast<QTableWidget *>(object)) {
        constexpr int SourceTextRole = Qt::UserRole + 914;
        for (int c = 0; c < table->columnCount(); ++c) {
            if (QTableWidgetItem *item = table->horizontalHeaderItem(c)) {
                const QString source = item->data(SourceTextRole).toString().isEmpty()
                                           ? M3I18n::sourceText(item->text())
                                           : item->data(SourceTextRole).toString();
                if (!source.trimmed().isEmpty()) {
                    item->setData(SourceTextRole, source);
                    item->setText(uiTextFromSource("text", source));
                }
            }
        }
        for (int r = 0; r < table->rowCount(); ++r) {
            if (QTableWidgetItem *item = table->verticalHeaderItem(r)) {
                const QString source = item->data(SourceTextRole).toString().isEmpty()
                                           ? M3I18n::sourceText(item->text())
                                           : item->data(SourceTextRole).toString();
                if (!source.trimmed().isEmpty()) {
                    item->setData(SourceTextRole, source);
                    item->setText(uiTextFromSource("text", source));
                }
            }
        }
    }

    const QList<QObject *> children = object->children();
    for (QObject *child : children) {
        translateObjectTree(child);
    }
}

void MainWindow::applyUiLanguageToObjectTree(QObject *root)
{
    translateObjectTree(root);
}

// ---------------------------------------------------------------------------
// Menu bar: File | Mode | Station | Operation | Filter | Decode | View | Tools | Help,
// plus an always visible Auto mode switch in the corner.  The pages of the
// unified Settings window are reachable directly from the menus (F2 still opens
// the whole window).
void MainWindow::rebuildMenuBar()
{
    if (m_menuStation != nullptr || ui == nullptr || ui->menubar == nullptr) return;
    QMenuBar *bar = ui->menubar;
    const auto newMenu = [this]() {
        auto *menu = new QMenu(this);
        hardenPopupMenuForFullscreen(menu);
        menu->setToolTipsVisible(true);
        return menu;
    };
    m_menuStation = newMenu();
    m_menuOperation = newMenu();
    m_menuView = newMenu();
    m_menuTools = newMenu();
    using Page = AppSettingsDialog::InitialPage;
    const auto addPage = [this](QMenu *menu, const QString &id, Page page) {
        QAction *action = menu->addAction(QString());
        m_menuActions.insert(id, action);
        connect(action, &QAction::triggered, this, [this, page]() { showAppSettingsDialogPage(page); });
    };
    addPage(m_menuStation, QStringLiteral("user_qth"), Page::UserQthMacros);
    addPage(m_menuStation, QStringLiteral("audio_cat"), Page::AudioPtt);
    addPage(m_menuStation, QStringLiteral("rotator"), Page::Rotator);
    addPage(m_menuStation, QStringLiteral("calibration"), Page::SoundCardCalibration);
    addPage(m_menuStation, QStringLiteral("logbook"), Page::Logbook);
    m_menuStation->addSeparator();
    if (m_actionAppSettings != nullptr) {
        bar->removeAction(m_actionAppSettings);
        m_menuStation->addAction(m_actionAppSettings);   // F2: the whole Settings window
    }
    addPage(m_menuOperation, QStringLiteral("bands"), Page::Bands);
    addPage(m_menuOperation, QStringLiteral("frequencies"), Page::Frequencies);
    addPage(m_menuOperation, QStringLiteral("scheduler"), Page::Scheduler);
    m_menuOperation->addSeparator();
    m_actAutoMode = m_menuOperation->addAction(QString());
    m_actAutoMode->setCheckable(true);
    connect(m_actAutoMode, &QAction::triggered, this, [this](bool on) { setAutoModeEnabledFromUi(on); });
    if (m_menuDecode != nullptr) {
        m_menuDecode->addSeparator();
        addPage(m_menuDecode, QStringLiteral("ft_decoder"), Page::FtDecoder);
    }
    addPage(m_menuView, QStringLiteral("display"), Page::Display);
    if (m_menuLanguage != nullptr) {
        bar->removeAction(m_menuLanguage->menuAction());
        m_menuView->addMenu(m_menuLanguage);
    }
    addPage(m_menuTools, QStringLiteral("diagnostics"), Page::Diagnostics);
    // Runtime log and country-file update belong to the tools, not to Help.
    for (QAction *action : {m_actionRuntimeLog, m_actionCtyUpdate}) {
        if (action == nullptr) continue;
        if (ui->menuHelp != nullptr) ui->menuHelp->removeAction(action);
        m_menuTools->addAction(action);
    }

    m_menuAutomodes = newMenu();
    buildAutomodesMenu();   // Auto mode + stage choice; the dialog follows below
    // New order.
    const QList<QAction *> old = bar->actions();
    for (QAction *action : old) bar->removeAction(action);
    for (QMenu *menu : {ui->menuFile, m_menuMode, m_menuStation, m_menuOperation, m_menuAutomodes, m_menuFilter, m_menuDecode,
                        m_menuView, m_menuTools, ui->menuHelp}) {
        if (menu != nullptr) bar->addMenu(menu);
    }

    m_btnAutoMode = new QToolButton(bar);
    m_btnAutoMode->setObjectName(QStringLiteral("autoModeButton"));
    m_btnAutoMode->setCheckable(true);
    m_btnAutoMode->setAutoRaise(false);
    // Switched on: orange background, readable in light and dark themes.
    m_btnAutoMode->setStyleSheet(QStringLiteral(
        "QToolButton#autoModeButton { padding: 2px 12px; border-radius: 4px; }"
        "QToolButton#autoModeButton:checked { background-color: #F28C00; color: #1A1A1A; font-weight: bold; }"));
    connect(m_btnAutoMode, &QToolButton::clicked, this, [this](bool on) { setAutoModeEnabledFromUi(on); });
    bar->setCornerWidget(m_btnAutoMode, Qt::TopRightCorner);
    m_btnAutoMode->show();
    retranslateMenuBar();
    syncAutoModeUi();
    buildAutomodesDialog();
    // Selection fields (band, frequency, mode ...) never change on the mouse
    // wheel: scrolling over them moved the rig (accidental QSY).
    for (QComboBox *combo : findChildren<QComboBox *>()) combo->installEventFilter(this);
    if (m_quickBandRow != nullptr) m_quickBandRow->installEventFilter(this);
}

void MainWindow::retranslateMenuBar()
{
    if (m_menuStation == nullptr) return;
    m_menuStation->setTitle(uiText("menu_station", "Station"));
    m_menuOperation->setTitle(uiText("menu_operation", "Operation"));
    m_menuView->setTitle(uiText("menu_view", "View"));
    m_menuTools->setTitle(uiText("menu_tools", "Tools"));
    if (m_menuDecode != nullptr) m_menuDecode->setTitle(uiText("menu_decode", "Decode"));
    if (m_menuFilter != nullptr) m_menuFilter->setTitle(uiText("ft_filter", "Filter"));
    const auto set = [this](const char *id, const QString &text) {
        if (QAction *action = m_menuActions.value(QString::fromLatin1(id))) action->setText(text);
    };
    set("user_qth", uiText("mi_user_qth", "User / QTH / Macros …"));
    set("audio_cat", uiText("mi_audio_cat", "Audio / PTT / CAT …"));
    set("rotator", uiText("mi_rotator", "Rotator …"));
    set("calibration", uiText("mi_calibration", "Soundcard calibration …"));
    set("logbook", uiText("mi_logbook", "Logbook …"));
    set("bands", uiText("mi_bands", "Bands …"));
    set("frequencies", uiText("mi_frequencies", "Frequencies …"));
    set("scheduler", uiText("mi_scheduler", "Scheduler (QSY plan) …"));
    set("ft_decoder", uiText("mi_ft_decoder", "FT8 / FT4 decoder options …"));
    set("display", uiText("mi_display", "Display / FT colours …"));
    set("diagnostics", uiText("mi_diagnostics", "Diagnostics …"));
    if (m_actAutoMode != nullptr) m_actAutoMode->setText(uiText("mi_auto_mode", "Auto mode"));
    refreshAutomodesDialog();
    if (m_actionAppSettings != nullptr) m_actionAppSettings->setText(uiText("mi_all_settings", "All settings …"));
    if (m_btnAutoMode != nullptr) {
        m_btnAutoMode->setText(uiText("auto_mode_button", "Auto"));
        m_btnAutoMode->setToolTip(uiText("auto_mode_button_tooltip", "Auto mode on/off for all modes (FT8/FT4 Auto QSO, JS8 automatic operation). Switching it on shows a legal and safety notice."));
    }
}

void MainWindow::applyUiLanguage()
{
    if (m_languageActionGroup != nullptr) {
        for (QAction *action : m_languageActionGroup->actions()) {
            action->setChecked(action->data().toString() == m_uiLanguageCode);
        }
    }

    // First update the generic object tree using the canonical source text
    // captured on the first pass.  Explicitly managed menus/actions/tabs are
    // updated below afterwards.  In v1.69 this call ran at the end: when the
    // user changed language, the generic translator could capture/restore the
    // previous translated caption as if it were the source text, so menu and tab
    // labels appeared to change only after restarting the application.
    applyUiLanguageToObjectTree(this);
    setWindowTitle(M3Identity::windowTitle());

    if (ui->menuFile != nullptr) ui->menuFile->setTitle(uiText("menu.file", "File"));
    if (ui->menuSettings != nullptr) ui->menuSettings->setTitle(uiText("menu.settings", "Settings"));
    if (ui->menuHelp != nullptr) ui->menuHelp->setTitle(uiText("menu.help", "Help"));
    if (m_menuLanguage != nullptr) m_menuLanguage->setTitle(uiText("menu.language", "Language"));
    retranslateMenuBar();
    // Startup motto removed in v2.42: keep the menu bar clean.

    if (ui->actionExit != nullptr) {
        ui->actionExit->setText(uiText("action.exit", "Exit"));
        ui->actionExit->setToolTip(uiText("action.exit.safe", "Safely close MultiModeModem."));
        ui->actionExit->setStatusTip(ui->actionExit->toolTip());
        ui->actionExit->setShortcut(QKeySequence(QStringLiteral("Ctrl+Q")));
    }
    if (m_actionAppSettings != nullptr) {
        // 0.5.63: Settings is a direct menubar action, not a drop-down menu.
        m_actionAppSettings->setText(uiText("mi_all_settings", "All settings …"));
        m_actionAppSettings->setToolTip(uiText("action.appSettings", "Settings..."));
        m_actionAppSettings->setStatusTip(m_actionAppSettings->toolTip());
    }
    if (ui->actionOpenWeatherFaxWav != nullptr) ui->actionOpenWeatherFaxWav->setText(uiText("action.openWefaxWav", "Analyze WEFAX WAV..."));
    if (ui->actionAboutM3 != nullptr) ui->actionAboutM3->setText(uiText("action.about", "About MM"));
    if (m_actionHelpContents != nullptr) {
        const QString helpTip = uiText("help.contents.tooltip", "Open the built-in MM help browser.");
        m_actionHelpContents->setText(uiText("action.helpContents", "Help contents..."));
        m_actionHelpContents->setStatusTip(helpTip);
        m_actionHelpContents->setToolTip(helpTip);
        m_actionHelpContents->setWhatsThis(helpTip);
    }
    if (m_actionWhatsThisMode != nullptr) {
        const QString whatsTip = uiText("help.whatsThis.tooltip", "Enter context-help mode. Click a control to see its explanation.");
        m_actionWhatsThisMode->setText(uiText("action.whatsThis", "What's This?"));
        m_actionWhatsThisMode->setStatusTip(whatsTip);
        m_actionWhatsThisMode->setToolTip(whatsTip);
        m_actionWhatsThisMode->setWhatsThis(whatsTip);
    }
    if (m_actionLogbook != nullptr) m_actionLogbook->setText(uiText("action.logbook", "+ Logbook..."));
    if (m_actionSstvEditor != nullptr) m_actionSstvEditor->setText(uiText("action.sstvEditor", "SSTV image editor..."));
    updateRxAudioRecordingActions();

    if (m_btnSstvEditor != nullptr) m_btnSstvEditor->setText(uiText("button.openSstvEditor", "Open SSTV editor..."));
    if (m_btnFaxForceRx != nullptr) m_btnFaxForceRx->setText(uiText("button.forceWefaxRx", "Force WEFAX RX now"));
    if (m_btnSstvForceRx != nullptr) m_btnSstvForceRx->setText(uiText("sstv_start_free_run", "Start RX without synchronization"));
    refreshSstvArchiveStatus();
    // Texts assembled at run time (value + caption) are rebuilt, not looked up.
    updateModeBandUis();
    js8RefreshMacroButtons();
    refreshTextMacroButtons();
    updateFt8TxPeriodButton();
    updateCwDualRxStatusLabel();
    refreshFt8StandardMessages();   // also updates the sequencer status
    if (m_lcdRigReadoutFrequency != nullptr) {
        m_lcdRigReadoutFrequency->setToolTip(uiText("rig_readout_tune_tooltip", "Dial frequency read by CAT. Mouse wheel over a digit tunes that digit; double-click enters a frequency (MHz, kHz or Hz). Not possible while transmitting."));
        if (QWidget *readout = m_lcdRigReadoutFrequency->parentWidget())
            readout->setToolTip(uiText("rig_readout_tooltip", "Dial frequency read from the transceiver by CAT. During transmission the output power, SWR and ALC reported by the transceiver are shown; afterwards the last reading stays visible in grey. -- means the transceiver does not report the value."));
    }
    for (QAction *action : m_actFt8FilterContinents) {
        const QString code = action->data().toString();
        action->setText(QStringLiteral("%1  %2").arg(code, uiText(QStringLiteral("continent_") + code.toLower(), code)));
    }
    if(m_chkSstvAutoSave)m_chkSstvAutoSave->setText(uiText("sstv_auto_save", "Automatically save received images"));
    if(m_btnSstvBrowseFolder)m_btnSstvBrowseFolder->setToolTip(uiText("sstv_choose_folder", "Choose received-image folder"));
    if(m_btnSstvOpenFolder)m_btnSstvOpenFolder->setText(uiText("sstv_open_folder", "Open received-image folder"));
    if(m_btnSstvAdjust)m_btnSstvAdjust->setText(uiText("sstv_adjust_image", "Adjust received image"));
    if(m_btnSstvClearAdjust)m_btnSstvClearAdjust->setText(uiText("sstv_clear_adjust", "Reset adjustments"));
    if(m_lblSstvManualHelp)m_lblSstvManualHelp->setText(uiText("sstv_free_run_help", "Restarts the image and disables VIS and line sync."));
    ui->lblSstvHorizontalShift->setText(uiText("sstv_horizontal_position", "Horizontal position"));
    ui->lblSstvRedShift->setText(uiText("sstv_red_alignment", "Red alignment"));
    ui->lblSstvBlueShift->setText(uiText("sstv_blue_alignment", "Blue alignment"));
    if (m_btnStartImageTx != nullptr && ui->cmbMode != nullptr && ui->cmbMode->currentText() == SstvDecoder::modeName()) {
        m_btnStartImageTx->setText(uiText("button.sendSstv", "Send SSTV"));
    }
    if (m_btnLoadTxImage != nullptr) m_btnLoadTxImage->setText(uiText("button.loadImage", "Load image..."));
    if (m_btnStopImageTx != nullptr) m_btnStopImageTx->setText(uiText("button.stopTx", "Stop TX"));

    if (m_lblSstvTxCall != nullptr) m_lblSstvTxCall->setText(uiText("label.call", "Call"));
    if (m_lblSstvTxName != nullptr) m_lblSstvTxName->setText(uiText("label.name", "Name"));
    if (m_lblSstvTxQth != nullptr) m_lblSstvTxQth->setText(uiText("label.qth", "QTH"));
    if (m_lblSstvTxInfo != nullptr) m_lblSstvTxInfo->setText(uiText("label.info", "Info"));
    if (m_grpWaterfallDisplay != nullptr) {
        m_grpWaterfallDisplay->setTitle(QString());
    }
    if (ui->grpStatusMeters != nullptr) {
        ui->grpStatusMeters->setTitle(QString());
    }
    if (m_lblWaterfallScale != nullptr) {
        m_lblWaterfallScale->setText(uiText("waterfall_color_scale", "Colour scale") +
                                     QStringLiteral(": %1%").arg(qBound(0, m_settings.waterfallColorScalePercent, 100)));
    }
    if (m_sliderWaterfallScale != nullptr) {
        m_sliderWaterfallScale->setToolTip(uiText("waterfall_scale_tooltip", "Display contrast/gamma for the waterfall. Lower values push the noise floor down while strong signals still reach the hot colours."));
    }
    if (m_cmbWaterfallPalette != nullptr) {
        const QSignalBlocker blocker(m_cmbWaterfallPalette);
        if (m_cmbWaterfallPalette->count() >= 6) {
            m_cmbWaterfallPalette->setItemText(0, uiText("waterfall_palette_m3", "MultiModeModem / WSJT-X default"));
            m_cmbWaterfallPalette->setItemText(1, uiText("waterfall_palette_wsjtx", "WSJT-X default"));
            m_cmbWaterfallPalette->setItemText(2, uiText("waterfall_palette_mshv", "MSHV contrast"));
            m_cmbWaterfallPalette->setItemText(3, uiText("waterfall_palette_fldigi", "fldigi colours"));
            m_cmbWaterfallPalette->setItemText(4, uiText("waterfall_palette_raptor", "Raptor green"));
            m_cmbWaterfallPalette->setItemText(5, uiText("waterfall_palette_grayscale", "Grayscale"));
        }
        m_cmbWaterfallPalette->setToolTip(uiText("waterfall_palette_tooltip", "Selects the waterfall colour palette. The default palette follows WSJT-X-style weak-signal contrast."));
    }
    if (ui->sideTabWidget != nullptr) {
        if (ui->tabStatus != nullptr && ui->sideTabWidget->tabBar() != nullptr) {
            const int i = ui->sideTabWidget->indexOf(ui->tabStatus);
            if (i >= 0) ui->sideTabWidget->tabBar()->setTabVisible(i, false);
        }
        if (ui->tabModeSettings != nullptr) {
            const int i = ui->sideTabWidget->indexOf(ui->tabModeSettings);
            if (i >= 0) ui->sideTabWidget->setTabText(i, uiText("tab_operating", "Operating"));
        }
        if (m_tabModeSetup != nullptr) {
            const int i = ui->sideTabWidget->indexOf(m_tabModeSetup);
            if (i >= 0) ui->sideTabWidget->setTabText(i, uiText("tab_parameters", "Parameters"));
        }
        if (m_tabDspSettings != nullptr) {
            const int i = ui->sideTabWidget->indexOf(m_tabDspSettings);
            if (i >= 0) ui->sideTabWidget->setTabText(i, uiText("tab_dsp", "DSP"));
        }
        if (m_tabRttyContest != nullptr) {
            const int i = ui->sideTabWidget->indexOf(m_tabRttyContest);
            if (i >= 0) ui->sideTabWidget->setTabText(i, uiText("rtty_contest", "Contest"));
        }
        if (m_tabQrz != nullptr) {
            const int i = ui->sideTabWidget->indexOf(m_tabQrz);
            if (i >= 0) ui->sideTabWidget->setTabText(i, uiText("tab_qrz", "QRZ"));
        }
        if (m_grpFrequencyHeader != nullptr) m_grpFrequencyHeader->setTitle(uiText("frequency", "Frequency"));
        if (m_tabCatRotator != nullptr) {
            const int i = ui->sideTabWidget->indexOf(m_tabCatRotator);
            if (i >= 0) ui->sideTabWidget->setTabText(i, uiText("tab_rotator", "Rotator"));
        }
    }
    updateCwTxMethodNotice();
    if (m_btnCwTxSettings) m_btnCwTxSettings->setText(uiText("cw_tx_settings", "CW transmission"));
    if (m_lblCwReceptionTitle != nullptr) m_lblCwReceptionTitle->setText(uiText("cw_reception", "CW reception"));
    if (m_cmbCwSkimmerDisplay) {
        m_cmbCwSkimmerDisplay->setItemText(0, uiText("cw_skimmer_text", "Text"));
        m_cmbCwSkimmerDisplay->setItemText(1, uiText("cw_skimmer_cq", "CQ calls only"));
    }
    if (m_cmbRttySkimmerDisplay) {
        m_cmbRttySkimmerDisplay->setItemText(0, uiText("cw_skimmer_text", "Text"));
        m_cmbRttySkimmerDisplay->setItemText(1, uiText("cw_skimmer_cq", "CQ calls only"));
    }
    if (m_lblCwRxATitle != nullptr) m_lblCwRxATitle->setText(uiText("cw_rx_a_panel", "RX A · green marker"));
    if (m_lblCwRxBTitle != nullptr) m_lblCwRxBTitle->setText(uiText("cw_rx_b_panel", "RX B · blue marker"));
    if (m_btnCwClearRx != nullptr) m_btnCwClearRx->setText(uiText("cw_clear_rx_a", "Clear RX A"));
    if (m_btnCwClearRxB != nullptr) m_btnCwClearRxB->setText(uiText("cw_clear_rx_b", "Clear RX B"));
    if (m_txtCwRx != nullptr) m_txtCwRx->setPlaceholderText(uiText("cw_rx_a_placeholder", "Decoded CW from the green RX A marker appears here."));
    if (m_txtCwRxB != nullptr) m_txtCwRxB->setPlaceholderText(uiText("cw_rx_b_placeholder", "Decoded CW from the blue RX B marker appears here. Right-click the waterfall to enable or retune RX B."));
    if (m_cwDisplayTabs != nullptr && m_cwDiagnosticWidget != nullptr) {
        const int diagIndex = m_cwDisplayTabs->indexOf(m_cwDiagnosticWidget);
        if (diagIndex >= 0) m_cwDisplayTabs->setTabText(diagIndex, uiText("cw_diagnostics_tab", "Diagnostics"));
        m_cwDiagnosticWidget->retranslateUi();
    }
    if (m_chkFt8CallerQueue != nullptr) {
        m_chkFt8CallerQueue->setText(uiText("ft8_queue_callers", "Queue stations calling me"));
        m_chkFt8CallerQueue->setToolTip(uiText("ft8_queue_callers_tooltip",
            "Keeps stations that call you directly while another FT QSO is active in a FIFO queue. MM still transmits only one QSO at a time and automatically serves the next caller after completion."));
    }
    if (m_lblFt8SessionQueue != nullptr) {
        m_lblFt8SessionQueue->setToolTip(uiText("ft8_session_stats_tooltip",
            "Counts completed FT4/FT8 QSOs since MultiModeModem was started and shows callers waiting in the passive FIFO."));
        updateFt8SessionQueueUi();
    }

    updateBandSchedulerTabForMode(ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString());
    updateDspTabForMode(ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString());
    updateRttyContestTabVisibility(ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString());
    updateFt8DecodePerformanceUi();

    updateRigControlStatusUi();
    updateMainStateButton();
    updateTxControlState();
}

void MainWindow::setUiLanguageFromAction(QAction *action)
{
    if (action == nullptr) {
        return;
    }
    const QString code = action->data().toString();
    if (code.isEmpty()) {
        return;
    }
    m_uiLanguageCode = code;
    loadUiTranslationFile(m_uiLanguageCode);
    saveUiLanguageSetting();
    applyUiLanguage();
    appendLog(uiText("log.languageChanged", "Language changed.") + " " + action->text());
}

void MainWindow::populateWeatherFaxLinePresets()
{
    const QSignalBlocker blockPreset(ui->cmbFaxLinePreset);

    ui->cmbFaxLinePreset->clear();

    for (const FaxLinePreset &preset : weatherFaxLinePresets()) {
        ui->cmbFaxLinePreset->addItem(preset.label, preset.key);
    }
}

void MainWindow::loadWeatherFaxSettingsToUi()
{
    const QSignalBlocker blockLpm(ui->cmbFaxLpm);
    const QSignalBlocker blockBlack(ui->spinFaxBlackHz);
    const QSignalBlocker blockWhite(ui->spinFaxWhiteHz);
    const QSignalBlocker blockAutoStart(ui->chkFaxAutoStartPhasing);
    const QSignalBlocker blockAutoTone(ui->chkFaxAutoToneTracking);
    const QSignalBlocker blockInputBandpass(ui->chkFaxInputBandpass);
    const QSignalBlocker blockAutoSlant(ui->chkFaxAutoSlant);
    const QSignalBlocker blockSlantPpm(ui->spinFaxSlantPpm);
    const QSignalBlocker blockLinePreset(ui->cmbFaxLinePreset);
    const QSignalBlocker blockImageLines(ui->spinFaxImageLines);
    const QSignalBlocker blockEndOfSignal(ui->chkFaxEndOfSignal);
    const QSignalBlocker blockEndTimeout(ui->spinFaxEndTimeoutSec);
    const QSignalBlocker blockAutoSave(ui->chkFaxAutoSave);
    const QSignalBlocker blockOutputFolder(ui->editFaxOutputFolder);

    const QString lpmText = QString::number(m_settings.weatherFaxLpm);
    const int lpmIndex = ui->cmbFaxLpm->findText(lpmText);

    if (lpmIndex >= 0) {
        ui->cmbFaxLpm->setCurrentIndex(lpmIndex);
    } else {
        ui->cmbFaxLpm->setCurrentIndex(ui->cmbFaxLpm->findText("120"));
        m_settings.weatherFaxLpm = 120;
    }

    ui->spinFaxBlackHz->setValue(m_settings.weatherFaxBlackHz);
    ui->spinFaxWhiteHz->setValue(m_settings.weatherFaxWhiteHz);
    ui->chkFaxAutoStartPhasing->setChecked(m_settings.weatherFaxAutoStartPhasing);
    ui->chkFaxAutoToneTracking->setChecked(m_settings.weatherFaxAutoToneTracking);
    ui->chkFaxInputBandpass->setChecked(m_settings.weatherFaxInputBandpass);
    m_settings.weatherFaxAutoSlantCorrection = false;
    m_settings.weatherFaxManualSlantPpm = 0.0;
    ui->chkFaxAutoSlant->setChecked(false);
    ui->spinFaxSlantPpm->setValue(0.0);

    const int presetIndex = ui->cmbFaxLinePreset->findData(m_settings.weatherFaxLinePreset);
    ui->cmbFaxLinePreset->setCurrentIndex(qMax(0, presetIndex));
    const FaxLinePreset selectedPreset = presetByKey(ui->cmbFaxLinePreset->currentData().toString());
    ui->cmbFaxLinePreset->setToolTip(selectedPreset.details);
    ui->cmbFaxLinePreset->setStatusTip(selectedPreset.details);
    ui->spinFaxImageLines->setValue(qBound(120, m_settings.weatherFaxImageLines, 8000));
    ui->chkFaxEndOfSignal->setChecked(m_settings.weatherFaxEndOfSignal);
    ui->spinFaxEndTimeoutSec->setValue(qBound(3, m_settings.weatherFaxEndOfSignalTimeoutSec, 180));
    ui->chkFaxAutoSave->setChecked(m_settings.weatherFaxAutoSave);

    if (m_settings.weatherFaxOutputFolder.trimmed().isEmpty()) {
        m_settings.weatherFaxOutputFolder = defaultWeatherFaxOutputFolder();
    }

    ui->editFaxOutputFolder->setText(m_settings.weatherFaxOutputFolder);
}

void MainWindow::loadSstvSettingsToUi()
{
    const QSignalBlocker blockMode(ui->cmbSstvMode);
    const QSignalBlocker blockSync(ui->chkSstvAutoSync);
    const QSignalBlocker blockShift(ui->spinSstvHorizontalShift);
    const QSignalBlocker blockRedShift(ui->spinSstvRedShift);
    const QSignalBlocker blockBlueShift(ui->spinSstvBlueShift);

    ui->cmbSstvMode->clear();

    for (const QString &modeName : SstvDecoder::availableModeNames()) {
        ui->cmbSstvMode->addItem(modeName);
    }

    int modeIndex = ui->cmbSstvMode->findText(m_settings.sstvMode);

    if (modeIndex < 0) {
        modeIndex = ui->cmbSstvMode->findText("Martin M1");
    }

    ui->cmbSstvMode->setCurrentIndex(qMax(0, modeIndex));
    ui->chkSstvAutoSync->setChecked(m_settings.sstvAutoSync);
    ui->spinSstvHorizontalShift->setValue(m_settings.sstvHorizontalShiftPixels);
    ui->spinSstvRedShift->setValue(m_settings.sstvRedShiftPixels);
    ui->spinSstvBlueShift->setValue(m_settings.sstvBlueShiftPixels);
}


void MainWindow::invokeRigConfigureFromSettings()
{
    if (m_rigController == nullptr) {
        return;
    }
    const AppSettings settingsCopy = m_settings;
    QMetaObject::invokeMethod(m_rigController, [controller = m_rigController, settingsCopy]() {
        controller->configureFromSettings(settingsCopy);
    }, Qt::QueuedConnection);
    appendLog(m_settings.hamlibCatEnabled
                  ? QStringLiteral("CAT: saved configuration queued; auto-connect enabled.")
                  : QStringLiteral("CAT: saved configuration queued; CAT disabled in settings."));
}

void MainWindow::invokeRigSetFrequency(double frequencyHz)
{
    if (m_rigController == nullptr || frequencyHz <= 0.0) {
        return;
    }
    QMetaObject::invokeMethod(m_rigController, [controller = m_rigController, frequencyHz]() {
        controller->setFrequencyHz(frequencyHz);
    }, Qt::QueuedConnection);
}

bool MainWindow::wantsLowerSideband() const
{
    if (ui == nullptr || ui->cmbMode == nullptr || ui->cmbMode->currentText() != SstvDecoder::modeName() ||
        m_lastRigFrequencyHz <= 0.0) {
        return false;
    }
    // The frequency list decides where it has an entry (3.735 / 7.165 MHz
    // "LSB"); otherwise the voice band plan: LSB below 10 MHz.
    for (const M3StandardFrequencies::Entry &e : M3StandardFrequencies::entriesFor(QStringLiteral("SSTV"), QString())) {
        if (std::fabs(e.hz - m_lastRigFrequencyHz) <= 5000.0)
            return e.description.contains(QStringLiteral("LSB"), Qt::CaseInsensitive);
    }
    return m_lastRigFrequencyHz < 10.0e6;
}

void MainWindow::syncRigSideband()
{
    if (m_rigController == nullptr || !m_settings.hamlibCatEnabled || m_txRunning || m_lastRigPttOn) return;
    const bool lower = wantsLowerSideband();
    const QString rigMode = m_lastRigModeName;
    const bool rigLower = rigMode == QStringLiteral("LSB") || rigMode == QStringLiteral("PKTLSB");
    const bool rigSsbData = rigLower || rigMode == QStringLiteral("USB") || rigMode == QStringLiteral("PKTUSB");
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    // Ask again only when the wish changed, or the rig still shows the other
    // sideband after a few seconds (a refused request is not repeated in a loop).
    const bool changed = m_rigSidebandRequested != (lower ? 1 : 0);
    const bool mismatch = rigSsbData && rigLower != lower && now - m_rigSidebandRequestMs > 10000;
    if (!changed && !mismatch) return;
    m_rigSidebandRequested = lower ? 1 : 0;
    m_rigSidebandRequestMs = now;
    QMetaObject::invokeMethod(m_rigController, [controller = m_rigController, lower]() {
        controller->setDataSideband(lower);
    }, Qt::QueuedConnection);
}

bool MainWindow::requestAudioInputStart(const QString &deviceName, int sampleRate)
{
    if (!m_audioEngine || !m_audioEngine->thread() || !m_audioEngine->thread()->isRunning()) return false;
    if (m_rxUiAudioDispatcher) m_rxUiAudioDispatcher->clear();
    if (m_dspAudioDispatcher) m_dspAudioDispatcher->clear();
    m_audioStopCompletion = {};
    m_rxStartPending = true;
    m_rxStopPending = false;
    m_audioInputRequest = m_audioEngine->requestStartInput(deviceName, sampleRate);
    updateMainStateButton();
    return true;
}

void MainWindow::requestAudioInputStop(std::function<void()> completion)
{
    m_rxStartPending = false;
    m_rxStopPending = true;
    m_audioStopCompletion = std::move(completion);
    if (!m_audioEngine) {
        m_rxStopPending = false;
        auto done = std::move(m_audioStopCompletion);
        m_audioStopCompletion = {};
        handleAudioStopped();
        if (done) done();
        return;
    }
    m_audioInputRequest = m_audioEngine->requestStopInput();
    if (m_rxUiAudioDispatcher) m_rxUiAudioDispatcher->clear();
    if (m_dspAudioDispatcher) m_dspAudioDispatcher->clear();
    updateMainStateButton();
}

void MainWindow::stopAudioInputBlocking()
{
    if (m_audioEngine == nullptr) {
        return;
    }
    m_audioEngine->invalidateInputRequests();
    m_audioInputRequest = m_audioEngine->latestInputRequest();
    m_rxStartPending = false;
    m_rxStopPending = false;
    m_audioStopCompletion = {};
    if (m_audioEngine->thread() == QThread::currentThread()) {
        m_audioEngine->stopInput();
    } else if (m_audioEngine->thread() != nullptr && m_audioEngine->thread()->isRunning()) {
        QMetaObject::invokeMethod(m_audioEngine,
                                  [engine = m_audioEngine]() { engine->stopInput(); },
                                  Qt::BlockingQueuedConnection);
    }
    if (m_rxUiAudioDispatcher != nullptr) {
        m_rxUiAudioDispatcher->clear();
    }
    if (m_dspAudioDispatcher != nullptr) {
        m_dspAudioDispatcher->clear();
    }
}



// All six rows visible without scrolling: the header as it is laid out (it can be taller than its size hint, e.g. with
// the theme's header font), so the fixed height is measured again once the window is shown.
void MainWindow::fitFt8TxTableHeight()
{
    QTableWidget *table = m_tableFt8TxMessages;
    if (table == nullptr) return;
    const int header = qMax(table->horizontalHeader()->sizeHint().height(), table->horizontalHeader()->isVisible() ? table->horizontalHeader()->height() : 0);
    int height = header + 2 * table->frameWidth();
    for (int r = 0; r < table->rowCount(); ++r) height += table->rowHeight(r);
    if (table->height() != height) table->setFixedHeight(height);
    table->verticalScrollBar()->setValue(0);
}



void MainWindow::updateRigControlStatusUi()
{
    const bool hamlibBuilt = HamlibController::isCompiledWithHamlib();
    const bool catEnabled = m_settings.hamlibCatEnabled;
    const bool pttEnabled = m_settings.hamlibPttEnabled;
    const bool connected = m_rigCatConnected;

    if (m_grpRigStatus != nullptr) {
        m_grpRigStatus->setTitle(uiText("rig_status_group", "Rig / CAT"));
        m_grpRigStatus->setVisible(catEnabled || pttEnabled || m_lastRigFrequencyHz > 0.0);
    }

    if (m_lblRigCatStatus != nullptr) {
        QString text;
        if (!catEnabled && !pttEnabled) {
            text = uiText("rig_cat_disabled", "CAT: disabled");
        } else if (!hamlibBuilt) {
            text = uiText("rig_hamlib_not_built", "Hamlib: not compiled in");
        } else {
            const QString status = m_rigStatusMirror;
            text = uiText("rig_cat_status", "CAT status") + QStringLiteral(": ") +
                   (status.isEmpty() ? (connected ? uiText("connected", "connected") : uiText("not_connected", "not connected")) : status);
        }
        m_lblRigCatStatus->setText(text);
    }

    if (m_lblRigFrequency != nullptr) {
        const QString freqText = m_lastRigFrequencyHz > 0.0
            ? formatRigFrequency(m_lastRigFrequencyHz)
            : QStringLiteral("--");
        QString text = uiText("rig_frequency", "Frequency") + QStringLiteral(": ") + freqText;
        const QString band = bandFromFrequencyHz(m_lastRigFrequencyHz);
        if (!band.isEmpty()) {
            text += QStringLiteral("  ") + uiText("band", "Band") + QStringLiteral(": ") + band;
        }
        if (!m_lastRigModeName.isEmpty()) text += QStringLiteral("  RX: ") + m_lastRigModeName;
        if (m_lastRigFilterWidthHz > 0) text += QStringLiteral(" / %1%2 Hz")
            .arg(m_lastRigFilterSource == 1 ? QStringLiteral("~") : QString())
            .arg(m_lastRigFilterWidthHz);
        m_lblRigFrequency->setText(text);
        m_lblRigFrequency->setVisible(catEnabled || pttEnabled || connected);
        m_lblRigFrequency->setToolTip(uiText("rig_rx_filter_hint",
            "RX mode and receiver filter width. ~ marks a Hamlib value that may be nominal. MultiModeModem transmits RTTY and CW as audio; native FSK/CW keying is a separate radio function."));
    }

    if (m_lblRigPttStatus != nullptr) {
        QString pttText;
        if (!pttEnabled) {
            pttText = uiText("rig_ptt_serial_or_none", "PTT: serial RTS / none");
        } else {
            pttText = uiText("rig_ptt", "PTT") + QStringLiteral(": ") +
                      (m_lastRigPttOn ? uiText("on", "ON") : uiText("off", "OFF"));
        }
        m_lblRigPttStatus->setText(pttText);
        m_lblRigPttStatus->setStyleSheet(QStringLiteral("font-weight: 500;"));
        M3Ui::setSemanticRole(m_lblRigPttStatus,
                                    m_lastRigPttOn ? QStringLiteral("negative")
                                                   : QStringLiteral("positive"));
    }
    updateRigReadout();
}

void MainWindow::setupRigReadoutPanel()
{
    auto *group = new QGroupBox(uiText("rig_readout_group", "Transceiver"), ui->tabModeSettings);
    group->setObjectName(QStringLiteral("rigReadoutGroup"));
    group->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    auto *groupLayout = new QVBoxLayout(group);
    groupLayout->setContentsMargins(8, 8, 8, 8);
    m_rigReadoutWidget = new QWidget(group);
    m_rigReadoutWidget->setObjectName(QStringLiteral("rigReadout"));
    groupLayout->addWidget(m_rigReadoutWidget);
    QWidget *readout = m_rigReadoutWidget;
    auto *layout = new QGridLayout(readout);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setHorizontalSpacing(8);
    layout->setVerticalSpacing(0);

    m_lcdRigReadoutFrequency = new QLCDNumber(readout);
    m_lcdRigReadoutFrequency->setObjectName(QStringLiteral("rigReadoutFrequency"));
    m_lcdRigReadoutFrequency->setSmallDecimalPoint(true);
    m_lcdRigReadoutFrequency->setDigitCount(8);
    m_lcdRigReadoutFrequency->setSegmentStyle(QLCDNumber::Filled);
    m_lcdRigReadoutFrequency->setMinimumHeight(40);
    m_lcdRigReadoutFrequency->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    auto *unit = new QLabel(QStringLiteral("MHz"), readout);
    unit->setObjectName(QStringLiteral("rigReadoutUnit"));

    m_lblRigReadoutPower = new QLabel(readout);
    m_lblRigReadoutPower->setObjectName(QStringLiteral("rigReadoutPower"));
    m_lblRigReadoutSwr = new QLabel(readout);
    m_lblRigReadoutSwr->setObjectName(QStringLiteral("rigReadoutSwr"));
    m_lblRigReadoutAlc = new QLabel(readout);
    m_lblRigReadoutAlc->setObjectName(QStringLiteral("rigReadoutAlc"));
    for (QLabel *label : {m_lblRigReadoutPower, m_lblRigReadoutSwr, m_lblRigReadoutAlc}) {
        QFont font = label->font();
        font.setBold(true);
        label->setFont(font);
    }

    // One row: frequency | MHz | Tune | PWR over SWR over ALC.
    m_btnTune = new QPushButton(uiText("tune", "Tune"), readout);
    m_btnTune->setObjectName(QStringLiteral("rigReadoutTune"));
    m_btnTune->setCheckable(true);
    m_btnTune->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    m_btnTune->setToolTip(uiText("tune_button_tip", "Transmits a steady carrier on the TX audio frequency of the current mode for tuning (ATU, power, ALC), at the Tune level. Click again to stop; it stops by itself after the set Tune time (Settings -> Audio / PTT / CAT, default 60 s). PWR, SWR and ALC are shown next to it."));
    connect(m_btnTune, &QPushButton::clicked, this, [this](bool) { toggleTune(); });
    layout->addWidget(m_lcdRigReadoutFrequency, 0, 0, 3, 1);
    // Up/down for the clicked digit, beside the display (never over a digit).
    const auto makeArrow = [this, readout](Qt::ArrowType type, int dir) {
        auto *button = new QToolButton(readout);
        button->setText(type == Qt::UpArrow ? QStringLiteral("\u25B2") : QStringLiteral("\u25BC"));
        QFont f = button->font();
        f.setPointSizeF(qMax(6.0, f.pointSizeF() * 0.7));
        button->setFont(f);
        button->setStyleSheet(QStringLiteral("QToolButton { color: #F28C00; padding: 0px; }"));
        button->setFocusPolicy(Qt::NoFocus);
        button->setAutoRepeat(true);
        button->setFixedSize(18, 14);
        button->setVisible(false);
        connect(button, &QToolButton::clicked, this, [this, dir]() { tuneRigByStep(dir, m_rigDigitPower); });
        return button;
    };
    m_btnRigDigitUp = makeArrow(Qt::UpArrow, 1);
    m_btnRigDigitDown = makeArrow(Qt::DownArrow, -1);
    layout->addWidget(m_btnRigDigitUp, 0, 1, Qt::AlignLeft | Qt::AlignTop);
    layout->addWidget(m_btnRigDigitDown, 1, 1, Qt::AlignLeft | Qt::AlignTop);
    layout->addWidget(unit, 2, 1, Qt::AlignLeft | Qt::AlignBottom);
    layout->addWidget(m_btnTune, 0, 2, 3, 1, Qt::AlignVCenter);
    layout->addWidget(m_lblRigReadoutPower, 0, 3, Qt::AlignLeft | Qt::AlignVCenter);
    layout->addWidget(m_lblRigReadoutSwr, 1, 3, Qt::AlignLeft | Qt::AlignVCenter);
    layout->addWidget(m_lblRigReadoutAlc, 2, 3, Qt::AlignLeft | Qt::AlignVCenter);
    setupManualFrequencyAndQuickBands(layout, readout);
    layout->setColumnStretch(0, 1);
    layout->setColumnMinimumWidth(3, m_lblRigReadoutPower->fontMetrics().horizontalAdvance(uiText("rig_readout_power", "PWR %1 W").arg(100)) + 4);
    readout->setToolTip(uiText("rig_readout_tooltip", "Dial frequency read from the transceiver by CAT. During transmission the output power, SWR and ALC reported by the transceiver are shown; afterwards the last reading stays visible in grey. -- means the transceiver does not report the value."));
    m_lcdRigReadoutFrequency->setToolTip(uiText("rig_readout_digit_tooltip", "Dial frequency read by CAT. Click a digit, then change it with the arrow keys Up/Down or the small arrows; Left/Right selects the next digit, Esc ends. Ctrl + mouse wheel changes the band. Double-click enters a frequency (MHz, kHz or Hz). Not possible while transmitting."));
    m_lcdRigReadoutFrequency->setFocusPolicy(Qt::ClickFocus);
    m_lcdRigReadoutFrequency->installEventFilter(this);
    m_lcdRigReadoutFrequency->setCursor(Qt::PointingHandCursor);
    m_rigTuneTimer = new QTimer(this);
    m_rigTuneTimer->setSingleShot(true);
    m_rigTuneTimer->setInterval(150);
    connect(m_rigTuneTimer, &QTimer::timeout, this, [this]() {
        if (m_rigTuneTargetHz > 0.0 && qsyOrSetManual(m_rigTuneTargetHz, QStringLiteral("frequency display"))) {
            m_rigTuneHoldUntilMs = QDateTime::currentMSecsSinceEpoch() + 1500;
        } else {
            m_rigTuneTargetHz = 0.0;
        }
        updateRigReadout();
    });
    m_grpRigReadout = group;
    rebuildQuickBandButtons();
}

bool MainWindow::tuneRigTo(double frequencyHz, const QString &reason)
{
    if (frequencyHz < 100000.0 || frequencyHz > 11000000000.0 || m_rigController == nullptr) return false;
    if (!m_settings.hamlibCatEnabled) {
        appendLog(QStringLiteral("QSY to %1 not possible: CAT is disabled.").arg(formatRigFrequency(frequencyHz)));
        return false;
    }
    if (m_txRunning || m_txPreparationPending) {
        appendLog(QStringLiteral("QSY to %1 refused: transmitting.").arg(formatRigFrequency(frequencyHz)));
        return false;
    }
    if (!m_rigController->isConnected()) invokeRigConfigureFromSettings();
    invokeRigSetFrequency(frequencyHz);
    appendLog(QStringLiteral("CAT QSY (%1): %2.").arg(reason, formatRigFrequency(frequencyHz)));
    return true;
}

// QLCDNumber digit geometry (as Qt draws it, qlcdnumber.cpp drawString):
// segment length from width and height, digits centred, small decimal points
// take two fifths of a segment.  Index 0 is the leftmost digit.
static void lcdDigitGeometry(const QLCDNumber *lcd, int *xOffset, int *xAdvance, int *segLen, int *yOffset)
{
    const int n = qMax(1, lcd->digitCount());
    const int digitSpace = lcd->smallDecimalPoint() ? 2 : 1;
    const int xSegLen = lcd->width() * 5 / (n * (5 + digitSpace) + digitSpace);
    const int ySegLen = lcd->height() * 5 / 12;
    *segLen = qMax(1, qMin(xSegLen, ySegLen));
    *xAdvance = *segLen * (5 + digitSpace) / 5;
    *xOffset = (lcd->width() - n * *xAdvance + *segLen / 5) / 2;
    *yOffset = (lcd->height() - *segLen * 2) / 2;
}

int MainWindow::rigDigitPowerAt(double x) const
{
    if (m_lcdRigReadoutFrequency == nullptr) return -1;
    int xOffset = 0, xAdvance = 1, segLen = 1, yOffset = 0;
    lcdDigitGeometry(m_lcdRigReadoutFrequency, &xOffset, &xAdvance, &segLen, &yOffset);
    const int n = qMax(1, m_lcdRigReadoutFrequency->digitCount());
    const int cell = qBound(0, int(std::floor((x - xOffset) / qMax(1, xAdvance))), n - 1);
    return qBound(0, n - 1 - cell, 9);
}

void MainWindow::tuneRigByStep(int notches, int power)
{
    if (m_lcdRigReadoutFrequency == nullptr || notches == 0 || power < 0 || m_txRunning || m_txPreparationPending) return;
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    const bool pending = m_rigTuneTargetHz > 0.0 && (m_rigTuneTimer->isActive() || nowMs < m_rigTuneHoldUntilMs);
    const double base = pending ? m_rigTuneTargetHz : m_lastRigFrequencyHz;
    if (base <= 0.0) return;
    double step = 1.0;
    for (int i = 0; i < power; ++i) step *= 10.0;
    m_rigTuneTargetHz = qMax(100000.0, base + notches * step);
    m_rigTuneTimer->start();
    updateRigReadout();
}

// Ctrl + mouse wheel over the frequency display or the band buttons: next or
// previous preferred band (with a frequency for this mode).  The QSY goes out
// 400 ms after the last notch, so a fast spin sends one command.
void MainWindow::stepBandByWheel(int notches)
{
    if (ui == nullptr || ui->cmbMode == nullptr || m_txRunning || m_txPreparationPending) return;
    // One band per wheel gesture step: mice with smooth scrolling or acceleration send
    // several events (or large deltas) per notch, which jumped straight to the end.
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    if (nowMs - m_bandWheelLastStepMs < 250) return;
    m_bandWheelLastStepMs = nowMs;
    const QString mode = ui->cmbMode->currentText();
    QStringList bands;
    for (const QString &band : M3BandPolicy::preferredInBandOrder(m_settings.preferredBands))
        if (quickBandDialHz(mode, band) > 0.0) bands << band;
    if (bands.isEmpty()) return;
    const double dial = m_settings.hamlibCatEnabled ? m_lastRigFrequencyHz : m_manualDialHz;
    // The rig reports the new band only after the CAT readback: until then (2.5 s)
    // the band just commanded is the starting point, not the old readback.
    const bool sentRecently = !m_bandWheelSentBand.isEmpty() && nowMs - m_bandWheelSentMs < 2500;
    const QString from = !m_bandWheelTarget.isEmpty() ? m_bandWheelTarget
                         : sentRecently ? m_bandWheelSentBand : M3StandardFrequencies::bandOf(dial);
    int index = bands.indexOf(from);
    if (index < 0) index = notches > 0 ? -1 : bands.size();
    index = qBound(0, index + notches, bands.size() - 1);
    m_bandWheelTarget = bands.at(index);
    for (auto it = m_quickBandButtons.cbegin(); it != m_quickBandButtons.cend(); ++it)
        it.value()->setChecked(it.key() == m_bandWheelTarget);
    if (m_bandWheelTimer == nullptr) {
        m_bandWheelTimer = new QTimer(this);
        m_bandWheelTimer->setSingleShot(true);
        m_bandWheelTimer->setInterval(400);
        connect(m_bandWheelTimer, &QTimer::timeout, this, [this]() {
            const QString band = m_bandWheelTarget;
            m_bandWheelTarget.clear();
            const double dial = m_settings.hamlibCatEnabled ? m_lastRigFrequencyHz : m_manualDialHz;
            if (!band.isEmpty() && band != M3StandardFrequencies::bandOf(dial)) {
                m_bandWheelSentBand = band;
                m_bandWheelSentMs = QDateTime::currentMSecsSinceEpoch();
                quickBandSelected(band);
            } else {
                updateQuickBandButtons();
            }
        });
    }
    m_bandWheelTimer->start();
}

void MainWindow::selectRigDigit(int power)
{
    if (m_lcdRigReadoutFrequency == nullptr) return;
    if (m_rigDigitOverlay == nullptr) {
        m_rigDigitOverlay = new QWidget(m_lcdRigReadoutFrequency);
        m_rigDigitOverlay->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_rigDigitOverlay->installEventFilter(this);
    }
    m_rigDigitPower = power;
    layoutRigDigitMarkers();
}

void MainWindow::layoutRigDigitMarkers()
{
    if (m_lcdRigReadoutFrequency == nullptr) return;
    const bool on = m_rigDigitPower >= 0;
    if (m_btnRigDigitUp != nullptr) m_btnRigDigitUp->setVisible(on);
    if (m_btnRigDigitDown != nullptr) m_btnRigDigitDown->setVisible(on);
    if (m_rigDigitOverlay == nullptr) return;
    m_rigDigitOverlay->setVisible(on);
    if (!on) return;
    // An orange bar under the digit; nothing covers the digit itself.
    int xOffset = 0, xAdvance = 1, segLen = 1, yOffset = 0;
    lcdDigitGeometry(m_lcdRigReadoutFrequency, &xOffset, &xAdvance, &segLen, &yOffset);
    const int n = qMax(1, m_lcdRigReadoutFrequency->digitCount());
    const int cell = qBound(0, n - 1 - m_rigDigitPower, n - 1);
    const int x = xOffset + cell * xAdvance;
    const int barH = 3;
    const int y = qMin(m_lcdRigReadoutFrequency->height() - barH, yOffset + 2 * segLen + 1);
    m_rigDigitOverlay->setGeometry(x, y, qMax(4, segLen + segLen / 5), barH);
    m_rigDigitOverlay->raise();
    m_rigDigitOverlay->update();
}

void MainWindow::promptRigFrequency()
{
    if (m_txRunning || m_txPreparationPending) {
        appendLog(QStringLiteral("QSY refused: transmitting."));
        return;
    }
    const double current = m_lastRigFrequencyHz > 0.0 ? m_lastRigFrequencyHz : 14078000.0;
    bool ok = false;
    const QString input = QInputDialog::getText(this, uiText("rig_set_frequency_title", "Set frequency"),
                                                uiText("rig_set_frequency_label", "Dial frequency (e.g. 14.078 MHz, 14078 kHz or 14078000 Hz):"),
                                                QLineEdit::Normal, QString::number(current / 1000000.0, 'f', 6), &ok);
    if (!ok) return;
    const double hz = M3StandardFrequencies::parseFrequency(input);
    if (hz <= 0.0) {
        appendLog(QStringLiteral("Invalid frequency: %1").arg(input));
        return;
    }
    if (!m_settings.hamlibCatEnabled) {
        setManualDialFrequency(hz, QStringLiteral("entered"));
    } else if (tuneRigTo(hz, QStringLiteral("entered"))) {
        m_rigTuneTargetHz = hz;
        m_rigTuneHoldUntilMs = QDateTime::currentMSecsSinceEpoch() + 1500;
        updateRigReadout();
    }
}

void MainWindow::updateRigReadout()
{
    if (m_grpRigReadout == nullptr || m_rigReadoutWidget == nullptr) return;
    // The readout sits in the Frequency area above the side tabs (all modes).
    QWidget *host = m_frequencyReadoutSlot != nullptr ? m_frequencyReadoutSlot : m_grpRigReadout;
    if (m_rigReadoutWidget->parentWidget() != host) {
        auto *hostLayout = qobject_cast<QBoxLayout *>(host->layout());
        if (hostLayout != nullptr) hostLayout->insertWidget(0, m_rigReadoutWidget);
    }
    // Without CAT the readout shows the entered frequency (and its field).
    m_rigReadoutWidget->setVisible(true);
    m_grpRigReadout->setVisible(host == m_grpRigReadout);
    for (QLabel *meter : {m_lblRigReadoutPower, m_lblRigReadoutSwr, m_lblRigReadoutAlc})
        if (meter != nullptr) meter->setVisible(m_settings.hamlibCatEnabled);
    updateQuickBandButtons();

    if (m_lcdRigReadoutFrequency != nullptr) {
        // While a QSY from the readout is on its way, show its target.
        const bool tuning = m_rigTuneTargetHz > 0.0 &&
                            ((m_rigTuneTimer != nullptr && m_rigTuneTimer->isActive()) ||
                             QDateTime::currentMSecsSinceEpoch() < m_rigTuneHoldUntilMs);
        if (!tuning) m_rigTuneTargetHz = 0.0;
        const double shownHz = m_settings.hamlibCatEnabled ? m_lastRigFrequencyHz : m_manualDialHz;
        const qint64 hz = qRound64(tuning ? m_rigTuneTargetHz : shownHz);
        QString text = QStringLiteral("--.---.---");
        int digits = 8;
        if (hz > 0) {
            text = QStringLiteral("%1.%2.%3")
                       .arg(hz / 1000000)
                       .arg((hz / 1000) % 1000, 3, 10, QLatin1Char('0'))
                       .arg(hz % 1000, 3, 10, QLatin1Char('0'));
            digits = qMax(8, text.size() - 2);
        }
        if (m_lcdRigReadoutFrequency->digitCount() != digits) m_lcdRigReadoutFrequency->setDigitCount(digits);
        m_lcdRigReadoutFrequency->display(text);
    }

    if (m_lblRigReadoutPower != nullptr && m_lblRigReadoutSwr != nullptr) {
        const QString power = m_rigTxWatts < 0.0
            ? QStringLiteral("--")
            : QString::number(m_rigTxWatts, 'f', m_rigTxWatts < 10.0 ? 1 : 0);
        const QString swr = m_rigTxSwr < 1.0 ? QStringLiteral("--") : QString::number(m_rigTxSwr, 'f', 1);
        m_lblRigReadoutPower->setText(uiText("rig_readout_power", "PWR %1 W").arg(power));
        m_lblRigReadoutSwr->setText(uiText("rig_readout_swr", "SWR %1").arg(swr));
        // Red while transmitting, grey for the last reading after TX.
        M3Ui::setSemanticRole(m_lblRigReadoutPower,
                                    m_rigTxMeterActive ? QStringLiteral("negative") : QStringLiteral("muted"));
        QString swrRole = m_rigTxMeterActive ? QStringLiteral("positive") : QStringLiteral("muted");
        if (m_rigTxSwr >= 3.0) swrRole = QStringLiteral("negative");
        else if (m_rigTxSwr >= 2.0) swrRole = QStringLiteral("warning");
        M3Ui::setSemanticRole(m_lblRigReadoutSwr, swrRole);
    }
    if (m_lblRigReadoutAlc != nullptr) {
        // Hamlib reports ALC on a 0..1 scale; shown in percent of full scale.
        // Digital modes want little or no ALC action: yellow from half scale.
        const QString alc = m_rigTxAlc < 0.0 ? QStringLiteral("--") : QString::number(qRound(m_rigTxAlc * 100.0));
        m_lblRigReadoutAlc->setText(uiText("rig_readout_alc", "ALC %1 %").arg(alc));
        QString alcRole = m_rigTxMeterActive ? QStringLiteral("positive") : QStringLiteral("muted");
        if (m_rigTxAlc >= 0.5) alcRole = QStringLiteral("warning");
        M3Ui::setSemanticRole(m_lblRigReadoutAlc, alcRole);
    }
}

void MainWindow::handleRigFrequencyChanged(double frequencyHz)
{
    const double previousFrequencyHz = m_lastRigFrequencyHz;
    if (frequencyHz <= 0.0) return;   // no reading: keep the last one
    {
        const QString fromBand = M3StandardFrequencies::bandOf(previousFrequencyHz);
        const QString toBand = M3StandardFrequencies::bandOf(frequencyHz);
        // Also a QSY between two places outside the amateur bands (different 100 kHz bucket).
        if (previousFrequencyHz > 0.0 && txBandKey(previousFrequencyHz) != txBandKey(frequencyHz)) abortTxForBandChange(fromBand, toBand);
    }
    m_lastRigFrequencyHz = frequencyHz;
    if (!m_lastRigPttOn && !m_ftSplitPreparedForTx) {
        const double previousRxDialHz = m_lastRxDialHz;
        m_lastRxDialHz = frequencyHz;
        notePskDialChange(previousRxDialHz, frequencyHz);
    }
    if (m_ft8RxDecoder) m_ft8RxDecoder->setRadioFrequencyHz(frequencyHz);
    if (previousFrequencyHz > 0 && qAbs(frequencyHz - previousFrequencyHz) >= 1.0 &&
        m_settings.cwSkimmerEnabled && ui->cmbMode->currentText() == CwDecoder::modeName()) {
        invokeRxDecoder(m_cwDecoder, &CwDecoder::resetBandSkimmer);
        if (m_waterfallWidget) m_waterfallWidget->clearSkimmer();
    }

    if (previousFrequencyHz > 0 && qAbs(frequencyHz - previousFrequencyHz) >= 1.0 &&
        m_settings.rttyMultiDecodeEnabled && ui->cmbMode->currentText() == RttyDecoder::modeName()) {
        invokeRxDecoder(m_rttyMultiDecoder, &RttyMultiDecoder::reset);
        m_rttySkimmerSpots.clear();
        if (m_waterfallWidget) m_waterfallWidget->clearSkimmer();
    }

    if (bandFromFrequencyHz(previousFrequencyHz) != bandFromFrequencyHz(frequencyHz)) {
        restoreTxLevelForContext();
        updateQsoFormBands();
    }
    syncRigSideband();

    // The CQ calls stand over audio frequencies: a new dial frequency - another
    // band, a QSY - makes them wrong (as in JTDX).
    if (previousFrequencyHz > 0 && qAbs(frequencyHz - previousFrequencyHz) >= 50.0 &&
        !m_ft8WaterfallCallouts.isEmpty()) {
        m_ft8WaterfallCallouts.clear();
        updateFt8WaterfallOverlays();
    }

    const QString band = ftBandFromFrequencyHz(frequencyHz);
    bool ftBandChanged = false;
    if (!band.isEmpty()) {
        if (m_cmbFt8Band != nullptr && m_cmbFt8Band->currentText() != band) {
            const int idx = m_cmbFt8Band->findText(band);
            if (idx >= 0) {
                const QSignalBlocker blockBand(m_cmbFt8Band);
                m_cmbFt8Band->setCurrentIndex(idx);
                m_settings.ft8Band = band;
                refreshFt8StandardMessages();
                ftBandChanged = true;
            }
        }
    }

    // Keep the runtime log useful without printing every 1 Hz tuning step:
    // record the initial CAT read, substantial QSYs, and every band change.
    if (previousFrequencyHz <= 0.0 || qAbs(frequencyHz - previousFrequencyHz) >= 1000.0 || ftBandChanged) {
        QString message = QStringLiteral("CAT frequency readback: %1").arg(formatRigFrequency(frequencyHz));
        if (!band.isEmpty()) {
            message += QStringLiteral(" — band %1").arg(band);
        }
        if (ftBandChanged) {
            message += QStringLiteral(" — FT band synchronized");
        }
        appendLog(message);
    }

    // JS8 band activity belongs to one dial frequency.
    if (previousFrequencyHz > 0 && qAbs(frequencyHz - previousFrequencyHz) >= 1000.0 && !m_js8Activity.isEmpty()) {
        m_js8Activity.clear();
        m_js8Commands.clear();
        js8RefreshActivity();
    }
    updateJs8BandFromCat(frequencyHz);
    followCatForModeBands(frequencyHz);
    updateFtBandFrequencyUi();
    updateRigControlStatusUi();
    updateRttyContestBandFromCat();
    updateQuickBandButtons();
    schedulerWsprTxTryArm();
}

void MainWindow::handleRigStatusChanged(const QString &status)
{
    Q_UNUSED(status)
    updateRigControlStatusUi();
    updateRttyContestBandFromCat();
}


QString MainWindow::stationCallsign() const
{
    return m_settings.textMyCallsign.trimmed().toUpper();
}

// The operator's own call at a club / special-event station; else the station call.
QString MainWindow::operatorCallsign() const
{
    const QString op = m_settings.textOperatorCall.trimmed().toUpper();
    return op.isEmpty() ? stationCallsign() : op;
}

QString MainWindow::stationLocator() const
{
    return m_settings.textMyLocator.trimmed().toUpper();
}

bool MainWindow::stationIdentityReady(QString *reason) const
{
    const QString call = stationCallsign();
    const QString locator = stationLocator();
    if (call.isEmpty()) {
        if (reason != nullptr) {
            *reason = uiText("station_identity_missing_call", "Set My Call in Settings -> User/QTH before using TX/PTT or moving the rotator.");
        }
        return false;
    }
    if (locator.isEmpty()) {
        if (reason != nullptr) {
            *reason = uiText("station_identity_missing_locator", "Set My Locator in Settings -> User/QTH before using TX/PTT or moving the rotator.");
        }
        return false;
    }
    QPointF homeLonLat;
    if (!QsoMapWidget::maidenheadToLonLat(locator, &homeLonLat)) {
        if (reason != nullptr) {
            *reason = uiText("station_identity_invalid_locator", "My Locator in Settings -> User/QTH is not a valid Maidenhead locator.");
        }
        return false;
    }
    return true;
}

QString MainWindow::bandFromFrequencyHz(double frequencyHz) const
{
    // One band table for display, logging and the TX permission.
    return frequencyHz > 0.0 ? M3StandardFrequencies::bandOf(frequencyHz) : QString();
}

double MainWindow::ftStandardFrequencyHz(const QString &modeName, const QString &band) const
{
    if (Js8Mode::isMode(modeName)) return M3StandardFrequencies::dialHz(QStringLiteral("JS8"), band);
    const bool ft4 = Ft8Mode::profileForMode(modeName).shortLabel.compare(QStringLiteral("FT4"), Qt::CaseInsensitive) == 0 ||
                     modeName.compare(QStringLiteral("FT4"), Qt::CaseInsensitive) == 0;
    // FT4 falls back to the FT8 frequency on bands without an FT4 entry.
    const double ft4Hz = ft4 ? M3StandardFrequencies::dialHz(QStringLiteral("FT4"), band) : 0.0;
    return ft4Hz > 0.0 ? ft4Hz : M3StandardFrequencies::dialHz(QStringLiteral("FT8"), band);
}

QString MainWindow::ftBandFromFrequencyHz(double frequencyHz) const
{
    return bandFromFrequencyHz(frequencyHz);
}

bool MainWindow::isFtFrequencyOnStandardSlot(double frequencyHz, const QString &modeName, const QString &band) const
{
    const double standard = ftStandardFrequencyHz(modeName, band);
    if (frequencyHz <= 0.0 || standard <= 0.0) {
        return false;
    }
    return qAbs(frequencyHz - standard) <= 1000.0;
}

void MainWindow::updateFtBandFrequencyUi()
{
    if (m_cmbFt8Band == nullptr) {
        return;
    }
    const QString modeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    const QString band = m_cmbFt8Band->currentText();
    const double standard = ftStandardFrequencyHz(modeName, band);
    const bool haveCat = m_lastRigFrequencyHz > 0.0;
    if (m_ft8RxDecoder) {
        const bool connected = m_rigController && m_rigController->isConnected();
        m_ft8RxDecoder->setRadioFrequencyHz(connected ? m_lastRigFrequencyHz : standard);
    }
    const bool onSlot = haveCat && isFtFrequencyOnStandardSlot(m_lastRigFrequencyHz, modeName, band);

    if (m_lblFt8BandStatus != nullptr) {
        const QString stdText = standard > 0.0 ? formatRigFrequency(standard) : QStringLiteral("--");
        QString text = uiText("ft_standard_frequency", "Standard FT frequency") + QStringLiteral(": ") + stdText;
        if (haveCat) {
            // With CAT enabled the readout above already shows the dial frequency.
            if (!m_settings.hamlibCatEnabled) {
                text += QStringLiteral(" — CAT: ") + formatRigFrequency(m_lastRigFrequencyHz);
            }
            if (!onSlot) {
                text += QStringLiteral(" — ") + uiText("off_ft_standard_frequency", "off standard FT frequency");
            }
        }
        m_lblFt8BandStatus->setText(text);
        m_lblFt8BandStatus->setStyleSheet(QStringLiteral("font-weight: 500;"));
        M3Ui::setSemanticRole(m_lblFt8BandStatus,
                                    onSlot || !haveCat ? QStringLiteral("positive")
                                                      : QStringLiteral("negative"));
    }
    m_cmbFt8Band->setStyleSheet(haveCat && !onSlot ? QStringLiteral("font-weight: 500;") : QString());
    M3Ui::setSemanticRole(m_cmbFt8Band,
                                haveCat && !onSlot ? QStringLiteral("negative") : QString());
}

void MainWindow::qsyRigToSelectedFtBand(bool modeChange)
{
    if (m_cmbFt8Band == nullptr) {
        return;
    }
    const QString modeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    const QString band = m_cmbFt8Band->currentText();
    const double targetHz = ftStandardFrequencyHz(modeName, band);
    if (targetHz <= 0.0) {
        appendLog(QStringLiteral("%1: no standard FT frequency configured for %2.").arg(modeName, band));
        return;
    }
    if (!m_settings.hamlibCatEnabled) {
        // Without CAT the displayed dial frequency follows (as in WSJT-X); the operator tunes the rig.
        if (modeChange && m_manualDialHz <= 0.0) return;   // no dial frequency entered yet
        if (m_manualDialHz > 0.0 && qAbs(m_manualDialHz - targetHz) < 1.0) return;
        setManualDialFrequency(targetHz, QStringLiteral("%1 %2").arg(modeName, band));
        return;
    }
    if (m_rigController == nullptr) return;
    if (m_rigController != nullptr && !m_rigController->isConnected()) {
        // Queue CAT configuration before the frequency write.  Queued calls to
        // the rig controller are processed in order, so selecting an FT band
        // also tunes a freshly-enabled rig without requiring a separate Test CAT.
        invokeRigConfigureFromSettings();
    }
    invokeRigSetFrequency(targetHz);
    appendLog(QStringLiteral("%1 CAT QSY queued: %2 -> %3.").arg(modeName, band, formatRigFrequency(targetHz)));
}



void MainWindow::setupBandSchedulerTab()
{
    if (ui == nullptr || ui->tabModeSettings == nullptr || ui->modeTabLayout == nullptr ||
        m_tabBandScheduler != nullptr) {
        return;
    }

    QWidget *schedulerBox = new QWidget(ui->tabModeSettings);
    m_tabBandScheduler = schedulerBox;

    QVBoxLayout *layout = new QVBoxLayout(schedulerBox);
    layout->setContentsMargins(8, 6, 8, 6);
    layout->setSpacing(4);

    m_lblBandSchedulerMode = new QLabel(schedulerBox);
    m_lblBandSchedulerMode->setWordWrap(true);
    layout->addWidget(m_lblBandSchedulerMode);

    QHBoxLayout *controls = new QHBoxLayout();
    controls->setContentsMargins(0, 0, 0, 0);
    controls->setSpacing(6);

    m_chkBandSchedulerEnabled = new QCheckBox(schedulerBox);
    controls->addWidget(m_chkBandSchedulerEnabled, 1);

    m_btnBandSchedulerSettings = new QPushButton(schedulerBox);
    m_btnBandSchedulerSettings->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    controls->addWidget(m_btnBandSchedulerSettings, 0);

    layout->addLayout(controls);

    m_lblBandSchedulerHint = nullptr;

    ui->modeTabLayout->addWidget(m_tabBandScheduler, 0);

    connect(m_chkBandSchedulerEnabled, &QCheckBox::toggled, this, [this](bool checked) {
        setBandSchedulerEnabledForMode(activeSchedulerModeGroup(), checked);
    });
    connect(m_btnBandSchedulerSettings, &QPushButton::clicked, this, &MainWindow::showBandSchedulerDialog);

    const QString modeName = (ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QString();
    updateBandSchedulerTabForMode(modeName);
}

void MainWindow::updateBandSchedulerTabForMode(const QString &modeName)
{
    const QString currentMode = modeName.trimmed().isEmpty() && ui != nullptr && ui->cmbMode != nullptr
                                ? ui->cmbMode->currentText()
                                : modeName.trimmed();
    const QString group = schedulerModeGroup(currentMode);
    if (m_tabBandScheduler != nullptr) {
        m_tabBandScheduler->setVisible(!group.isEmpty());
    }
    if (group.isEmpty()) {
        return;
    }
    const bool enabledForMode = isBandSchedulerEnabledForMode(group);
    QString statusText;
    if (m_hasPendingScheduledQsy) {
        statusText = uiText("scheduler_status_pending", "Scheduler: pending QSY to %1.")
                         .arg(scheduledQsyDescription(m_pendingScheduledQsy));
    } else if (enabledForMode) {
        // Next entry still to come (today, then tomorrow) so a test run can be followed.
        const QDateTime now = QDateTime::currentDateTimeUtc();
        const QTime minute(now.time().hour(), now.time().minute());
        const ScheduledQsyEntry *next = nullptr;
        QDate nextDate;
        const QList<ScheduledQsyEntry> entries = schedulerEntries();
        for (int day = 0; day < 2 && next == nullptr; ++day) {
            const QDate date = now.date().addDays(day);
            for (const ScheduledQsyEntry &entry : entries) {
                if (!entry.enabled || !entry.runsOn(date) || (day == 0 && entry.timeUtc <= minute) ||
                    !shouldRunScheduledQsyForMode(entry.mode)) {
                    continue;
                }
                if (next == nullptr || entry.timeUtc < next->timeUtc) {
                    next = &entry;
                    nextDate = date;
                }
            }
        }
        statusText = next != nullptr
            ? uiText("scheduler_status_next", "QSY plan on. Next: %1 UTC %2.")
                  .arg(nextDate == now.date() ? next->timeUtc.toString(QStringLiteral("HH:mm"))
                                              : nextDate.toString(Qt::ISODate) + QLatin1Char(' ') + next->timeUtc.toString(QStringLiteral("HH:mm")),
                       scheduledQsyDescription(*next))
            : uiText("scheduler_status_no_next", "QSY plan on. No further entry.");
    } else {
        statusText = uiText("scheduler_status_off", "QSY plan off.");
    }

    if (m_lblBandSchedulerMode != nullptr) {
        m_lblBandSchedulerMode->setText(statusText);
    }
    if (m_chkBandSchedulerEnabled != nullptr) {
        const QSignalBlocker blocker(m_chkBandSchedulerEnabled);
        m_chkBandSchedulerEnabled->setText(uiText("scheduler_enable_plan", "Run QSY plan"));
        m_chkBandSchedulerEnabled->setToolTip(uiText("scheduler_enable_plan_tooltip", "When enabled, m³ follows the UTC QSY plan in all modes: each entry switches mode, band and rig frequency. It never starts TX and waits for TX/QSO end."));
        m_chkBandSchedulerEnabled->setChecked(enabledForMode);
        m_chkBandSchedulerEnabled->setEnabled(!group.isEmpty());
    }
    if (m_btnBandSchedulerSettings != nullptr) {
        m_btnBandSchedulerSettings->setText(uiText("scheduler_settings_button", "Settings..."));
        m_btnBandSchedulerSettings->setToolTip(uiText("scheduler_settings_tooltip", "Open the daily UTC band/frequency plan. FT4/FT8 entries can use the standard frequencies for the selected band."));
    }
    if (m_lblBandSchedulerHint != nullptr) {
        m_lblBandSchedulerHint->setText(uiText("scheduler_safe_qsy_hint", "Scheduled QSY waits for TX/QSO to finish. Auto CQ and Auto QSO remain enabled."));
    }
}


void MainWindow::updateDspTabForMode(const QString &modeName)
{
    if (m_tabDspSettings == nullptr || ui == nullptr || ui->sideTabWidget == nullptr) {
        return;
    }

    const QString key = dspModeKeyForModeName(modeName);
    const bool ftMode = Ft8Mode::isFamilyMode(modeName);
    const bool showTab = !ftMode && !key.isEmpty();
    const int tabIndex = ui->sideTabWidget->indexOf(m_tabDspSettings);
    if (tabIndex >= 0) {
        ui->sideTabWidget->tabBar()->setTabVisible(tabIndex, showTab);
        if (!showTab && ui->sideTabWidget->currentIndex() == tabIndex) {
            const int modeIndex = ui->tabModeSettings != nullptr
                ? ui->sideTabWidget->indexOf(ui->tabModeSettings)
                : -1;
            ui->sideTabWidget->setCurrentIndex(modeIndex >= 0 ? modeIndex : 0);
        }
    }
    if (!showTab) {
        return;
    }

    if (m_grpDspCore != nullptr) m_grpDspCore->setTitle(uiText("dsp_core_group", "Common RX conditioning"));
    if (m_grpDspRtty != nullptr) m_grpDspRtty->setTitle(uiText("dsp_rtty_group", "RTTY contest DSP"));
    if (m_grpDspBpsk != nullptr) m_grpDspBpsk->setTitle(uiText("dsp_psk_group", "PSK coherent tracking"));
    if (m_grpDspImage != nullptr) m_grpDspImage->setTitle(uiText("dsp_image_group", "Image-mode denoise"));
    if (m_chkDspSoftwareAgc != nullptr) m_chkDspSoftwareAgc->setText(uiText("dsp_software_agc", "Software AGC"));
    if (m_chkDspNoiseReduction != nullptr) m_chkDspNoiseReduction->setText(uiText("dsp_noise_reduction", "Noise reduction"));
    if (m_chkDspAdaptiveLineEnhancer != nullptr) m_chkDspAdaptiveLineEnhancer->setText(uiText("dsp_adaptive_line_enhancer", "Adaptive line enhancer (LMS)"));
    if (m_chkRttyMultiDecode != nullptr) m_chkRttyMultiDecode->setText(uiText("rtty_multi_decode", "Skimmer"));
    if (m_chkRttyWaterfallTextOverlay != nullptr) m_chkRttyWaterfallTextOverlay->setText(uiText("rtty_waterfall_text_overlay", "Show decoded text on waterfall"));
    if (m_chkDspBpskCoherentTracking != nullptr) m_chkDspBpskCoherentTracking->setText(uiText("dsp_bpsk_coherent_tracking", "Costas + timing tracking"));
    if (m_chkDspImageWaveletDenoise != nullptr) m_chkDspImageWaveletDenoise->setText(uiText("dsp_wavelet_denoise", "Wavelet-style soft denoise"));

    const bool rttyMode = key == QStringLiteral("RTTY");
    const bool bpskMode = key == QStringLiteral("BPSK31");
    const bool cwMode = key == QStringLiteral("CW");
    const bool imageMode = key == QStringLiteral("WEFAX") || key == QStringLiteral("SSTV");
    const bool aleAvailable = cwMode || rttyMode;

    if (m_lblDspMode != nullptr) {
        m_lblDspMode->setText(uiText("dsp_current_mode", "DSP options for: %1").arg(modeName));
    }
    if (m_grpDspRtty != nullptr) m_grpDspRtty->setVisible(rttyMode);
    if (m_grpDspBpsk != nullptr) m_grpDspBpsk->setVisible(bpskMode);
    if (m_grpDspImage != nullptr) m_grpDspImage->setVisible(imageMode);
    if (m_chkDspAdaptiveLineEnhancer != nullptr) m_chkDspAdaptiveLineEnhancer->setVisible(aleAvailable);

    const QSignalBlocker b0(m_chkDspSoftwareAgc);
    const QSignalBlocker b1(m_chkDspNoiseReduction);
    const QSignalBlocker b2(m_chkDspAdaptiveLineEnhancer);
    const QSignalBlocker b5(m_chkRttyMultiDecode);
    const QSignalBlocker b6a(m_chkRttyWaterfallTextOverlay);
    const QSignalBlocker b9(m_spinRttyMaxDecoders);
    const QSignalBlocker b10(m_chkDspBpskCoherentTracking);
    const QSignalBlocker b11(m_chkDspImageWaveletDenoise);

    if (m_chkDspSoftwareAgc != nullptr) m_chkDspSoftwareAgc->setChecked(dspAgcEnabledForModeKey(key));
    if (m_chkDspNoiseReduction != nullptr) m_chkDspNoiseReduction->setChecked(dspNoiseReductionEnabledForModeKey(key));
    if (m_chkDspAdaptiveLineEnhancer != nullptr) {
        m_chkDspAdaptiveLineEnhancer->setChecked(cwMode ? m_settings.cwAdaptiveLineEnhancerEnabled
                                                         : (rttyMode ? m_settings.rttyAdaptiveLineEnhancerEnabled : false));
    }
    if (m_chkRttyMultiDecode != nullptr) m_chkRttyMultiDecode->setChecked(m_settings.rttyMultiDecodeEnabled);
    if (m_chkRttyWaterfallTextOverlay != nullptr) m_chkRttyWaterfallTextOverlay->setChecked(m_settings.rttyWaterfallTextOverlayEnabled);
    if (m_spinRttyMaxDecoders != nullptr) m_spinRttyMaxDecoders->setValue(qBound(2, m_settings.rttyMaxParallelDecoders, 16));
    if (m_chkDspBpskCoherentTracking != nullptr) m_chkDspBpskCoherentTracking->setChecked(m_settings.bpsk31CoherentTrackingEnabled);
    if (m_chkDspImageWaveletDenoise != nullptr) {
        m_chkDspImageWaveletDenoise->setChecked(key == QStringLiteral("WEFAX") ? m_settings.weatherFaxWaveletDenoiseEnabled
                                                                               : m_settings.sstvWaveletDenoiseEnabled);
    }

    const bool multi = m_settings.rttyMultiDecodeEnabled;
    if (m_spinRttyMaxDecoders != nullptr) m_spinRttyMaxDecoders->setEnabled(multi);
}


QString MainWindow::dspModeKeyForModeName(const QString &modeName) const
{
    const QString mode = modeName.trimmed();
    if (mode == WeatherFaxDecoder::modeName()) return QStringLiteral("WEFAX");
    if (mode == SstvModeDefinition::modeName() || mode == SstvDecoder::modeName()) return QStringLiteral("SSTV");
    if (mode == RttyDecoder::modeName()) return QStringLiteral("RTTY");
    if (mode == Bpsk31Decoder::modeName()) return QStringLiteral("BPSK31");
    if (mode == MfskDecoder::modeName()) return QStringLiteral("MFSK");
    if (mode == CwDecoder::modeName()) return QStringLiteral("CW");
    if (mode == HellschreiberDecoder::modeName()) return QStringLiteral("HELL");
    return QString();
}

bool MainWindow::dspNoiseReductionEnabledForModeKey(const QString &modeKey) const
{
    const QString key = modeKey.trimmed().toUpper();
    if (key == QStringLiteral("WEFAX")) return m_settings.weatherFaxNoiseReductionEnabled;
    if (key == QStringLiteral("SSTV")) return m_settings.sstvNoiseReductionEnabled;
    if (key == QStringLiteral("RTTY")) return m_settings.rttyNoiseReductionEnabled;
    if (key == QStringLiteral("BPSK31")) return m_settings.bpsk31NoiseReductionEnabled;
    if (key == QStringLiteral("MFSK")) return m_settings.mfskNoiseReductionEnabled;
    if (key == QStringLiteral("CW")) return m_settings.cwNoiseReductionEnabled;
    if (key == QStringLiteral("HELL")) return m_settings.hellNoiseReductionEnabled;
    return false;
}

bool MainWindow::dspAgcEnabledForModeKey(const QString &modeKey) const
{
    const QString key = modeKey.trimmed().toUpper();
    if (key == QStringLiteral("WEFAX")) return m_settings.weatherFaxAgcEnabled;
    if (key == QStringLiteral("SSTV")) return m_settings.sstvAgcEnabled;
    if (key == QStringLiteral("RTTY")) return m_settings.rttyAgcEnabled;
    if (key == QStringLiteral("BPSK31")) return m_settings.bpsk31AgcEnabled;
    if (key == QStringLiteral("MFSK")) return m_settings.mfskAgcEnabled;
    if (key == QStringLiteral("CW")) return false;
    if (key == QStringLiteral("HELL")) return m_settings.hellAgcEnabled;
    return false;
}


void MainWindow::setDspNoiseReductionEnabledForModeKey(const QString &modeKey, bool enabled)
{
    const QString key = modeKey.trimmed().toUpper();
    if (key == QStringLiteral("WEFAX")) m_settings.weatherFaxNoiseReductionEnabled = enabled;
    else if (key == QStringLiteral("SSTV")) m_settings.sstvNoiseReductionEnabled = enabled;
    else if (key == QStringLiteral("RTTY")) m_settings.rttyNoiseReductionEnabled = enabled;
    else if (key == QStringLiteral("BPSK31")) m_settings.bpsk31NoiseReductionEnabled = enabled;
    else if (key == QStringLiteral("MFSK")) m_settings.mfskNoiseReductionEnabled = enabled;
    else if (key == QStringLiteral("CW")) m_settings.cwNoiseReductionEnabled = enabled;
    else if (key == QStringLiteral("HELL")) m_settings.hellNoiseReductionEnabled = enabled;

    for (QCheckBox *check : m_dspNoiseReductionChecks.value(key)) {
        if (check != nullptr && check->isChecked() != enabled) {
            const QSignalBlocker blocker(check);
            check->setChecked(enabled);
        }
    }
}

void MainWindow::setDspAgcEnabledForModeKey(const QString &modeKey, bool enabled)
{
    const QString key = modeKey.trimmed().toUpper();
    if (key == QStringLiteral("WEFAX")) m_settings.weatherFaxAgcEnabled = enabled;
    else if (key == QStringLiteral("SSTV")) m_settings.sstvAgcEnabled = enabled;
    else if (key == QStringLiteral("RTTY")) m_settings.rttyAgcEnabled = enabled;
    else if (key == QStringLiteral("BPSK31")) m_settings.bpsk31AgcEnabled = enabled;
    else if (key == QStringLiteral("MFSK")) m_settings.mfskAgcEnabled = enabled;
    else if (key == QStringLiteral("CW")) m_settings.cwAgcEnabled = false;
    else if (key == QStringLiteral("HELL")) m_settings.hellAgcEnabled = enabled;

    for (QCheckBox *check : m_dspAgcChecks.value(key)) {
        if (check != nullptr && check->isChecked() != enabled) {
            const QSignalBlocker blocker(check);
            check->setChecked(enabled);
        }
    }
}

QString MainWindow::schedulerModeGroup(const QString &modeName) const
{
    // Every mode with a frequency-list entry (FT8 … WEFAX, WSPR) can be planned.
    return M3StandardFrequencies::listModeForName(modeName);
}

QString MainWindow::activeSchedulerModeGroup() const
{
    if (ui == nullptr || ui->cmbMode == nullptr) {
        return QString();
    }
    return schedulerModeGroup(ui->cmbMode->currentText());
}

bool MainWindow::isBandSchedulerEnabledForMode(const QString &modeName) const
{
    // One plan for all modes: an entry switches the mode itself.
    return !schedulerModeGroup(modeName).isEmpty() && m_settings.schedulerEnabled;
}

void MainWindow::setBandSchedulerEnabledForMode(const QString &, bool enabled)
{
    m_settings.schedulerEnabled = enabled;
    m_settings.schedulerQsyEnabledModes.clear();   // replaced by the master switch
    savePersistentSettings();

    if (m_chkBandSchedulerEnabled != nullptr) {
        const QSignalBlocker block(m_chkBandSchedulerEnabled);
        m_chkBandSchedulerEnabled->setChecked(enabled);
    }
    updateBandSchedulerTabForMode(ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString());
    appendLog(enabled ? uiText("scheduler_log_enabled", "QSY plan enabled.")
                      : uiText("scheduler_log_disabled", "QSY plan disabled."));
    if (enabled && m_ft8AutoModeEnabled)
        appendLog(uiText("scheduler_log_auto_tx_paused", "QSY plan on: automatic transmissions (JS8 heartbeat/CQ/replies, FT Auto QSO, WSPR beacon) are paused; manual TX stays possible."));
    if (enabled && m_chkWsprTx != nullptr && m_chkWsprTx->isChecked())
        wsprStopBeacon(QStringLiteral("QSY plan on"));
    if (!enabled) schedulerWsprTxEnd(QStringLiteral("QSY plan off"));
    else schedulerRestoreActiveWsprTx(QStringLiteral("plan on"));
}

QList<ScheduledQsyEntry> MainWindow::schedulerEntries() const
{
    return BandSchedulerDialog::deserializeEntries(m_settings.schedulerQsyPlanJson);
}

bool MainWindow::shouldRunScheduledQsyForMode(const QString &modeName) const
{
    if (!m_settings.schedulerEnabled || schedulerModeGroup(modeName).isEmpty()) {
        return false;
    }
    // The entry's mode must exist in this build (e.g. not a removed mode name).
    return ui != nullptr && ui->cmbMode != nullptr && ui->cmbMode->findText(modeName.trimmed()) >= 0;
}

QString MainWindow::scheduledQsyDescription(const ScheduledQsyEntry &entry) const
{
    return QStringLiteral("%1 %2 %3").arg(entry.mode.trimmed(),
                                          entry.band.trimmed(),
                                          formatRigFrequency(entry.frequencyHz));
}

bool MainWindow::canApplyScheduledQsyNow() const
{
    if (m_cwKeyReleaseFailed || m_cwSerialActive) return false;
    if (m_txRunning || m_txPreparationPending || m_ftTxWorkerRunning || m_lastRigPttOn ||
        m_ft8PendingTxArmed || m_pendingFt8PttKeyed) {
        return false;
    }
    if (m_ftSession.qsoActive) {
        return false;
    }
    return true;
}

void MainWindow::requestScheduledQsy(const ScheduledQsyEntry &entry, const QString &reason)
{
    if (entry.frequencyHz <= 0.0) {
        return;
    }
    if (!m_settings.hamlibCatEnabled) {
        appendLog(QStringLiteral("Scheduled QSY skipped: CAT is disabled (%1).").arg(scheduledQsyDescription(entry)));
        return;
    }

    m_pendingScheduledQsy = entry;
    m_hasPendingScheduledQsy = true;
    m_pendingScheduledQsyReason = reason;

    if (canApplyScheduledQsyNow()) {
        applyScheduledQsy(m_pendingScheduledQsy);
        m_hasPendingScheduledQsy = false;
        m_pendingScheduledQsyReason.clear();
    } else {
        appendLog(QStringLiteral("Scheduled QSY pending: %1 — waiting for TX/QSO end.").arg(scheduledQsyDescription(entry)));
    }
}

void MainWindow::applyScheduledQsy(const ScheduledQsyEntry &entry)
{
    const QString targetMode = entry.mode.trimmed();
    // The beacon permission belongs to one entry: it ends with the next one.
    schedulerWsprTxEnd(QStringLiteral("QSY plan: next entry"));
    if (ui != nullptr && ui->cmbMode != nullptr && !targetMode.isEmpty() &&
        ui->cmbMode->findText(targetMode) >= 0 && ui->cmbMode->currentText() != targetMode) {
        // The normal mode switch (stops the old mode, restarts RX in the new
        // one), but without its own QSY to the mode's last band: the plan's
        // frequency follows below, so the rig moves once, not twice.
        appendLog(uiText("scheduler_log_mode_switch", "QSY plan: mode %1 -> %2.").arg(ui->cmbMode->currentText(), targetMode));
        // A runtime flag, never the setting: the mode change persists the
        // settings, and a temporarily cleared setting was saved as "off"
        // (QSY on mode change stayed off after the 2026-11-15 plan run).
        m_suppressModeChangeQsy = true;
        ui->cmbMode->setCurrentText(targetMode);
        m_suppressModeChangeQsy = false;
    }

    if (Ft8Mode::isFamilyMode(targetMode) && m_cmbFt8Band != nullptr && !entry.band.isEmpty()) {
        const int idx = m_cmbFt8Band->findText(entry.band, Qt::MatchFixedString);
        if (idx >= 0) {
            const QSignalBlocker block(m_cmbFt8Band);
            m_cmbFt8Band->setCurrentIndex(idx);
            m_settings.ft8Band = entry.band;
            refreshFt8StandardMessages();
            updateFtBandFrequencyUi();
        }
    }

    if (Js8Mode::isMode(targetMode) && m_cmbJs8Band != nullptr && !entry.band.isEmpty()) {
        const int idx = m_cmbJs8Band->findText(entry.band, Qt::MatchFixedString);
        if (idx >= 0) {
            const QSignalBlocker block(m_cmbJs8Band);
            m_cmbJs8Band->setCurrentIndex(idx);
        }
    }

    invokeRigSetFrequency(entry.frequencyHz);
    appendLog(QStringLiteral("Scheduled QSY applied: %1.").arg(scheduledQsyDescription(entry)));
    if (entry.wsprTx && WsprMode::isMode(targetMode)) {
        m_schedulerWsprTxBand = M3StandardFrequencies::bandOf(entry.frequencyHz);
        m_schedulerWsprTxEntryTime = entry.timeUtc.toString(QStringLiteral("HH:mm"));
        m_schedulerWsprTxRefusalLogged = false;
        schedulerWsprTxTryArm();   // or after the CAT readback of the new band
    }
}

void MainWindow::handleBandSchedulerTick()
{
    const QDateTime now = QDateTime::currentDateTimeUtc();
    const QDate today = now.date();
    // After a restart the plan entry that is running now still allows its
    // WSPR beacon (only the switch into the entry set that before).
    if (!m_schedulerStartupChecked) {
        m_schedulerStartupChecked = true;
        schedulerRestoreActiveWsprTx(QStringLiteral("start"));
    }

    if (m_hasPendingScheduledQsy) {
        if (canApplyScheduledQsyNow()) {
            applyScheduledQsy(m_pendingScheduledQsy);
            m_hasPendingScheduledQsy = false;
            m_pendingScheduledQsyReason.clear();
        }
        updateBandSchedulerTabForMode(ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString());
        return;
    }

    // Check the whole current minute. The per-day trigger key prevents repeats,
    // while this avoids missing a scheduled QSY if the UI thread is briefly busy
    // at second 0.
    const QTime minute(now.time().hour(), now.time().minute());
    const QList<ScheduledQsyEntry> entries = schedulerEntries();
    for (const ScheduledQsyEntry &entry : entries) {
        if (!entry.enabled || !entry.timeUtc.isValid() || entry.timeUtc != minute || !entry.runsOn(today)) {
            continue;
        }
        if (!shouldRunScheduledQsyForMode(entry.mode)) {
            continue;
        }
        const QString key = entry.triggerKey(today);
        if (m_bandSchedulerTriggeredKeys.contains(key)) {
            continue;
        }
        m_bandSchedulerTriggeredKeys.insert(key);
        requestScheduledQsy(entry, QStringLiteral("daily UTC plan"));
        break;
    }

    updateBandSchedulerTabForMode(ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString());

    if (now.time().hour() == 0 && now.time().minute() == 0 && now.time().second() < 5) {
        const QString todayPrefix = today.toString(Qt::ISODate);
        QSet<QString> kept;
        for (const QString &key : m_bandSchedulerTriggeredKeys) {
            if (key.startsWith(todayPrefix)) {
                kept.insert(key);
            }
        }
        m_bandSchedulerTriggeredKeys = kept;
    }
}

void MainWindow::showBandSchedulerDialog()
{
    showAppSettingsDialogPage(AppSettingsDialog::InitialPage::Scheduler);
}

QString MainWindow::formatRigFrequency(double frequencyHz) const
{
    if (frequencyHz <= 0.0) {
        return QStringLiteral("--");
    }
    if (frequencyHz >= 1000000.0) {
        return QStringLiteral("%1 MHz").arg(frequencyHz / 1000000.0, 0, 'f', 6);
    }
    if (frequencyHz >= 1000.0) {
        return QStringLiteral("%1 kHz").arg(frequencyHz / 1000.0, 0, 'f', 3);
    }
    return QStringLiteral("%1 Hz").arg(frequencyHz, 0, 'f', 0);
}


QString MainWindow::defaultWeatherFaxOutputFolder() const
{
    return QDir::home().filePath("WeatherFAX");
}

QString MainWindow::makeWeatherFaxAutoSaveFileName() const
{
    const QString folder = ui->editFaxOutputFolder->text().trimmed().isEmpty()
                               ? defaultWeatherFaxOutputFolder()
                               : ui->editFaxOutputFolder->text().trimmed();

    const QString baseName =
        "WeatherFAX_" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");

    QDir dir(folder);
    QString fileName = dir.filePath(baseName + ".png");

    int suffix = 1;
    while (QFile::exists(fileName)) {
        fileName = dir.filePath(QString("%1_%2.png").arg(baseName).arg(suffix));
        ++suffix;
    }

    return fileName;
}

bool MainWindow::saveWeatherFaxImageToFile(const QImage &image, const QString &fileName)
{
    if (image.isNull()) {
        appendLog("Save PNG failed: no MeteoFax image available.");
        return false;
    }

    QFileInfo fileInfo(fileName);
    QDir dir = fileInfo.dir();

    if (!dir.exists() && !dir.mkpath(".")) {
        appendLog("Save PNG failed: unable to create folder " + dir.absolutePath());
        return false;
    }

    if (!image.save(fileName, "PNG")) {
        appendLog("Save PNG failed: " + fileName);
        return false;
    }

    appendLog("MeteoFax image saved: " + fileName);
    return true;
}

void MainWindow::updateLinePresetSelectionFromCurrentValues()
{
    const QString currentKey = ui->cmbFaxLinePreset->currentData().toString();

    if (currentKey == "CUSTOM") {
        return;
    }

    const FaxLinePreset preset = presetByKey(currentKey);

    if (preset.key == "CUSTOM") {
        return;
    }

    const int currentLpm = ui->cmbFaxLpm->currentText().toInt();
    const int currentLines = ui->spinFaxImageLines->value();
    const int currentBlackHz = ui->spinFaxBlackHz->value();
    const int currentWhiteHz = ui->spinFaxWhiteHz->value();

    if (preset.lpm == currentLpm &&
        preset.lines == currentLines &&
        preset.blackHz == currentBlackHz &&
        preset.whiteHz == currentWhiteHz) {
        return;
    }

    const QSignalBlocker blockPreset(ui->cmbFaxLinePreset);
    ui->cmbFaxLinePreset->setCurrentIndex(ui->cmbFaxLinePreset->findData("CUSTOM"));
}

void MainWindow::selectComboByBackendName(QComboBox *combo, const QString &backendName)
{
    if (combo == nullptr || backendName.isEmpty()) {
        return;
    }

    const int index = combo->findData(backendName);

    if (index >= 0) {
        combo->setCurrentIndex(index);
    }
}

void MainWindow::setReceiverRunning(bool running)
{
    m_rxRunning = running;
    scheduleLiveRxConfig();
    updateWeakSignalLiveInputs();

    if (!m_rxRunning && !m_txRunning && m_rttyScopeWidget != nullptr) {
        m_rttyScopeWidget->setTrace(QVector<QPointF>(), 0.0, false);
    }

    const bool idle = !m_rxRunning && !m_txRunning && !m_offlineAnalysisActive;
    const bool configurable = !m_txRunning && !m_offlineAnalysisActive;

    ui->btnStartRx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    ui->btnStopRx->setEnabled(m_rxRunning);

    ui->cmbMode->setEnabled(idle);

    ui->btnTxTone->setEnabled(idle);
    ui->btnTestPtt->setEnabled(idle);

    ui->cmbFaxLpm->setEnabled(configurable);
    ui->spinFaxBlackHz->setEnabled(configurable);
    ui->spinFaxWhiteHz->setEnabled(configurable);
    ui->chkFaxAutoStartPhasing->setEnabled(configurable);
    ui->chkFaxAutoToneTracking->setEnabled(configurable);
    ui->chkFaxInputBandpass->setEnabled(configurable);
    ui->chkFaxAutoSlant->setEnabled(false);
    ui->spinFaxSlantPpm->setEnabled(false);
    ui->cmbFaxLinePreset->setEnabled(configurable);
    ui->spinFaxImageLines->setEnabled(false);
    ui->chkFaxEndOfSignal->setEnabled(configurable);
    ui->spinFaxEndTimeoutSec->setEnabled(configurable);
    ui->chkFaxAutoSave->setEnabled(configurable);
    ui->editFaxOutputFolder->setEnabled(configurable);
    ui->btnFaxBrowseOutputFolder->setEnabled(configurable);
    ui->btnFaxAnalyzeWav->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    if (m_btnFaxForceRx != nullptr) m_btnFaxForceRx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    ui->actionOpenWeatherFaxWav->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    ui->cmbSstvMode->setEnabled(configurable);
    ui->chkSstvAutoSync->setEnabled(configurable);
    ui->spinSstvHorizontalShift->setEnabled(configurable);
    ui->spinSstvRedShift->setEnabled(configurable);
    ui->spinSstvBlueShift->setEnabled(configurable);
    if(m_btnSstvClearAdjust)m_btnSstvClearAdjust->setEnabled(configurable);
    ui->btnSstvAnalyzeWav->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    if (m_btnSstvForceRx != nullptr) m_btnSstvForceRx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    ui->btnSstvResetImage->setEnabled(configurable);
    ui->btnSstvSaveImage->setEnabled(configurable);
    ui->btnSstvZoomFit->setEnabled(true);
    ui->btnSstvZoom100->setEnabled(true);
    ui->btnSstvZoomOut->setEnabled(true);
    ui->btnSstvZoomIn->setEnabled(true);

    if (m_cmbRttyPreset != nullptr) {
        m_cmbRttyPreset->setEnabled(configurable);
        m_spinRttyBaud->setEnabled(configurable);
        m_spinRttyShiftHz->setEnabled(configurable);
        m_spinRttyMarkHz->setEnabled(configurable);
        m_chkRttyReverse->setEnabled(configurable);
        m_chkRttyAfc->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_spinRttyAfcRangeHz->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        if (m_chkRttyMultiDecode != nullptr) {
            const bool monitorConfigurable = !m_txRunning && !m_offlineAnalysisActive;
            const bool monitorEnabled = monitorConfigurable && m_chkRttyMultiDecode->isChecked();
            m_chkRttyMultiDecode->setEnabled(monitorConfigurable);
            if (m_spinRttyMaxDecoders != nullptr) m_spinRttyMaxDecoders->setEnabled(monitorEnabled);
        }
        m_txtRttyTx->setEnabled(!m_offlineAnalysisActive);
        m_txtRttyTx->setReadOnly(m_txRunning || m_offlineAnalysisActive);
        m_btnRttyLoadTxText->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_btnRttyClearTx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_btnRttyClearRx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    }

    if (m_spinBpsk31ToneHz != nullptr) {
        if (m_cmbBpsk31Variant != nullptr) {
            m_cmbBpsk31Variant->setEnabled(configurable);
        }
        m_spinBpsk31ToneHz->setEnabled(configurable);
        m_chkBpsk31Afc->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_spinBpsk31AfcRangeHz->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_chkBpsk31Invert->setEnabled(configurable);
        m_txtBpsk31Tx->setEnabled(!m_offlineAnalysisActive);
        m_txtBpsk31Tx->setReadOnly(m_txRunning || m_offlineAnalysisActive);
        m_btnBpsk31LoadTxText->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_btnBpsk31ClearTx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_btnBpsk31ClearRx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    }

    if (m_spinMfskCenterHz != nullptr) {
        if (m_cmbMfskVariant != nullptr) {
            m_cmbMfskVariant->setEnabled(configurable);
        }
        m_spinMfskCenterHz->setEnabled(configurable);
        m_chkMfskAfc->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_spinMfskAfcRangeHz->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_txtMfskTx->setEnabled(!m_offlineAnalysisActive);
        m_txtMfskTx->setReadOnly(m_txRunning || m_offlineAnalysisActive);
        m_btnMfskLoadTxText->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_btnMfskClearTx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_btnMfskClearRx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    }

    if (m_spinCwToneHz != nullptr) {
        m_spinCwToneHz->setEnabled(configurable);
        if (m_chkCwAutoWpmA != nullptr) m_chkCwAutoWpmA->setEnabled(configurable);
        if (m_chkCwAutoWpmB != nullptr) m_chkCwAutoWpmB->setEnabled(configurable);
        if (m_spinCwWpmA != nullptr) m_spinCwWpmA->setEnabled(configurable && !(m_chkCwAutoWpmA != nullptr && m_chkCwAutoWpmA->isChecked()));
        if (m_spinCwWpmB != nullptr) m_spinCwWpmB->setEnabled(configurable && !(m_chkCwAutoWpmB != nullptr && m_chkCwAutoWpmB->isChecked()));
        if (m_spinCwTxWpm != nullptr) m_spinCwTxWpm->setEnabled(configurable);
        updateCwDualRxStatusLabel();
        if (m_chkCwAutoBandwidth != nullptr) m_chkCwAutoBandwidth->setEnabled(configurable);
        m_spinCwBandwidthHz->setEnabled(configurable &&
            !(m_chkCwAutoBandwidth != nullptr && m_chkCwAutoBandwidth->isChecked()));
        m_chkCwAfc->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_spinCwAfcRangeHz->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        if (m_cmbCwDecodeEngine) m_cmbCwDecodeEngine->setEnabled(configurable);
        if (m_settings.cwDecodeEngine != QStringLiteral("native")) {
            for (QWidget* w : QList<QWidget*>{m_spinCwWpmA, m_spinCwWpmB, m_chkCwAutoWpmA,
                    m_chkCwAutoWpmB, m_chkCwAutoBandwidth, m_spinCwBandwidthHz, m_chkCwAfc, m_spinCwAfcRangeHz})
                if (w) w->setEnabled(false);
        }
        m_btnCwClearRx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        if (m_btnCwClearRxB != nullptr) m_btnCwClearRxB->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        if (m_txtCwTx != nullptr) {
            m_txtCwTx->setEnabled(!m_offlineAnalysisActive);
            m_txtCwTx->setReadOnly(m_txRunning || m_offlineAnalysisActive);
        }
        if (m_btnCwLoadTxText != nullptr) m_btnCwLoadTxText->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        if (m_btnCwClearTx != nullptr) m_btnCwClearTx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    }

    if (m_spinHellToneHz != nullptr) {
        if (m_cmbHellVariant != nullptr) {
            m_cmbHellVariant->setEnabled(configurable);
        }
        m_spinHellToneHz->setEnabled(configurable);
        m_spinHellColumnRate->setEnabled(configurable);
        m_spinHellBandwidthHz->setEnabled(configurable);
        if (m_sliderHellPaperScale != nullptr) {
            m_sliderHellPaperScale->setEnabled(!m_offlineAnalysisActive);
        }
        m_chkHellAfc->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_spinHellAfcRangeHz->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_txtHellTx->setEnabled(!m_offlineAnalysisActive);
        m_txtHellTx->setReadOnly(m_txRunning || m_offlineAnalysisActive);
        m_btnHellLoadTxText->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_btnHellClearTx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_btnHellResetImage->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    }



    updateFt8ControlStates();

    ui->btnFaxResetImage->setEnabled(configurable);
    ui->btnFaxSaveImage->setEnabled(configurable);
    ui->btnFaxZoomFit->setEnabled(true);
    ui->btnFaxZoom100->setEnabled(true);
    ui->btnFaxZoomOut->setEnabled(true);
    ui->btnFaxZoomIn->setEnabled(true);

    if (m_txRunning) {
        ui->lblAppStatus->setText(uiText("status_tx_active", "TX active"));
        updateMainStateButton();
        updateTxControlState();
        return;
    }

    if (m_offlineAnalysisActive) {
        ui->lblAppStatus->setText(uiText("status_wav_analysis", "WAV analysis"));
        updateMainStateButton();
        updateTxControlState();
        return;
    }

    ui->lblAppStatus->setText(m_rxRunning
        ? uiText("status_rx_running", "RX running")
        : uiText("ready", "Ready"));
    updateMainStateButton();
    updateTxControlState();
}

// Enable state of the FT controls.  It depends on the armed TX as well as
// on RX/TX, so the sequencer refreshes it too: otherwise controls disabled
// while a CQ was armed (band, TX slot, frequencies) stayed disabled after
// the operator stopped CQ retry until the next RX/TX change.
void MainWindow::updateFt8ControlStates()
{
    if (m_spinFt8RxFreq == nullptr) return;
    const bool configurable = !m_txRunning && !m_offlineAnalysisActive;
    {
        const bool ft8Pending = m_ft8PendingTxArmed;
        const bool ft8TuneActive = m_pendingFt8TxPlan.tune ||
                                   (m_ftSession.lastTxPlan.tune && (m_txRunning || m_ftTxWorkerRunning)) ||
                                   (m_pendingFt8PttKeyed && !m_txRunning && !m_ftTxWorkerRunning);
        m_spinFt8RxFreq->setEnabled(configurable && !ft8Pending);
        m_spinFt8TxFreq->setEnabled(configurable && !ft8Pending);
        if (m_editFt8DxCall != nullptr) m_editFt8DxCall->setEnabled(!m_offlineAnalysisActive && !ft8Pending);
        if (m_editFt8DxGrid != nullptr) m_editFt8DxGrid->setEnabled(!m_offlineAnalysisActive && !ft8Pending);
        if (m_cmbFt8Band != nullptr) m_cmbFt8Band->setEnabled(!m_offlineAnalysisActive && !ft8Pending);
        if (m_chkFt8HoldTxFreq != nullptr) m_chkFt8HoldTxFreq->setEnabled(!m_offlineAnalysisActive && !ft8Pending);
        if (m_cmbFt8TxStrategy != nullptr) m_cmbFt8TxStrategy->setEnabled(!m_offlineAnalysisActive && !ft8Pending);
        if (m_radioFt8TxFirst != nullptr) m_radioFt8TxFirst->setEnabled(!m_txRunning && !m_offlineAnalysisActive && !ft8Pending);
        if (m_radioFt8TxSecond != nullptr) m_radioFt8TxSecond->setEnabled(!m_txRunning && !m_offlineAnalysisActive && !ft8Pending);
        if (m_btnFt8TxPeriod != nullptr) m_btnFt8TxPeriod->setEnabled(!m_txRunning && !m_offlineAnalysisActive && !ft8Pending);
        if (m_btnFt8ClearDx != nullptr) m_btnFt8ClearDx->setEnabled(!m_offlineAnalysisActive);
        if (m_btnFt8GenerateStd != nullptr) m_btnFt8GenerateStd->setEnabled(!m_offlineAnalysisActive && !ft8Pending);
        if (m_cmbFtCqTarget != nullptr) m_cmbFtCqTarget->setEnabled(!m_offlineAnalysisActive && !ft8Pending && !m_txRunning);
        if (m_btnFt8Rx != nullptr) m_btnFt8Rx->setEnabled(!m_txRunning && !m_offlineAnalysisActive && !ft8Pending);
        if (m_btnFt8Tx != nullptr) m_btnFt8Tx->setEnabled(!m_txRunning && !m_offlineAnalysisActive && !ft8Pending);
        if (m_btnFt8Stop != nullptr) m_btnFt8Stop->setEnabled((m_rxRunning || m_txRunning || ft8Pending || ft8TuneActive || m_ftSession.cqRepeatActive || m_ftSession.qsoActive) && !m_offlineAnalysisActive);
        updateTuneButton();   // the Tune button beside the frequency display
        if (m_chkFt8AutoSeq != nullptr) m_chkFt8AutoSeq->setEnabled(!m_offlineAnalysisActive);
        if (m_chkFt8CqRepeat != nullptr) m_chkFt8CqRepeat->setEnabled(!m_offlineAnalysisActive);
        if (m_chkFt8AutoLog != nullptr) m_chkFt8AutoLog->setEnabled(!m_offlineAnalysisActive);
        if (m_chkFt8FullAutoQso != nullptr) m_chkFt8FullAutoQso->setEnabled(!m_offlineAnalysisActive && m_ft8AutoModeEnabled);
        if (m_btnFt8AutoQso != nullptr) m_btnFt8AutoQso->setEnabled(!m_offlineAnalysisActive && m_ft8AutoModeEnabled);
        if (m_spinFt8CqTimeoutMin != nullptr) m_spinFt8CqTimeoutMin->setEnabled(!m_offlineAnalysisActive);
        if (m_spinFt8NoResponseLimit != nullptr) m_spinFt8NoResponseLimit->setEnabled(!m_offlineAnalysisActive);
        if (m_btnFt8AnalyzeWav != nullptr) m_btnFt8AnalyzeWav->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        if (m_btnFtDecodeAnalyzeWav != nullptr) m_btnFtDecodeAnalyzeWav->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    }
}

void MainWindow::updateMainStateButton()
{
    if (ui->btnStartRx == nullptr) {
        return;
    }

    if (m_txRunning) {
        ui->btnStartRx->setText(uiText("button.transport_tx_busy", "● TX"));
        ui->btnStartRx->setEnabled(false);
        return;
    }

    if (m_offlineAnalysisActive) {
        ui->btnStartRx->setText(uiText("button.transport_wav", "… WAV"));
        ui->btnStartRx->setEnabled(false);
        return;
    }

    if (m_rxRunning || m_rxStartPending) {
        ui->btnStartRx->setText(uiText("button.transport_rx_stop", "■ RX"));
        ui->btnStartRx->setEnabled(true);
        return;
    }

    ui->btnStartRx->setText(uiText("button.transport_rx", "▶ RX"));
    ui->btnStartRx->setEnabled(true);
}

bool MainWindow::prepareForOfflineAnalysis(const QString &label)
{
    if (m_txRunning || (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning())) {
        QMessageBox::information(
            this,
            label,
            M3I18n::text(QStringLiteral("Stop TX before analyzing a WAV test file."))
            );
        return false;
    }

    if (m_audioEngine != nullptr && (m_rxStartPending || m_audioEngine->isRunning())) {
        appendLog(label + ": stopping live RX first.");
        stopAudioInputBlocking();
        handleAudioStopped();
    }

    m_rxRunning = false;
    m_offlineAnalysisActive = true;
    setReceiverRunning(false);
    return true;
}



void MainWindow::requestModeChange(const QString &modeName)
{
    if (ui->cmbMode == nullptr || modeName.isEmpty()) {
        return;
    }

    const QString currentMode = ui->cmbMode->currentText();
    if (RadioTelescopeMode::isMode(modeName) && !RadioTelescopeMode::isMode(currentMode) &&
        !radioTelescopeModeAvailable()) {
        QMessageBox notice(QMessageBox::Information,
                           uiText("radio_telescope_mode_title", "Radio Telescope"),
                           uiText("radio_telescope_mode_needs_rotator", "The Radio Telescope mode only works with a rotator: the antenna is moved across the sky and the received level is drawn as a sky map.\n\nEnable and configure a rotator under Settings > Rotator first."),
                           QMessageBox::Ok, this);
        QPushButton *bench = notice.addButton(
            uiText("radio_telescope_allow_no_rotator", "Bench test without rotator (no real sky map)"),
            QMessageBox::AcceptRole);
        bench->setToolTip(uiText("radio_telescope_allow_no_rotator_tip", "Disabled by default. Use only for audio/heatmap bench tests: the antenna will not move, so the map is not a real sky survey."));
        notice.setDefaultButton(QMessageBox::Ok);
        notice.exec();
        if (notice.clickedButton() == bench && m_chkRadioTelescopeAllowNoRotator != nullptr) {
            // Persisted by the check box's own toggled handler.
            m_chkRadioTelescopeAllowNoRotator->setChecked(true);
            appendLog(QStringLiteral("Radio Telescope: bench test without rotator enabled."));
        } else {
            appendLog(QStringLiteral("Mode change blocked: Radio Telescope needs an enabled rotator."));
            // The Mode menu already checked the refused action; move the check back.
            for (QAction *action : findChildren<QAction *>()) {
                if (action->actionGroup() != nullptr && action->isCheckable() &&
                    action->data().toString() == currentMode) {
                    action->setChecked(true);
                    break;
                }
            }
            return;
        }
    }
    const bool txActive = m_txPreparationPending || m_txRunning ||
                          (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning());
    const bool rxActive = m_rxStartPending || m_rxStopPending || m_rxRunning ||
                          (m_audioEngine != nullptr && m_audioEngine->isRunning());

    if (m_offlineAnalysisActive) {
        appendLog("Mode change blocked: WAV analysis is active.");
        QMessageBox::information(
            this,
            M3I18n::text(QStringLiteral("Change mode")),
            M3I18n::text(QStringLiteral("Wait for WAV analysis to finish before changing modem mode."))
            );
        return;
    }

    if (!txActive && !rxActive) {
        if (currentMode != modeName) {
            ui->cmbMode->setCurrentText(modeName);
            appendLog("Mode changed to " + shortModeLabel(modeName) + ".");
        }
        return;
    }

    if (currentMode == modeName && rxActive && !txActive) {
        return;
    }

    m_pendingModeName = modeName;
    m_pendingModeRestartRx = true;

    appendLog(QString("Changing mode to %1: stopping active audio first.")
                  .arg(shortModeLabel(modeName)));

    if (txActive) {
        m_returnToRxAfterTx = false;
        m_txFinishedNaturally = false;

        stopImageTx();
        if (m_pendingModeName.isEmpty()) return;
        m_returnToRxAfterTx = false;
        if (!m_txRunning && !m_ftTxWorkerRunning) {
            if (rxActive) requestAudioInputStop();
            else finishPendingModeChange();
        }
        return;
    }

    if (rxActive && m_audioEngine != nullptr) {
        requestAudioInputStop();
        return;
    }

    finishPendingModeChange();
}

void MainWindow::finishPendingModeChange()
{
    if (m_pendingModeName.isEmpty() || ui->cmbMode == nullptr) {
        return;
    }

    // RX and TX acknowledge independently. An early capture-stop reply must
    // not switch the decoder/UI while a TX worker is still releasing output.
    if (m_txRunning || m_ftTxWorkerRunning || m_txPreparationPending) return;
    if (m_rxStartPending || m_rxStopPending ||
        (m_audioEngine && m_audioEngine->isRunning())) {
        if (!m_rxStopPending) requestAudioInputStop();
        return;
    }
    const QString targetMode = m_pendingModeName;
    const bool restartRx = m_pendingModeRestartRx;

    m_pendingModeName.clear();
    m_pendingModeRestartRx = false;

    if (ui->cmbMode->currentText() != targetMode) {
        ui->cmbMode->setCurrentText(targetMode);
    }

    setReceiverRunning(false);
    updateWaterfallMarkers();
    updateTxPreview();

    appendLog("Mode changed to " + shortModeLabel(targetMode) + ".");

    if (!restartRx) {
        return;
    }

    QTimer::singleShot(250, this, [this]() {
        if (m_pendingModeName.isEmpty() &&
            !m_txRunning &&
            !m_offlineAnalysisActive &&
            (m_audioEngine == nullptr || !m_audioEngine->isRunning())) {
            appendLog("Restarting RX after mode change.");
            startRx();
        }
    });
}


// Waterfall range of a mode: WSPR 1200-1800 Hz, else 100 Hz up to the
// configured upper edge.  The zoom may lengthen the FFT up to a per-mode
// limit: CW keeps short windows (keying would smear), text modes 16384,
// the FT/WSPR family 65536.
void MainWindow::applyRigPassbandForWaterfall()
{
    if (m_rigController == nullptr || !m_settings.hamlibCatEnabled) return;
    const int widthHz = qBound(3000, m_settings.waterfallMaxHz, 5000);
    appendLog(QStringLiteral("CAT: requesting receive passband %1 Hz for SSB/DATA (waterfall upper edge); the rig's answer follows as \"CAT RX filter\".").arg(widthHz));
    QMetaObject::invokeMethod(m_rigController, [controller = m_rigController, widthHz]() {
        controller->setDataPassbandHz(widthHz);
    }, Qt::QueuedConnection);
}

void MainWindow::updateWaterfallSpeedControl()
{
    if (m_spinWaterfallSpeed == nullptr || ui == nullptr || ui->cmbMode == nullptr) return;
    const QString mode = ui->cmbMode->currentText();
    const QString key = waterfallModeKey(mode);
    m_lblWaterfallSpeed->setText(uiText("waterfall_speed_label", "Waterfall %1:").arg(shortModeLabel(mode)));
    const QSignalBlocker block(m_spinWaterfallSpeed);
    m_spinWaterfallSpeed->setEnabled(!key.isEmpty());
    m_spinWaterfallSpeed->setValue(key.isEmpty() ? 0 : m_settings.waterfallRowMsFor(key));
    if (m_chkWaterfallShowTx != nullptr) {
        const QSignalBlocker blockTx(m_chkWaterfallShowTx);
        m_chkWaterfallShowTx->setEnabled(!key.isEmpty());
        m_chkWaterfallShowTx->setChecked(!key.isEmpty() && m_settings.waterfallShowTxFor(key));
    }
}

double MainWindow::waterfallRowSecondsForMode(const QString &modeName) const
{
    const QString key = waterfallModeKey(modeName);
    return key.isEmpty() ? 0.0 : m_settings.waterfallRowMsFor(key) / 1000.0;
}

void MainWindow::applyWaterfallRangeForMode(const QString &modeName)
{
    updateWaterfallSpeedControl();
    const bool wspr = WsprMode::isMode(modeName);
    const double minHz = wspr ? 1200.0 : 100.0;
    const double maxHz = wspr ? 1800.0 : double(m_settings.waterfallMaxHz);
    const bool longWindowMode = wspr || Ft8Mode::isFamilyMode(modeName) || Js8Mode::isMode(modeName) ||
                                Q65Mode::isFamilyMode(modeName);
    const int maxFft = modeName == CwDecoder::modeName() ? 8192 : (longWindowMode ? 65536 : 16384);
    if (m_waterfallWidget != nullptr) m_waterfallWidget->setFullFrequencyRange(minHz, maxHz);
    if (m_dspEngine == nullptr) return;
    QMetaObject::invokeMethod(m_dspEngine, "setDisplayRange", Qt::QueuedConnection, Q_ARG(double, minHz), Q_ARG(double, maxHz));
    QMetaObject::invokeMethod(m_dspEngine, "setMaxFftSize", Qt::QueuedConnection, Q_ARG(int, maxFft));
    // About four FFT windows per row (48 kHz), at least 2048 samples apart and
    // never more than the shortest FFT, so no audio is skipped; slow rows
    // then cost little even with the 65536-point FFT.
    const int hop = qBound(2048, qRound(waterfallRowSecondsForMode(modeName) * 48000.0 / 4.0), 8192);
    QMetaObject::invokeMethod(m_dspEngine, "setHopSamples", Qt::QueuedConnection, Q_ARG(int, hop));
    QMetaObject::invokeMethod(m_dspEngine, "setTargetRowSeconds", Qt::QueuedConnection,
                              Q_ARG(double, waterfallRowSecondsForMode(modeName)));
}

void MainWindow::handleModeChanged(const QString &modeName)
{
    ++m_ftCqResumeGen;   // a pending automatic CQ resume never survives a mode change
    pauseAutoStage(QStringLiteral("mode change"));
    if (!WsprMode::isMode(modeName) && m_chkWsprTx != nullptr && m_chkWsprTx->isChecked())
        wsprStopBeacon(QStringLiteral("mode changed"));
    restoreTxLevelForContext();
    m_rttySkimmerSpots.clear();
    if (m_waterfallWidget) m_waterfallWidget->clearSkimmer();
    if (m_rttyMultiDecoder) invokeRxDecoder(m_rttyMultiDecoder, &RttyMultiDecoder::reset);
    if (m_dspEngine != nullptr) QMetaObject::invokeMethod(m_dspEngine, "setNarrowBandDisplay",
        Qt::QueuedConnection, Q_ARG(bool, modeName == RttyDecoder::modeName() || modeName == CwDecoder::modeName()));
    // FT8/FT4: a fine waterfall like JTDX's, in which the tones of a signal
    // stand apart (FT8 6.25 Hz, FT4 20.8 Hz spacing). Other modes keep the
    // shorter FFT, whose shorter window does not smear CW/RTTY characters.
    if (m_dspEngine != nullptr) QMetaObject::invokeMethod(m_dspEngine, "setTargetBinHz",
        Qt::QueuedConnection, Q_ARG(double, waterfallTargetBinHz(modeName)));
    if (m_dspEngine != nullptr) QMetaObject::invokeMethod(m_dspEngine, "setTargetRowSeconds",
        Qt::QueuedConnection, Q_ARG(double, waterfallRowSecondsForMode(modeName)));
    // WSPR: only its band with some room (1200-1800 Hz), at full resolution.
    applyWaterfallRangeForMode(modeName);
    if (m_waterfallWidget != nullptr) m_waterfallWidget->setPeriodMs(Js8Mode::isMode(modeName) ? js8WaterfallPeriodMs() : waterfallPeriodMs(modeName));
    if(m_txPreparationPending)stopImageTx();
    if (m_nativeWeakSignalTxPending) {
        const bool sameFamily =
            (Msk144Mode::isMode(modeName) && Msk144Mode::isMode(m_nativeWeakSignalTxMode)) ||
            (Q65Mode::isFamilyMode(modeName) && Q65Mode::isFamilyMode(m_nativeWeakSignalTxMode)) ||
            (Js8Mode::isMode(modeName) && Js8Mode::isMode(m_nativeWeakSignalTxMode));
        if (!sameFamily) {
            cancelNativeWeakSignalPeriodTx(QStringLiteral("mode changed"));
        }
    }
    const auto setDecoderReady = [this](const QString &label) {
        if (ui != nullptr && ui->lblDecoderState != nullptr) {
            ui->lblDecoderState->setText(uiText("decoder_ready_short", "%1 ready").arg(label));
            ui->lblDecoderState->setToolTip(uiText("decoder_ready_tip", "%1 receive decoder is ready.").arg(label));
        }
    };
    const QString ftPerfModeName = modeName.trimmed().toUpper();
    if (Ft8Mode::isFamilyMode(modeName)) {
        if (!m_ftCallerQueueMode.isEmpty() && m_ftCallerQueueMode != ftPerfModeName) {
            clearFt8CallerQueue(QStringLiteral("FT mode changed"));
            m_workQueue.removeSource(M3::QueueSource::AutoCq); m_workQueue.removeSource(M3::QueueSource::Manual); m_ft8AutoCqBusySlots.clear(); refreshFtCqWorkListUi();
        }
        m_ftCallerQueueMode = ftPerfModeName;
    } else {
        // A QSO or CQ sequence cannot continue in another mode. Without this
        // the session stayed "QSO active" after returning to FT8 and blocked
        // Auto QSO and CQ repeat (seen after FT8 -> WSPR during a call).
        if (m_ftSession.qsoActive || m_ftSession.cqRepeatActive || m_ft8PendingTxArmed || m_hasDeferredFt8TxPlan) {
            stopFt8Sequencer(QStringLiteral("left FT mode"));
        }
        if (m_workQueue.count(M3::QueueSource::Caller) > 0) {
            clearFt8CallerQueue(QStringLiteral("left FT mode"));
        }
        m_ftCallerQueueMode.clear();
        m_workQueue.removeSource(M3::QueueSource::AutoCq); m_workQueue.removeSource(M3::QueueSource::Manual); m_ft8AutoCqBusySlots.clear(); refreshFtCqWorkListUi();
    }
    if (Ft8Mode::isFamilyMode(modeName) && m_ft8RecentLiveDecodeModeName != ftPerfModeName) {
        m_ft8RecentLiveDecodeMs.clear();
        m_ft8RecentLiveDecodeSlots.clear();
        m_ft8RecentLiveDecodeModeName = ftPerfModeName;
    }

    if (!RadioTelescopeMode::isMode(modeName) && m_radioTelescopeScanActive) {
        stopRadioTelescopeScan(false);
    }

    updateCentralDisplayForMode(modeName);
    populateQsoFormDefaults(activeQsoForm(), modeName);
    updateBandSchedulerTabForMode(modeName);
    updateDspTabForMode(modeName);
    updateRttyContestTabVisibility(modeName);

    updateFtUtcClockVisibility(modeName);

    if (modeName == WeatherFaxDecoder::modeName()) {
        ui->stkModeSettings->setCurrentWidget(ui->pageFaxSettings);
        setDecoderReady(QStringLiteral("WEFAX"));

        if (m_faxImageWidget != nullptr) {
            m_faxImageWidget->setLineStartOffset(m_spinFaxLineStart != nullptr ? m_spinFaxLineStart->value() : 0);
            m_faxImageWidget->setImage(m_rxDecoderWorker->image(m_weatherFaxDecoder));
        }
    } else if (modeName == SstvDecoder::modeName()) {
        ui->stkModeSettings->setCurrentWidget(ui->pageSstvSettings);
        applySstvSettings();
        setDecoderReady(QStringLiteral("SSTV"));

        if (m_faxImageWidget != nullptr) {
            m_faxImageWidget->setLineStartOffset(0);   // SSTV has its own horizontal position
            m_faxImageWidget->setImage(m_rxDecoderWorker->image(m_sstvDecoder));
        }
    } else if (modeName == RttyDecoder::modeName()) {
        if (m_pageRttySettings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageRttySettings);
        }
        applyRttySettings();
        setDecoderReady(QStringLiteral("RTTY"));
    } else if (modeName == Bpsk31Decoder::modeName()) {
        if (m_pageBpsk31Settings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageBpsk31Settings);
        }
        applyBpsk31Settings();
        setDecoderReady(QStringLiteral("PSK/QPSK"));
    } else if (modeName == MfskDecoder::modeName()) {
        if (m_pageMfskSettings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageMfskSettings);
        }
        applyMfskSettings();
        setDecoderReady(QStringLiteral("MFSK"));
    } else if (modeName == CwDecoder::modeName()) {
        if (m_pageCwSettings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageCwSettings);
        }
        applyCwSettings();
        setDecoderReady(QStringLiteral("CW"));
    } else if (modeName == HellschreiberDecoder::modeName()) {
        if (m_pageHellSettings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageHellSettings);
        }
        applyHellSettings();
        setDecoderReady(QStringLiteral("Hellschreiber"));

        if (m_lblHellRaster != nullptr) {
            const QImage image = m_rxDecoderWorker->image(m_hellDecoder);
            updateHellRasterDisplay(image);
        }
    } else if (WsprMode::isMode(modeName)) {
        if (m_pageWsprSettings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageWsprSettings);
        }
    } else if (RadioTelescopeMode::isMode(modeName)) {
        if (m_pageRadioTelescopeSettings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageRadioTelescopeSettings);
        }
        applyRadioTelescopeSettings();
        setDecoderReady(uiText("radio_telescope", "Radio Telescope"));
    } else if (Msk144Mode::isMode(modeName)) {
        if (m_pageMsk144Settings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageMsk144Settings);
        }
        applyMsk144Settings();
        setDecoderReady(QStringLiteral("MSK144"));
    } else if (Q65Mode::isFamilyMode(modeName)) {
        if (m_pageQ65Settings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageQ65Settings);
        }
        applyQ65Settings();
        setDecoderReady(Q65Mode::modeName(currentQ65Submode()));
    } else if (Js8Mode::isMode(modeName)) {
        // Heartbeat/CQ repeats restart their interval on entering JS8; an
        // interval that ran out in another mode is not caught up at once.
        {
            const qint64 now = QDateTime::currentMSecsSinceEpoch();
            const int hb = m_cmbJs8HbInterval != nullptr ? m_cmbJs8HbInterval->currentData().toInt() : 0;
            const int cq = m_cmbJs8CqInterval != nullptr ? m_cmbJs8CqInterval->currentData().toInt() : 0;
            m_js8NextHeartbeatMs = hb > 0 ? now + qint64(hb) * 60000 : 0;
            m_js8NextCqMs = cq > 0 ? now + qint64(cq) * 60000 : 0;
        }
        if (m_pageJs8Settings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageJs8Settings);
        }
        applyJs8Settings();
        // As FT8/FT4: switching to JS8 tunes the rig to the JS8 frequency of
        // the band it is on (the saved JS8 band without a CAT reading).
        if (m_cmbJs8Band != nullptr && m_lastRigFrequencyHz > 0.0) {
            const int idx = m_cmbJs8Band->findText(bandFromFrequencyHz(m_lastRigFrequencyHz));
            if (idx >= 0 && idx != m_cmbJs8Band->currentIndex()) {
                const QSignalBlocker block(m_cmbJs8Band);
                m_cmbJs8Band->setCurrentIndex(idx);
            }
        }
        if (m_settings.frequencyQsyOnModeChange && !m_suppressModeChangeQsy) js8QsyToSelectedBand(true);
        js8UpdateBandUi();
        setDecoderReady(QStringLiteral("JS8 ") + Js8Mode::submodeName(currentJs8Submode()));
    } else if (Ft8Mode::isFamilyMode(modeName)) {
        if (m_pageFt8Settings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageFt8Settings);
        }
        applyFt8Settings();
        if (m_settings.frequencyQsyOnModeChange && !m_suppressModeChangeQsy) qsyRigToSelectedFtBand(true);
        const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
        if (profile.interoperableCoreAvailable) {
            setDecoderReady(profile.shortLabel);
        } else {
            ui->lblDecoderState->setText(uiText("decoder_unavailable_short", "%1 unavailable").arg(profile.shortLabel));
            ui->lblDecoderState->setToolTip(uiText("decoder_unavailable_tip", "%1 receive decoder is unavailable in this build.").arg(profile.shortLabel));
        }
        updateFt8SlotStatus();
    }

    qsyForModeChange(modeName);
    updateWeakSignalLiveInputs();
    syncRigSideband();
    updateSideTabsForMode(modeName);
    if (ui->sideTabWidget != nullptr && ui->sideTabWidget->tabBar()->count() > 0) {
        // Qt 5.15: hiding a tab (Parameter/Contest/Frequencies per mode) leaves
        // its old width as a gap until the bar lays out again; setTabText()
        // forces that layout without changing anything.
        QTabBar *bar = ui->sideTabWidget->tabBar();
        bar->setTabText(0, bar->tabText(0));
    }

    updateWaterfallMarkers();
    updateTxPreview();
}


void MainWindow::updateWaterfallMarkers()
{
    if (m_waterfallWidget == nullptr) {
        return;
    }

    const QString mode = ui->cmbMode->currentText();
    const bool cwMode = (mode == CwDecoder::modeName());
    m_waterfallWidget->setChordClickEnabled(cwMode);
    if (!((cwMode && m_settings.cwSkimmerEnabled) ||
          (mode == RttyDecoder::modeName() && m_settings.rttyMultiDecodeEnabled))) m_waterfallWidget->clearSkimmer();

    if (mode != RttyDecoder::modeName()) {
        m_waterfallWidget->clearTextOverlayStream(QStringLiteral("rtty-live"));
    }

    // CW keeps operator markers explicit: RX A green, optional RX B blue, TX red.
    // The skimmer
    // runs underneath but its internal FFT channels are never drawn as markers.
    if (ui->frameWaterfall != nullptr) {
        ui->frameWaterfall->setMinimumHeight(cwMode ? 200 : 210);
        ui->frameWaterfall->setContentsMargins(0, 0, 0, 0);
    }
    if (ui->waterfallVerticalLayout != nullptr) {
        ui->waterfallVerticalLayout->setContentsMargins(0, 0, 0, 0);
        ui->waterfallVerticalLayout->setSpacing(0);
    }
    if (ui->frameSstvImage != nullptr) {
        ui->frameSstvImage->setMinimumHeight(cwMode ? 360 : 360);
    }
    if (m_txtCwRx != nullptr) {
        m_txtCwRx->setMinimumHeight(cwMode ? 150 : 190);
        m_txtCwRx->setMaximumHeight(QWIDGETSIZE_MAX);
    }
    if (m_txtCwRxB != nullptr) {
        m_txtCwRxB->setMinimumHeight(cwMode ? 150 : 190);
        m_txtCwRxB->setMaximumHeight(QWIDGETSIZE_MAX);
    }

    m_waterfallWidget->setScrollDirection(WaterfallWidget::ScrollDirection::Down);
    if (!Ft8Mode::isFamilyMode(mode) &&
        mode != RttyDecoder::modeName() &&
        mode != CwDecoder::modeName()) {
        m_waterfallWidget->setTextOverlays({});
    }

    if (mode == WeatherFaxDecoder::modeName()) {
        m_waterfallWidget->setMarkers(m_rxDecoderWorker->faxMarkers());
        return;
    }

    if (mode == SstvDecoder::modeName()) {
        m_waterfallWidget->setMarkers(SstvDecoder::frequencyMarkers());
        return;
    }

    if (mode == RttyDecoder::modeName()) {
        const double mark = (m_spinRttyMarkHz != nullptr) ? m_spinRttyMarkHz->value() : 2125.0;
        const double shift = (m_spinRttyShiftHz != nullptr) ? m_spinRttyShiftHz->value() : 170.0;
        const bool reverse = (m_chkRttyReverse != nullptr) ? m_chkRttyReverse->isChecked() : false;
        m_waterfallWidget->setMarkers(RttyDecoder::frequencyMarkers(mark, mark + shift, reverse));
        updateRttyWaterfallOverlays();
        return;
    }

    if (mode == Bpsk31Decoder::modeName()) {
        const double tone = (m_spinBpsk31ToneHz != nullptr) ? m_spinBpsk31ToneHz->value() : 1000.0;
        const QString variant = (m_cmbBpsk31Variant != nullptr)
                                    ? m_cmbBpsk31Variant->currentData().toString()
                                    : QStringLiteral("BPSK31");
        const double symbolRate = bpskSymbolRateForVariant(variant);
        m_waterfallWidget->setMarkers(Bpsk31Decoder::frequencyMarkers(tone, symbolRate, pskVariantIsQpsk(variant)));
        return;
    }

    if (mode == MfskDecoder::modeName()) {
        const double center = (m_spinMfskCenterHz != nullptr) ? m_spinMfskCenterHz->value() : 1000.0;
        const QString variantKey = (m_cmbMfskVariant != nullptr)
                                       ? m_cmbMfskVariant->currentData().toString()
                                       : QStringLiteral("MFSK16");
        m_waterfallWidget->setMarkers(MfskDecoder::frequencyMarkers(center, MfskDecoder::variantFromKey(variantKey)));
        return;
    }

    if (mode == CwDecoder::modeName()) {
        QVector<FrequencyMarker> markers;
        FrequencyMarker rxA;
        rxA.frequencyHz = (m_spinCwToneHz != nullptr) ? m_spinCwToneHz->value() : m_settings.cwToneHz;
        rxA.label = QStringLiteral("A");
        rxA.color = QColor(80, 255, 120);
        rxA.width = 2;
        rxA.dashed = false;
        markers.append(rxA);

        if (m_cwSecondaryEnabled) {
            FrequencyMarker rxB;
            rxB.frequencyHz = m_cwSecondaryToneHz;
            rxB.label = QStringLiteral("B");
            rxB.color = QColor(80, 170, 255);
            rxB.width = 2;
            rxB.dashed = false;
            markers.append(rxB);
        }

        FrequencyMarker tx;
        tx.frequencyHz = (m_spinCwTxToneHz != nullptr) ? m_spinCwTxToneHz->value() : m_settings.cwTxToneHz;
        tx.label = QStringLiteral("TX");
        tx.color = QColor(255, 80, 80);
        tx.width = 2;
        tx.dashed = true;
        markers.append(tx);

        m_waterfallWidget->setMarkers(markers);
        return;
    }

    if (mode == HellschreiberDecoder::modeName()) {
        const double tone = (m_spinHellToneHz != nullptr) ? m_spinHellToneHz->value() : 1000.0;
        const double bandwidth = (m_spinHellBandwidthHz != nullptr) ? m_spinHellBandwidthHz->value() : 245.0;
        const HellschreiberDecoder::Variant variant = (m_cmbHellVariant != nullptr)
                                                         ? HellschreiberDecoder::variantFromKey(m_cmbHellVariant->currentData().toString())
                                                         : HellschreiberDecoder::Variant::FeldHell;
        m_waterfallWidget->setMarkers(HellschreiberDecoder::frequencyMarkers(tone,
                                                                              bandwidth,
                                                                              variant,
                                                                              HellschreiberDecoder::fsk105ShiftHz()));
        return;
    }

    if (RadioTelescopeMode::isMode(mode)) {
        QVector<FrequencyMarker> markers;
        FrequencyMarker low;
        low.frequencyHz = (m_spinRadioTelescopeLowHz != nullptr) ? m_spinRadioTelescopeLowHz->value() : RadioTelescopeMode::defaultLowFrequencyHz();
        low.label = QStringLiteral("L");
        low.color = QColor(80, 255, 120);
        low.width = 2;
        markers.append(low);
        FrequencyMarker high;
        high.frequencyHz = (m_spinRadioTelescopeHighHz != nullptr) ? m_spinRadioTelescopeHighHz->value() : RadioTelescopeMode::defaultHighFrequencyHz();
        high.label = QStringLiteral("H");
        high.color = QColor(255, 170, 60);
        high.width = 2;
        markers.append(high);
        m_waterfallWidget->setMarkers(markers);
        return;
    }

    if (WsprMode::isMode(mode)) {
        // WSPR signals sit in 1400-1600 Hz (wsprd searches 1500 +-110 Hz).
        QVector<FrequencyMarker> markers;
        for (int hz : {1400, 1600}) {
            FrequencyMarker edge;
            edge.frequencyHz = hz;
            edge.label = QString::number(hz);
            edge.color = QColor(120, 200, 255);
            edge.width = 1;
            markers.append(edge);
        }
        m_waterfallWidget->setMarkers(markers);
        return;
    }

    if (Msk144Mode::isMode(mode)) {
        QVector<FrequencyMarker> markers;
        FrequencyMarker rx;
        rx.frequencyHz = (m_spinMsk144RxFreq != nullptr) ? m_spinMsk144RxFreq->value() : 1500.0;
        // MSK144: 2000 baud MSK, tones at f -/+ 500 Hz; the main lobe spans
        // about f -/+ 1000 Hz. Marked: the two tones' span around f.
        rx.bandwidthHz = 1000.0;
        rx.centred = true;
        rx.label = QStringLiteral("RX");
        rx.color = QColor(80, 255, 120);
        rx.width = 2;
        rx.dashed = false;
        markers.append(rx);
        FrequencyMarker tx;
        tx.frequencyHz = (m_spinMsk144TxFreq != nullptr) ? m_spinMsk144TxFreq->value() : 1500.0;
        tx.bandwidthHz = 1000.0;
        tx.centred = true;
        tx.label = QStringLiteral("TX");
        tx.color = QColor(255, 80, 80);
        tx.width = 2;
        tx.dashed = true;
        markers.append(tx);
        m_waterfallWidget->setMarkers(markers);
        m_waterfallWidget->setTextOverlays({});
        return;
    }

    if (Js8Mode::isMode(mode)) {
        updateJs8WaterfallMarkers();
        return;
    }

    if (Q65Mode::isFamilyMode(mode)) {
        // Q65: 65 tones from the base tone, spaced baud x submode multiplier.
        const int q65Period = (m_cmbQ65Period != nullptr) ? m_cmbQ65Period->currentData().toInt()
                                                          : Q65Mode::defaultPeriodSeconds();
        const double q65BandwidthHz = 65.0 * Q65Mode::baud(q65Period) *
                                      Q65Mode::mshvToneSpacingMultiplier(currentQ65Submode());
        QVector<FrequencyMarker> markers;
        FrequencyMarker rx;
        rx.bandwidthHz = q65BandwidthHz;
        rx.frequencyHz = (m_spinQ65RxFreq != nullptr) ? m_spinQ65RxFreq->value() : 1500.0;
        rx.label = QStringLiteral("RX");
        rx.color = QColor(80, 255, 120);
        rx.width = 2;
        rx.dashed = false;
        markers.append(rx);
        FrequencyMarker tx;
        tx.frequencyHz = (m_spinQ65TxFreq != nullptr) ? m_spinQ65TxFreq->value() : 1500.0;
        tx.bandwidthHz = q65BandwidthHz;
        tx.label = QStringLiteral("TX");
        tx.color = QColor(255, 80, 80);
        tx.width = 2;
        tx.dashed = true;
        markers.append(tx);
        m_waterfallWidget->setMarkers(markers);
        return;
    }

    if (Ft8Mode::isFamilyMode(mode)) {
        const int rxHz = (m_spinFt8RxFreq != nullptr) ? m_spinFt8RxFreq->value() : 1500;
        const int txHz = (m_spinFt8TxFreq != nullptr) ? m_spinFt8TxFreq->value() : 1500;
        m_waterfallWidget->setMarkers(Ft8Mode::frequencyMarkers(rxHz, txHz, mode));
        updateFt8WaterfallOverlays();
        return;
    }

    m_waterfallWidget->setMarkers({});
    m_waterfallWidget->setTextOverlays({});
}

void MainWindow::handleWaterfallFrequencyClicked(double frequencyHz, Qt::MouseButton button)
{
    if (m_txRunning || m_offlineAnalysisActive) {
        return;
    }

    // The waterfall reaches up to 5000 Hz (DATA passband); each mode's own
    // spin box range limits further (PSK31 stays below 3500 Hz).
    const int roundedHz = qBound(100, static_cast<int>(qRound(frequencyHz)), 4900);
    const QString mode = ui->cmbMode->currentText();

    if (Msk144Mode::isMode(mode) && m_spinMsk144RxFreq != nullptr) {
        const int hz = qBound(m_spinMsk144RxFreq->minimum(), roundedHz, m_spinMsk144RxFreq->maximum());
        m_spinMsk144RxFreq->setValue(hz);
        applyMsk144Settings();
        appendLog(QStringLiteral("MSK144 RX frequency from waterfall: %1 Hz.").arg(hz));
        return;
    }

    if (Js8Mode::isMode(mode) && m_spinJs8RxFreq != nullptr) {
        const bool tx = button == Qt::RightButton || (m_chkJs8TxFollowsRx != nullptr && m_chkJs8TxFollowsRx->isChecked());
        js8SetOffset(roundedHz, button != Qt::RightButton, tx);
        appendLog(QStringLiteral("JS8 offset from waterfall: %1 Hz.").arg(roundedHz));
        return;
    }

    if (Q65Mode::isFamilyMode(mode) && m_spinQ65RxFreq != nullptr) {
        const int hz = qBound(m_spinQ65RxFreq->minimum(), roundedHz, m_spinQ65RxFreq->maximum());
        m_spinQ65RxFreq->setValue(hz);
        applyQ65Settings();
        appendLog(QStringLiteral("Q65 RX frequency from waterfall: %1 Hz.").arg(hz));
        return;
    }

    if (RadioTelescopeMode::isMode(mode) && m_spinRadioTelescopeLowHz != nullptr && m_spinRadioTelescopeHighHz != nullptr) {
        if (button == Qt::RightButton) {
            m_spinRadioTelescopeHighHz->setValue(qBound(m_spinRadioTelescopeHighHz->minimum(), roundedHz, m_spinRadioTelescopeHighHz->maximum()));
        } else {
            m_spinRadioTelescopeLowHz->setValue(qBound(m_spinRadioTelescopeLowHz->minimum(), roundedHz, m_spinRadioTelescopeLowHz->maximum()));
        }
        applyRadioTelescopeSettings();
        appendLog(QStringLiteral("Radio Telescope audio slice from waterfall: %1-%2 Hz.").arg(m_spinRadioTelescopeLowHz->value()).arg(m_spinRadioTelescopeHighHz->value()));
        return;
    }

    if (mode == RttyDecoder::modeName() &&
        m_spinRttyMarkHz != nullptr &&
        m_spinRttyShiftHz != nullptr &&
        m_cmbRttyPreset != nullptr) {
        const int shiftHz = m_spinRttyShiftHz->value();
        const int currentMark = m_spinRttyMarkHz->value();
        const int currentSpace = currentMark + shiftHz;
        const bool clickedSpace = qAbs(roundedHz - currentSpace) < qAbs(roundedHz - currentMark);

        int newMark = clickedSpace ? (roundedHz - shiftHz) : roundedHz;
        newMark = qBound(m_spinRttyMarkHz->minimum(), newMark, m_spinRttyMarkHz->maximum());

        if (newMark + shiftHz > 4900) {
            newMark = 4900 - shiftHz;
        }

        const int customIndex = m_cmbRttyPreset->findData(QStringLiteral("CUSTOM"));
        {
            const QSignalBlocker blockPreset(m_cmbRttyPreset);
            const QSignalBlocker blockMark(m_spinRttyMarkHz);
            if (customIndex >= 0) {
                m_cmbRttyPreset->setCurrentIndex(customIndex);
            }
            m_spinRttyMarkHz->setValue(newMark);
        }

        applyRttySettings();
        appendLog(QString("RTTY tones from waterfall: Mark %1 Hz, Space %2 Hz.")
                      .arg(newMark)
                      .arg(newMark + shiftHz));
        if (newMark + shiftHz > 3000)
            appendLog(uiText("rtty_tones_above_tx_passband", "Note: tones above about 3000 Hz are received, but the rig's TX filter would cut them on transmit."));
        return;
    }

    if (mode == Bpsk31Decoder::modeName() && m_spinBpsk31ToneHz != nullptr) {
        const int newTone = qBound(m_spinBpsk31ToneHz->minimum(),
                                   roundedHz,
                                   m_spinBpsk31ToneHz->maximum());
        {
            const QSignalBlocker blockTone(m_spinBpsk31ToneHz);
            m_spinBpsk31ToneHz->setValue(newTone);
        }

        applyBpsk31Settings();
        appendLog(QString("PSK tone from waterfall: %1 Hz.").arg(newTone));
        return;
    }

    if (mode == MfskDecoder::modeName() && m_spinMfskCenterHz != nullptr) {
        const int newCenter = qBound(m_spinMfskCenterHz->minimum(),
                                     roundedHz,
                                     m_spinMfskCenterHz->maximum());
        {
            const QSignalBlocker blockCenter(m_spinMfskCenterHz);
            m_spinMfskCenterHz->setValue(newCenter);
        }

        applyMfskSettings();
        appendLog(QString("MFSK center from waterfall: %1 Hz.").arg(newCenter));
        return;
    }

    if (mode == CwDecoder::modeName() && m_spinCwToneHz != nullptr) {
        const int newTone = qBound(m_spinCwToneHz->minimum(),
                                   roundedHz,
                                   m_spinCwToneHz->maximum());
        if (button == Qt::RightButton) {
            m_cwSecondaryEnabled = true;
            m_cwSecondaryToneHz = newTone;
            m_settings.cwSecondaryEnabled = true;
            m_settings.cwSecondaryToneHz = newTone;
            if (m_cwDecoder != nullptr) {
                invokeRxDecoder(m_cwDecoder, &CwDecoder::setSecondaryToneHz, static_cast<double>(newTone));
                invokeRxDecoder(m_cwDecoder, &CwDecoder::setSecondaryEnabled, true);
            }
            m_cwTrackedWpmB = 0.0;
            if (m_lblCwTrackedWpmB != nullptr) m_lblCwTrackedWpmB->setText(QStringLiteral("--"));
            updateCwDualRxStatusLabel();
            savePersistentSettings();
            updateWaterfallMarkers();
            appendLog(QString("CW RX B from waterfall: %1 Hz.").arg(newTone));
            return;
        }

        {
            const QSignalBlocker blockTone(m_spinCwToneHz);
            m_spinCwToneHz->setValue(newTone);
        }

        applyCwSettings();
        updateCwDualRxStatusLabel();
        appendLog(QString("CW RX A from waterfall: %1 Hz.").arg(newTone));
        return;
    }

    if (mode == HellschreiberDecoder::modeName() && m_spinHellToneHz != nullptr) {
        const int newTone = qBound(m_spinHellToneHz->minimum(),
                                   roundedHz,
                                   m_spinHellToneHz->maximum());
        {
            const QSignalBlocker blockTone(m_spinHellToneHz);
            m_spinHellToneHz->setValue(newTone);
        }

        applyHellSettings();
        appendLog(QString("Hellschreiber center tone from waterfall: %1 Hz.").arg(newTone));
        return;
    }



    if (Ft8Mode::isFamilyMode(mode) && m_spinFt8RxFreq != nullptr && m_spinFt8TxFreq != nullptr) {
        if (button == Qt::RightButton) {
            const int tx = qBound(m_spinFt8TxFreq->minimum(), roundedHz, m_spinFt8TxFreq->maximum());
            const QSignalBlocker blockTx(m_spinFt8TxFreq);
            m_spinFt8TxFreq->setValue(tx);
            m_settings.ft8TxFrequencyHz = tx;
            if (m_cmbFt8TxStrategy != nullptr) {
                const int idx = m_cmbFt8TxStrategy->findData(QStringLiteral("fixed"));
                if (idx >= 0) {
                    const QSignalBlocker blockStrategy(m_cmbFt8TxStrategy);
                    m_cmbFt8TxStrategy->setCurrentIndex(idx);
                }
            }
            if (m_chkFt8HoldTxFreq != nullptr) {
                const QSignalBlocker blockHold(m_chkFt8HoldTxFreq);
                m_chkFt8HoldTxFreq->setChecked(true);
            }
            m_settings.ft8TxFrequencyStrategy = QStringLiteral("fixed");
            m_settings.ft8HoldTxFrequency = true;
            appendLog(QString("%1 TX marker from waterfall: %2 Hz; strategy set to fixed/manual.")
                          .arg(Ft8Mode::profileForMode(mode).shortLabel)
                          .arg(m_spinFt8TxFreq->value()));
            updateWaterfallMarkers();
            savePersistentSettings();
        } else {
            applyFt8RuntimeFrequencySelection(roundedHz,
                                              QStringLiteral("manual RX focus marker from waterfall"),
                                              true);
            savePersistentSettings();
        }
        return;
    }
    if (mode == WeatherFaxDecoder::modeName()) {
        const int blackHz = ui->spinFaxBlackHz->value();
        const int whiteHz = ui->spinFaxWhiteHz->value();
        const int centerHz = (blackHz + whiteHz) / 2;
        const int halfSpan = qMax(50, qAbs(whiteHz - blackHz) / 2);

        const int dBlack = qAbs(roundedHz - blackHz);
        const int dWhite = qAbs(roundedHz - whiteHz);
        const int dCenter = qAbs(roundedHz - centerHz);

        int newBlack = blackHz;
        int newWhite = whiteHz;

        if (dCenter <= dBlack && dCenter <= dWhite) {
            newBlack = roundedHz - halfSpan;
            newWhite = roundedHz + halfSpan;
        } else if (dBlack <= dWhite) {
            newBlack = roundedHz;
        } else {
            newWhite = roundedHz;
        }

        newBlack = qBound(ui->spinFaxBlackHz->minimum(), newBlack, ui->spinFaxBlackHz->maximum());
        newWhite = qBound(ui->spinFaxWhiteHz->minimum(), newWhite, ui->spinFaxWhiteHz->maximum());

        if (qAbs(newWhite - newBlack) < 50) {
            if (newWhite >= newBlack) {
                newWhite = qMin(ui->spinFaxWhiteHz->maximum(), newBlack + 50);
            } else {
                newBlack = qMin(ui->spinFaxBlackHz->maximum(), newWhite + 50);
            }
        }

        {
            const QSignalBlocker blockBlack(ui->spinFaxBlackHz);
            const QSignalBlocker blockWhite(ui->spinFaxWhiteHz);
            ui->spinFaxBlackHz->setValue(newBlack);
            ui->spinFaxWhiteHz->setValue(newWhite);
        }

        applyWeatherFaxSettings();
        appendLog(QString("WEFAX tones from waterfall: black %1 Hz, white %2 Hz.")
                      .arg(newBlack)
                      .arg(newWhite));
    }
}


void MainWindow::handleRxAudioBlock(const AudioBlock &block)
{
    const QString modeName = (ui != nullptr && ui->cmbMode != nullptr)
        ? ui->cmbMode->currentText()
        : QString();

    if (Ft8Mode::isFamilyMode(modeName)) {
        // Routed directly AudioEngine -> Ft8RxDecoder in
        // setupProcessingConnections().  MainWindow never transports, gates
        // or duplicates live FT audio.
        return;
    }

    if (!m_rxRunning || m_txRunning || m_offlineAnalysisActive) {
        return;
    }

    if (RadioTelescopeMode::isMode(modeName)) return; // RX worker owns measurement audio.

    // Live decoders receive capture directly through RxDecoderWorker.
}




void MainWindow::applyWeatherFaxSettings()
{
    if (m_weatherFaxDecoder == nullptr) {
        return;
    }

    const int lpm = ui->cmbFaxLpm->currentText().toInt();
    const int blackHz = ui->spinFaxBlackHz->value();
    const int whiteHz = ui->spinFaxWhiteHz->value();
    const bool autoStartPhasing = ui->chkFaxAutoStartPhasing->isChecked();
    const bool autoToneTracking = ui->chkFaxAutoToneTracking->isChecked();
    const bool inputBandpass = ui->chkFaxInputBandpass->isChecked();
    const bool autoSlant = false;
    const double manualSlantPpm = 0.0;
    const QString linePresetKey = ui->cmbFaxLinePreset->currentData().toString();
    const int imageLines = qBound(256, m_settings.weatherFaxImageLines, 12000);
    const bool endOfSignal = ui->chkFaxEndOfSignal->isChecked();
    const int endTimeoutSec = ui->spinFaxEndTimeoutSec->value();
    const bool autoSave = ui->chkFaxAutoSave->isChecked();
    const QString outputFolder = ui->editFaxOutputFolder->text().trimmed().isEmpty()
                                     ? defaultWeatherFaxOutputFolder()
                                     : ui->editFaxOutputFolder->text().trimmed();

    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setLpm, lpm);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoStartEnabled, autoStartPhasing);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoToneTrackingEnabled, autoToneTracking);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setInputBandpassEnabled, inputBandpass);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoSlantCorrectionEnabled, false);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setManualSlantPpm, 0.0);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setTargetImageLines, imageLines);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setEndOfSignalCompletionEnabled, endOfSignal);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setEndOfSignalTimeoutSec, endTimeoutSec);

    if (whiteHz <= blackHz + 50) {
        invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setToneRange, static_cast<double>(blackHz),
                                          static_cast<double>(whiteHz));
        return;
    }

    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setToneRange, static_cast<double>(blackHz),
                                      static_cast<double>(whiteHz));

    m_settings.weatherFaxLpm = lpm;
    m_settings.weatherFaxBlackHz = blackHz;
    m_settings.weatherFaxWhiteHz = whiteHz;
    m_settings.weatherFaxAutoStartPhasing = autoStartPhasing;
    m_settings.weatherFaxAutoToneTracking = autoToneTracking;
    m_settings.weatherFaxInputBandpass = inputBandpass;
    m_settings.weatherFaxAutoSlantCorrection = autoSlant;
    m_settings.weatherFaxManualSlantPpm = manualSlantPpm;
    m_settings.weatherFaxLinePreset = linePresetKey;
    m_settings.weatherFaxImageLines = imageLines;
    m_settings.weatherFaxAutoSave = autoSave;
    m_settings.weatherFaxOutputFolder = outputFolder;
    m_settings.weatherFaxEndOfSignal = endOfSignal;
    m_settings.weatherFaxEndOfSignalTimeoutSec = endTimeoutSec;

    updateLinePresetSelectionFromCurrentValues();
    m_settings.weatherFaxLinePreset = ui->cmbFaxLinePreset->currentData().toString();
    savePersistentSettings();
    updateCwDualRxStatusLabel();
    updateWaterfallMarkers();
    updateTxPreview();
}

void MainWindow::applySstvSettings()
{
    if (m_sstvDecoder == nullptr) {
        return;
    }

    const QString modeName = ui->cmbSstvMode->currentText().trimmed().isEmpty()
                                 ? QString("Martin M1")
                                 : ui->cmbSstvMode->currentText().trimmed();
    invokeRxDecoder(m_sstvDecoder,&SstvDecoder::setAutoVisEnabled,m_settings.sstvAutoVis);
    const int width=SstvDecoder::imageSizeForMode(modeName).width();
    {
        const QSignalBlocker h(ui->spinSstvHorizontalShift),r(ui->spinSstvRedShift),b(ui->spinSstvBlueShift);
        ui->spinSstvHorizontalShift->setRange(-width,width);
        ui->spinSstvRedShift->setRange(-qMax(8,width/3),qMax(8,width/3));
        ui->spinSstvBlueShift->setRange(-qMax(8,width/3),qMax(8,width/3));
    }
    const bool autoSync = ui->chkSstvAutoSync->isChecked();
    const int horizontalShiftPixels = ui->spinSstvHorizontalShift->value();
    const int redShiftPixels = ui->spinSstvRedShift->value();
    const int blueShiftPixels = ui->spinSstvBlueShift->value();

    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::setModeName, modeName);
    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::setAutoSyncEnabled, autoSync);
    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::setHorizontalShiftPixels, horizontalShiftPixels);
    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::setColorShiftPixels, redShiftPixels, blueShiftPixels);

    m_settings.sstvMode = modeName;
    m_settings.sstvAutoSync = autoSync;
    m_settings.sstvHorizontalShiftPixels = horizontalShiftPixels;
    m_settings.sstvRedShiftPixels = redShiftPixels;
    m_settings.sstvBlueShiftPixels = blueShiftPixels;

    savePersistentSettings();
    updateCwDualRxStatusLabel();
    updateWaterfallMarkers();
    updateTxPreview();
}







void MainWindow::applyFt8Settings()
{
    if (m_editFt8DxCall == nullptr || m_editFt8DxGrid == nullptr ||
        m_cmbFt8Band == nullptr || m_spinFt8RxFreq == nullptr ||
        m_spinFt8TxFreq == nullptr || m_lblFt8DecodeEngine == nullptr ||
        m_radioFt8TxFirst == nullptr ||
        m_chkFt8AutoSeq == nullptr || m_chkFt8CqRepeat == nullptr ||
        m_chkFt8AutoLog == nullptr || m_chkFt8CallerQueue == nullptr ||
        m_chkFt8HoldTxFreq == nullptr || m_cmbFt8TxStrategy == nullptr ||
        m_chkFt8DeepDecode == nullptr || m_chkFt8DspPlusDecode == nullptr ||
        m_spinFt8CqTimeoutMin == nullptr || m_spinFt8NoResponseLimit == nullptr ||
        m_cmbFtLiveDecodeDepth == nullptr) {
        return;
    }

    m_settings.ft8MyCallsign = stationCallsign();
    m_settings.ft8MyGrid = stationLocator();
    m_settings.ft8DxCallsign = m_editFt8DxCall->text().trimmed().toUpper();
    m_settings.ft8DxGrid = m_editFt8DxGrid->text().trimmed().toUpper();
    m_settings.ft8Band = m_cmbFt8Band->currentText();
    m_settings.ft8RxFrequencyHz = m_spinFt8RxFreq->value();
    m_settings.ft8TxFrequencyHz = m_spinFt8TxFreq->value();
    // v2.19: single FT RX pipeline.  Keep the setting key only for backwards
    // profile compatibility; do not expose or persist pseudo-engine choices.
    m_settings.ft8DecodeEngine = QStringLiteral("mshv");
    m_settings.ft8TxFirstPeriod = m_radioFt8TxFirst->isChecked();
    m_settings.ft8AutoSequence = true;
    m_settings.ft8CqRepeat = m_chkFt8CqRepeat->isChecked();
    m_settings.ft8AutoLog = m_chkFt8AutoLog->isChecked();
    m_settings.ft8QueueCallers = m_chkFt8CallerQueue->isChecked();
    m_settings.ft8TxFrequencyStrategy = ft8TxFrequencyStrategyKey();
    m_settings.ft8HoldTxFrequency = (m_settings.ft8TxFrequencyStrategy == QStringLiteral("fixed"));
    if (m_chkFt8HoldTxFreq->isChecked() != m_settings.ft8HoldTxFrequency) {
        const QSignalBlocker blockHold(m_chkFt8HoldTxFreq);
        m_chkFt8HoldTxFreq->setChecked(m_settings.ft8HoldTxFrequency);
    }
    const QString liveDepth = QStringLiteral("adaptive");
    m_settings.ft8LiveDecodeDepth = liveDepth;
    m_settings.ft8DeepDecode = true;
    m_settings.ft8DspPlusDecode = true;
    if (m_chkFt8DeepDecode != nullptr) {
        const QSignalBlocker blockDeep(m_chkFt8DeepDecode);
        m_chkFt8DeepDecode->setChecked(m_settings.ft8DeepDecode);
    }
    if (m_chkFt8DspPlusDecode != nullptr) {
        const QSignalBlocker blockDsp(m_chkFt8DspPlusDecode);
        m_chkFt8DspPlusDecode->setChecked(m_settings.ft8DspPlusDecode);
    }
    m_settings.ft8CqRepeatCount = m_spinFt8CqTimeoutMin->value();
    m_settings.ft8NoResponseRetryCount = m_spinFt8NoResponseLimit->value();

    const QString activeModeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    if (m_ft8RxDecoder != nullptr) {
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setModeName", Qt::QueuedConnection, Q_ARG(QString, activeModeName));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setDecodeEngine", Qt::QueuedConnection, Q_ARG(QString, QStringLiteral("mshv")));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setDeepDecodeEnabled", Qt::QueuedConnection, Q_ARG(bool, m_settings.ft8DeepDecode));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setDspPlusDecodeEnabled", Qt::QueuedConnection, Q_ARG(bool, m_settings.ft8DspPlusDecode));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setGpuSyncEnabled", Qt::QueuedConnection, Q_ARG(bool, m_settings.ftGpuSyncEnabled));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setGpuDecodeEnabled", Qt::QueuedConnection, Q_ARG(bool, m_settings.ftGpuDecodeEnabled));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setDriftRxOptions", Qt::QueuedConnection, Q_ARG(bool, m_settings.ftDriftRxEnabled), Q_ARG(double, m_settings.ftDriftMaxHzPerSec));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setLateDecodeEnabled", Qt::QueuedConnection, Q_ARG(bool, m_settings.ftLateDecodeEnabled));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setRxMarkerHz", Qt::QueuedConnection, Q_ARG(int, m_settings.ft8RxFrequencyHz));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setMyCall", Qt::QueuedConnection, Q_ARG(QString, stationCallsign()));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setDxCall", Qt::QueuedConnection, Q_ARG(QString, m_settings.ft8DxCallsign));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setQsoDeadlineActive", Qt::QueuedConnection, Q_ARG(bool, m_ftSession.qsoActive));
    }
    if (m_ftSlotScheduler != nullptr) {
        QMetaObject::invokeMethod(m_ftSlotScheduler,
                                  "configure",
                                  Qt::QueuedConnection,
                                  Q_ARG(QString, activeModeName),
                                  Q_ARG(bool, m_settings.ft8TxFirstPeriod));
    }

    refreshFt8StandardMessages();
    updateFt8SlotStatus();
    updateFtBandFrequencyUi();
    updateWaterfallMarkers();
    updateFt8SequencerUi();
    savePersistentSettings();
}


QString MainWindow::ft8TxFrequencyStrategyKey() const
{
    QString key;
    if (m_cmbFt8TxStrategy != nullptr) {
        key = m_cmbFt8TxStrategy->currentData().toString().trimmed().toLower();
    }
    if (key.isEmpty()) {
        key = m_settings.ft8TxFrequencyStrategy.trimmed().toLower();
    }
    if (key != QStringLiteral("fixed") && key != QStringLiteral("auto_free") && key != QStringLiteral("follow_rx")) {
        key = (m_chkFt8HoldTxFreq != nullptr && m_chkFt8HoldTxFreq->isChecked())
            ? QStringLiteral("fixed")
            : QStringLiteral("auto_free");
    }
    return key;
}

void MainWindow::pruneFt8AudioActivity()
{
    const qint64 nowMs = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
    const QString modeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
    const qint64 keepMs = static_cast<qint64>(qMax(profile.slotMs * 4, 45000));
    QVector<Ft8AudioActivity> kept;
    kept.reserve(m_ft8RecentAudioActivity.size());
    for (const Ft8AudioActivity &a : std::as_const(m_ft8RecentAudioActivity)) {
        const qint64 t = a.heardUtc.isValid() ? a.heardUtc.toMSecsSinceEpoch() : a.slotStartUtcMs;
        if (a.frequencyHz >= 100 && a.frequencyHz <= 3000 && t > 0 && nowMs - t <= keepMs) {
            kept.append(a);
        }
    }
    if (kept.size() > 300) {
        kept = kept.mid(kept.size() - 300);
    }
    m_ft8RecentAudioActivity = kept;
}

void MainWindow::rememberFt8AudioActivity(const Ft8RxDecoder::Decode &decode, const QString &callHint)
{
    if (decode.frequencyHz < 100 || decode.frequencyHz > 3000) {
        return;
    }
    Ft8AudioActivity a;
    a.frequencyHz = decode.frequencyHz;
    a.slotStartUtcMs = decode.slotStartUtcMs;
    a.heardUtc = QDateTime::currentDateTimeUtc();
    a.call = callHint.trimmed().toUpper();
    m_ft8RecentAudioActivity.append(a);
    pruneFt8AudioActivity();
}

int MainWindow::chooseFt8AutoFreeTxFrequency(int wantedHz, QString *reason) const
{
    const int low = 300;
    const int high = 2700;
    const int preferredLow = 900;
    const int preferredHigh = 2100;
    const int stepHz = 10;
    const int guardHz = qBound(60, m_settings.ft8TxGuardHz, 220);

    QVector<int> occupied;
    occupied.reserve(m_ft8RecentAudioActivity.size() + 8);
    const qint64 nowMs = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
    const QString modeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
    const qint64 keepMs = static_cast<qint64>(qMax(profile.slotMs * 4, 45000));
    for (const Ft8AudioActivity &a : m_ft8RecentAudioActivity) {
        const qint64 t = a.heardUtc.isValid() ? a.heardUtc.toMSecsSinceEpoch() : a.slotStartUtcMs;
        if (a.frequencyHz >= 100 && a.frequencyHz <= 3000 && t > 0 && nowMs - t <= keepMs) {
            occupied.append(a.frequencyHz);
        }
    }
    if (m_spinFt8RxFreq != nullptr) {
        occupied.append(m_spinFt8RxFreq->value());
    }
    if (wantedHz >= 100 && wantedHz <= 3000) {
        occupied.append(wantedHz);
    }

    auto clearAt = [&](int hz) -> bool {
        if (hz < low || hz > high) {
            return false;
        }
        for (int f : occupied) {
            if (qAbs(f - hz) <= guardHz) {
                return false;
            }
        }
        return true;
    };

    int bestHz = 0;
    int bestScore = -1000000;
    for (int hz = low; hz <= high; hz += stepHz) {
        if (!clearAt(hz)) {
            continue;
        }
        int score = 10000;
        if (hz >= preferredLow && hz <= preferredHigh) {
            score += 2500;
        }
        // Prefer the middle of the audio passband, but avoid gratuitous jumps
        // if the current TX marker is already clear.
        score -= qAbs(hz - 1500) / 2;
        if (m_spinFt8TxFreq != nullptr) {
            score -= qAbs(hz - m_spinFt8TxFreq->value()) / 8;
        }
        if (score > bestScore) {
            bestScore = score;
            bestHz = hz;
        }
    }

    if (bestHz <= 0) {
        bestHz = qBound(low, wantedHz > 0 ? wantedHz : 1500, high);
        if (reason != nullptr) {
            *reason = QStringLiteral("no clear slot found; using bounded fallback %1 Hz").arg(bestHz);
        }
        return bestHz;
    }

    if (reason != nullptr) {
        *reason = QStringLiteral("auto-free %1 Hz, guard ±%2 Hz from recent decodes").arg(bestHz).arg(guardHz);
    }
    return bestHz;
}

int MainWindow::resolveFt8TxFrequencyForStrategy(int correspondentHz, QString *reason) const
{
    const QString strategy = ft8TxFrequencyStrategyKey();
    if (strategy == QStringLiteral("fixed")) {
        const int tx = (m_spinFt8TxFreq != nullptr) ? m_spinFt8TxFreq->value() : m_settings.ft8TxFrequencyHz;
        if (reason != nullptr) {
            *reason = QStringLiteral("fixed/manual TX marker %1 Hz").arg(tx);
        }
        return qBound(100, tx, 3000);
    }
    if (strategy == QStringLiteral("follow_rx")) {
        const int tx = qBound(100, correspondentHz > 0 ? correspondentHz : ((m_spinFt8RxFreq != nullptr) ? m_spinFt8RxFreq->value() : 1500), 3000);
        if (reason != nullptr) {
            *reason = QStringLiteral("following correspondent/RX frequency %1 Hz").arg(tx);
        }
        return tx;
    }
    return chooseFt8AutoFreeTxFrequency(correspondentHz, reason);
}

void MainWindow::applyFt8RuntimeFrequencySelection(int rxHz, const QString &source, bool updateTx)
{
    const int boundedRx = qBound(100, rxHz, 3000);
    const int oldRx = (m_spinFt8RxFreq != nullptr) ? m_spinFt8RxFreq->value() : m_settings.ft8RxFrequencyHz;
    const int oldTx = (m_spinFt8TxFreq != nullptr) ? m_spinFt8TxFreq->value() : m_settings.ft8TxFrequencyHz;
    if (m_spinFt8RxFreq != nullptr) {
        const QSignalBlocker blockRx(m_spinFt8RxFreq);
        m_spinFt8RxFreq->setValue(boundedRx);
        m_settings.ft8RxFrequencyHz = boundedRx;
    }
    if (m_ft8RxDecoder != nullptr) {
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setRxMarkerHz", Qt::QueuedConnection, Q_ARG(int, boundedRx));
    }

    QString why;
    if (updateTx && m_spinFt8TxFreq != nullptr) {
        const int txHz = resolveFt8TxFrequencyForStrategy(boundedRx, &why);
        const QSignalBlocker blockTx(m_spinFt8TxFreq);
        m_spinFt8TxFreq->setValue(qBound(m_spinFt8TxFreq->minimum(), txHz, m_spinFt8TxFreq->maximum()));
        m_settings.ft8TxFrequencyHz = m_spinFt8TxFreq->value();
    }

    const bool important = source.contains(QStringLiteral("manual"), Qt::CaseInsensitive) ||
                           source.contains(QStringLiteral("AutoQSO"), Qt::CaseInsensitive) ||
                           source.contains(QStringLiteral("reclaim"), Qt::CaseInsensitive);
    if (important || qAbs(oldRx - m_settings.ft8RxFrequencyHz) >= 20 ||
        (updateTx && qAbs(oldTx - m_settings.ft8TxFrequencyHz) >= 20)) {
        appendLog(QString("FT frequency: RX focus %1 Hz, TX marker %2 Hz (%3) — %4.")
                      .arg(m_settings.ft8RxFrequencyHz)
                      .arg(m_settings.ft8TxFrequencyHz)
                      .arg(ft8TxFrequencyStrategyKey())
                      .arg(source.isEmpty() ? why : source + (why.isEmpty() ? QString() : QStringLiteral("; ") + why)));
    }
    updateWaterfallMarkers();
}

void MainWindow::refreshFt8StandardMessages()
{
    if (m_tableFt8TxMessages == nullptr) {
        return;
    }

    const QString myCall = stationCallsign();
    const QString myGrid = stationLocator();
    const QString dxCall = (m_editFt8DxCall != nullptr) ? m_editFt8DxCall->text().trimmed().toUpper() : QString();
    const QString dxGrid = (m_editFt8DxGrid != nullptr) ? m_editFt8DxGrid->text().trimmed().toUpper() : QString();

    if (myCall.isEmpty() || myGrid.isEmpty()) {
        m_ftStandardMessages = FtStandardMessageSet();
        const QString warning = uiText("station_identity_required_short", "Set My Call and My Locator in Settings -> User/QTH");
        for (int row = 0; row < FtStandardMessageSet::RowCount; ++row) {
            QTableWidgetItem *item = m_tableFt8TxMessages->item(row, 2);
            if (item == nullptr) {
                item = new QTableWidgetItem();
                m_tableFt8TxMessages->setItem(row, 2, item);
            }
            item->setText(row == 0 ? warning : QString());
        }
        updateFt8SequencerUi();
        return;
    }

    const int reportDb = m_ftSession.haveLastSnr ? m_ftSession.lastSnrDb : -10;
    QString report = formatFt8SignalReport(reportDb, false);
    QString rReport = formatFt8SignalReport(reportDb, true);

    // The QSO session owns the active reports once a QSO is underway.  The
    // standard-message table is rebuilt from the same object used by the
    // sequencer and FtTxPlan, so Tx3/Tx4 cannot silently drift apart from the
    // message actually armed for the next slot.
    const QString seqReport = m_ftSession.reportSent.trimmed().toUpper();
    if (!seqReport.isEmpty()) {
        if (seqReport.startsWith(QLatin1Char('R'))) {
            rReport = seqReport;
        } else {
            report = seqReport;
        }
    }

    FtStandardMessageSet::Inputs inputs;
    inputs.myCall = myCall;
    inputs.myGrid = myGrid;
    inputs.dxCall = dxCall;
    inputs.dxGrid = dxGrid;
    inputs.report = report;
    inputs.rReport = rReport;
    inputs.cqTarget = m_settings.ft8CqTarget;
    inputs.audioFrequencyHz = (m_spinFt8TxFreq != nullptr) ? m_spinFt8TxFreq->value() : m_settings.ft8TxFrequencyHz;
    m_ftStandardMessages.rebuild(inputs);

    for (int row = 0; row < FtStandardMessageSet::RowCount; ++row) {
        QTableWidgetItem *item = m_tableFt8TxMessages->item(row, 2);
        if (item == nullptr) {
            item = new QTableWidgetItem();
            m_tableFt8TxMessages->setItem(row, 2, item);
        }
        item->setText(m_ftStandardMessages.message(row));
    }
    updateFt8SkipLocatorRowStyle();
}

// Ctrl + left click on Tx2 switches it off/on: answers then start with the report (Tx3), as JTDX "Skip Tx1".
void MainWindow::toggleFt8SkipLocatorAnswer()
{
    m_settings.ft8SkipLocatorAnswer = !m_settings.ft8SkipLocatorAnswer;
    savePersistentSettings();
    updateFt8SkipLocatorRowStyle();
    appendLog(m_settings.ft8SkipLocatorAnswer
        ? uiText("ft_skip_tx2_on", "Tx1 skipped: answers start with the report (Tx2). Ctrl+click on Tx1 switches it on again.")
        : uiText("ft_skip_tx2_off", "Tx1 on again: answers start with the locator."));
}

void MainWindow::updateFt8SkipLocatorRowStyle()
{
    if (m_tableFt8TxMessages == nullptr || m_tableFt8TxMessages->rowCount() <= FtStandardMessageSet::Tx2Locator) return;
    const bool skip = m_settings.ft8SkipLocatorAnswer;
    const QColor grey = m_tableFt8TxMessages->palette().color(QPalette::Disabled, QPalette::Text);
    for (int col = 0; col < m_tableFt8TxMessages->columnCount(); ++col) {
        QTableWidgetItem *item = m_tableFt8TxMessages->item(FtStandardMessageSet::Tx2Locator, col);
        if (item == nullptr) continue;
        if (skip) item->setForeground(QBrush(grey)); else item->setData(Qt::ForegroundRole, QVariant());
        QFont font = item->font();
        font.setItalic(skip);
        item->setFont(font);
        item->setToolTip(skip ? uiText("ft_skip_tx2_tip", "Tx1 is skipped: answers start with the report (Tx2). Ctrl+click switches Tx1 on again.")
                              : uiText("ft_skip_tx2_tip_off", "Ctrl+click: skip Tx1 and answer directly with the report (Tx2)."));
    }
}

// The first message of an answer to a station: Tx2 (locator), or Tx3 (report) when Tx2 is skipped.
int MainWindow::ft8AnswerStartRow() const
{
    return m_settings.ft8SkipLocatorAnswer ? int(FtStandardMessageSet::Tx3Report) : int(FtStandardMessageSet::Tx2Locator);
}

void MainWindow::updateFtUtcClockVisibility(const QString &modeName)
{
    const QString activeModeName = !modeName.isEmpty()
        ? modeName
        : ((ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QString());
    const bool showFtClock = Ft8Mode::isFamilyMode(activeModeName);
    const bool slotMode = showFtClock || Js8Mode::isMode(activeModeName) || Q65Mode::isFamilyMode(activeModeName) ||
                          Msk144Mode::isMode(activeModeName) || WsprMode::isMode(activeModeName);

    if (m_grpFt8UtcClock != nullptr) {
        m_grpFt8UtcClock->setVisible(slotMode);
        if (auto *box = qobject_cast<QGroupBox *>(m_grpFt8UtcClock)) box->setTitle(showFtClock ? uiText("ft_period_clock", "FT periods")
                                               : uiText("slot_period_clock", "%1 slots").arg(
                                                     Q65Mode::isFamilyMode(activeModeName) ? QStringLiteral("Q65") : activeModeName));
        if (!showFtClock) m_grpFt8UtcClock->setToolTip(QString());
    }
    // FT is driven by its slot scheduler; the other slot modes by this timer.
    if (slotMode && !showFtClock) {
        if (!m_slotClockTimer.isActive()) m_slotClockTimer.start();
        updateSlotModeClock();
    } else {
        m_slotClockTimer.stop();
    }
    updateRigReadout();
}


void MainWindow::updateSlotModeClock()
{
    if (m_ft8SlotClock == nullptr || ui == nullptr || ui->cmbMode == nullptr) return;
    const QString mode = ui->cmbMode->currentText();
    int periodS = 0;
    bool periodChoice = true;
    bool txFirst = true;
    QString label;
    if (Js8Mode::isMode(mode)) {
        periodS = Js8Mode::parameters(currentJs8Submode()).periodSeconds; periodChoice = false; label = QStringLiteral("JS8");
    } else if (WsprMode::isMode(mode)) {
        periodS = 120; periodChoice = false; label = QStringLiteral("WSPR");
    } else if (Q65Mode::isFamilyMode(mode)) {
        periodS = m_cmbQ65Period != nullptr ? m_cmbQ65Period->currentData().toInt() : 60;
        txFirst = m_chkQ65TxFirst == nullptr || m_chkQ65TxFirst->isChecked(); label = QStringLiteral("Q65");
    } else if (Msk144Mode::isMode(mode)) {
        periodS = m_cmbMsk144Period != nullptr ? m_cmbMsk144Period->currentData().toInt() : 15;
        txFirst = m_chkMsk144TxFirst == nullptr || m_chkMsk144TxFirst->isChecked(); label = QStringLiteral("MSK144");
    } else {
        m_slotClockTimer.stop();
        return;
    }
    periodS = qMax(1, periodS);
    const QDateTime now = QDateTime::currentDateTimeUtc();
    const QTime t = now.time();
    const qint64 msOfDay = qint64(t.msecsSinceStartOfDay());
    const qint64 cycleMs = 2LL * periodS * 1000;
    const qint64 cyclePosMs = msOfDay % cycleMs;
    const bool firstPeriodNow = cyclePosMs < periodS * 1000LL;
    // Periods with a first/second choice: TX window as selected; JS8/WSPR:
    // TX while actually transmitting.
    const bool txWindow = periodChoice ? (firstPeriodNow == txFirst) : (m_txRunning || m_lastRigPttOn);
    m_ft8SlotClock->setSlotState(double(cyclePosMs) / 1000.0, firstPeriodNow, txWindow,
                                 double(periodS), double(cycleMs) / 1000.0, label, periodChoice);
    if (m_lcdFt8UtcClock != nullptr) m_lcdFt8UtcClock->display(t.toString(QStringLiteral("HH:mm:ss")));
}

void MainWindow::updateFt8SlotStatus()
{
    const QString modeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
    const int slotMs = qMax(1000, profile.slotMs);
    const int cycleMs = qMax(slotMs * 2, profile.cycleMs);

    const QDateTime now = QDateTime::currentDateTimeUtc();
    const QTime t = now.time();
    const int msOfDay = (((t.hour() * 60 + t.minute()) * 60) + t.second()) * 1000 + t.msec();

    // Use one shared UTC phase model for the dial, labels and scheduler:
    // FT8  = 30 s cycle split into 15 + 15 s periods.
    // FT4  = 15 s cycle split into 7.5 + 7.5 s periods.
    // The previous code was mathematically close, but it still let the clock
    // widget look FT8-centric and made FT4 half-second boundaries hard to see.
    const int cyclePosMs = msOfDay % cycleMs;
    const int slotIndexInCycle = qBound(0, cyclePosMs / slotMs, 1);
    const int slotElapsedMs = cyclePosMs - slotIndexInCycle * slotMs;
    const bool firstPeriodNow = (slotIndexInCycle == 0);
    const bool txFirst = (m_radioFt8TxFirst != nullptr) ? m_radioFt8TxFirst->isChecked() : true;
    const bool txWindow = (firstPeriodNow == txFirst);
    const int remainMs = qMax(0, slotMs - slotElapsedMs);
    const double remainExactSec = static_cast<double>(remainMs) / 1000.0;
    const double cycleSeconds = static_cast<double>(cyclePosMs) / 1000.0;

    const QString first = uiText("first_period", "first period");
    const QString second = uiText("second_period", "second period");
    const QString selectedPeriod = txFirst ? first : second;
    const QString window = txWindow ? uiText("ft8_tx_window", "TX window")
                                    : uiText("ft8_rx_window", "RX window");

    // Only FT owns the shared slot clock; JS8/Q65/MSK144/WSPR draw it in
    // updateSlotModeClock() (two writers made it flicker between RX and TX).
    const bool ftClock = Ft8Mode::isFamilyMode(modeName);
    if (m_ft8SlotClock != nullptr && ftClock) {
        m_ft8SlotClock->setSlotState(cycleSeconds,
                                      firstPeriodNow,
                                      txWindow,
                                      static_cast<double>(slotMs) / 1000.0,
                                      static_cast<double>(cycleMs) / 1000.0,
                                      profile.shortLabel);
    }
    if (m_lcdFt8UtcClock != nullptr && ftClock) {
        m_lcdFt8UtcClock->display(t.toString("HH:mm:ss"));
    }
    if (m_lblFt8WindowStatus != nullptr) {
        const QString currentPeriod = firstPeriodNow ? QStringLiteral("I") : QStringLiteral("II");
        const QString timingDetail = txWindow
            ? uiText("ft8_tx_window_ends_in", "TX window ends in %1 s")
                  .arg(QString::number(remainExactSec, 'f', 1))
            : uiText("ft8_next_tx_in", "next TX in %1 s")
                  .arg(QString::number(static_cast<double>(millisecondsToNextFt8TxPeriod()) / 1000.0, 'f', 1));
        // Keep the always-visible line scannable in the narrow side panel.
        // The natural-language explanation remains in the tooltip.
        m_lblFt8WindowStatus->setText(QStringLiteral("%1 · %2 · %3 s")
                                         .arg(currentPeriod,
                                              txWindow ? QStringLiteral("TX") : QStringLiteral("RX"),
                                              QString::number(remainExactSec, 'f', 1)));
        m_lblFt8WindowStatus->setToolTip(window + QStringLiteral(" · ") + timingDetail);
        m_lblFt8WindowStatus->setStyleSheet(QStringLiteral("font-weight: 500; font-size: 9pt;"));
        M3Ui::setSemanticRole(m_lblFt8WindowStatus,
                                    txWindow ? QStringLiteral("negative")
                                             : QStringLiteral("positive"));
    }
    updateFt8SequencerUi();
    updateFt8WaterfallOverlays();
    updateFt8DecodePerformanceUi();
}


void MainWindow::handleFtSlotUpdated(const QString &modeLabel,
                                     int slotMs,
                                     int cycleMs,
                                     bool firstPeriodNow,
                                     bool /*txWindow*/,
                                     int cyclePosMs,
                                     int slotElapsedMs,
                                     int remainMs,
                                     qint64 nowUtcMs)
{
    const double remainExactSec = static_cast<double>(remainMs) / 1000.0;
    const double cycleSeconds = static_cast<double>(cyclePosMs) / 1000.0;
    const bool txFirst = (m_radioFt8TxFirst != nullptr) ? m_radioFt8TxFirst->isChecked() : true;

    const bool txWindow = (firstPeriodNow == txFirst);
    const QString first = uiText("first_period", "first period");
    const QString second = uiText("second_period", "second period");
    const QString selectedPeriod = txFirst ? first : second;
    const QString window = txWindow ? uiText("ft8_tx_window", "TX window")
                                    : uiText("ft8_rx_window", "RX window");

    const bool ftClock = ui != nullptr && ui->cmbMode != nullptr && Ft8Mode::isFamilyMode(ui->cmbMode->currentText());
    if (m_ft8SlotClock != nullptr && ftClock) {
        m_ft8SlotClock->setSlotState(cycleSeconds,
                                      firstPeriodNow,
                                      txWindow,
                                      static_cast<double>(slotMs) / 1000.0,
                                      static_cast<double>(cycleMs) / 1000.0,
                                      modeLabel);
    }
    if (m_lcdFt8UtcClock != nullptr && ftClock) {
        m_lcdFt8UtcClock->display(QDateTime::fromMSecsSinceEpoch(nowUtcMs, Qt::UTC).time().toString("HH:mm:ss"));
    }
    if (m_lblFt8WindowStatus != nullptr) {
        const QString currentPeriod = firstPeriodNow ? QStringLiteral("I") : QStringLiteral("II");
        const QString timingDetail = txWindow
            ? uiText("ft8_tx_window_ends_in", "TX window ends in %1 s")
                  .arg(QString::number(remainExactSec, 'f', 1))
            : uiText("ft8_next_tx_in", "next TX in %1 s")
                  .arg(QString::number(static_cast<double>(millisecondsToNextFt8TxPeriod()) / 1000.0, 'f', 1));
        m_lblFt8WindowStatus->setText(QStringLiteral("%1 · %2 · %3 s")
                                         .arg(currentPeriod,
                                              txWindow ? QStringLiteral("TX") : QStringLiteral("RX"),
                                              QString::number(remainExactSec, 'f', 1)));
        m_lblFt8WindowStatus->setToolTip(window + QStringLiteral(" · ") + timingDetail);
        m_lblFt8WindowStatus->setStyleSheet(QStringLiteral("font-weight: 500; font-size: 9pt;"));
        M3Ui::setSemanticRole(m_lblFt8WindowStatus,
                                    txWindow ? QStringLiteral("negative")
                                             : QStringLiteral("positive"));
    }
    // RX restart after FT TX belongs to the TX-completion path. Restarting it
    // here raced that path and produced duplicate capture starts/partial slots.

    updateFt8WaterfallOverlays();
    updateFt8DecodePerformanceUi();
}

void MainWindow::handleFtScheduledPttPrearmDue(const QString &token,
                                                qint64 slotBoundaryUtcMs,
                                                int audioTargetDelayMs,
                                                int pttLeadMs,
                                                qint64 nowUtcMs)
{
    Q_UNUSED(nowUtcMs);
    if (!m_ft8PendingTxArmed || token != m_ft8PendingTxToken) {
        appendLog("FT timing: stale scheduler PTT pre-arm event ignored.");
        return;
    }
    m_pendingFt8TxPlan.slotBoundaryUtcMs = slotBoundaryUtcMs;
    m_pendingFt8TxPlan.audioTargetDelayMs = qMax(0, audioTargetDelayMs);
    m_pendingFt8TxPlan.pttLeadMs = qMax(0, pttLeadMs);
    m_pendingFt8TxPlan.slotBoundaryUtcMs = slotBoundaryUtcMs;
    beginScheduledFt8Transmit();
}

void MainWindow::handleFtScheduledTxDue(const QString &token,
                                        qint64 slotBoundaryUtcMs,
                                        int audioTargetDelayMs,
                                        int pttLeadMs,
                                        qint64 nowUtcMs)
{
    Q_UNUSED(nowUtcMs);

    const bool havePendingMessage = !m_pendingFt8TxPlan.message.trimmed().isEmpty();
    const bool exactTokenMatch = (!m_ft8PendingTxToken.isEmpty() &&
                                  token == m_ft8PendingTxToken);

    if (!havePendingMessage || !exactTokenMatch) {
        appendLog(QString("FT timing: stale scheduler audio-start event ignored; exact token match=%1 pending message=%2.")
                      .arg(exactTokenMatch ? QStringLiteral("yes") : QStringLiteral("no"),
                           havePendingMessage ? QStringLiteral("yes") : QStringLiteral("no")));
        return;
    }

    m_ft8AudioStartRequested = true;
    m_pendingFt8TxPlan.slotBoundaryUtcMs = slotBoundaryUtcMs;
    m_pendingFt8TxPlan.audioTargetDelayMs = qMax(0, audioTargetDelayMs);
    m_pendingFt8TxPlan.pttLeadMs = qMax(0, pttLeadMs);
    m_pendingFt8TxPlan.slotBoundaryUtcMs = slotBoundaryUtcMs;
    startFtPreparedSlotTransmit();
}

void MainWindow::handleFtSchedulerPendingChanged(bool pending, qint64 slotBoundaryUtcMs)
{
    Q_UNUSED(pending);
    Q_UNUSED(slotBoundaryUtcMs);
    // The GUI owns plan state. An untagged cancel/consumed notification from
    // an older arm must never disarm a newer one or revoke CAT acknowledgement.
    updateTxControlState();
    updateFt8SequencerUi();
}


void MainWindow::updateFt8SignalReportUi()
{
    if (m_lblFt8LastSnr == nullptr && m_lblFt8TxReport == nullptr) {
        return;
    }

    if (!m_ftSession.haveLastSnr) {
        if (m_lblFt8LastSnr != nullptr) {
            m_lblFt8LastSnr->setText(uiText("ft8_last_snr", "Last decoded SNR") + QStringLiteral(": -- dB"));
        }
        if (m_lblFt8TxReport != nullptr) {
            m_lblFt8TxReport->setText(uiText("ft8_tx_report", "TX report") + QStringLiteral(": --"));
        }
        return;
    }

    const QString baseReport = formatFt8SignalReport(m_ftSession.lastSnrDb, false);
    const QString acknowledgedReport = formatFt8SignalReport(m_ftSession.lastSnrDb, true);

    if (m_lblFt8LastSnr != nullptr) {
        QString text = uiText("ft8_last_snr", "Last decoded SNR") + QStringLiteral(": ") +
                       baseReport + QStringLiteral(" dB");
        if (!m_ftSession.lastSnrMessage.trimmed().isEmpty()) {
            text += QStringLiteral("  —  ") + m_ftSession.lastSnrMessage.trimmed().left(48);
        }
        m_lblFt8LastSnr->setText(text);
    }

    if (m_lblFt8TxReport != nullptr) {
        m_lblFt8TxReport->setText(uiText("ft8_tx_report", "TX report") +
                                  QStringLiteral(": ") + baseReport +
                                  QStringLiteral("  /  ") + acknowledgedReport);
        m_lblFt8TxReport->setToolTip(uiText("ft8_tx_report_tooltip",
                                            "FT8 reports are SNR in dB. Send the plain report first; send the R-prefixed report when acknowledging the correspondent's report."));
    }
}


void MainWindow::handleFt8DecodePerformance(const Ft8RxDecoder::PerfStats &stats)
{
    recordFtPerformance(stats,"gui.delivery");
    if (!stats.gpuSyncDiagnostic.isEmpty()) {
        appendLog(QStringLiteral("%1 GPU sync: %2; GPU total %3 ms, CPU grid %4 ms; used %5")
            .arg(stats.modeName).arg(stats.gpuSyncDiagnostic).arg(stats.gpuSyncMs,0,'f',2)
            .arg(stats.cpuSyncMs,0,'f',2).arg(stats.gpuSyncUsed?QStringLiteral("GPU"):QStringLiteral("CPU")));
    }
    if (stats.driftRecoveryMs > 0.0) {
        appendLog(QStringLiteral("%1 RX drift resources: RF %2 MHz, %3 CPU workers")
                      .arg(stats.modeName).arg(stats.driftRadioHz / 1e6, 0, 'f', 6).arg(stats.driftWorkers));
        appendLog(QStringLiteral("%1 RX drift recovery: %2 attempts, %3 recovered, %4 ms")
                      .arg(stats.modeName).arg(stats.driftAttempts).arg(stats.driftDecodes)
                      .arg(stats.driftRecoveryMs, 0, 'f', 1));
    }
    if (stats.replyArmDeadlineUtcMs > 0 && stats.coherentTailCandidates > 0) {
        appendLog(QStringLiteral("%1 RX coherent tail: %2 tried, %3 new, %4 ms; UI/sequencer delivered with %5 ms to full-frame arm cutoff")
                      .arg(stats.modeName).arg(stats.coherentTailCandidates).arg(stats.coherentTailDecodes)
                      .arg(stats.coherentTailMs, 0, 'f', 1)
                      .arg(stats.replyArmDeadlineUtcMs - QDateTime::currentMSecsSinceEpoch()));
    }
    if (!stats.offline) {
        appendLog(QStringLiteral("%1 RX prepared during capture: %2 FFT windows, %3 tone values reused; %4 rows ready, %5 ms background preparation")
                      .arg(stats.modeName).arg(stats.incrementalFftHits).arg(stats.incrementalToneHits)
                      .arg(stats.incrementalPreparedRows).arg(stats.incrementalPreparationMs, 0, 'f', 1));
    }
    m_lastFt8PerfStats = stats;
    m_haveFt8PerfStats = true;

    const QString statsModeName = stats.modeName.trimmed().isEmpty()
        ? ((ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText().trimmed().toUpper() : QStringLiteral("FT"))
        : stats.modeName.trimmed().toUpper();
    const QString statsModeLabel = Ft8Mode::profileForMode(statsModeName).shortLabel.trimmed().isEmpty()
        ? statsModeName
        : Ft8Mode::profileForMode(statsModeName).shortLabel;

    if (!stats.offline) {
        if (m_ft8RecentLiveDecodeModeName != statsModeName) {
            m_ft8RecentLiveDecodeMs.clear();
            m_ft8RecentLiveDecodeSlots.clear();
            m_ft8RecentLiveDecodeModeName = statsModeName;
        }
        const QString slotKey = statsModeName + QLatin1Char('|') +
                                (stats.slotUtc.trimmed().isEmpty() ? QStringLiteral("--") : stats.slotUtc.trimmed());
        int existingSlot = -1;
        for (int i = 0; i < m_ft8RecentLiveDecodeSlots.size(); ++i) {
            if (m_ft8RecentLiveDecodeSlots.at(i) == slotKey) {
                existingSlot = i;
                break;
            }
        }
        if (existingSlot >= 0) {
            // A live slot can have an early gate pass plus a boundary pass.
            // Store total CPU time for the slot, not one entry per pass.
            m_ft8RecentLiveDecodeMs[existingSlot] += stats.totalMs;
        } else {
            m_ft8RecentLiveDecodeSlots.append(slotKey);
            m_ft8RecentLiveDecodeMs.append(stats.totalMs);
        }
        while (m_ft8RecentLiveDecodeMs.size() > 10) {
            m_ft8RecentLiveDecodeMs.removeFirst();
            m_ft8RecentLiveDecodeSlots.removeFirst();
        }
    }

    double liveAvgMs = 0.0;
    double liveMaxMs = 0.0;
    for (double value : m_ft8RecentLiveDecodeMs) {
        liveAvgMs += value;
        liveMaxMs = qMax(liveMaxMs, value);
    }
    if (!m_ft8RecentLiveDecodeMs.isEmpty()) {
        liveAvgMs /= static_cast<double>(m_ft8RecentLiveDecodeMs.size());
    }

    const QString phase = stats.phase.trimmed().isEmpty()
        ? (stats.offline ? QStringLiteral("offline") : QStringLiteral("live"))
        : stats.phase.trimmed();

    // Keep the decode stopwatch in the runtime log and in the dedicated
    // FT decode tab.  The field log must always show per-slot latency because
    // multi-second FT8 decodes are a real QSO-timing regression.
    appendLog(QStringLiteral("%1 decode profiler: %2, slot %3, %4 pass(es), %5 candidate(s), %6 decode(s), total %7 ms [search %8 ms, LDPC %9 ms, subtract %10 ms, sync-gate %11, LDPC tried %12, workers %13/%14, SIMD %15]")
                  .arg(statsModeLabel)
                  .arg(phase)
                  .arg(stats.slotUtc.trimmed().isEmpty() ? QStringLiteral("--") : stats.slotUtc)
                  .arg(stats.passCount)
                  .arg(stats.candidateCount)
                  .arg(stats.decodeCount)
                  .arg(stats.totalMs, 0, 'f', 0)
                  .arg(stats.candidateSearchMs, 0, 'f', 0)
                  .arg(stats.candidateDecodeMs, 0, 'f', 0)
                  .arg(stats.subtractionMs, 0, 'f', 0)
                  .arg(stats.syncGateRejects)
                  .arg(stats.ldpcTried)
                  .arg(stats.workerCount)
                  .arg(stats.liveWorkerTarget)
                  .arg(stats.simdBackend.trimmed().isEmpty() ? QStringLiteral("portable") : stats.simdBackend));

    if (!stats.offline) {
        appendLog(uiText("ft_audio_timeline_log", "%1 audio timeline: blocks %2, boundary splits %3, sequence gaps %4, UTC pre-pad %5, gap %6 samples, overlap %7 samples, max block age %8 ms")
                      .arg(statsModeLabel)
                      .arg(stats.audioBlocksReceived)
                      .arg(stats.audioBoundarySplits)
                      .arg(stats.audioSequenceGaps)
                      .arg(stats.initialUtcPadSamples)
                      .arg(stats.audioGapSamples)
                      .arg(stats.audioOverlapSamples)
                      .arg(stats.maxCaptureQueueLatencyMs, 0, 'f', 1) +
                  QStringLiteral("; generation %1, stale blocks %2, timestamp jumps %3, invalid slots %4")
                      .arg(stats.captureGeneration)
                      .arg(stats.staleCaptureBlocks)
                      .arg(stats.timestampJumps)
                      .arg(stats.invalidSlotsSkipped));
        appendLog(QStringLiteral("FT resources: CPU %1C/%2T, pool %3, targets gate/boundary/OSD %4/%5/%6, GUI latency %7 ms, waterfall %8 ms/q%9 (%10), system CPU %11%")
                      .arg(stats.physicalCores)
                      .arg(stats.logicalProcessors)
                      .arg(stats.poolCapacity)
                      .arg(stats.gateWorkerTarget)
                      .arg(stats.boundaryWorkerTarget)
                      .arg(stats.osdWorkerTarget)
                      .arg(stats.guiFrameMs, 0, 'f', 1)
                      .arg(stats.waterfallFrameMs, 0, 'f', 1)
                      .arg(stats.waterfallQueueRows, 0, 'f', 1)
                      .arg(stats.waterfallGpuBacked ? QStringLiteral("GPU") : QStringLiteral("CPU"))
                      .arg(stats.systemCpuLoadPercent, 0, 'f', 1));
        if (!stats.resourceAdjustment.trimmed().isEmpty() &&
            stats.resourceAdjustment != m_lastFtResourceAdjustment) {
            m_lastFtResourceAdjustment = stats.resourceAdjustment;
            appendLog(QStringLiteral("FT resource policy: ") + stats.resourceAdjustment);
        }
    }

    QString displayDiagUtc = stats.slotUtc.trimmed();
    const int fractionalPos = displayDiagUtc.indexOf(QLatin1Char('.'));
    if (fractionalPos >= 0) {
        displayDiagUtc.truncate(fractionalPos);
    }
    displayDiagUtc.remove(QLatin1Char(':'));
    const QString displayDiagSlotKey = statsModeName + QLatin1Char('|') + displayDiagUtc;
    if (m_ftDisplayDiagSlotKey == displayDiagSlotKey) {
        appendLog(QStringLiteral("%1 display diagnostic: slot %2, decoder decodes %3, decodeReady signals %4, rows inserted %5, duplicate/update %6, blacklisted %7, table rows %8→%9")
                      .arg(statsModeLabel)
                      .arg(stats.slotUtc.trimmed().isEmpty() ? QStringLiteral("--") : stats.slotUtc.trimmed())
                      .arg(stats.decodeCount)
                      .arg(m_ftDisplayDiagDecodeSignals)
                      .arg(m_ftDisplayDiagRowsInserted)
                      .arg(m_ftDisplayDiagRowsUpdated)
                      .arg(m_ftDisplayDiagBlacklisted)
                      .arg(m_ftDisplayDiagRowsBefore)
                      .arg(m_ftDisplayDiagRowsAfter));
        if (stats.decodeCount > 0 &&
            m_ftDisplayDiagDecodeSignals > 0 &&
            (m_ftDisplayDiagRowsInserted + m_ftDisplayDiagRowsUpdated) <= 0) {
            appendLog(QStringLiteral("WARNING: %1 decoder produced valid messages but no visible decode table row/action was registered for this slot; check UI filters, table rendering and row-height/font settings.")
                          .arg(statsModeLabel));
        }
    }

    if (statsModeLabel == QStringLiteral("FT4") && !stats.offline && stats.totalMs > 800.0) {
        appendLog(QStringLiteral("WARNING: FT4 live decode took %1 ms; target is <800 ms on this path. Check CPU load and live decode depth.")
                      .arg(stats.totalMs, 0, 'f', 0));
    }

    if (stats.osdGf2Tried > 0 || stats.osdGf2Recovered > 0) {
        appendLog(QStringLiteral("FT OSD GF2 lab: tried %1, recovered %2, rank-fail %3, pivot-skip %4, order0/1/2 %5/%6/%7, post-CRC reject %8, budget-skip %9, %10 ms")
                      .arg(stats.osdGf2Tried)
                      .arg(stats.osdGf2Recovered)
                      .arg(stats.osdGf2RankFails)
                      .arg(stats.osdGf2PivotSkips)
                      .arg(stats.osdGf2Order0Hits)
                      .arg(stats.osdGf2Order1Hits)
                      .arg(stats.osdGf2Order2Hits)
                      .arg(stats.osdGf2PostCrcRejects)
                      .arg(stats.osdGf2BudgetSkips)
                      .arg(stats.osdGf2TotalMs, 0, 'f', 1));
    }

    if (stats.sumProductAttempts > 0 || stats.coherentMetricAttempts > 0 ||
        stats.bucketRescueCandidates > 0) {
        appendLog(uiText("ft_wideband_recovery",
                         "FT wideband recovery: SPA recovered/attempted %1/%2, coherent recovered/attempted %3/%4, bucket rescue decoded/candidates %5/%6")
                      .arg(stats.sumProductDecodes)
                      .arg(stats.sumProductAttempts)
                      .arg(stats.coherentMetricDecodes)
                      .arg(stats.coherentMetricAttempts)
                      .arg(stats.bucketRescueDecodes)
                      .arg(stats.bucketRescueCandidates));
    }

    if (!stats.offline && !m_ft8RecentLiveDecodeMs.isEmpty()) {
        appendLog(QStringLiteral("%1 live decode rolling: last %2 slot(s), avg %3 ms, max %4 ms")
                      .arg(statsModeLabel)
                      .arg(m_ft8RecentLiveDecodeMs.size())
                      .arg(liveAvgMs, 0, 'f', 0)
                      .arg(liveMaxMs, 0, 'f', 0));
    }

    // A live decode of 1-2 s is normal on a busy band.  Warn only when it
    // takes a fifth of the period (FT8 3 s, FT4 1.5 s): then a reply in the
    // next period may start late.  At most once in ten minutes.
    const double slowLimitMs = qMax(1500.0, Ft8Mode::profileForMode(statsModeName).slotMs / 5.0);
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    if (!stats.offline && stats.totalMs > slowLimitMs &&
        (m_ftSlowDecodeWarnedMs == 0 || nowMs - m_ftSlowDecodeWarnedMs >= 10 * 60 * 1000)) {
        m_ftSlowDecodeWarnedMs = nowMs;
        appendLog(uiText("ft_decode_warning_reply_risk",
                         "WARNING: the FT live decode took %1 ms, so a reply in the next period may start late. Check the CPU load (shown at most every 10 minutes).")
                      .arg(stats.totalMs, 0, 'f', 0));
    }

    if (stats.timeBudgetHit && !stats.earlyStopReason.trimmed().isEmpty()) {
        appendLog(QStringLiteral("FT decode profiler: ") + stats.earlyStopReason.trimmed());
    }

    updateFt8DecodePerformanceUi();
}

void MainWindow::handleFt8NtpStatus(bool synced, const QString &statusText)
{
    m_ft8NtpSynced = synced;
    m_ft8NtpStatusText = statusText;
    if (m_ntpClient != nullptr) {
        m_ft8NtpServers = m_ntpClient->lastServerCount();
        m_ft8NtpRttMs = m_ntpClient->lastRttMs();
        m_ft8NtpLastSyncUtc = m_ntpClient->lastSyncUtc();
    }
    updateFt8DecodePerformanceUi();
}

void MainWindow::handleFt8NtpOffset(double offsetMs)
{
    m_ft8NtpOffsetMs = offsetMs;
    if (m_ntpClient != nullptr) {
        m_ft8NtpSynced = m_ntpClient->isSynced();
        m_ft8NtpStatusText = m_ntpClient->lastStatusText();
        m_ft8NtpServers = m_ntpClient->lastServerCount();
        m_ft8NtpRttMs = m_ntpClient->lastRttMs();
        m_ft8NtpLastSyncUtc = m_ntpClient->lastSyncUtc();
    }
    updateFt8DecodePerformanceUi();
}

void MainWindow::updateFt8DecodePerformanceUi()
{
    if (m_grpFt8DecodePerformance != nullptr) {
        m_grpFt8DecodePerformance->setTitle(QString());
    }
    if (m_lblFt8DecodePerformance == nullptr) {
        return;
    }

    // NtpClient is asynchronous.  Never invoke timedatectl/ntpq/w32tm from
    // this GUI/audio status path: their process timeout previously stalled
    // live capture for up to 1.8 seconds.
    const QString systemClockState = m_ft8NtpSynced
        ? QStringLiteral("synced")
        : QStringLiteral("unknown");
    QString ntpState = m_ft8NtpStatusText.trimmed().isEmpty()
        ? systemClockState
        : m_ft8NtpStatusText.trimmed();
    bool effectiveTimeOk = m_ft8NtpSynced;
    if (!m_ft8NtpSynced && systemClockState == QStringLiteral("synced")) {
        effectiveTimeOk = true;
        if (ntpState.contains(QStringLiteral("no UDP response"), Qt::CaseInsensitive) ||
            ntpState.contains(QStringLiteral("no response"), Qt::CaseInsensitive) ||
            ntpState.contains(QStringLiteral("no reply"), Qt::CaseInsensitive) ||
            ntpState.contains(QStringLiteral("trying next"), Qt::CaseInsensitive)) {
            ntpState = uiText("ft8_diag_ntp_udp_blocked_system_ok", "System clock synced; UDP NTP still retrying");
        }
    }
    const double rxPpm = m_settings.audioRxClockPpm;

    double avgDt = 0.0;
    for (double dt : m_ft8RecentDtSeconds) {
        avgDt += dt;
    }
    if (!m_ft8RecentDtSeconds.isEmpty()) {
        avgDt /= static_cast<double>(m_ft8RecentDtSeconds.size());
    }
    const double dtCorrectionMs = -avgDt * 1000.0;

    QStringList lastDt;
    const int firstDt = qMax(0, m_ft8RecentDtSeconds.size() - 6);
    for (int i = firstDt; i < m_ft8RecentDtSeconds.size(); ++i) {
        lastDt << QString::number(m_ft8RecentDtSeconds.at(i), 'f', 2);
    }

    QString convergence = uiText("ft8_diag_waiting", "WAITING");
    if (m_ft8RecentDtSeconds.size() >= 5 && qAbs(avgDt) <= 0.35) {
        convergence = uiText("ft8_diag_locked", "LOCKED");
    } else if (m_ft8RecentDtSeconds.size() >= 3) {
        convergence = uiText("ft8_diag_tracking", "TRACKING");
    }

    double liveAvgForWarningMs = 0.0;
    for (double value : m_ft8RecentLiveDecodeMs) {
        liveAvgForWarningMs += value;
    }
    if (!m_ft8RecentLiveDecodeMs.isEmpty()) {
        liveAvgForWarningMs /= static_cast<double>(m_ft8RecentLiveDecodeMs.size());
    }

    QString warning = uiText("ft8_diag_none", "None");
    if (!effectiveTimeOk && systemClockState == QStringLiteral("not synced")) {
        warning = uiText("ft8_diag_warning_clock", "System clock is not NTP-synchronized");
    } else if (!effectiveTimeOk && systemClockState == QStringLiteral("unknown")) {
        warning = uiText("ft8_diag_warning_ntp_unknown", "NTP status unknown; verify PC clock before FT8");
    } else if (!m_ft8RecentLiveDecodeMs.isEmpty() && liveAvgForWarningMs > 1000.0) {
        warning = uiText("ft8_diag_warning_live_slow", "Unified live decode average is above 1 s; check CPU load on slow PCs");
    } else if (m_haveFt8PerfStats && m_lastFt8PerfStats.totalMs > 9000.0) {
        warning = uiText("ft8_diag_warning_slow", "Decode is close to the next FT8 slot");
    } else if (qAbs(avgDt) > 1.0 && m_ft8RecentDtSeconds.size() >= 3) {
        warning = uiText("ft8_diag_warning_dt", "Average DT is large; check PC clock or audio timing");
    }

    const QString latencyText = m_haveFt8PerfStats
        ? QStringLiteral("%1 ms").arg(m_lastFt8PerfStats.totalMs, 0, 'f', 0)
        : QStringLiteral("--");
    const QString accentColour = M3Ui::themeColor(M3Ui::ThemeColorRole::Accent).name();
    const QString latencyColour = (m_haveFt8PerfStats && m_lastFt8PerfStats.totalMs > 3000.0)
        ? M3Ui::themeColor(M3Ui::ThemeColorRole::Negative).name()
        : accentColour;

    double liveAvgMs = 0.0;
    double liveMaxMs = 0.0;
    for (double value : m_ft8RecentLiveDecodeMs) {
        liveAvgMs += value;
        liveMaxMs = qMax(liveMaxMs, value);
    }
    if (!m_ft8RecentLiveDecodeMs.isEmpty()) {
        liveAvgMs /= static_cast<double>(m_ft8RecentLiveDecodeMs.size());
    }
    const QString liveAvgText = m_ft8RecentLiveDecodeMs.isEmpty()
        ? QStringLiteral("--")
        : QStringLiteral("%1 ms").arg(liveAvgMs, 0, 'f', 0);
    const QString liveMaxText = m_ft8RecentLiveDecodeMs.isEmpty()
        ? QStringLiteral("--")
        : QStringLiteral("%1 ms").arg(liveMaxMs, 0, 'f', 0);
    const QString phaseText = (m_haveFt8PerfStats && !m_lastFt8PerfStats.phase.trimmed().isEmpty())
        ? m_lastFt8PerfStats.phase.trimmed()
        : QStringLiteral("--");

    QString html;
    QTextStream out(&html);
    auto row = [&out](const QString &label, const QString &value) {
        out << "<tr><td>" << htmlEscaped(label) << ":</td><td>" << value << "</td></tr>";
    };

    out << "<div style='font-family:monospace;'>";
    out << "<table width='100%' cellspacing='3' cellpadding='1'>";

    out << "<tr><td colspan='2'><b>" << htmlEscaped(uiText("ft8_diag_decode_timing", "Decode timing")) << "</b></td></tr>";
    row(uiText("ft8_diag_avg_dt", "Avg DT"),
        QStringLiteral("<span style='color:%1;'>%2 s</span>").arg(accentColour).arg(avgDt, 0, 'f', 3));
    row(uiText("ft8_diag_dt_correction", "DT correction"),
        htmlEscaped(QStringLiteral("%1 ms").arg(dtCorrectionMs, 0, 'f', 1)));
    row(uiText("ft8_decode_perf_decodes", "Decodes used"),
        htmlEscaped(QString::number(m_ft8RecentDtSeconds.size())));
    row(uiText("ft8_decode_perf_total", "Decode latency"),
        QStringLiteral("<span style='color:%1;'>%2</span>").arg(latencyColour, htmlEscaped(latencyText)));
    row(uiText("ft8_decode_perf_phase", "Last phase"),
        htmlEscaped(phaseText));
    row(uiText("ft8_decode_perf_live_avg", "Live avg 10"),
        htmlEscaped(liveAvgText));
    row(uiText("ft8_decode_perf_live_max", "Live max 10"),
        htmlEscaped(liveMaxText));
    row(uiText("ft8_diag_last_dts", "Last DTs"),
        htmlEscaped(lastDt.isEmpty() ? QStringLiteral("--") : lastDt.join(QStringLiteral(", "))));
    row(uiText("ft8_diag_convergence", "Convergence"),
        QStringLiteral("<span style='color:%1; font-weight:bold;'>%2</span>").arg(accentColour, htmlEscaped(convergence)));
    row(uiText("ft8_diag_sc_drift_comp", "SC drift comp"),
        htmlEscaped(QStringLiteral("%1 ppm").arg(rxPpm, 0, 'f', 1)));

    row(uiText("ft8_diag_warning", "Warning"),
        QStringLiteral("<span style='color:%1;'>%2</span>").arg(ft8StatusColour(warning), htmlEscaped(warning)));
    out << "</table></div>";

    m_lblFt8DecodePerformance->setText(html);
}



void MainWindow::updateFt8TxPeriodButton()
{
    if (m_btnFt8TxPeriod == nullptr || m_radioFt8TxSecond == nullptr) return;
    // Name the slot and when it starts, so the button reads as a slot switch:
    // FT8 slot 1 at :00/:30, slot 2 at :15/:45; FT4 even/odd 7.5-s periods.
    const bool second = m_radioFt8TxSecond->isChecked();
    const bool ft4 = ui != nullptr && ui->cmbMode != nullptr &&
                     Ft8Mode::profileForMode(ui->cmbMode->currentText()).slotMs < 15000;
    const QString when = ft4 ? (second ? uiText("ft_slot_odd", "odd") : uiText("ft_slot_even", "even"))
                             : (second ? QStringLiteral(":15/:45") : QStringLiteral(":00/:30"));
    m_btnFt8TxPeriod->setText(uiText("ft_tx_slot_button", "TX slot %1 · %2").arg(second ? 2 : 1).arg(when));
    m_btnFt8TxPeriod->setToolTip(uiText("ft_tx_slot_tooltip",
        "Selects the slot you transmit in. FT8: slot 1 starts at :00 and :30, slot 2 at :15 and :45. FT4: slot 1 is the even, slot 2 the odd 7.5-s period. Click to switch. When you answer a station, MM switches to the slot opposite to it."));
}

namespace {
}





void MainWindow::handleFt8QsoHistoryDoubleClicked(QTableWidgetItem *item)
{
    m_ft8OperatorStopLatched = false;
    if (item == nullptr || m_tableFt8QsoHistory == nullptr) {
        return;
    }
    const int row = item->row();
    QTableWidgetItem *utcItem = m_tableFt8QsoHistory->item(row, 0);
    QTableWidgetItem *dirItem = m_tableFt8QsoHistory->item(row, 1);
    QTableWidgetItem *freqItem = m_tableFt8QsoHistory->item(row, 4);
    QTableWidgetItem *msgItem = m_tableFt8QsoHistory->item(row, 5);
    if (msgItem == nullptr) {
        return;
    }
    const QString message = msgItem->text().trimmed().toUpper();
    if (message.isEmpty() || message.startsWith(QChar(0x2500))) {
        return;
    }

    const QString direction = dirItem != nullptr ? dirItem->text().trimmed().toUpper() : QString();
    const QString utc = utcItem != nullptr ? utcItem->text().trimmed() : QString();
    const QString freq = freqItem != nullptr ? freqItem->text().trimmed() : QString();

    // Prefer the normal RX-table activation path when the history row mirrors a
    // visible received decode.  This keeps CQ/report/RR73 row selection identical
    // to double-clicking the left decode table and avoids maintaining two parsers.
    if (direction != QStringLiteral("TX") && m_tableFt8Rx != nullptr) {
        for (int r = m_tableFt8Rx->rowCount() - 1; r >= 0; --r) {
            QTableWidgetItem *rxUtc = m_tableFt8Rx->item(r, 0);
            QTableWidgetItem *rxFreq = m_tableFt8Rx->item(r, 3);
            QTableWidgetItem *rxMsg = m_tableFt8Rx->item(r, 4);
            if (rxMsg == nullptr || rxMsg->text().trimmed().toUpper() != message) {
                continue;
            }
            const bool utcMatches = utc.isEmpty() || (rxUtc != nullptr && rxUtc->text().trimmed() == utc);
            const bool freqMatches = freq.isEmpty() || (rxFreq != nullptr && rxFreq->text().trimmed() == freq);
            if (utcMatches && freqMatches) {
                m_tableFt8Rx->selectRow(r);
                // A station that calls me (or answers me) is answered at once, like a double-click in the decode
                // table: this also switches away from the station that is being called now. Other rows are only
                // selected (press TX).
                const bool toMe = parseFt8MessageText(message, stationCallsign()).addressedToMe;
                const bool previousSelectionOnly = m_ft8SelectionOnly;
                m_ft8SelectionOnly = !toMe;
                handleFt8DecodeDoubleClicked(rxMsg);
                m_ft8SelectionOnly = previousSelectionOnly;
                return;
            }
        }
    }

    // A TX history row may prepare only a normal FT message involving this
    // station.  It never arms a transmission by itself.
    const QString myCall = stationCallsign();
    const ParsedFt8Message parsed = parseFt8MessageText(message, myCall);
    const bool containsMe = !myCall.trimmed().isEmpty() && message.contains(myCall.trimmed().toUpper());
    const bool plausibleFtMessage = containsMe && (parsed.parts.size() >= 2 || !parsed.senderCall.isEmpty());
    if (!plausibleFtMessage) {
        QMessageBox::information(this,
                                 uiText("ft_history_not_transmittable_title", "FT QSO activity"),
                                 uiText("ft_history_not_transmittable", "This history row is not a valid transmittable FT message for this station."));
        return;
    }

    bool freqOk = false;
    const int audioHz = freq.toInt(&freqOk);
    if (freqOk && audioHz >= 100 && audioHz <= 3000) {
        applyFt8RuntimeFrequencySelection(audioHz,
                                          QStringLiteral("QSO activity table selection"),
                                          true);
    }

    QString call;
    QString grid;
    const QStringList parts = message.split(kRegexWhitespaceRun, Qt::SkipEmptyParts);
    if (parts.size() >= 2) {
        if (FtDecodedText::callMatches(parts.value(0), myCall)) {
            call = parts.value(1).trimmed().toUpper();
        } else if (FtDecodedText::callMatches(parts.value(1), myCall)) {
            call = parts.value(0).trimmed().toUpper();
        }
    }
    if (parts.size() >= 3 && kRegexGridCi.match(parts.value(2)).hasMatch()) {
        grid = parts.value(2).left(4).toUpper();
    }
    if (!call.isEmpty() && m_editFt8DxCall != nullptr) {
        m_editFt8DxCall->setText(call);
    }
    if (!grid.isEmpty() && m_editFt8DxGrid != nullptr) {
        m_editFt8DxGrid->setText(grid);
    }
    applyFt8Settings();

    int matchedRow = m_ftStandardMessages.findRow(message);
    if (matchedRow < 0 && parts.size() >= 3) {
        const QString payload = parts.value(2).trimmed().toUpper();
        if (parts.value(0).compare(QStringLiteral("CQ"), Qt::CaseInsensitive) == 0) {
            matchedRow = 0;
        } else if (kRegexGridCi.match(payload).hasMatch()) {
            matchedRow = 1;
        } else if (kRegexReport.match(payload).hasMatch()) {
            matchedRow = 2;
        } else if (kRegexRReport.match(payload).hasMatch()) {
            matchedRow = 3;
        } else if (payload == QStringLiteral("RR73") || payload == QStringLiteral("RRR")) {
            matchedRow = 4;
        } else if (payload == QStringLiteral("73")) {
            matchedRow = 5;
        }
    }
    if (matchedRow >= 0) {
        setFt8ActiveTxRow(matchedRow);
        if (m_tableFt8TxMessages != nullptr) {
            m_tableFt8TxMessages->selectRow(matchedRow);
        }
    }
    if (!call.isEmpty()) {
        updateCatRotatorQsoTarget(QStringLiteral("FT history selection %1").arg(call));
    }
    appendLog(QStringLiteral("FT QSO activity selected only: %1 — press TX to transmit.").arg(message));
    updateFt8SequencerUi();
}

void MainWindow::handleFt8DecodeDoubleClicked(QTableWidgetItem *item)
{
    m_ft8OperatorStopLatched = false;
    restartAutoIdle();   // the operator picks a station: activity
    if (item == nullptr || m_tableFt8Rx == nullptr) {
        return;
    }

    const int row = item->row();
    QTableWidgetItem *messageItem = m_tableFt8Rx->item(row, 4);
    if (messageItem == nullptr) {
        return;
    }

    const auto selectedDecode = messageItem->data(kFtDecodeRole).value<Ft8RxDecoder::Decode>();
    const QString message = selectedDecode.message.isEmpty() ? messageItem->text().trimmed().toUpper()
                                                            : selectedDecode.message.trimmed().toUpper();
    traceFtAutomation("operator.select","decode_double_click",{{"rx_message",message},{"rx_slot_utc_ms",selectedDecode.slotStartUtcMs}});
    const QString myCall = stationCallsign();
    const ParsedFt8Message parsed = parseFt8MessageText(message, myCall);

    QTableWidgetItem *snrItem = m_tableFt8Rx->item(row, 1);
    bool snrOk = false;
    const int selectedSnr = snrItem != nullptr ? snrItem->text().trimmed().toInt(&snrOk) : 0;
    if (snrOk) {
        m_ftSession.haveLastSnr = true;
        m_ftSession.lastSnrDb = selectedSnr;
        m_ftSession.lastSnrMessage = message;
        updateFt8SignalReportUi();
    }

    // When answering a received FT4/FT8 decode, transmit in the opposite UTC
    // period from the correspondent.  FT8 uses 15 s slots within a 30 s cycle;
    // FT4 uses 7.5 s slots within a 15 s cycle.  The decode table UTC column is
    // HHmmss, so this is exact for FT8 and conservative around FT4 half-second
    // boundaries.
    QString txPeriodNote;
    if (selectedDecode.slotStartUtcMs > 0) {
        selectFt8OppositePeriodFromDecode(selectedDecode);
    } else if (m_radioFt8TxFirst != nullptr && m_radioFt8TxSecond != nullptr) {
        QTableWidgetItem *utcItem = m_tableFt8Rx->item(row, 0);
        const QString utcText = utcItem != nullptr ? utcItem->text().trimmed() : QString();
        QTime decodedTime;
        if (utcText.size() >= 6) {
            decodedTime = QTime::fromString(utcText.left(6), QStringLiteral("HHmmss"));
        }
        if (decodedTime.isValid()) {
            const QString modeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
            const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
            const int slotMs = qMax(1000, profile.slotMs);
            const int cycleMs = qMax(slotMs * 2, profile.cycleMs);
            const int msOfDay = (((decodedTime.hour() * 60 + decodedTime.minute()) * 60) + decodedTime.second()) * 1000 + decodedTime.msec();
            const int cyclePosMs = msOfDay % cycleMs;
            const bool decodedWasFirstPeriod = cyclePosMs < slotMs;
            const QSignalBlocker blockFirst(m_radioFt8TxFirst);
            const QSignalBlocker blockSecond(m_radioFt8TxSecond);
            m_radioFt8TxFirst->setChecked(!decodedWasFirstPeriod);
            m_radioFt8TxSecond->setChecked(decodedWasFirstPeriod);
            m_settings.ft8TxFirstPeriod = m_radioFt8TxFirst->isChecked();
            updateFt8TxPeriodButton();   // signals of the radios are blocked here
            txPeriodNote = decodedWasFirstPeriod
                ? QStringLiteral("; correspondent first/even period -> TX second/odd")
                : QStringLiteral("; correspondent second/odd period -> TX first/even");
            updateFt8SlotStatus();
            updateFt8SequencerUi();
            savePersistentSettings();
        }
    }

    QString call;
    QString grid = parsed.grid.left(4);
    int preferredTxRow = 0; // default: own CQ

    if (parsed.cq) {
        call = ft8CqCallsignFromMessage(parsed);
        preferredTxRow = 1; // DX MY GRID: normal answer to CQ
    } else if (!parsed.senderCall.isEmpty()) {
        call = parsed.senderCall;
        if (!parsed.addressedToMe) {
            // A double-click on a third-party exchange, especially a worked-before
            // / strikethrough line, must not start our QSO at Tx3/Tx4 just because
            // that other QSO contains a report.  Start a fresh call instead.
            preferredTxRow = 1; // DX MY GRID
        } else if (parsed.rr73 || parsed.final73) {
            preferredTxRow = 5; // DX MY 73
        } else if (parsed.rrr || parsed.contestAck || (parsed.report.startsWith('R') && !parsed.report.isEmpty())) {
            preferredTxRow = 4; // DX MY RR73
        } else if (!parsed.report.isEmpty()) {
            preferredTxRow = 3; // DX MY R-report
        } else {
            preferredTxRow = 2; // DX MY report / first contest-exchange reply
        }
    } else {
        // Generic third-party line: choose the first real callsign that is not ours.
        for (const QString &part : parsed.parts) {
            if (FtDecodedText::callMatches(part, myCall)) {
                continue;
            }
            if (isFt8CallsignToken(part)) {
                call = part;
                break;
            }
        }
        preferredTxRow = 2;
    }

    const QStringList rawParts = message.split(kRegexWhitespaceRun, Qt::SkipEmptyParts);
    const bool rawIsMyRReportToDx = rawParts.size() >= 3 &&
                                    FtDecodedText::callMatches(rawParts.at(0), myCall) &&
                                    !FtDecodedText::callMatches(rawParts.at(1), myCall) &&
                                    kRegexRReport.match(rawParts.at(2)).hasMatch();
    if (rawIsMyRReportToDx) {
        // The DX has acknowledged our report with R-xx.  Reply with RR73/73
        // (Tx5/Tx6 family), never with another R-report.  This protects manual
        // reselection and compound-call cases even if the generic parser returns
        // the report token in a reduced form.
        call = rawParts.at(1).trimmed().toUpper();
        preferredTxRow = 4; // DX MY RR73
    }

    // A double-click on our own TX/history line ("DX MYCALL ..."): the
    // correspondent is the addressee, never our own call. Resume with the
    // message of that line (WSJT-X behaviour).
    auto unhashed = [](QString word) { return word.remove(QLatin1Char('<')).remove(QLatin1Char('>')).trimmed().toUpper(); };
    const bool rawIsMyOwnTx = rawParts.size() >= 2 &&
                              FtDecodedText::callMatches(unhashed(rawParts.at(1)), myCall) &&
                              !FtDecodedText::callMatches(unhashed(rawParts.at(0)), myCall) &&
                              rawParts.at(0) != QStringLiteral("CQ") &&
                              isFt8CallsignToken(unhashed(rawParts.at(0)));
    if (rawIsMyOwnTx) {
        call = unhashed(rawParts.at(0));
        const QString payload = rawParts.size() >= 3 ? rawParts.at(2).trimmed().toUpper() : QString();
        if (payload == QStringLiteral("73")) preferredTxRow = 5;
        else if (payload == QStringLiteral("RR73") || payload == QStringLiteral("RRR")) preferredTxRow = 4;
        else if (kRegexRReport.match(payload).hasMatch()) preferredTxRow = 3;
        else if (!payload.isEmpty() && (payload.startsWith('+') || payload.startsWith('-'))) preferredTxRow = 2;
        else preferredTxRow = 1;
        grid = m_ftSession.knownGridFor(call).left(4);
    }
    if (!call.isEmpty() && FtDecodedText::callMatches(call, myCall)) {
        appendLog(QStringLiteral("FT selection ignored: %1 would make my own call %2 the correspondent.")
                      .arg(message, myCall));
        traceFtAutomation("operator.select_rejected", "own_call", {{"rx_message", message}});
        return;
    }

    if (!m_ft8SelectionOnly && !call.isEmpty()) {
        releaseFtOperatorBlock(call);
        const QString previousDx = m_ftSession.dxCall.trimmed().toUpper();
        const bool changingCorrespondent = !previousDx.isEmpty() &&
                                          !FtDecodedText::callMatches(call, previousDx);
        const bool hadArmedOrRetry = m_ft8PendingTxArmed || m_hasDeferredFt8TxPlan ||
                                     !m_ftSession.retryMessage.trimmed().isEmpty();
        if (changingCorrespondent) {
            appendLog(QString("FT sequencer: correspondent changed %1 -> %2; clearing old QSO/retry/TX plan.")
                          .arg(previousDx, call));
            pauseFt8QsoForLaterReply();   // the station that is left may still answer: his late message resumes that QSO
            dropDoubleMessage(true);      // a planned double message is gone with the old plan
            m_ftSession.clearQso();
            m_ftSession.cqRepeatActive = false;
            m_ftSession.resumeCqAfterQso = false;
            m_ftSession.deferredState = Ft8SequencerState::Idle;
            m_hasDeferredFt8TxPlan = false;
            m_deferredFt8TxPlan.message.clear();
            m_deferredFt8TxPlan.tag.clear();
            m_deferredFt8TxPlan = FtTxPlan();
            if (!m_txRunning && !m_ftTxWorkerRunning &&
                !(m_txAudioEngine != nullptr && m_txAudioEngine->isRunning())) {
                if (m_ftSlotScheduler != nullptr) {
                    ++m_txRequestGeneration; m_catCommand->cancel();
        QMetaObject::invokeMethod(m_ftSlotScheduler, "cancelTransmission", Qt::QueuedConnection);
                }
                if (m_pendingFt8PttKeyed) {
                    unkeyPttAfterTx();
                }
                m_ft8PendingTxArmed = false;
                m_ft8PendingTxToken.clear();
                m_pendingFt8TxPlan.message.clear();
                m_pendingFt8TxPlan.tag.clear();
                m_pendingFt8TxPlan.tune = false;
                m_pendingFt8TxPlan.latePartial = false;
                m_pendingFt8TxPlan.slotBoundaryUtcMs = 0;
                m_pendingFt8TxPlan.audioTargetDelayMs = 0;
                m_pendingFt8TxPlan.pttLeadMs = 0;
                m_pendingFt8PreparedModulator.reset();
                m_pendingFt8TxPlan = FtTxPlan();
                m_pendingFt8PttPrearmed = false;
                m_pendingFt8PttKeyed = false;
            }
        } else if (!m_ftSession.qsoActive && hadArmedOrRetry) {
            // Manual reselection of the same visible correspondent after STOP or an
            // aborted sequence must not inherit a stale retry/deferred plan.
            m_ftSession.clearRetry();
            m_hasDeferredFt8TxPlan = false;
            m_deferredFt8TxPlan.message.clear();
            m_deferredFt8TxPlan.tag.clear();
            m_deferredFt8TxPlan = FtTxPlan();
            m_ftSession.deferredState = Ft8SequencerState::Idle;
        }
    }

    if (!m_ft8SelectionOnly && !call.isEmpty()) {
        // Explicit selection takes this target out of both work queues.
        m_ft8FullAutoCqSelectionTimer.stop();
        m_workQueue.removeCall(call);
        refreshFtCqWorkListUi();
    }
    if (!call.isEmpty()) {
        removeFt8QueuedCaller(call);
    }
    if (!call.isEmpty() && m_editFt8DxCall != nullptr) {
        m_editFt8DxCall->setText(call);
    }
    if (!grid.isEmpty() && m_editFt8DxGrid != nullptr) {
        m_editFt8DxGrid->setText(grid);
    }

    // WSJT-X-like frequency handling: selecting/double-clicking a decode moves
    // RX to the correspondent and, by default, TX follows it.  Hold TX
    // Frequency is the explicit exception for split/clear-slot operation.
    QTableWidgetItem *freqItem = m_tableFt8Rx->item(row, 3);
    bool freqOk = false;
    const int decodeAudioHz = freqItem != nullptr ? freqItem->text().trimmed().toInt(&freqOk) : 0;
    if (freqOk && decodeAudioHz >= 100 && decodeAudioHz <= 3000) {
        applyFt8RuntimeFrequencySelection(decodeAudioHz,
                                          QStringLiteral("manual decode selection"),
                                          true);
    }

    applyFt8Settings();

    QString autoTxMessage;
    if (m_tableFt8TxMessages != nullptr) {
        // Tx1 skipped: start with the report - only with this line's own SNR (an own TX line has none: locator).
        if (preferredTxRow == FtStandardMessageSet::Tx2Locator && snrOk) {
            preferredTxRow = ft8AnswerStartRow();
            if (preferredTxRow == FtStandardMessageSet::Tx3Report) {
                m_ftSession.reportSent = formatFt8SignalReport(selectedSnr, false);
                refreshFt8StandardMessages();
            }
        }
        preferredTxRow = qBound(0, preferredTxRow, m_tableFt8TxMessages->rowCount() - 1);
        autoTxMessage = selectFt8TxRow(preferredTxRow);

        const bool selectedShouldBeFinalAck = rawIsMyRReportToDx ||
                                              (parsed.addressedToMe &&
                                               (parsed.rrr || parsed.contestAck ||
                                                (!parsed.report.isEmpty() && parsed.report.trimmed().toUpper().startsWith('R'))));
        if (selectedShouldBeFinalAck &&
            kRegexTrailingRReport.match(autoTxMessage.trimmed().toUpper()).hasMatch()) {
            const int rr73Row = qMin(4, m_tableFt8TxMessages->rowCount() - 1);
            const QString rr73Message = selectFt8TxRow(rr73Row);
            if (!rr73Message.trimmed().isEmpty() && !kRegexTrailingRReport.match(rr73Message.trimmed().toUpper()).hasMatch()) {
                preferredTxRow = rr73Row;
                autoTxMessage = rr73Message;
                appendLog("FT sequencer safety: R-report reply corrected to RR73/73 row.");
            }
        }

        m_tableFt8TxMessages->scrollToItem(m_tableFt8TxMessages->item(preferredTxRow, 0), QAbstractItemView::PositionAtCenter);
    }

    appendLog(QString("%1 correspondent selected: %2 %3; TX%4 %5.")
                  .arg(Ft8Mode::profileForMode(ui->cmbMode->currentText()).shortLabel,
                       call.isEmpty() ? QString("--") : call,
                       grid.isEmpty() ? QString("--") : grid)
                  .arg(ftTxNumber(preferredTxRow))
                  .arg(m_ft8SelectionOnly ? QStringLiteral("selected; press TX") : QStringLiteral("queued")) + txPeriodNote);

    if (m_ft8SelectionOnly) {
        if (!call.isEmpty()) {
            updateCatRotatorQsoTarget(QStringLiteral("FT decode selection %1").arg(call));
        }
        updateFt8SequencerUi();
        return;
    }

    if (!autoTxMessage.trimmed().isEmpty() && !call.isEmpty()) {
        m_ftSession.cqRepeatActive = false;
        m_ftSession.qsoActive = true;
        m_ftSession.operatorStarted = true;
        if (m_ft8RxDecoder != nullptr) {
            QMetaObject::invokeMethod(m_ft8RxDecoder, "setDxCall", Qt::QueuedConnection, Q_ARG(QString, call));
            QMetaObject::invokeMethod(m_ft8RxDecoder, "setQsoDeadlineActive", Qt::QueuedConnection, Q_ARG(bool, true));
        }
        m_ftSession.resumeCqAfterQso = false;
        m_ftSession.autoLogDone = false;
        m_ftSession.qsoStartUtc = QDateTime::currentDateTimeUtc();
        m_ftSession.dxCall = call;
        m_ftSession.dxGrid = grid;
        m_ftSession.audioFreqHz = (m_spinFt8RxFreq != nullptr) ? m_spinFt8RxFreq->value() : 0;
        if (preferredTxRow == 0) {
            m_ftSession.state = Ft8SequencerState::CallingCq;
        } else if (preferredTxRow == 1) {
            m_ftSession.state = Ft8SequencerState::SendingLocator;
        } else if (preferredTxRow == 2) {
            m_ftSession.state = Ft8SequencerState::SendingReport;
        } else if (preferredTxRow == 3) {
            m_ftSession.state = Ft8SequencerState::SendingRReport;
        } else {
            m_ftSession.state = Ft8SequencerState::SendingRr73;
        }
        updateCatRotatorQsoTarget(QStringLiteral("FT sequencer target %1").arg(call));
        if (!m_rxRunning && !m_txRunning && m_audioEngine != nullptr && !m_audioEngine->isRunning()) {
            startFt8RxShell();
        }
        scheduleFt8SequencerMessage(autoTxMessage, QStringLiteral("SEQ"), true);
    }
}

void MainWindow::clearFt8DecodeList()
{
    if (m_tableFt8Rx != nullptr) {
        m_tableFt8Rx->setRowCount(0);
    }
    if (m_tableFt8QsoHistory != nullptr) {
        m_tableFt8QsoHistory->setRowCount(0);
    }
    m_lastFt8RxTableUtc.clear();
    m_ft8RecentLiveDecodeMs.clear();
    m_ft8RecentLiveDecodeSlots.clear();
    m_ft8RecentLiveDecodeModeName.clear();
    m_ftDisplayDiagSlotKey.clear();
    m_ftDisplayDiagDecodeSignals = 0;
    m_ftDisplayDiagRowsInserted = 0;
    m_ftDisplayDiagRowsUpdated = 0;
    m_ftDisplayDiagBlacklisted = 0;
    m_ftDisplayDiagRowsBefore = 0;
    m_ftDisplayDiagRowsAfter = 0;
    m_ft8WaterfallCallouts.clear();
    updateFt8WaterfallOverlays();
    appendLog(uiText("ft_decodes_cleared", "FT decode list cleared."));
}

QString MainWindow::selectedFt8TxMessage() const
{
    if (m_tableFt8TxMessages == nullptr) {
        return QString();
    }

    int row = -1;
    const QList<QTableWidgetItem *> selected = m_tableFt8TxMessages->selectedItems();
    if (!selected.isEmpty()) {
        row = selected.first()->row();
    }
    if (row < 0) {
        row = 0;
    }

    QTableWidgetItem *item = m_tableFt8TxMessages->item(row, 2);
    return item != nullptr ? item->text().trimmed().toUpper() : QString();
}

int MainWindow::millisecondsToNextFt8TxPeriod() const
{
    const qint64 nowMs = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
    const qint64 boundaryMs = selectedFt8TxSlotBoundaryUtcMs();
    return static_cast<int>(qBound<qint64>(qint64{0}, boundaryMs - nowMs, qint64{60000}));
}

qint64 MainWindow::selectedFt8TxSlotBoundaryUtcMs(bool allowManualLatePartial) const
{
    const QString modeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
    const int slotMs = qMax(1000, profile.slotMs);
    const int cycleMs = qMax(slotMs * 2, profile.cycleMs);
    const bool txFirst = (m_radioFt8TxFirst != nullptr) ? m_radioFt8TxFirst->isChecked() : true;

    const QDateTime now = QDateTime::currentDateTimeUtc();
    const QTime t = now.time();
    const int msOfDay = (((t.hour() * 60 + t.minute()) * 60) + t.second()) * 1000 + t.msec();
    const int cyclePosMs = msOfDay % cycleMs;
    const int selectedStartMs = txFirst ? 0 : slotMs;
    const int selectedEndMs = selectedStartMs + slotMs;
    const bool insideSelectedWindow = (cyclePosMs >= selectedStartMs && cyclePosMs < selectedEndMs);

    int deltaToBoundaryMs = 0;
    if (insideSelectedWindow) {
        const int elapsedInSelectedMs = cyclePosMs - selectedStartMs;
        const int latestSafeImmediateArmMs = latestFtFullFrameArmMs(profile);
        const int latestManualPartialArmMs = latestFtManualPartialArmMs(profile);

        if (elapsedInSelectedMs <= latestSafeImmediateArmMs) {
            // Start in the selected period without amputating the frame. The
            // scheduler assigns a fresh target after backend preparation and
            // the complete generated waveform still ends before the slot guard.
            deltaToBoundaryMs = -elapsedInSelectedMs;
        } else if (allowManualLatePartial && elapsedInSelectedMs <= latestManualPartialArmMs) {
            // An operator action may start at the current UTC symbol position.
            // Automatic retries keep the intact-frame admission policy.
            deltaToBoundaryMs = -elapsedInSelectedMs;
        } else {
            // Starting now would run past the selected slot. Defer the intact
            // frame instead of producing the two-second/truncated transmission
            // that the deadline guard is specifically designed to prevent.
            deltaToBoundaryMs = cycleMs - cyclePosMs + selectedStartMs;
        }
    } else if (cyclePosMs < selectedStartMs) {
        deltaToBoundaryMs = selectedStartMs - cyclePosMs;
    } else {
        deltaToBoundaryMs = cycleMs - cyclePosMs + selectedStartMs;
    }

    qint64 boundary = now.toMSecsSinceEpoch() + static_cast<qint64>(deltaToBoundaryMs);
    // Automatic retries use a new period. An explicit operator takeover may
    // replace an interrupted frame in this same selected period.
    if (!allowManualLatePartial)
        while (boundary <= m_ft8LastAttemptedSlotBoundaryUtcMs) boundary += cycleMs;
    return boundary;
}

bool MainWindow::ft8DecodeRowPassesFilter(int row) const
{
    const bool cqEnd = m_settings.ftDecodeFilterCqEnd;
    const bool worked = m_settings.ftDecodeFilterWorked;
    const bool hideBlocked = m_settings.ftDecodeFilterHideBlocked;
    const bool countries = m_settings.ftDecodeFilterCountries && hideBlocked;
    const QStringList hiddenContinents = hideBlocked ? FtDecodeFilter::continentList(m_settings.ftDecodeFilterContinentList) : QStringList();
    const bool continents = !hiddenContinents.isEmpty();
    if (m_tableFt8Rx == nullptr || (!cqEnd && !worked && !countries && !continents)) {
        return true;
    }
    const QTableWidgetItem *messageItem = m_tableFt8Rx->item(row, 4);
    const QTableWidgetItem *dbItem = m_tableFt8Rx->item(row, 1);
    if (messageItem == nullptr || dbItem == nullptr) {
        return true;   // a slot separator
    }
    bool numericDb = false;
    dbItem->text().toInt(&numericDb);
    if (!numericDb) {
        return true;   // my own TX line (tag instead of a dB value)
    }
    if (m_spinFt8RxFreq != nullptr) {
        // The RX focus is what the operator listens to: never hidden by a view filter.
        const int hz = messageItem->data(kFtDecodeRole).value<Ft8RxDecoder::Decode>().frequencyHz;
        if (hz > 0 && qAbs(hz - m_spinFt8RxFreq->value()) <= kFtRxFocusHz) return true;
    }
    QString message = messageItem->data(kFtOriginalMessageRole).toString();
    if (message.isEmpty()) message = messageItem->text();
    const QString myCall = stationCallsign();
    const bool keepMine = m_settings.ftDecodeFilterKeepMine;
    if (keepMine && FtDecodeFilter::lineKind(message, myCall) == FtDecodeFilter::LineKind::MyCall) {
        return true;   // lines to me stay (switch in the Filter menu)
    }
    if (cqEnd && !FtDecodeFilter::passesCqEnd(message, keepMine ? myCall : QString())) {
        return false;
    }
    if (countries && !messageItem->data(kFtWatchedRole).toBool() &&
        FtDecodeFilter::hiddenByCountry(messageItem->data(kFtCountryPrefixRole).toString(),
                                        hiddenCountryPrimaryPrefixes())) {
        return false;   // JTDX "Hide messages from countries"; watched stations stay
    }
    if (continents && !messageItem->data(kFtWatchedRole).toBool() &&
        FtDecodeFilter::hiddenByContinent(messageItem->data(kFtContinentRole).toString(), hiddenContinents)) {
        return false;   // JTDX "Hide messages from continents"; watched stations stay
    }
    if (worked) {
        const qint64 pendingSince = messageItem->data(kFtLogPendingSinceRole).toLongLong();
        if (pendingSince > 0 && QDateTime::currentMSecsSinceEpoch() - pendingSince < kFtLogPendingHideMs) {
            return false;   // logbook answer pending: do not show it just to hide it again
        }
    }
    if (worked && FtDecodeFilter::hiddenAsWorked(messageItem->data(kFtWorkedRole).toBool(),
                                                 messageItem->data(kFtLastQsoUtcRole).toDateTime(),
                                                 m_settings.ftDecodeFilterWorkedDays,
                                                 QDateTime::currentDateTimeUtc())) {
        return false;
    }
    return true;
}

void MainWindow::updateFt8DecodeFilterButton()
{
    if (m_btnFt8DecodeFilter == nullptr) {
        return;
    }
    const int active = (m_settings.ftDecodeFilterCqEnd ? 1 : 0) + (m_settings.ftDecodeFilterWorked ? 1 : 0) +
                       ((m_settings.ftDecodeFilterHideBlocked && m_settings.ftDecodeFilterCountries) ? 1 : 0) +
                       ((m_settings.ftDecodeFilterHideBlocked && !FtDecodeFilter::continentList(m_settings.ftDecodeFilterContinentList).isEmpty()) ? 1 : 0);
    const QString title = uiText("ft_filter", "Filter");
    m_btnFt8DecodeFilter->setText(active > 0 ? QStringLiteral("%1 (%2) ▾").arg(title).arg(active)
                                             : title + QStringLiteral(" ▾"));
    QFont f = m_btnFt8DecodeFilter->font();
    f.setBold(active > 0);
    m_btnFt8DecodeFilter->setFont(f);
    if (m_spinFt8FilterWorkedDays != nullptr) {
        m_spinFt8FilterWorkedDays->setEnabled(m_settings.ftDecodeFilterWorked);
    }
    if (m_actFt8FilterCountries != nullptr) {
        const QSignalBlocker block(m_actFt8FilterCountries);
        m_actFt8FilterCountries->setChecked(m_settings.ftDecodeFilterCountries);
    }
}

void MainWindow::scheduleFt8PendingFilterRecheck()
{
    // One recheck for all rows still waiting for the logbook: show the ones
    // whose answer never came (the regular restyle handles all others).
    if (m_ft8PendingFilterRecheckQueued || !m_settings.ftDecodeFilterWorked) {
        return;
    }
    m_ft8PendingFilterRecheckQueued = true;
    QTimer::singleShot(kFtLogPendingHideMs + 100, this, [this]() {
        m_ft8PendingFilterRecheckQueued = false;
        if (m_tableFt8Rx == nullptr) return;
        bool stillPending = false;
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        for (int row = 0; row < m_tableFt8Rx->rowCount(); ++row) {
            const QTableWidgetItem *messageItem = m_tableFt8Rx->item(row, 4);
            const qint64 since = messageItem ? messageItem->data(kFtLogPendingSinceRole).toLongLong() : 0;
            if (since <= 0) continue;
            if (now - since >= kFtLogPendingHideMs) {
                if (m_tableFt8Rx->isRowHidden(row)) applyFt8DecodeFilterToRow(row);
            } else {
                stillPending = true;
            }
        }
        if (stillPending) scheduleFt8PendingFilterRecheck();
        if (m_chkFt8AutoScroll == nullptr || m_chkFt8AutoScroll->isChecked()) m_tableFt8Rx->scrollToBottom();
    });
}

void MainWindow::applyFt8DecodeFilterToRow(int row)
{
    if (m_tableFt8Rx != nullptr && row >= 0 && row < m_tableFt8Rx->rowCount()) {
        m_tableFt8Rx->setRowHidden(row, !ft8DecodeRowPassesFilter(row));
    }
}

void MainWindow::applyFt8DecodeFilter()
{
    if (m_tableFt8Rx == nullptr) {
        return;
    }
    m_tableFt8Rx->setUpdatesEnabled(false);
    for (int row = 0; row < m_tableFt8Rx->rowCount(); ++row) {
        applyFt8DecodeFilterToRow(row);
    }
    m_tableFt8Rx->setUpdatesEnabled(true);
    if (m_chkFt8AutoScroll == nullptr || m_chkFt8AutoScroll->isChecked()) {
        m_tableFt8Rx->scrollToBottom();
    }
}

void MainWindow::appendFt8LocalTxRow(const QString &message, int frequencyHz, const QString &tag)
{
    if (m_tableFt8Rx == nullptr) {
        return;
    }

    const QString utc = QDateTime::currentDateTimeUtc().time().toString("HHmmss");
    if (!m_lastFt8RxTableUtc.isEmpty() && m_lastFt8RxTableUtc != utc) {
        // The time is already in every row; the separator names the band the
        // rig is on (CAT), else the selected FT band.
        QString band = m_lastRigFrequencyHz > 0.0 ? bandFromFrequencyHz(m_lastRigFrequencyHz) : QString();
        if (band.isEmpty()) band = m_settings.ft8Band;
        const QString separatorText = band.isEmpty() ? QStringLiteral("────────") : QStringLiteral("──── %1 ────").arg(band);
        const int sepRow = m_tableFt8Rx->rowCount();
        m_tableFt8Rx->insertRow(sepRow);
        for (int col = 0; col < m_tableFt8Rx->columnCount(); ++col) {
            QTableWidgetItem *sep = new QTableWidgetItem(col == 0 ? separatorText : QString());
            sep->setFlags(sep->flags() & ~Qt::ItemIsEditable & ~Qt::ItemIsSelectable);
            sep->setData(kFtSlotSeparatorRole, true);
            sep->setBackground(QBrush(m_tableFt8Rx->palette().color(QPalette::AlternateBase)));
            sep->setForeground(QBrush(M3Ui::themeColor(M3Ui::ThemeColorRole::MutedText)));
            QFont f = m_tableFt8Rx->font();
            f.setBold(true);
            sep->setFont(f);
            m_tableFt8Rx->setItem(sepRow, col, sep);
        }
        // One cell across the whole row: the band text is not cut by the
        // narrow UTC column.
        m_tableFt8Rx->setSpan(sepRow, 0, 1, m_tableFt8Rx->columnCount());
    }
    m_lastFt8RxTableUtc = utc;

    const int row = m_tableFt8Rx->rowCount();
    m_tableFt8Rx->insertRow(row);
    QList<QTableWidgetItem *> items;
    items << new QTableWidgetItem(utc)
          << new QTableWidgetItem(tag)
          << new QTableWidgetItem(QStringLiteral("0.0"))
          << new QTableWidgetItem(QString::number(frequencyHz))
          << new QTableWidgetItem(message)
          << new QTableWidgetItem(QString())
          << new QTableWidgetItem(QString())
          << new QTableWidgetItem(QString())
          << new QTableWidgetItem(QString());
    const QColor txBackground = FtDecodeColours::forTheme(mmColourFromSetting(m_settings.ftHighlightTxBackground, QColor(0xee, 0xee, 0x00)),
                                                          FtDecodeColours::isDark(m_tableFt8Rx->palette().color(QPalette::Base)));
    const QColor txForeground = FtDecodeColours::readable(mmColourFromSetting(m_settings.ftHighlightTxForeground, QColor(0, 0, 0)), txBackground);
    for (QTableWidgetItem *it : items) {
        it->setBackground(QBrush(txBackground));
        it->setForeground(QBrush(txForeground));
        QFont f = m_tableFt8Rx->font();
        f.setBold(true);
        it->setFont(f);
    }
    for (int col = 0; col < items.size(); ++col) {
        m_tableFt8Rx->setItem(row, col, items.at(col));
    }
    while (m_tableFt8Rx->rowCount() > 600) {
        m_tableFt8Rx->removeRow(0);
    }
    // Own TX line: follows the Auto-scroll setting like every other row.
    if (m_chkFt8AutoScroll == nullptr || m_chkFt8AutoScroll->isChecked()) scheduleFt8DecodeScroll();

    appendFt8QsoHistoryRow(utc,
                           QStringLiteral("TX"),
                           tag,
                           QStringLiteral("0.0"),
                           frequencyHz,
                           message,
                           txBackground,
                           txForeground);
}

void MainWindow::appendFt8QsoHistoryRow(const QString &utc,
                                        const QString &direction,
                                        const QString &dbOrTag,
                                        const QString &dt,
                                        int frequencyHz,
                                        const QString &message,
                                        const QColor &background,
                                        const QColor &foreground)
{
    if (m_tableFt8QsoHistory == nullptr) {
        return;
    }

    const int row = m_tableFt8QsoHistory->rowCount();
    m_tableFt8QsoHistory->insertRow(row);
    QList<QTableWidgetItem *> items;
    items << new QTableWidgetItem(utc)
          << new QTableWidgetItem(direction)
          << new QTableWidgetItem(dbOrTag)
          << new QTableWidgetItem(dt)
          << new QTableWidgetItem(QString::number(frequencyHz))
          << new QTableWidgetItem(message);
    for (QTableWidgetItem *it : items) {
        it->setBackground(QBrush(background));
        it->setForeground(QBrush(foreground));
        if (direction.trimmed().toUpper() == QStringLiteral("TX")) {
            QFont f = m_tableFt8QsoHistory->font();
            f.setBold(true);
            it->setFont(f);
        }
    }
    for (int col = 0; col < items.size(); ++col) {
        m_tableFt8QsoHistory->setItem(row, col, items.at(col));
    }
    while (m_tableFt8QsoHistory->rowCount() > 250) {
        m_tableFt8QsoHistory->removeRow(0);
    }
    m_tableFt8QsoHistory->scrollToBottom();
}


void MainWindow::startFt8RxShell()
{
    applyFt8Settings();
    const QString modeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);

    // Load the DXCC/prefix database before opening the timed FT capture. Its
    // first lazy construction can take close to one second on Windows and used
    // to consume the only manual-selection interval before the opposite slot.
    (void) CtyCountryFile::instance().isLoaded();

    if (!profile.interoperableCoreAvailable) {
        appendLog(QString("%1 RX not started: %2").arg(profile.shortLabel, profile.note));
        QMessageBox::information(this,
                                 profile.shortLabel + QStringLiteral(" RX"),
                                 profile.note + QStringLiteral("\n\nOnly FT8 and FT4 have active interoperable cores in this build."));
        return;
    }

    if (m_ft8RxDecoder != nullptr) {
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setModeName", Qt::QueuedConnection, Q_ARG(QString, profile.modeName));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "reset", Qt::QueuedConnection);
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setRxMarkerHz", Qt::QueuedConnection, Q_ARG(int, m_spinFt8RxFreq != nullptr ? m_spinFt8RxFreq->value() : m_settings.ft8RxFrequencyHz));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setMyCall", Qt::QueuedConnection, Q_ARG(QString, stationCallsign()));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setDxCall", Qt::QueuedConnection, Q_ARG(QString, m_editFt8DxCall != nullptr ? m_editFt8DxCall->text() : m_settings.ft8DxCallsign));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setQsoDeadlineActive", Qt::QueuedConnection, Q_ARG(bool, m_ftSession.qsoActive));
    }
    appendLog(QString("%1 RX decoder started: whole-passband multi-decode, UTC %2 s slots, Costas candidates, LDPC/CRC decoding, CQ/reply waterfall callouts.")
                  .arg(profile.shortLabel)
                  .arg(static_cast<double>(profile.slotMs) / 1000.0, 0, 'f', profile.slotMs % 1000 == 0 ? 0 : 2));
    if (!m_rxRunning) {
        startRx();
    }
}

bool MainWindow::isFtCallBlacklisted(const QString &call) const
{
    const QString normalized = normalizeFtFilterCall(call);
    if (normalized.isEmpty()) {
        return false;
    }
    for (const QString &entry : m_settings.ftBlacklistCalls) {
        const QString item = normalizeFtFilterCall(entry);
        if (!item.isEmpty() && (FtDecodedText::callMatches(normalized, item) || normalized == item)) {
            return true;
        }
    }
    return false;
}

QStringList MainWindow::hiddenCountryPrimaryPrefixes() const
{
    const CtyCountryFile &cty = CtyCountryFile::instance();
    if (m_hiddenCountryCacheKey != m_settings.ftDecodeFilterCountryList || m_hiddenCountryCacheCty != &cty) {
        m_hiddenCountryCacheKey = m_settings.ftDecodeFilterCountryList;
        m_hiddenCountryCacheCty = &cty;
        m_hiddenCountryCache.clear();
        for (const QString &token : FtDecodeFilter::countryPrefixList(m_settings.ftDecodeFilterCountryList)) {
            const QString primary = cty.primaryPrefixForFilterToken(token);
            const QString use = primary.isEmpty() ? token : primary;
            if (!m_hiddenCountryCache.contains(use)) m_hiddenCountryCache << use;
        }
    }
    return m_hiddenCountryCache;
}

QString MainWindow::describeCountryFilter(const QString &list, QStringList *unknown) const
{
    const CtyCountryFile &cty = CtyCountryFile::instance();
    QStringList known, missing;
    for (const QString &token : FtDecodeFilter::countryPrefixList(list)) {
        const QString primary = cty.primaryPrefixForFilterToken(token);
        if (primary.isEmpty()) { missing << token; continue; }
        const CtyCountryFile::LookupResult entity = cty.lookupEntityNameOrPrefix(primary);
        const QString name = entity.valid ? entity.entity.name : primary;
        known << (primary == token ? QStringLiteral("%1 %2").arg(token, name)
                                   : QStringLiteral("%1 = %2 %3").arg(token, primary, name));
    }
    if (unknown) *unknown = missing;
    QString text = known.join(QStringLiteral(" · "));
    if (!missing.isEmpty()) {
        if (!text.isEmpty()) text += QLatin1Char('\n');
        text += uiText("ft_filter_country_unknown", "Not a DXCC prefix, ignored: %1").arg(missing.join(QStringLiteral(", ")));
    }
    return text;
}

QString MainWindow::ftAutoQsoFilterReason(const QString &call) const
{
    if (call.trimmed().isEmpty()) return QString();
    if (isFtCallBlacklisted(call)) return QStringLiteral("blacklisted");
    const QStringList hiddenContinents = FtDecodeFilter::continentList(m_settings.ftDecodeFilterContinentList);
    const bool countries = m_settings.ftDecodeFilterCountries;
    if ((!countries && hiddenContinents.isEmpty()) || isFtCallWatched(call)) return QString();
    const CtyCountryFile::LookupResult cty = CtyCountryFile::instance().lookupCallsign(call);
    if (!cty.valid) return QString();
    if (countries && FtDecodeFilter::hiddenByCountry(cty.entity.primaryPrefix, hiddenCountryPrimaryPrefixes()))
        return QStringLiteral("country filter %1 (%2)").arg(cty.entity.primaryPrefix, cty.entity.name);
    if (FtDecodeFilter::hiddenByContinent(cty.entity.continent, hiddenContinents))
        return QStringLiteral("continent filter %1").arg(cty.entity.continent);
    return QString();
}

bool MainWindow::isFtCallWatched(const QString &call) const
{
    const QString normalized = normalizeFtFilterCall(call);
    if (normalized.isEmpty()) {
        return false;
    }
    for (const QString &entry : m_settings.ftWatchListCalls) {
        const QString item = normalizeFtFilterCall(entry);
        if (!item.isEmpty() && (FtDecodedText::callMatches(normalized, item) || normalized == item)) {
            return true;
        }
    }
    return false;
}

// A-priori (AP) decodes assume my own call (or "CQ") and can come out of noise as phantom stations. Reasons why one
// looks like a phantom; empty = no objection (or not an AP decode).
QString MainWindow::apDecodeSuspectReason(const Ft8RxDecoder::Decode &decode, const QString &senderCall, bool isCq) const
{
    if (!decode.apDecode) return QString();
    const QString sender = senderCall.trimmed().toUpper();
    if (sender.isEmpty()) return QString();
    if (!ftCallerPlausible(sender)) return QStringLiteral("implausible callsign");
    if ((sender.endsWith(QStringLiteral("/R")) || sender.endsWith(QStringLiteral("/P"))) && !isCq)
        return QStringLiteral("rover/portable call with a contest exchange");
    return QString();
}

void MainWindow::handleFt8DecodeReady(const Ft8RxDecoder::Decode &decode)
{
    SessionDiagnostics::instance().record("rx.message.delivery",{{"mode","FT"},{"message",decode.message},{"snr",decode.snrDb},{"frequency",decode.frequencyHz}});
    if (m_ft8DecodeBatchActive && !m_ft8UiBatchApplying) {
        m_ft8PendingDisplayBatch.append(decode);
        return;
    }
    if (m_tableFt8Rx == nullptr) {
        return;
    }

    const bool presentationOnly = m_ft8DecodeBatchPhase.endsWith(QStringLiteral(" presentation"));
    const QString ftDisplayMode = Ft8Mode::profileForMode(ui->cmbMode->currentText()).shortLabel.trimmed().toUpper();
    const QString ftDisplaySlotKey = ftDisplayMode + QLatin1Char('|') + decode.utc.trimmed();
    if (m_ftDisplayDiagSlotKey != ftDisplaySlotKey) {
        m_ftDisplayDiagSlotKey = ftDisplaySlotKey;
        m_ftDisplayDiagDecodeSignals = 0;
        m_ftDisplayDiagRowsInserted = 0;
        m_ftDisplayDiagRowsUpdated = 0;
        m_ftDisplayDiagBlacklisted = 0;
        m_ftDisplayDiagRowsBefore = m_tableFt8Rx->rowCount();
        m_ftDisplayDiagRowsAfter = m_ftDisplayDiagRowsBefore;
    }
    if (!presentationOnly) ++m_ftDisplayDiagDecodeSignals;
    if (std::abs(decode.driftHzPerSec) > 0.0) {
        appendLog(QStringLiteral("%1 RX drift: %2 Hz/s; sync evidence %3; %4 Hz; %5")
                      .arg(ftDisplayMode).arg(decode.driftHzPerSec, 0, 'f', 2)
                      .arg(decode.driftSyncEvidence, 0, 'f', 2).arg(decode.frequencyHz).arg(decode.message));
    }



    const QString myCall = stationCallsign();
    const ParsedFt8Message parsed = parseFt8MessageText(decode.message, myCall);
    if (decode.apDecode && m_settings.ftHideSuspectApDecodes) {
        const QString suspect = apDecodeSuspectReason(decode, parsed.cq ? ft8CqCallsignFromMessage(parsed) : parsed.senderCall, parsed.cq);
        if (!suspect.isEmpty()) {
            if (!presentationOnly) {
                SessionDiagnostics::instance().record("rx.ap_hidden", {{"message", decode.message}, {"reason", suspect}, {"frequency", decode.frequencyHz}});
                static QString lastHidden;
                if (lastHidden != decode.message) {
                    lastHidden = decode.message;
                    appendLog(uiText("ft_ap_hidden_log", "Hidden: a-priori (AP) decode that looks like a phantom (%1): %2").arg(suspect, decode.message));
                }
            }
            return;
        }
    }
    if (!presentationOnly) observeFt8AutoCqActivity(decode);
    if (!presentationOnly && !m_workQueue.isEmpty() && decode.slotStartUtcMs > 0) {
        // What the queue knows about a station follows what is heard: his CQ keeps him ready, directed traffic
        // of his means he is busy. Older publications never undo a later one.
        const QString heard = (parsed.cq ? ft8CqCallsignFromMessage(parsed) : parsed.senderCall).trimmed().toUpper();
        const int qi = heard.isEmpty() ? -1 : m_workQueue.indexOf(heard);
        if (qi >= 0 && m_workQueue.entries.at(qi).source != M3::QueueSource::Caller &&
            decode.slotStartUtcMs >= m_workQueue.entries.at(qi).decode.slotStartUtcMs) {
            auto &e = m_workQueue.entries[qi];
            if (!(decode.slotStartUtcMs == e.decode.slotStartUtcMs && !e.cq)) {
                e.decode = decode;
                e.cq = parsed.cq;
                e.lastSeenUtc = QDateTime::currentDateTimeUtc();
            }
        }
    }
    if (!presentationOnly && m_settings.pskReporterEnabled && !m_offlineAnalysisActive && !decode.apDecode) {   // an AP decode may be a phantom: never reported
        // The station the locator belongs to: the CQ caller or the sender.
        const QString spotCall = parsed.cq ? ft8CqCallsignFromMessage(parsed) : parsed.senderCall;
        if (!FtDecodedText::isAckLikeGridTrap(parsed.grid.left(4)))
            spotFt8ToPskReporter(decode, spotCall, parsed.grid, ftDisplayMode);
    }
    const bool directReplyToMe = isFt8DirectReplyToMyCall(parsed, myCall);
    if (!presentationOnly && directReplyToMe && (parsed.rr73 || parsed.rrr || parsed.final73)) {
        handleFt8LateFinal(decode, parsed.senderCall);
    }
    const bool cqMessage = parsed.cq;
    const bool autoTargetMessage = cqMessage || !ft8QsoEndSender(parsed).isEmpty();   // CQ or end of a QSO (RR73/73)
    QString workedCall = parsed.senderCall;
    if (cqMessage) {
        const QString cqCall = ft8CqCallsignFromMessage(parsed);
        if (!cqCall.isEmpty()) {
            workedCall = cqCall;
        }
    }
    const QStringList highlightCandidateCalls = ft8HighlightCandidateCallsigns(parsed, myCall);
    if (workedCall.isEmpty() && !highlightCandidateCalls.isEmpty()) {
        workedCall = highlightCandidateCalls.constFirst();
    }
    queueFtLogbookQueriesForDecode(decode, false);
    const QString lookupBand = (m_cmbFt8Band != nullptr) ? m_cmbFt8Band->currentText().trimmed().toLower()
                                                         : m_settings.ft8Band.trimmed().toLower();
    const QString lookupMode = currentAdifMode().trimmed().toUpper();
    const int lookupRecentHours = kFtLogbookRecentHours;
    const QString primaryCallForDisplay = ft8PrimaryCallsignForDisplay(parsed, myCall);
    const Ft8DecodeDisplayInfo displayInfo = makeFt8DecodeDisplayInfo(parsed, myCall,
                                                                       primaryCallForDisplay.isEmpty() ? QString() : m_ftSession.knownGridFor(primaryCallForDisplay));

    QStringList callsForFilters = highlightCandidateCalls;
    if (!parsed.senderCall.isEmpty()) callsForFilters << parsed.senderCall;
    if (!workedCall.isEmpty()) callsForFilters << workedCall;
    if (!primaryCallForDisplay.isEmpty()) callsForFilters << primaryCallForDisplay;
    bool blacklistedDecode = false;
    bool watchedDecode = false;
    for (const QString &call : callsForFilters) {
        if (isFtCallBlacklisted(call)) {
            blacklistedDecode = true;
        }
        if (isFtCallWatched(call)) {
            watchedDecode = true;
        }
    }
    if (blacklistedDecode) {
        ++m_ftDisplayDiagBlacklisted;
        appendLog(QStringLiteral("%1 blacklist: decoded %2 at %3 Hz; marked with skull and ignored by AutoQSO/sequencer.")
                      .arg(Ft8Mode::profileForMode(ui->cmbMode->currentText()).shortLabel,
                           decode.message.trimmed(),
                           QString::number(decode.frequencyHz)));
    }

    const QString dxccForDisplay = displayInfo.countryDxcc.trimmed();
    QString primaryLookupGrid = (FtDecodedText::callMatches(primaryCallForDisplay, parsed.senderCall) || parsed.cq)
        ? parsed.grid
        : QString();
    if (!FtDecodedText::isGrid(primaryLookupGrid.left(4)) || FtDecodedText::isAckLikeGridTrap(primaryLookupGrid.left(4)))
        primaryLookupGrid = m_ftSession.knownGridFor(primaryCallForDisplay);
    const QVariantMap primaryQuery = makeFtLogbookQuery(primaryCallForDisplay,
                                                        lookupBand,
                                                        lookupMode,
                                                        dxccForDisplay,
                                                        primaryLookupGrid,
                                                        lookupRecentHours,
                                                        0);
    const QVariantMap primaryStatus = cachedFtLogbookStatus(primaryQuery);

    QString bearingText = QStringLiteral("--");
    {
        QPointF homeLonLat;
        QPointF dxLonLat;
        const QString homeGrid = stationLocator().trimmed().toUpper();
        QString bearingGrid = displayInfo.locator.trimmed().left(displayInfo.locator.size() >= 6 ? 6 : 4).toUpper();
        if ((bearingGrid.isEmpty() || !QsoMapWidget::maidenheadToLonLat(bearingGrid, &dxLonLat)) &&
            !displayInfo.callsign.trimmed().isEmpty()) {
            const CtyCountryFile::LookupResult cty = CtyCountryFile::instance().lookupCallsign(displayInfo.callsign);
            if (cty.valid && QsoMapWidget::maidenheadToLonLat(cty.entity.referenceGrid.left(4), &dxLonLat)) {
                bearingGrid = cty.entity.referenceGrid.left(4).toUpper();
            }
        }
        if (!homeGrid.isEmpty() && !bearingGrid.isEmpty() &&
            QsoMapWidget::maidenheadToLonLat(homeGrid, &homeLonLat) &&
            QsoMapWidget::maidenheadToLonLat(bearingGrid, &dxLonLat)) {
            const double b = QsoMapWidget::bearingDeg(homeLonLat, dxLonLat);
            bearingText = QStringLiteral("%1°").arg(QString::number(b, 'f', 0));
        }
    }

    if (!blacklistedDecode) {
        rememberFt8AudioActivity(decode, primaryCallForDisplay);
    }

    // Decode filter (hidden countries/continents) also keeps automation away.
    QString autoFilterReason = blacklistedDecode ? QStringLiteral("blacklisted") : QString();
    if (autoFilterReason.isEmpty() && !presentationOnly) {
        const QString filterCall = !workedCall.isEmpty() ? workedCall : parsed.senderCall;
        autoFilterReason = ftAutoQsoFilterReason(filterCall);
    }
    const bool autoExcluded = !autoFilterReason.isEmpty();

    if (!presentationOnly) considerFt8CallerForQueue(decode, autoExcluded);

    if (!presentationOnly && autoExcluded && autoTargetMessage && canCollectFt8FullAutoCqs())
        traceFtAutomation("candidate.reject",autoFilterReason,{{"candidate_call",workedCall},{"rx_message",decode.message},{"rx_slot_utc_ms",decode.slotStartUtcMs}},true);
    bool fullAutoStartedFromThisDecode = false;
    if (!presentationOnly && !autoExcluded && autoTargetMessage) {
        if (!primaryStatus.isEmpty()) {
            fullAutoStartedFromThisDecode = tryStartFt8FullAutoQso(decode, primaryStatus);
        } else {
            queueFtLogbookQueriesForDecode(decode, true);
        }
    }
    Q_UNUSED(fullAutoStartedFromThisDecode);

    QString displayMessage = decode.message;
    if (blacklistedDecode) {
        displayMessage = QString::fromUtf8("☠ ") + displayMessage;
    }
    if (m_settings.ftWatchListIconEnabled && watchedDecode) {
        displayMessage = QString::fromUtf8("🚨 ") + displayMessage;
    }
    if (decode.apDecode) displayMessage += QStringLiteral(" ?");   // a-priori decode: assumes my call, may be false
    const QString upperMessage = decode.message.trimmed().toUpper();
    if (upperMessage.contains(QStringLiteral("IC8TEM")) || upperMessage.contains(QStringLiteral("IC8FAX"))) {
        displayMessage += QString::fromUtf8("  🐣📡✨");
    }

    // Maintain a lightweight QSO-context grid source from actual decoded FT
    // messages.  The active QSO's DX grid remains the primary logbook source;
    // this observed map is only used to fill the context when the same station
    // was decoded with a locator earlier/later in the session.
    if (!parsed.senderCall.isEmpty() && !parsed.grid.isEmpty() &&
        !parsed.final73 && !parsed.rr73 && !parsed.rrr && parsed.report.isEmpty() &&
        !FtDecodedText::isAckLikeGridTrap(parsed.grid)) {
        m_ftSession.rememberGrid(parsed.senderCall, parsed.grid);
        if (!m_ftSession.dxCall.isEmpty() && FtDecodedText::callMatches(parsed.senderCall, m_ftSession.dxCall) &&
            (m_ftSession.dxGrid.isEmpty() || !FtDecodedText::isGrid(m_ftSession.dxGrid))) {
            m_ftSession.dxGrid = parsed.grid.left(4).toUpper();
        }
    }

    QString heardCall = parsed.senderCall;
    if (parsed.cq) {
        const QString cqCall = ft8CqCallsignFromMessage(parsed);
        if (!cqCall.isEmpty()) {
            heardCall = cqCall;
        }
    }
    if (!blacklistedDecode &&
        !heardCall.isEmpty() && !parsed.grid.isEmpty() && !FtDecodedText::isAckLikeGridTrap(parsed.grid)) {
        recordHeardStationForMaps(heardCall,
                                  parsed.grid,
                                  Ft8Mode::profileForMode(ui->cmbMode->currentText()).adifMode,
                                  m_cmbFt8Band != nullptr ? m_cmbFt8Band->currentText().trimmed().toLower() : QString(),
                                  decode.message);
    }

    const auto recordDecodeMetrics = [this, &decode]() {
        m_ftSession.haveLastSnr = true;
        m_ftSession.lastSnrDb = decode.snrDb;
        m_ftSession.lastSnrMessage = decode.message;
        m_ft8RecentDtSeconds.append(decode.dt);
        while (m_ft8RecentDtSeconds.size() > 12) {
            m_ft8RecentDtSeconds.remove(0);
        }
    };

    const Ft8DecodeRowText rowText{displayMessage, displayInfo.callsign, displayInfo.locator, bearingText,
                                   displayInfo.country, displayInfo.countryTooltip};
    const int duplicateRow = findFt8DecodeTableRow(decode);
    if (duplicateRow >= 0) {
        const bool wasPresentation = updateFt8DecodeTableRow(duplicateRow, decode, rowText, presentationOnly);
        if (!presentationOnly && wasPresentation) recordDecodeMetrics();
        // Do not let visual de-duplication suppress auto-sequencing.
        // WSJT-X may receive multiple candidate copies of the same message;
        // the UI table should keep one row, but a valid direct report/RR73
        // must still be offered to the sequencer immediately.
        if (!blacklistedDecode && (directReplyToMe || wasPresentation)) {
            queueFt8SequencerDecode(decode);
        }
        ++m_ftDisplayDiagRowsUpdated;
        m_ftDisplayDiagRowsAfter = m_tableFt8Rx->rowCount();
        return;
    }

    appendFt8DecodeTableRow(decode, rowText, presentationOnly);
    ++m_ftDisplayDiagRowsInserted;
    m_ftDisplayDiagRowsAfter = m_tableFt8Rx->rowCount();
    if (directReplyToMe) {
        appendFt8QsoHistoryRow(decode.utc,
                               QStringLiteral("RX"),
                               QString::number(decode.snrDb),
                               QString::number(decode.dt, 'f', 1),
                               decode.frequencyHz,
                               decode.message,
                               m_tableFt8QsoHistory != nullptr ? m_tableFt8QsoHistory->palette().color(QPalette::Base) : QColor(Qt::white),
                               FtDecodeColours::readable(mmColourFromSetting(m_settings.ftHighlightMyCallForeground, QColor(255, 0, 0)),
                                                         m_tableFt8QsoHistory != nullptr ? m_tableFt8QsoHistory->palette().color(QPalette::Base) : QColor(Qt::white)));
    } else if (m_spinFt8RxFreq != nullptr && decode.frequencyHz > 0 &&
               qAbs(decode.frequencyHz - m_spinFt8RxFreq->value()) <= kFtRxFocusHz) {
        // As the Rx Frequency window of WSJT-X: every line on my RX frequency, in the normal text colour.
        const QColor base = m_tableFt8QsoHistory != nullptr ? m_tableFt8QsoHistory->palette().color(QPalette::Base) : QColor(Qt::white);
        const QColor text = m_tableFt8QsoHistory != nullptr ? m_tableFt8QsoHistory->palette().color(QPalette::Text) : QColor(Qt::black);
        appendFt8QsoHistoryRow(decode.utc, QStringLiteral("RX"), QString::number(decode.snrDb), QString::number(decode.dt, 'f', 1),
                               decode.frequencyHz, decode.message, base, text);
    }
    trimFt8DecodeTable();
    m_ftDisplayDiagRowsAfter = m_tableFt8Rx->rowCount();
    // Rows that arrive one by one (late decodes) would scroll the table once
    // per row while the layout is still catching up: it seems to jump up and
    // down.  One scroll after all pending rows instead.
    if (!m_ft8UiBatchApplying &&
        (m_chkFt8AutoScroll == nullptr || m_chkFt8AutoScroll->isChecked())) {
        scheduleFt8DecodeScroll();
    }

    addFt8WaterfallOverlayForDecode(decode, blacklistedDecode);

    if (!presentationOnly) recordDecodeMetrics();
    if (!m_ft8UiBatchApplying) {
        updateFt8SignalReportUi();
        updateFt8DecodePerformanceUi();
    }

    const QString decodeLog = QString("%1 decode: %2 dB DT %3 Freq %4 Hz: %5").arg(Ft8Mode::profileForMode(ui->cmbMode->currentText()).shortLabel)
                  .arg(decode.snrDb)
                  .arg(decode.dt, 0, 'f', 1)
                  .arg(decode.frequencyHz)
                  .arg(decode.message);
    if (m_ft8UiBatchApplying) {
        m_ft8DeferredDecodeLogs.append(decodeLog);
    } else {
        appendLog(decodeLog);
    }

    if (!blacklistedDecode) {
        queueFt8SequencerDecode(decode);
    }
}

void MainWindow::addFt8WaterfallOverlayForDecode(const Ft8RxDecoder::Decode &decode, bool blacklistedDecode)
{
    const QString myCall = stationCallsign();
    const ParsedFt8Message parsed = parseFt8MessageText(decode.message, myCall);

    QString call;
    QString label;
    QColor color = QColor(255, 228, 120);
    bool directReplyToMe = false;
    bool blacklistedCallout = false;
    // CQ calls stay for the time set by the operator (0 = none), as in JTDX;
    // a station answering me stays at least 45 s.
    const int cqSeconds = qBound(0, m_settings.ftWaterfallCqSeconds, 600);

    if (blacklistedDecode) {
        if (cqSeconds <= 0) {
            return;
        }
        call = ft8PrimaryCallsignForDisplay(parsed, myCall).trimmed().toUpper();
        if (parsed.cq) {
            const QString cqCall = ft8CqCallsignFromMessage(parsed).trimmed().toUpper();
            if (!cqCall.isEmpty()) call = cqCall;
        }
        if (call.isEmpty()) call = QStringLiteral("BLACKLIST");
        label = QString::fromUtf8("☠ ") + call;
        color = QColor(255, 68, 68);
        blacklistedCallout = true;
    } else if (parsed.cq) {
        call = ft8CqCallsignFromMessage(parsed).trimmed().toUpper();
        if (call.isEmpty() || cqSeconds <= 0) {
            return;
        }
        label = call;   // just the call, as in JTDX: the narrower the labels, the more of them fit
        color = QColor(255, 228, 120);
    } else if (isFt8DirectReplyToMyCall(parsed, myCall)) {
        directReplyToMe = true;
        call = parsed.senderCall.trimmed().toUpper();
        label = QStringLiteral("%1 → %2").arg(parsed.senderCall, myCall.trimmed().toUpper());
        if (!parsed.report.isEmpty()) {
            label += QStringLiteral(" ") + parsed.report;
        } else if (!parsed.grid.isEmpty()) {
            label += QStringLiteral(" ") + parsed.grid;
        }
        color = mmColourFromSetting(m_settings.ftHighlightMyCallForeground, QColor(255, 60, 60));
    } else {
        return;
    }

    Ft8WaterfallCallout callout;
    callout.frequencyHz = qBound(100, decode.frequencyHz, 3000);
    callout.call = call;
    callout.label = label;
    callout.color = color;
    callout.heardUtc = QDateTime::currentDateTimeUtc();
    callout.durationMs = (directReplyToMe ? qMax(45, cqSeconds) : cqSeconds) * 1000;
    callout.directReplyToMe = directReplyToMe;
    callout.blacklisted = blacklistedCallout;

    // One callout per station: one heard again - on another frequency, say -
    // moves its callout and starts its time afresh. The list stays in the
    // order the calls were heard, the newest last.
    for (int i = m_ft8WaterfallCallouts.size() - 1; i >= 0; --i) {
        if (!call.isEmpty() && m_ft8WaterfallCallouts.at(i).call == call) {
            m_ft8WaterfallCallouts.removeAt(i);
        }
    }
    if (m_ft8WaterfallCallouts.size() >= 256) {   // bounds the memory only
        m_ft8WaterfallCallouts.removeFirst();
    }

    m_ft8WaterfallCallouts.append(callout);
    if (!m_ft8UiBatchApplying) {
        updateFt8WaterfallOverlays();
    }
}

void MainWindow::updateFt8WaterfallOverlays()
{
    if (m_waterfallWidget == nullptr) {
        return;
    }

    QVector<WaterfallTextOverlay> overlays;
    if (ui->cmbMode != nullptr && Ft8Mode::isFamilyMode(ui->cmbMode->currentText())) {
        const QString mode = ui->cmbMode->currentText();
        // Width of one signal from its base tone, the same as the RX/TX markers.
        const double bandwidthHz = Ft8Mode::signalBandwidthHz(mode);
        const QDateTime now = QDateTime::currentDateTimeUtc();
        QVector<Ft8WaterfallCallout> kept;
        kept.reserve(m_ft8WaterfallCallouts.size());
        for (const Ft8WaterfallCallout &callout : m_ft8WaterfallCallouts) {
            const qint64 ageMs = callout.heardUtc.isValid() ? qMax(qint64{0}, callout.heardUtc.msecsTo(now)) : 0;
            if (callout.durationMs <= 0 || ageMs >= callout.durationMs) {
                continue;
            }
            kept.append(callout);
        }
        m_ft8WaterfallCallouts = kept;
        // newest first: the newest call has the first choice of row
        for (int i = kept.size() - 1; i >= 0; --i) {
            const Ft8WaterfallCallout &callout = kept.at(i);
            const qint64 ageMs = qMax(qint64{0}, callout.heardUtc.msecsTo(now));
            WaterfallTextOverlay overlay;
            overlay.frequencyHz = static_cast<double>(callout.frequencyHz);
            overlay.bandwidthHz = bandwidthHz;
            overlay.alpha = cq_spots::fade(ageMs, callout.durationMs);
            overlay.label = callout.label;
            overlay.textColor = callout.color;
            overlay.backgroundColor = callout.blacklisted
                                          ? QColor(90, 0, 0, 225)
                                          : (callout.directReplyToMe
                                                ? QColor(70, 0, 0, 220)
                                                : QColor(0, 0, 0, 170));
            overlays.append(overlay);
        }
    } else {
        m_ft8WaterfallCallouts.clear();
    }

    m_waterfallWidget->setTextOverlays(overlays);
}

void MainWindow::startFt8TxShell()
{
    restartAutoIdle();   // the operator transmits: activity
    if (!confirmTxBand(ui->cmbMode->currentText())) return;
    m_ft8OperatorStopLatched = false;
    if (m_editFt8DxCall != nullptr) releaseFtOperatorBlock(m_editFt8DxCall->text());
    applyFt8Settings();
    const QString modeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
    if (!profile.interoperableCoreAvailable) {
        appendLog(QString("%1 TX blocked: %2").arg(profile.shortLabel, profile.note));
        QMessageBox::information(this,
                                 profile.shortLabel + QStringLiteral(" TX"),
                                 profile.note + QStringLiteral("\n\nOnly FT8 and FT4 have active interoperable TX cores in this build."));
        return;
    }

    if (m_txRunning || (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning())) {
        appendLog("FT8 TX blocked: another TX is active.");
        return;
    }

    if (m_offlineAnalysisActive) {
        appendLog("FT8 TX blocked: WAV analysis is active.");
        return;
    }

    if (!ensureStationIdentityForTx(profile.shortLabel)) {
        return;
    }

    const QString message = selectedFt8TxMessage().trimmed().toUpper();
    if (message.isEmpty()) {
        QMessageBox::information(this,
                                 profile.shortLabel + QStringLiteral(" TX"),
                                 uiText("ft8_select_message_before_tx", "Select or generate an FT8 message before starting TX."));
        return;
    }

    int selectedRow = -1;
    if (m_tableFt8TxMessages != nullptr) {
        const QList<QTableWidgetItem *> selected = m_tableFt8TxMessages->selectedItems();
        if (!selected.isEmpty()) {
            selectedRow = selected.first()->row();
            setFt8ActiveTxRow(selectedRow);
        }
    }
    if (selectedRow < 0) {
        selectedRow = m_ftStandardMessages.findRow(message);
    }

    const bool repeatCq = (m_chkFt8CqRepeat != nullptr) && m_chkFt8CqRepeat->isChecked() && isFt8CqMessage(message);
    if (repeatCq) {
        startFt8CqRepeat();
        m_ftSession.operatorStarted = m_ftSession.cqRepeatActive;
        return;
    }

    m_ftSession.cqRepeatActive = false;
    if (m_ftSession.state == Ft8SequencerState::CallingCq) {
        m_ftSession.state = Ft8SequencerState::Idle;
    }

    // Only the explicit TX button turns a prepared selection into a live QSO
    // state.  History/decode selection may prepare call, grid, frequency and
    // standard row, but it never arms or resurrects the sequencer by itself.
    if (selectedRow == 0) {
        m_ftSession.clearQso();
        if (m_ft8RxDecoder != nullptr) {
            QMetaObject::invokeMethod(m_ft8RxDecoder, "setQsoDeadlineActive", Qt::QueuedConnection, Q_ARG(bool, false));
        }
        m_ftSession.state = Ft8SequencerState::CallingCq;
    } else if (selectedRow > 0) {
        const QString dxCall = (m_editFt8DxCall != nullptr)
            ? m_editFt8DxCall->text().trimmed().toUpper()
            : QString();
        const QString dxGrid = (m_editFt8DxGrid != nullptr)
            ? m_editFt8DxGrid->text().trimmed().left(4).toUpper()
            : QString();
        if (!dxCall.isEmpty()) {
            m_ftSession.startQso(dxCall,
                                 dxGrid,
                                 (m_spinFt8RxFreq != nullptr)
                                     ? m_spinFt8RxFreq->value()
                                     : m_settings.ft8RxFrequencyHz);
            if (m_ft8RxDecoder != nullptr) {
                QMetaObject::invokeMethod(m_ft8RxDecoder, "setDxCall", Qt::QueuedConnection, Q_ARG(QString, dxCall));
                QMetaObject::invokeMethod(m_ft8RxDecoder, "setQsoDeadlineActive", Qt::QueuedConnection, Q_ARG(bool, true));
            }
            if (selectedRow == 1) {
                m_ftSession.state = Ft8SequencerState::SendingLocator;
            } else if (selectedRow == 2) {
                m_ftSession.state = Ft8SequencerState::SendingReport;
            } else if (selectedRow == 3) {
                m_ftSession.state = Ft8SequencerState::SendingRReport;
            } else {
                m_ftSession.state = Ft8SequencerState::SendingRr73;
            }
        }
    }
    m_ftSession.operatorStarted = true;
    scheduleFt8SequencerMessage(message, QStringLiteral("TX"), true);
}

void MainWindow::beginScheduledFt8Transmit()
{
    const Ft8Mode::Profile activeFtProfile = Ft8Mode::profileForMode(ui->cmbMode->currentText());
    if (!ensureStationIdentityForTx(activeFtProfile.shortLabel)) {
        m_pendingFt8TxPlan.message.clear();
        m_pendingFt8TxPlan.tag.clear();
        m_pendingFt8TxPlan.tune = false;
        m_pendingFt8TxPlan.latePartial = false;
        m_pendingFt8TxPlan.slotBoundaryUtcMs = 0;
        m_pendingFt8TxPlan.audioTargetDelayMs = 0;
        m_pendingFt8TxPlan.pttLeadMs = 0;
        m_pendingFt8PreparedModulator.reset();
        m_pendingFt8TxPlan = FtTxPlan();
        m_pendingFt8PttPrearmed = false;
        m_pendingFt8PttKeyed = false;
        m_ft8PendingTxArmed = false;
        m_ft8PendingTxToken.clear();
        updateFt8TxBannerUi();
        return;
    }
    if (!Ft8Mode::isFamilyMode(ui->cmbMode->currentText()) || (!m_pendingFt8TxPlan.tune && !activeFtProfile.interoperableCoreAvailable)) {
        appendLog("Pending FT digital TX cancelled: selected mode has no active interoperable TX core.");
        m_pendingFt8TxPlan.message.clear();
        m_pendingFt8TxPlan.tag.clear();
        m_pendingFt8TxPlan.tune = false;
        m_pendingFt8TxPlan.latePartial = false;
        m_pendingFt8TxPlan.slotBoundaryUtcMs = 0;
        m_pendingFt8TxPlan.audioTargetDelayMs = 0;
        m_pendingFt8TxPlan.pttLeadMs = 0;
        m_pendingFt8PreparedModulator.reset();
        m_pendingFt8TxPlan = FtTxPlan();
        m_pendingFt8PttPrearmed = false;
        m_pendingFt8PttKeyed = false;
        m_ft8PendingTxArmed = false;
        m_ft8PendingTxToken.clear();
        updateFt8TxBannerUi();
        updateTxControlState();
        return;
    }

    if (m_pendingFt8TxPlan.tag == QStringLiteral("CQ") &&
        m_ftSession.cqRepeatActive &&
        m_ftSession.cqRepeatDeadlineUtc.isValid() &&
        QDateTime::currentDateTimeUtc() >= m_ftSession.cqRepeatDeadlineUtc) {
        m_pendingFt8TxPlan.message.clear();
        m_pendingFt8TxPlan.tag.clear();
        m_pendingFt8TxPlan.tune = false;
        m_pendingFt8TxPlan.latePartial = false;
        m_ftSession.cqRepeatActive = false;
        m_ftSession.state = Ft8SequencerState::Idle;
        m_ft8PendingTxArmed = false;
        m_ft8PendingTxToken.clear();
        appendLog(activeFtProfile.shortLabel + " CQ repeat timeout reached before next TX; staying in RX.");
        updateFt8SequencerUi();
        updateTxControlState();
        return;
    }

    // Validate the complete-frame deadline before appending a local TX row or
    // keying PTT.  The audio-start path retains the same check as a second hard
    // guard for backend-opening latency.
    if (!m_pendingFt8TxPlan.tune && m_pendingFt8TxPlan.slotBoundaryUtcMs > 0) {
        const qint64 targetMs = pendingFt8AudioStartDeadlineUtcMs();
        const qint64 nowMs = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
        const qint64 lateMs = nowMs - targetMs;
        if (lateMs > 0) {
            deferPendingFtTx(QStringLiteral("audio target expired by %1 ms").arg(lateMs));
            return;
        }
    }

    updateFt8TxBannerUi();

    if (m_pendingFt8TxPlan.tune) {
        appendLog(QString("Starting %1 tune at %2 Hz.")
                      .arg(activeFtProfile.shortLabel)
                      .arg(m_spinFt8TxFreq != nullptr ? m_spinFt8TxFreq->value() : 1500));
    } else {
        const QString timingSuffix = QStringLiteral(" (UTC slot boundary target, PTT/audio lead %1 ms)")
            .arg(m_pendingFt8TxPlan.pttLeadMs);
        appendLog(QString("Preparing %1 %2 slot TX: %3%4")
                      .arg(activeFtProfile.shortLabel,
                           m_pendingFt8TxPlan.tag,
                           m_pendingFt8TxPlan.message,
                           timingSuffix));
    }

    prearmFtPreparedSlotTransmit();
}

void MainWindow::stopFt8Shell()
{
    stopFt8ShellImpl(false);
}

void MainWindow::stopFt8ShellImpl(bool keepAutomation, const char *keepReason)
{
    ++m_ftCqResumeGen;
    setTxLevelTune(false);
    if (m_txWaveformPreparer) m_txWaveformPreparer->cancel();
    if(m_ftTxWorker)m_ftTxWorker->cancelPendingStart();
    // STOP latches the automation off; Clear DX (keepAutomation) does not.
    m_ft8OperatorStopLatched = !keepAutomation;
    m_ft8StopLatchedSinceMs = keepAutomation ? 0 : QDateTime::currentMSecsSinceEpoch();
    m_ft8TxStartFailureCount = 0;
    const bool txWasActive = (m_txRunning ||
                              m_ftTxWorkerRunning ||
                              (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning()));

    if (m_ftSlotScheduler != nullptr) {
        ++m_txRequestGeneration; m_catCommand->cancel();
        QMetaObject::invokeMethod(m_ftSlotScheduler, "cancelTransmission", Qt::QueuedConnection);
    }

    m_txPreparationPending=false;
    unkeyPttAfterTx();

    m_ft8PendingTxArmed = false;
    m_ft8PendingTxToken.clear();
    m_pendingFt8TxPlan.message.clear();
    m_pendingFt8TxPlan.tag.clear();
    m_pendingFt8TxPlan.tune = false;
    m_pendingFt8TxPlan.latePartial = false;
    m_pendingFt8TxPlan.slotBoundaryUtcMs = 0;
    m_pendingFt8TxPlan.audioTargetDelayMs = 0;
    m_pendingFt8TxPlan.pttLeadMs = 0;
    m_pendingFt8PreparedModulator.reset();
    m_pendingFt8TxPlan = FtTxPlan();
    m_pendingFt8PttPrearmed = false;
    m_pendingFt8PttKeyed = false;
    m_ft8AudioStartRequested = false;
    m_hasDeferredFt8TxPlan = false;
    m_deferredFt8TxPlan.message.clear();
    m_deferredFt8TxPlan.tag.clear();
    m_deferredFt8TxPlan = FtTxPlan();
    m_ftSession.deferredState = Ft8SequencerState::Idle;

    // FT STOP must immediately cancel the armed state that disables the FT RX/TX
    // controls.  The previous code cleared the state, but in some paths the UI
    // refresh only happened later, after the worker stopped.  If the worker signal
    // was delayed or lost, RX/TX stayed visually locked.
    appendLog("Pending FT digital TX cancelled.");

    // FT STOP has one deterministic meaning: cancel active/pending TX and stop
    // the automatic sequence.  Do not start RX in parallel while the FT TX
    // worker is still unwinding; handleTxStopped() will return to RX cleanly.
    if (txWasActive) {
        stopImageTx();

        // Safety net for the dedicated FT worker/audio engine: if STOP was pressed
        // and no stopped() signal reaches MainWindow, force the logical UI state
        // back to idle/RX-safe after a short grace period.  This avoids locked RX/TX
        // buttons while still giving the worker the first chance to shut down cleanly.
        const quint64 stoppedRequest=m_ftTxActiveRequest;
        QTimer::singleShot(900, this, [this,stoppedRequest]() {
            if (stoppedRequest!=m_ftTxActiveRequest) return;
            if (!Ft8Mode::isFamilyMode(ui->cmbMode->currentText())) {
                return;
            }
            if (m_txRunning || m_ftTxWorkerRunning ||
                (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning())) {
                appendLog("FT STOP watchdog: TX worker did not confirm stop; forcing UI/audio state unlock.");
                if (m_ftTxWorker != nullptr) {
                    QMetaObject::invokeMethod(m_ftTxWorker, "stopOutput", Qt::QueuedConnection);
                }
                if (m_txAudioEngine != nullptr) {
                    m_txAudioEngine->stopOutput();
                }
                unkeyPttAfterTx();
                m_ftTxWorkerRunning = false;
                m_txRunning = false;
                m_returnToRxAfterTx = false;
                m_txFinishedNaturally = false;
                m_currentTxIsTextMode = false;
                setReceiverRunning(false);
                updateTxPreview();
                updateTxControlState();
                startFt8RxShell();
            }
        });
    }

    if (!keepAutomation) pauseAutoStage(QStringLiteral("STOP"));
    if (!keepAutomation && m_chkFt8FullAutoQso != nullptr && m_chkFt8FullAutoQso->isChecked()) {
        m_chkFt8FullAutoQso->setChecked(false);
    }
    if (!keepAutomation && m_chkFt8CqRepeat != nullptr && m_chkFt8CqRepeat->isChecked()) {
        m_chkFt8CqRepeat->setChecked(false);
    }

    stopFt8Sequencer(keepAutomation ? QString::fromLatin1(keepReason) : QStringLiteral("STOP requested"));
    updateStopLatchIndicator();
    setReceiverRunning(m_rxRunning && !m_txRunning);
    updateTxControlState();
    updateFt8TxBannerUi();

    if (!txWasActive && !m_rxRunning && (m_audioEngine == nullptr || !m_audioEngine->isRunning())) {
        startFt8RxShell();
    }

    appendLog(txWasActive
              ? QStringLiteral("FT digital STOP requested: active TX stopping, auto-sequence cancelled; RX will resume after TX worker stops.")
              : QStringLiteral("FT digital STOP requested: pending TX/auto-sequence cancelled, RX monitor active."));
}

void MainWindow::tuneFt8Shell()
{
    ++m_ftCqResumeGen;
    applyFt8Settings();

    const bool tuneActive = m_pendingFt8TxPlan.tune ||
                            (m_ftSession.lastTxPlan.tune && (m_txRunning || m_ftTxWorkerRunning ||
                                (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning()))) ||
                            (m_pendingFt8PttKeyed && !m_txRunning && !m_ftTxWorkerRunning);
    if (tuneActive) {
        appendLog("FT digital Tune toggle: stopping tune/PTT and returning to RX.");
        stopFt8Shell();
        return;
    }

    if (m_txRunning || m_ftTxWorkerRunning || (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning())) {
        appendLog("FT digital Tune blocked: another TX is active.");
        return;
    }
    if (!confirmTxBand(QStringLiteral("Tune"))) return;

    if (m_ftSlotScheduler != nullptr) {
        ++m_txRequestGeneration; m_catCommand->cancel();
        QMetaObject::invokeMethod(m_ftSlotScheduler, "cancelTransmission", Qt::QueuedConnection);
    }

    m_ft8OperatorStopLatched = false;
    m_txPreparationPending = false;

    // Tune is a manual carrier/action, not part of CQ repeat or the QSO
    // sequencer.  Cancel any armed auto-CQ/deferred slot so Tune cannot be
    // followed by an unexpected CQ restart when the user stops or the tone ends.
    m_ftSession.cqRepeatActive = false;
    if (m_ftSession.state == Ft8SequencerState::CallingCq) {
        m_ftSession.state = Ft8SequencerState::Idle;
    }
    m_hasDeferredFt8TxPlan = false;
    m_deferredFt8TxPlan.message.clear();
    m_deferredFt8TxPlan.tag.clear();
    m_deferredFt8TxPlan = FtTxPlan();
    m_ftSession.deferredState = Ft8SequencerState::Idle;

    if (m_pendingFt8PttKeyed) {
        unkeyPttAfterTx();
    }

    m_ft8PendingTxArmed = false;
    m_ft8PendingTxToken.clear();
    m_pendingFt8PreparedModulator.reset();
    m_pendingFt8PttPrearmed = false;
    m_pendingFt8PttKeyed = false;
    m_ft8AudioStartRequested = false;
    m_pendingFt8TxPlan = FtTxPlan();
    m_pendingFt8TxPlan.slotBoundaryUtcMs = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
    m_pendingFt8TxPlan.audioTargetDelayMs = 0;
    m_pendingFt8TxPlan.pttLeadMs = 0;
    m_pendingFt8TxPlan.tune = true;
    m_pendingFt8TxPlan.audioFrequencyHz = (m_spinFt8TxFreq != nullptr) ? m_spinFt8TxFreq->value() : m_settings.ft8TxFrequencyHz;
    m_pendingFt8TxPlan.audioTargetDelayMs = 0;
    m_pendingFt8TxPlan.pttLeadMs = 0;

    m_pendingFt8TxPlan.tag = QStringLiteral("TUNE");
    m_pendingFt8TxPlan.latePartial = false;
    m_pendingFt8TxPlan.tune = true;
    m_pendingFt8TxPlan.message = QStringLiteral("TUNE");

    setTxLevelTune(true);
    beginScheduledFt8Transmit();
    startFtPreparedSlotTransmit();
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
AudioBlock MainWindow::conditionAudioForWaterfall(const AudioBlock &block)
{
    DspConditioner::Config config;
    config.enabled = true;
    config.profile = DspConditioner::Profile::DisplayWide;
    config.humNotchEnabled = true;
    config.impulseBlankerEnabled = false;
    config.modeBandpassEnabled = true;
    config.noiseReductionEnabled = false;
    config.agcEnabled = false;
    config.blackHz = 65.0;
    config.whiteHz = 3400.0;

    m_waterfallConditioner.setConfig(config);
    return m_waterfallConditioner.processBlock(block);
}

DspConditioner::Config MainWindow::decoderConditionerConfig() const
{
    DspConditioner::Config config;
    const QString modeName = ui->cmbMode->currentText();

    config.enabled = true;
    config.humNotchEnabled = true;
    config.impulseBlankerEnabled = false;
    config.noiseReductionEnabled = false;
    config.agcEnabled = false;

    if (modeName == WeatherFaxDecoder::modeName()) {
        config.profile = DspConditioner::Profile::WeatherFax;
        config.modeBandpassEnabled = ui->chkFaxInputBandpass->isChecked();
        config.noiseReductionEnabled = m_settings.weatherFaxNoiseReductionEnabled;
        config.agcEnabled = m_settings.weatherFaxAgcEnabled;
        config.imageWaveletDenoiseEnabled = m_settings.weatherFaxWaveletDenoiseEnabled;
        config.blackHz = static_cast<double>(ui->spinFaxBlackHz->value());
        config.whiteHz = static_cast<double>(ui->spinFaxWhiteHz->value());
    } else if (modeName == SstvDecoder::modeName()) {
        config.profile = DspConditioner::Profile::Sstv;
        config.modeBandpassEnabled = true;
        config.noiseReductionEnabled = m_settings.sstvNoiseReductionEnabled;
        config.agcEnabled = m_settings.sstvAgcEnabled;
        config.imageWaveletDenoiseEnabled = m_settings.sstvWaveletDenoiseEnabled;
        config.blackHz = 1500.0;
        config.whiteHz = 2300.0;
    } else if (modeName == RttyDecoder::modeName()) {
        config.profile = DspConditioner::Profile::Rtty;
        config.modeBandpassEnabled = true;
        config.noiseReductionEnabled = m_settings.rttyNoiseReductionEnabled;
        config.agcEnabled = m_settings.rttyAgcEnabled;
        config.adaptiveLineEnhancerEnabled = m_settings.rttyAdaptiveLineEnhancerEnabled;
        const double mark = (m_spinRttyMarkHz != nullptr) ? m_spinRttyMarkHz->value() : 2125.0;
        const double shift = (m_spinRttyShiftHz != nullptr) ? m_spinRttyShiftHz->value() : 170.0;
        config.blackHz = mark;
        config.whiteHz = mark + shift;
    } else if (modeName == Bpsk31Decoder::modeName()) {
        config.profile = DspConditioner::Profile::Bpsk31;
        config.modeBandpassEnabled = true;
        config.noiseReductionEnabled = m_settings.bpsk31NoiseReductionEnabled;
        config.agcEnabled = m_settings.bpsk31AgcEnabled;
        config.bpskCoherentTrackingEnabled = m_settings.bpsk31CoherentTrackingEnabled;
        const double tone = (m_spinBpsk31ToneHz != nullptr) ? m_spinBpsk31ToneHz->value() : 1000.0;
        config.blackHz = tone;
        config.whiteHz = tone;
    } else if (modeName == MfskDecoder::modeName()) {
        config.profile = DspConditioner::Profile::Mfsk;
        config.modeBandpassEnabled = true;
        config.noiseReductionEnabled = m_settings.mfskNoiseReductionEnabled;
        config.agcEnabled = m_settings.mfskAgcEnabled;
        const double center = (m_spinMfskCenterHz != nullptr) ? m_spinMfskCenterHz->value() : 1000.0;
        const QString variantKey = (m_cmbMfskVariant != nullptr) ? m_cmbMfskVariant->currentData().toString() : QStringLiteral("MFSK16");
        const bool mfsk32 = (MfskDecoder::variantFromKey(variantKey) == MfskDecoder::Variant::Mfsk32);
        const double span = mfsk32 ? (31.25 * 34.0) : (15.625 * 18.0);
        config.blackHz = center - span * 0.5;
        config.whiteHz = center + span * 0.5;
    } else if (modeName == HellschreiberDecoder::modeName()) {
        config.profile = DspConditioner::Profile::Hell;
        config.modeBandpassEnabled = true;
        config.noiseReductionEnabled = m_settings.hellNoiseReductionEnabled;
        config.agcEnabled = m_settings.hellAgcEnabled;
        const double tone = (m_spinHellToneHz != nullptr) ? m_spinHellToneHz->value() : 1000.0;
        const bool fsk105 = (m_cmbHellVariant != nullptr && m_cmbHellVariant->currentData().toString() == "FSK105");
        const double halfShift = fsk105 ? (HellschreiberDecoder::fsk105ShiftHz() * 0.5) : 0.0;
        config.blackHz = tone - halfShift;
        config.whiteHz = tone + halfShift;
    } else if (Ft8Mode::isFamilyMode(modeName)) {
        config.profile = DspConditioner::Profile::FtWeakSignal;
        config.modeBandpassEnabled = true;
        config.noiseReductionEnabled = false;
        config.agcEnabled = false;
        config.blackHz = 100.0;
        config.whiteHz = 3000.0;
    } else if (modeName == CwDecoder::modeName()) {
        config.profile = DspConditioner::Profile::Cw;
        config.modeBandpassEnabled = true;
        config.noiseReductionEnabled = m_settings.cwNoiseReductionEnabled;
        config.agcEnabled = false;
        config.adaptiveLineEnhancerEnabled = m_settings.cwAdaptiveLineEnhancerEnabled;
        const double tone = (m_spinCwToneHz != nullptr) ? m_spinCwToneHz->value() : 700.0;
        config.blackHz = tone;
        config.whiteHz = tone;
    } else {
        config.profile = DspConditioner::Profile::General;
        config.modeBandpassEnabled = true;
    }

    return config;
}

AudioBlock MainWindow::conditionAudioForActiveMode(const AudioBlock &block)
{
    m_decoderConditioner.setConfig(decoderConditionerConfig());
    return m_decoderConditioner.processBlock(block);
}
void MainWindow::syncLiveRxConfig()
{
    m_rxConfigPending=false;
    if (!m_rxDecoderWorker || m_shutdownInProgress || !ui->cmbMode) return;
    RxDecoderWorker::Config config;
    config.mode=ui->cmbMode->currentText();
    const bool supported=config.mode==RttyDecoder::modeName() || config.mode==CwDecoder::modeName()
        || config.mode==WeatherFaxDecoder::modeName() || config.mode==SstvDecoder::modeName()
        || config.mode==Bpsk31Decoder::modeName() || config.mode==MfskDecoder::modeName()
        || config.mode==HellschreiberDecoder::modeName() || config.mode==Msk144Decoder::modeName()
        || RadioTelescopeMode::isMode(config.mode);
    config.enabled=supported && m_rxRunning && !m_txRunning && !m_offlineAnalysisActive;
    config.filter=decoderConditionerConfig();
    config.multi=m_settings.rttyMultiDecodeEnabled;
    if(config.mode==RttyDecoder::modeName()) {
        config.afc=m_chkRttyAfc && m_chkRttyAfc->isChecked();
        config.afcRange=m_spinRttyAfcRangeHz?m_spinRttyAfcRangeHz->value():20;
    } else if(config.mode==Bpsk31Decoder::modeName()) {
        config.afc=m_chkBpsk31Afc && m_chkBpsk31Afc->isChecked();
        config.afcRange=m_spinBpsk31AfcRangeHz?m_spinBpsk31AfcRangeHz->value():20;
    } else if(config.mode==HellschreiberDecoder::modeName()) {
        config.hellFsk105=m_cmbHellVariant && m_cmbHellVariant->currentData().toString()==QStringLiteral("FSK105");
        config.afc=m_chkHellAfc && m_chkHellAfc->isChecked();
        config.afcRange=m_spinHellAfcRangeHz?m_spinHellAfcRangeHz->value():20;
    }
    QMetaObject::invokeMethod(m_rxDecoderWorker,[worker=m_rxDecoderWorker,config](){worker->configure(config);},Qt::QueuedConnection);
}
void MainWindow::scheduleLiveRxConfig()
{
    if(m_rxConfigPending)return;
    m_rxConfigPending=true;
    QTimer::singleShot(0,this,&MainWindow::syncLiveRxConfig);
}

bool MainWindow::keepWaterfallHistory(const QString &modeName) const
{
    const bool periodic = Ft8Mode::isFamilyMode(modeName) || Msk144Mode::isMode(modeName) ||
                          Q65Mode::isFamilyMode(modeName) || Js8Mode::isMode(modeName);
    return periodic && !m_offlineAnalysisActive && modeName == m_waterfallHistoryMode;
}

void MainWindow::resetDspEngine()
{
    m_wavWaterfallDecimationCounter = 0;
    m_waterfallConditioner.reset();

    if (m_dspEngine == nullptr) {
        return;
    }

    if (m_dspEngine->thread() == QThread::currentThread()) {
        m_dspEngine->reset();
        return;
    }

    if (m_dspAudioDispatcher) m_dspAudioDispatcher->clear();
    QMetaObject::invokeMethod(
        m_dspEngine,
        "reset",
        Qt::QueuedConnection
        );
}

void MainWindow::processDspAudioBlockForWav(const AudioBlock &block)
{
    if (m_dspEngine == nullptr) {
        return;
    }

    /*
     * Offline WAV analysis may run tens or hundreds of times faster than real
     * time.  Feeding every block into the diagnostic waterfall makes the UI
     * queue thousands of FFT/rendering updates while the actual decoder is
     * already finished.  Keep only a light preview stream for the waterfall;
     * the modem decoder still receives every audio sample through its normal
     * path, so no decoded information is lost.
     */
    ++m_wavWaterfallDecimationCounter;

    if ((m_wavWaterfallDecimationCounter % 8) != 0) {
        return;
    }

    if (m_dspEngine->thread() == QThread::currentThread()) {
        m_dspEngine->processAudioBlock(block);
        return;
    }

    QMetaObject::invokeMethod(
        m_dspEngine,
        "processAudioBlock",
        Qt::QueuedConnection,
        Q_ARG(AudioBlock, block)
        );
}
void MainWindow::openFtWavFile()
{
    if (!Ft8Mode::isFamilyMode(ui->cmbMode->currentText())) {
        QMessageBox::information(this,
                                 uiText("ft_wav_analysis", "FT WAV analysis"),
                                 uiText("ft_wav_select_ft_mode", "Select FT8 or FT4 before analyzing an FT WAV file."));
        return;
    }

    if (!prepareForOfflineAnalysis(uiText("ft_wav_analysis", "FT WAV analysis"))) {
        return;
    }

    const QString fileName = QFileDialog::getOpenFileName(
        this,
        uiText("ft_open_wav", "Open FT8/FT4 WAV test file"),
        QDir::homePath(),
        uiText("wav_audio_filter", "WAV audio (*.wav *.wave);;All files (*)")
        );

    if (fileName.isEmpty()) {
        m_offlineAnalysisActive = false;
        setReceiverRunning(false);
        return;
    }

    clearFt8DecodeList();
    resetDspEngine();
    if (m_waterfallWidget != nullptr) {
        m_waterfallWidget->clear();
    }
    m_waterfallHistoryMode.clear();   // WAV content: the next live RX starts empty

    applyFt8Settings();
    ui->lblAudioLevelDb->setText(QStringLiteral("WAV"));
    ui->lblEstimatedFrequency->setText(uiText("frequency_idle", "Freq: -- Hz"));
    ui->lblAppStatus->setText(uiText("ft_wav_analysis", "FT WAV analysis"));
    const Ft8Mode::Profile wavProfile = Ft8Mode::profileForMode(ui->cmbMode->currentText());
    QString wavDecodeMode = QStringLiteral("Unified adaptive");
    m_settings.ft8LiveDecodeDepth = QStringLiteral("adaptive");
    m_settings.ft8DeepDecode = true;
    m_settings.ft8DspPlusDecode = true;
    Q_UNUSED(wavProfile);
    appendLog(QStringLiteral("FT WAV analysis: %1 (%2, %3 decode)")
                  .arg(fileName)
                  .arg(ui->cmbMode->currentText())
                  .arg(wavDecodeMode));
    appendLog(QStringLiteral("FT WAV analysis is RX-only: PTT, slot scheduler and TX worker are not armed."));

    // No global WAV/audio fingerprint priming is used.
    if (m_ft8RxDecoder != nullptr) {
        QMetaObject::invokeMethod(m_ft8RxDecoder,
                                  "analyzeAudioFile",
                                  Qt::QueuedConnection,
                                  Q_ARG(QString, fileName));
    } else {
        m_offlineAnalysisActive = false;
        setReceiverRunning(false);
    }
}

void MainWindow::handleFtOfflineAnalysisFinished(const QString &filePath, bool ok, int decodeCount, const QString &message)
{
    Q_UNUSED(decodeCount)
    m_offlineAnalysisActive = false;
    setReceiverRunning(false);
    ui->lblAppStatus->setText(ok ? uiText("ready", "Ready") : uiText("ft_wav_failed", "FT WAV failed"));

    if (ok) {
        appendLog(QStringLiteral("FT WAV analysis completed: %1 — %2").arg(filePath, message));
    } else {
        appendLog(QStringLiteral("FT WAV analysis failed: %1 — %2").arg(filePath, message));
        QMessageBox::warning(this,
                             uiText("ft_wav_failed", "FT WAV analysis failed"),
                             message);
    }
}

void MainWindow::openWeatherFaxWavFile()
{
    if (!prepareForOfflineAnalysis(uiText("wefax_wav_analysis", "WEFAX WAV analysis"))) {
        return;
    }

    const QString fileName = QFileDialog::getOpenFileName(
        this,
        uiText("wefax_open_wav", "Open WEFAX WAV test file"),
        QDir::homePath(),
        uiText("wav_audio_filter", "WAV audio (*.wav *.wave);;All files (*)")
        );

    if (fileName.isEmpty()) {
        m_offlineAnalysisActive = false;
        setReceiverRunning(false);
        return;
    }

    if (!analyzeWeatherFaxWavFile(fileName)) {
        QMessageBox::warning(
            this,
            uiText("wefax_wav_failed", "WEFAX WAV analysis failed"),
            uiText("wav_analysis_failed_detail", "Unable to analyze the selected WAV file. See the runtime log for details.")
            );
    }
}

bool MainWindow::analyzeWeatherFaxWavFile(const QString &fileName)
{
    QFile file(fileName);

    if (!file.open(QIODevice::ReadOnly)) {
        appendLog("WAV open failed: " + file.errorString());
        m_offlineAnalysisActive = false;
        setReceiverRunning(false);
        return false;
    }

    WavStreamFormat wav;
    QString errorMessage;

    if (!M3Audio::parseWavHeader(file, wav, errorMessage)) {
        appendLog("WAV parse failed: " + errorMessage);
        m_offlineAnalysisActive = false;
        setReceiverRunning(false);
        return false;
    }

    const bool restoreAutoStartAfterWav = ui->chkFaxAutoStartPhasing->isChecked();

    applyWeatherFaxSettings();

    /*
     * v45/v46 offline policy: a WAV test file is usually already cut at the
     * wanted image start.  Waiting for a guessed image/control pattern and
     * then clearing the decoder buffer starts reception mid-line, which causes
     * the visible wrap/fold reported in v43.  For WAV analysis we therefore
     * decode free-running from sample zero while preserving the live-RX APT
     * setting in the UI.
     */
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoStartEnabled, false);

    resetDspEngine();
    m_decoderConditioner.reset();

    if (m_waterfallWidget != nullptr) {
        m_waterfallWidget->clear();
    }
    m_waterfallHistoryMode.clear();   // WAV content: the next live RX starts empty

    if (m_faxImageWidget != nullptr) {
        m_faxImageWidget->clear();
    }

    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::reset);

    if (ui->progressAudioLevel != nullptr) ui->progressAudioLevel->setValue(0);
    if (m_ledVuMeter != nullptr) {
        m_ledVuMeter->setLevelPercent(0);
        m_ledVuMeter->setDbText(QStringLiteral("WAV"));
    }
    if (ui->lblAudioLevelDb != nullptr) ui->lblAudioLevelDb->setText(QStringLiteral("WAV"));
    if (m_lblVuMeterDb != nullptr) m_lblVuMeterDb->setText(QStringLiteral("WAV"));
    ui->lblEstimatedFrequency->setText(uiText("frequency_idle", "Freq: -- Hz"));
    ui->lblAppStatus->setText(M3I18n::text(QStringLiteral("WAV analysis")));

    appendLog("Analyzing WEFAX WAV: " + fileName);
    appendLog(QString("WAV format: %1 Hz, %2 channel(s), %3-bit, %4 byte(s).")
                  .arg(wav.sampleRate)
                  .arg(wav.channels)
                  .arg(wav.bitsPerSample)
                  .arg(wav.dataSize));
    appendLog("WEFAX WAV timing: manual/free-run from first sample, with early line-sync stripe lock; APT start is used only for live RX.");

    const int framesPerChunk = 4096;
    const qint64 preferredBytes =
        static_cast<qint64>(framesPerChunk) * static_cast<qint64>(wav.blockAlign);

    qint64 remainingBytes = wav.dataSize;
    qint64 firstSampleIndex = 0;
    int chunkCounter = 0;

    QProgressDialog progress(
        uiText("wefax_wav_progress", "Analyzing WEFAX WAV..."),
        QString(),
        0,
        100,
        this
        );
    progress.setWindowModality(Qt::ApplicationModal);
    progress.setCancelButton(nullptr);
    progress.setMinimumDuration(300);
    progress.setValue(0);

    while (remainingBytes > 0) {
        qint64 bytesToRead = qMin(remainingBytes, preferredBytes);
        bytesToRead -= bytesToRead % static_cast<qint64>(wav.blockAlign);

        if (bytesToRead <= 0) {
            break;
        }

        const QByteArray raw = file.read(bytesToRead);

        if (raw.isEmpty()) {
            appendLog("WAV analysis stopped: unexpected end of file.");
            invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoStartEnabled, restoreAutoStartAfterWav);
            ui->lblAppStatus->setText(uiText("ready", "Ready"));
            m_offlineAnalysisActive = false;
            setReceiverRunning(false);
            return false;
        }

        errorMessage.clear();
        const QVector<float> samples = M3Audio::convertWavBytesToMono(raw, wav, &errorMessage);

        if (!errorMessage.isEmpty()) {
            appendLog("WAV conversion failed: " + errorMessage);
            invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoStartEnabled, restoreAutoStartAfterWav);
            ui->lblAppStatus->setText(uiText("ready", "Ready"));
            m_offlineAnalysisActive = false;
            setReceiverRunning(false);
            return false;
        }

        if (!samples.isEmpty()) {
            AudioBlock block;
            block.samples = samples;
            block.sampleRate = static_cast<int>(wav.sampleRate);
            block.firstSampleIndex = firstSampleIndex;

            processDspAudioBlockForWav(block);
            const AudioBlock conditionedBlock = conditionAudioForActiveMode(block);
            invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::processAudioBlock, conditionedBlock);

            firstSampleIndex += samples.size();
        }

        remainingBytes -= raw.size();
        ++chunkCounter;

        if ((chunkCounter % 16) == 0 || remainingBytes == 0) {
            const int percent = static_cast<int>(
                qBound<qint64>(
                    qint64{0},
                    ((wav.dataSize - remainingBytes) * qint64{100}) / qMax<qint64>(qint64{1}, wav.dataSize),
                    qint64{100}
                    )
                );

            progress.setValue(percent);
            progress.repaint();
        }
    }

    progress.setValue(100);

    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::finishCurrentImage, "end of WAV file");
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoStartEnabled, restoreAutoStartAfterWav);

    if (m_faxImageWidget != nullptr) {
        m_faxImageWidget->setImage(m_rxDecoderWorker->image(m_weatherFaxDecoder));
    }

    m_offlineAnalysisActive = false;
    setReceiverRunning(false);

    appendLog(QString("WAV analysis completed: %1 sample(s) processed.")
                  .arg(firstSampleIndex));

    return true;
}

void MainWindow::openSstvWavFile()
{
    if (!prepareForOfflineAnalysis(uiText("sstv_wav_analysis", "SSTV WAV analysis"))) {
        return;
    }

    const QString fileName = QFileDialog::getOpenFileName(
        this,
        uiText("sstv_open_wav", "Open SSTV WAV test file"),
        QDir::homePath(),
        uiText("wav_audio_filter", "WAV audio (*.wav *.wave);;All files (*)")
        );

    if (fileName.isEmpty()) {
        m_offlineAnalysisActive = false;
        setReceiverRunning(false);
        return;
    }

    if (!analyzeSstvWavFile(fileName)) {
        QMessageBox::warning(
            this,
            uiText("sstv_wav_failed", "SSTV WAV analysis failed"),
            uiText("wav_analysis_failed_detail", "Unable to analyze the selected WAV file. See the runtime log for details.")
            );
    }
}

bool MainWindow::analyzeSstvWavFile(const QString &fileName)
{
    QFile file(fileName);

    if (!file.open(QIODevice::ReadOnly)) {
        appendLog("SSTV WAV open failed: " + file.errorString());
        m_offlineAnalysisActive = false;
        setReceiverRunning(false);
        return false;
    }

    WavStreamFormat wav;
    QString errorMessage;

    if (!M3Audio::parseWavHeader(file, wav, errorMessage)) {
        appendLog("SSTV WAV parse failed: " + errorMessage);
        m_offlineAnalysisActive = false;
        setReceiverRunning(false);
        return false;
    }

    applySstvSettings();

    resetDspEngine();
    m_decoderConditioner.reset();

    if (m_waterfallWidget != nullptr) {
        m_waterfallWidget->clear();
    }
    m_waterfallHistoryMode.clear();   // WAV content: the next live RX starts empty

    if (m_faxImageWidget != nullptr) {
        m_faxImageWidget->clear();
    }

    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::reset);

    if (ui->progressAudioLevel != nullptr) ui->progressAudioLevel->setValue(0);
    if (m_ledVuMeter != nullptr) {
        m_ledVuMeter->setLevelPercent(0);
        m_ledVuMeter->setDbText(QStringLiteral("WAV"));
    }
    if (ui->lblAudioLevelDb != nullptr) ui->lblAudioLevelDb->setText(QStringLiteral("WAV"));
    if (m_lblVuMeterDb != nullptr) m_lblVuMeterDb->setText(QStringLiteral("WAV"));
    ui->lblEstimatedFrequency->setText(uiText("frequency_idle", "Freq: -- Hz"));
    ui->lblAppStatus->setText(M3I18n::text(QStringLiteral("SSTV WAV analysis")));

    appendLog("Analyzing SSTV WAV: " + fileName);
    appendLog(QString("WAV format: %1 Hz, %2 channel(s), %3-bit, %4 byte(s).")
                  .arg(wav.sampleRate)
                  .arg(wav.channels)
                  .arg(wav.bitsPerSample)
                  .arg(wav.dataSize));

    const int framesPerChunk = 4096;
    const qint64 preferredBytes =
        static_cast<qint64>(framesPerChunk) * static_cast<qint64>(wav.blockAlign);

    qint64 remainingBytes = wav.dataSize;
    qint64 firstSampleIndex = 0;
    int chunkCounter = 0;

    QProgressDialog progress(
        uiText("sstv_wav_progress", "Analyzing SSTV WAV..."),
        QString(),
        0,
        100,
        this
        );
    progress.setWindowModality(Qt::ApplicationModal);
    progress.setCancelButtonText(uiTextFromSource("text","Cancel"));
    progress.setMinimumDuration(300);
    progress.setValue(0);

    while (remainingBytes > 0) {
        if(progress.wasCanceled()) {
            m_offlineAnalysisActive=false;setReceiverRunning(false);
            ui->lblAppStatus->setText(uiText("ready","Ready"));
            appendLog("SSTV WAV analysis cancelled.");return false;
        }
        qint64 bytesToRead = qMin(remainingBytes, preferredBytes);
        bytesToRead -= bytesToRead % static_cast<qint64>(wav.blockAlign);

        if (bytesToRead <= 0) {
            break;
        }

        const QByteArray raw = file.read(bytesToRead);

        if (raw.isEmpty()) {
            appendLog("SSTV WAV analysis stopped: unexpected end of file.");
            ui->lblAppStatus->setText(uiText("ready", "Ready"));
            m_offlineAnalysisActive = false;
            setReceiverRunning(false);
            return false;
        }

        errorMessage.clear();
        const QVector<float> samples = M3Audio::convertWavBytesToMono(raw, wav, &errorMessage);

        if (!errorMessage.isEmpty()) {
            appendLog("SSTV WAV conversion failed: " + errorMessage);
            ui->lblAppStatus->setText(uiText("ready", "Ready"));
            m_offlineAnalysisActive = false;
            setReceiverRunning(false);
            return false;
        }

        if (!samples.isEmpty()) {
            AudioBlock block;
            block.samples = samples;
            block.sampleRate = static_cast<int>(wav.sampleRate);
            block.firstSampleIndex = firstSampleIndex;

            processDspAudioBlockForWav(block);
            const AudioBlock conditionedBlock = conditionAudioForActiveMode(block);
            invokeRxDecoder(m_sstvDecoder, &SstvDecoder::processAudioBlock, conditionedBlock);

            firstSampleIndex += samples.size();
        }

        remainingBytes -= raw.size();
        ++chunkCounter;

        if ((chunkCounter % 16) == 0 || remainingBytes == 0) {
            const int percent = static_cast<int>(
                qBound<qint64>(
                    qint64{0},
                    ((wav.dataSize - remainingBytes) * qint64{100}) / qMax<qint64>(qint64{1}, wav.dataSize),
                    qint64{100}
                    )
                );

            progress.setValue(percent);
            progress.repaint();
        }
    }

    progress.setValue(100);

    if (m_faxImageWidget != nullptr) {
        m_faxImageWidget->setImage(m_rxDecoderWorker->image(m_sstvDecoder));
    }

    m_offlineAnalysisActive = false;
    setReceiverRunning(false);

    appendLog(QString("SSTV WAV analysis completed: %1 sample(s) processed.")
                  .arg(firstSampleIndex));

    return true;
}

void MainWindow::forceSstvManualRx()
{
    if (m_sstvDecoder == nullptr || m_txRunning || m_offlineAnalysisActive) {
        return;
    }

    if (ui->cmbMode != nullptr && ui->cmbMode->currentText() != SstvDecoder::modeName()) {
        requestModeChange(SstvDecoder::modeName());
    }

    if(m_chkSstvAutoVis)m_chkSstvAutoVis->setChecked(false);
    if (ui->chkSstvAutoSync != nullptr) {
        ui->chkSstvAutoSync->setChecked(false);
    }
    applySstvSettings();
    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::setAutoSyncEnabled, false);
    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::reset);
    if (m_faxImageWidget != nullptr) {
        m_faxImageWidget->setImage(m_rxDecoderWorker->image(m_sstvDecoder));
    }

    appendLog(uiText("log.forceSstvRx", "Forced SSTV manual RX: sync wait bypassed."));
    if (ui->lblAppStatus != nullptr) {
        ui->lblAppStatus->setText(uiText("status.forceSstvRx", "SSTV manual RX forced"));
    }

    if (!m_rxRunning && m_audioEngine != nullptr && !m_audioEngine->isRunning()) {
        startRx();
    }
}

void MainWindow::resetSstvImage()
{
    if (m_sstvDecoder == nullptr) {
        return;
    }

    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::reset);

    if (m_faxImageWidget != nullptr) {
        m_faxImageWidget->setImage(m_rxDecoderWorker->image(m_sstvDecoder));
    }

    appendLog("SSTV image reset.");
}

void MainWindow::saveSstvImage()
{
    if (m_sstvDecoder == nullptr) {
        return;
    }

    const QImage image = m_rxDecoderWorker->image(m_sstvDecoder);

    if (image.isNull()) {
        appendLog("Save PNG failed: no SSTV image available.");
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(
        this,
        M3I18n::text(QStringLiteral("Save SSTV image")),
        QDir::home().filePath("SSTV.png"),
        M3I18n::text(QStringLiteral("PNG image (*.png)"))
        );

    if (fileName.isEmpty()) {
        return;
    }

    if (!fileName.endsWith(".png", Qt::CaseInsensitive)) {
        fileName += ".png";
    }

    if (!image.save(fileName, "PNG")) {
        QMessageBox::warning(this,
                             M3I18n::text(QStringLiteral("Save PNG failed")),
                             M3I18n::text(QStringLiteral("Unable to save the SSTV image.")));
        return;
    }

    appendLog("SSTV image saved: " + fileName);
}

void MainWindow::forceWeatherFaxManualRx()
{
    if (m_weatherFaxDecoder == nullptr || m_txRunning || m_offlineAnalysisActive) {
        return;
    }

    if (ui->cmbMode != nullptr && ui->cmbMode->currentText() != WeatherFaxDecoder::modeName()) {
        requestModeChange(WeatherFaxDecoder::modeName());
    }

    if (ui->chkFaxAutoStartPhasing != nullptr) {
        ui->chkFaxAutoStartPhasing->setChecked(false);
    }
    applyWeatherFaxSettings();
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoStartEnabled, false);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::reset);
    if (m_faxImageWidget != nullptr) {
        m_faxImageWidget->clear();
    }

    appendLog(uiText("log.forceWefaxRx", "Forced WEFAX manual RX: APT start wait bypassed."));
    if (ui->lblAppStatus != nullptr) {
        ui->lblAppStatus->setText(uiText("status.forceWefaxRx", "WEFAX manual RX forced"));
    }

    if (!m_rxRunning && m_audioEngine != nullptr && !m_audioEngine->isRunning()) {
        startRx();
    }
}

void MainWindow::resetWeatherFaxImage()
{
    if (m_weatherFaxDecoder == nullptr) {
        return;
    }

    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::reset);

    if (m_faxImageWidget != nullptr) {
        m_faxImageWidget->setImage(m_rxDecoderWorker->image(m_weatherFaxDecoder));
    }

    appendLog("MeteoFax image reset.");
}

void MainWindow::saveWeatherFaxImage()
{
    if (m_weatherFaxDecoder == nullptr) {
        return;
    }

    const QImage image = FaxImageWidget::rotateLines(m_rxDecoderWorker->image(m_weatherFaxDecoder),
                                                     m_spinFaxLineStart != nullptr ? m_spinFaxLineStart->value() : 0);

    if (image.isNull()) {
        appendLog("Save PNG failed: no MeteoFax image available.");
        return;
    }

    const QString defaultName = makeWeatherFaxAutoSaveFileName();

    QString fileName = QFileDialog::getSaveFileName(
        this,
        M3I18n::text(QStringLiteral("Save MeteoFax image")),
        defaultName,
        M3I18n::text(QStringLiteral("PNG image (*.png)"))
        );

    if (fileName.isEmpty()) {
        return;
    }

    if (!fileName.endsWith(".png", Qt::CaseInsensitive)) {
        fileName += ".png";
    }

    if (!saveWeatherFaxImageToFile(image, fileName)) {
        QMessageBox::warning(this,
                             M3I18n::text(QStringLiteral("Save PNG failed")),
                             M3I18n::text(QStringLiteral("Unable to save the MeteoFax image.")));
    }
}



mm::CatRotatorController::Config MainWindow::catRotatorConfigFromSettings() const
{
    auto normalizeBand = [](QString band) {
        return band.trimmed().toLower().remove(QChar(' '));
    };
    auto profileMatchesBand = [&](const AppSettings::RotatorProfileSettings &profile, const QString &band) {
        const QString wanted = normalizeBand(band);
        if (wanted.isEmpty()) {
            return false;
        }
        const QStringList parts = profile.bandsCsv.split(QRegularExpression(QStringLiteral("[\\s,;]+")), Qt::SkipEmptyParts);
        for (QString part : parts) {
            part = normalizeBand(part);
            if (part == wanted) return true;
        }
        return false;
    };

    QString currentBand;
    if (ui != nullptr && ui->cmbMode != nullptr && Ft8Mode::isFamilyMode(ui->cmbMode->currentText()) && m_cmbFt8Band != nullptr) {
        currentBand = m_cmbFt8Band->currentText();
    }
    if (currentBand.trimmed().isEmpty() && m_lastRigFrequencyHz > 0.0) {
        currentBand = bandFromFrequencyHz(m_lastRigFrequencyHz);
    }
    if (currentBand.trimmed().isEmpty()) {
        currentBand = m_settings.ft8Band;
    }

    const bool currentBandKnown = !normalizeBand(currentBand).isEmpty();
    bool profileMatchedCurrentBand = false;
    int selected = -1;
    for (int i = 0; i < 3; ++i) {
        if (profileMatchesBand(m_settings.rotatorProfiles[i], currentBand)) {
            selected = i;
            profileMatchedCurrentBand = true;
            break;
        }
    }

    // Do not silently fall back to the active profile when the current band is
    // known but no rotator profile is assigned to it. Example: a 2 m rotator
    // must not move when the radio/app is on 20 m. Manual Connect remains
    // blocked too; the panel shows cfg.disabledReason as a clear warning.
    const bool rotatorAllowedForCurrentBand = !currentBandKnown || profileMatchedCurrentBand;
    if (selected < 0) {
        selected = qBound(0, m_settings.rotatorActiveProfile, 2);
    }

    const AppSettings::RotatorProfileSettings &profile = m_settings.rotatorProfiles[selected];
    mm::CatRotatorController::Config cfg;
    cfg.enabled = m_settings.rotatorEnabled && rotatorAllowedForCurrentBand;
    if (m_settings.rotatorEnabled && !rotatorAllowedForCurrentBand) {
        cfg.disabledReason = uiText("rotator_disabled_for_current_band",
                                    "Rotator: disabled for current band %1")
                                 .arg(currentBand.trimmed().isEmpty() ? QStringLiteral("--") : currentBand.trimmed());
    }
    cfg.stationIdentityOk = stationIdentityReady(nullptr);
    cfg.autoConnect = m_settings.rotatorAutoConnect;
    cfg.showWindowOnStart = false;
    cfg.profileIndex = selected;
    cfg.label = profile.label.trimmed().isEmpty() ? QStringLiteral("Rotator %1").arg(selected + 1) : profile.label.trimmed();
    cfg.bandsCsv = profile.bandsCsv;
    cfg.hamlibModel = qMax(1, profile.hamlibModel);
    cfg.path = profile.path;
    cfg.baudRate = qBound(300, profile.baudRate, 1000000);
    cfg.pollIntervalMs = qBound(250, profile.pollIntervalMs, 10000);
    cfg.useElevation = profile.useElevation;
    cfg.overlap = profile.overlap;
    cfg.azimuthGeometryPreset = profile.azimuthGeometryPreset;
    cfg.azimuthStopDeg = profile.azimuthStopDeg;
    cfg.autoReverseOnStall = profile.autoReverseOnStall;
    cfg.noMovementTimeoutMs = profile.noMovementTimeoutMs;
    cfg.noMovementThresholdDeg = profile.noMovementThresholdDeg;
    cfg.parkAzimuth = qBound(0.0, profile.parkAzimuth, 359.9);
    cfg.parkElevation = qBound(-10.0, profile.parkElevation, 180.0);
    cfg.trackSelectedQso = m_settings.rotatorTrackSelectedQso;
    cfg.trackOnlyWhenQsoActive = m_settings.rotatorTrackOnlyWhenQsoActive;
    cfg.targetToleranceDeg = qBound(0, profile.targetToleranceDeg, 45);
    cfg.azimuthMinDeg = profile.azimuthMinDeg;
    cfg.azimuthMaxDeg = profile.azimuthMaxDeg;
    cfg.elevationMinDeg = profile.elevationMinDeg;
    cfg.elevationMaxDeg = profile.elevationMaxDeg;
    cfg.azimuthMsPerDeg = profile.azimuthMsPerDeg;
    cfg.elevationMsPerDeg = profile.elevationMsPerDeg;
    cfg.startupDelayMs = profile.startupDelayMs;
    cfg.settleDelayMs = profile.settleDelayMs;
    cfg.txGuardMarginMs = profile.txGuardMarginMs;
    cfg.calibrationStampUtc = profile.calibrationStampUtc;

    if (m_settings.textMyCoordinatesEnabled &&
        std::isfinite(m_settings.textMyLatitudeDeg) &&
        std::isfinite(m_settings.textMyLongitudeDeg) &&
        m_settings.textMyLatitudeDeg >= -90.0 && m_settings.textMyLatitudeDeg <= 90.0 &&
        m_settings.textMyLongitudeDeg >= -180.0 && m_settings.textMyLongitudeDeg <= 180.0) {
        cfg.homeCoordinatesValid = true;
        cfg.homeLongitudeDeg = m_settings.textMyLongitudeDeg;
        cfg.homeLatitudeDeg = m_settings.textMyLatitudeDeg;
        cfg.homeAltitudeM = 0.0;
    } else {
        QPointF homeLonLat;
        if (QsoMapWidget::maidenheadToLonLat(stationLocator(), &homeLonLat)) {
            cfg.homeCoordinatesValid = true;
            cfg.homeLongitudeDeg = homeLonLat.x();
            cfg.homeLatitudeDeg = homeLonLat.y();
            cfg.homeAltitudeM = 0.0;
        }
    }
    return cfg;
}
void MainWindow::setupCatRotatorModule()
{
    if (m_catRotatorController == nullptr) {
        m_catRotatorController = new mm::CatRotatorController(this);
        connect(m_catRotatorController, &mm::CatRotatorController::statusChanged, this, [this](const QString &text) {
            if (!text.trimmed().isEmpty()) {
                appendLog(QStringLiteral("CatRotator: ") + text.trimmed());
            }
        });
        connect(m_catRotatorController, &mm::CatRotatorController::connectionChanged,
                this, [this](bool connected) {
        });
        connect(m_catRotatorController, &mm::CatRotatorController::positionChanged,
                this, [this](double azimuthDeg, double elevationDeg) {
            handleRadioTelescopeRotatorPosition(azimuthDeg, elevationDeg);
        });
        connect(m_catRotatorController, &mm::CatRotatorController::targetChanged,
                this, [this](double azimuthDeg, double elevationDeg, const QString &reason) {
        });
        connect(m_catRotatorController, &mm::CatRotatorController::motionChanged,
                this, [this](bool moving) {
        });
        connect(m_catRotatorController, &mm::CatRotatorController::calibrationProgress,
                this, [this](int percent, const QString &message) {
            if (!message.trimmed().isEmpty()) {
                appendLog(QStringLiteral("CatRotator calibration %1%: %2").arg(percent).arg(message.trimmed()));
            }
        });
        connect(m_catRotatorController, &mm::CatRotatorController::calibrationFinished,
                this, [this](const mm::CatRotatorController::Config &cfg, const QString &message) {
            if (m_appSettingsDialogActive) {
                // The dialog-specific connection stages the calibration values
                // inside AppSettingsDialog. Persist them only if the user later
                // presses OK; Cancel must discard them.
                appendLog(QStringLiteral("CatRotator calibration result staged in Settings; waiting for OK before saving."));
                return;
            }
            const int profile = qBound(0, cfg.profileIndex, 2);
            AppSettings::RotatorProfileSettings &rp = m_settings.rotatorProfiles[profile];
            rp.azimuthMsPerDeg = cfg.azimuthMsPerDeg;
            rp.elevationMsPerDeg = cfg.elevationMsPerDeg;
            rp.startupDelayMs = cfg.startupDelayMs;
            rp.settleDelayMs = cfg.settleDelayMs;
            rp.txGuardMarginMs = cfg.txGuardMarginMs;
            rp.calibrationStampUtc = cfg.calibrationStampUtc;
            savePersistentSettings();
            if (m_catRotatorSidePanel != nullptr) m_catRotatorSidePanel->applyConfig(cfg);
            if (!message.trimmed().isEmpty()) appendLog(QStringLiteral("CatRotator: ") + message.trimmed());
        });
    }
    applyCatRotatorSettings();
}

void MainWindow::setupCatRotatorSideTab()
{
    if (ui == nullptr || ui->sideTabWidget == nullptr || m_tabCatRotator != nullptr) {
        return;
    }
    if (m_catRotatorController == nullptr) {
        setupCatRotatorModule();
    }

    m_tabCatRotator = new QWidget(ui->sideTabWidget);
    QVBoxLayout *layout = new QVBoxLayout(m_tabCatRotator);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    m_catRotatorSidePanel = new mm::CatRotatorPanel(m_catRotatorController, m_tabCatRotator);
    m_catRotatorSidePanel->applyConfig(catRotatorConfigFromSettings());
    connect(m_catRotatorSidePanel, &mm::CatRotatorPanel::requestDirectTarget,
            this, &MainWindow::pointCatRotatorToDirectTarget);
    auto *scroll = new QScrollArea(m_tabCatRotator);
    scroll->setWidgetResizable(true);
    scroll->setWidget(m_catRotatorSidePanel);
    scroll->setFrameShape(QFrame::NoFrame);
    layout->addWidget(scroll, 2);

    ui->sideTabWidget->insertTab(ui->sideTabWidget->count(), m_tabCatRotator, uiText("tab_rotator", "Rotator"));
    if (ui->sideTabWidget->tabBar() != nullptr) {
        const int idx = ui->sideTabWidget->indexOf(m_tabCatRotator);
        if (idx >= 0) {
            // Only with rotator control on (Settings → Rotator).
            ui->sideTabWidget->tabBar()->setTabVisible(idx, m_settings.rotatorEnabled);
        }
    }
}


void MainWindow::applyCatRotatorSettings()
{
    if (m_catRotatorController == nullptr) {
        return;
    }
    const mm::CatRotatorController::Config cfg = catRotatorConfigFromSettings();
    m_catRotatorController->configure(cfg);
    m_catRotatorController->setTrackingQsoTarget(cfg.trackSelectedQso);
    if (m_catRotatorSidePanel != nullptr) {
        m_catRotatorSidePanel->applyConfig(cfg);
    }
    if (ui != nullptr && ui->sideTabWidget != nullptr && m_tabCatRotator != nullptr && ui->sideTabWidget->tabBar() != nullptr) {
        const int idx = ui->sideTabWidget->indexOf(m_tabCatRotator);
        if (idx >= 0) ui->sideTabWidget->tabBar()->setTabVisible(idx, true);
    }
    updateCatRotatorQsoTarget(QStringLiteral("settings applied"));
}


void MainWindow::pointCatRotatorToDirectTarget(const QString &query)
{
    if (m_catRotatorController == nullptr) {
        setupCatRotatorModule();
    }
    if (m_catRotatorController == nullptr) {
        return;
    }

    QString identityReason;
    if (!stationIdentityReady(&identityReason)) {
        appendLog(uiText("rotator_identity_required_log",
                         "Rotator command blocked: set a valid My Call and My Locator in Settings -> User/QTH first."));
        QMessageBox::warning(this,
                             uiText("station_identity_required", "Station identity required"),
                             uiText("rotator_identity_required_text",
                                    "Set a valid My Call and My Locator in Settings -> User/QTH before moving the rotator.") + QStringLiteral("\n\n") + identityReason);
        return;
    }

    const QString homeGrid = stationLocator();
    QPointF homeLonLat;
    QsoMapWidget::maidenheadToLonLat(homeGrid, &homeLonLat);

    QString q = query.trimmed();
    if (q.isEmpty()) {
        return;
    }

    QPointF targetLonLat;
    QString label = q;
    QString targetGrid;
    bool ok = false;

    if (QsoMapWidget::maidenheadToLonLat(q, &targetLonLat)) {
        ok = true;
        targetGrid = q.trimmed().toUpper();
        label = targetGrid;
    } else {
        const CtyCountryFile::LookupResult cty = CtyCountryFile::instance().lookupEntityNameOrPrefix(q);
        if (cty.valid) {
            targetLonLat = QPointF(cty.entity.longitude, cty.entity.latitude);
            targetGrid = cty.entity.referenceGrid.left(6).toUpper();
            label = QStringLiteral("%1 (%2)").arg(cty.entity.name, cty.entity.primaryPrefix);
            ok = true;
        }
    }

    if (!ok) {
        QMessageBox::warning(this,
                             uiText("rotator_target_not_found", "Target not found"),
                             uiText("rotator_target_not_found_text",
                                    "Enter a Maidenhead locator, a DXCC/country name, or a callsign/prefix known in cty.csv."));
        return;
    }

    const double bearing = QsoMapWidget::bearingDeg(homeLonLat, targetLonLat);
    const double distance = QsoMapWidget::distanceKm(homeLonLat, targetLonLat);

    mm::CatRotatorController::QsoTarget target;
    target.callsign = label.toUpper();
    target.grid = targetGrid;
    target.reason = uiText("rotator_manual_locator_country", "manual locator/country target");
    target.bearingDeg = bearing;
    target.distanceKm = distance;
    target.qsoActive = false;
    target.updatedUtc = QDateTime::currentDateTimeUtc();
    m_catRotatorController->setTrackingMode(mm::CatRotatorController::TrackingMode::Manual);
    m_catRotatorController->setQsoTarget(target);
    m_catRotatorController->setAzEl(bearing, 0.0, uiText("rotator_manual_locator_country", "manual locator/country target"));

    appendLog(QStringLiteral("CatRotator direct target: %1 -> %2° (%3 km)")
              .arg(label, QString::number(bearing, 'f', 1), QString::number(distance, 'f', 0)));
}

void MainWindow::updateCatRotatorQsoTarget(const QString &reason)
{
    if (m_catRotatorController == nullptr) {
        return;
    }
    mm::CatRotatorController::QsoTarget target;
    target.callsign = m_ftSession.dxCall.trimmed().toUpper();
    target.grid = m_ftSession.dxGrid.trimmed().left(6).toUpper();
    if (target.grid.isEmpty() && !target.callsign.isEmpty()) {
        target.grid = m_ftSession.knownGridFor(target.callsign).trimmed().left(6).toUpper();
    }
    target.rxFrequencyHz = m_ftSession.audioFreqHz > 0 ? m_ftSession.audioFreqHz :
        ((m_spinFt8RxFreq != nullptr) ? m_spinFt8RxFreq->value() : m_settings.ft8RxFrequencyHz);
    target.qsoActive = m_ftSession.qsoActive;
    target.reason = reason;
    target.updatedUtc = QDateTime::currentDateTimeUtc();

    QPointF homeLonLat;
    QPointF dxLonLat;
    const QString homeGrid = stationLocator();
    QString bearingGrid = target.grid.left(target.grid.size() >= 6 ? 6 : 4);
    if (!target.callsign.isEmpty() && (bearingGrid.isEmpty() || !QsoMapWidget::maidenheadToLonLat(bearingGrid, &dxLonLat))) {
        const CtyCountryFile::LookupResult cty = CtyCountryFile::instance().lookupCallsign(target.callsign);
        if (cty.valid && QsoMapWidget::maidenheadToLonLat(cty.entity.referenceGrid.left(4), &dxLonLat)) {
            bearingGrid = cty.entity.referenceGrid.left(4).toUpper();
            if (target.grid.isEmpty()) {
                target.grid = bearingGrid;
            }
        }
    }
    if (!homeGrid.trimmed().isEmpty() && !bearingGrid.trimmed().isEmpty() &&
        QsoMapWidget::maidenheadToLonLat(homeGrid, &homeLonLat) &&
        QsoMapWidget::maidenheadToLonLat(bearingGrid, &dxLonLat)) {
        target.bearingDeg = QsoMapWidget::bearingDeg(homeLonLat, dxLonLat);
        target.distanceKm = QsoMapWidget::distanceKm(homeLonLat, dxLonLat);
    }

    QString peakKey;
    if (target.bearingDeg >= 0.0) {
        const QString bandKey = bandFromFrequencyHz(m_lastRigFrequencyHz).trimmed().toUpper();
        peakKey = QStringLiteral("%1|%2|%3")
                                    .arg(target.callsign, target.grid.trimmed().toUpper(), bandKey);
        m_qsoPeakTheoreticalAzDeg = target.bearingDeg;
        m_qsoPeakTheoreticalElDeg = 0.0;
        if (m_qsoPeakCorrectionValid && m_qsoPeakCorrectionKey == peakKey) {
            target.bearingDeg += m_qsoPeakCorrectionAzDeg;
            target.elevationDeg = m_qsoPeakCorrectionElDeg;
        }
        if (m_qsoPeakTargetKey != peakKey) {
            resetQsoSignalPeakTracking(QStringLiteral("FT QSO peak target changed"), false);
            m_qsoPeakTargetKey = peakKey;
        }
    }

    if (target.callsign.isEmpty()) {
        resetQsoSignalPeakTracking(QStringLiteral("FT QSO target cleared"), false);
        m_catRotatorController->clearQsoTarget();
        if (m_catRotatorSidePanel != nullptr) {
            m_catRotatorSidePanel->updateQsoTarget(mm::CatRotatorController::QsoTarget());
        }
    } else {
        if (m_qsoPeakSearchActive && target.qsoActive && !peakKey.isEmpty() && peakKey == m_qsoPeakTargetKey) {
            // The peak-search session owns physical movement until its current
            // probe cycle finishes. Keep FT call/grid/activity fresh without
            // snapping the antenna back to the geometric bearing every decode.
            m_catRotatorController->updateQsoTargetMetadata(target);
        } else {
            if (m_qsoPeakSearchActive && !target.qsoActive) {
                resetQsoSignalPeakTracking(QStringLiteral("FT QSO no longer active"), false);
            }
            m_catRotatorController->setQsoTarget(target);
        }
        if (m_catRotatorSidePanel != nullptr) {
            m_catRotatorSidePanel->updateQsoTarget(target);
        }
    }
}


void MainWindow::updateCatRotatorTextQsoTarget(const QString &reason)
{
    if (m_catRotatorController == nullptr || ui == nullptr || ui->cmbMode == nullptr) return;
    if (Ft8Mode::isFamilyMode(ui->cmbMode->currentText())) return;

    QsoFormWidgets *form = activeQsoForm();
    if (form == nullptr || form->callsign == nullptr || form->grid == nullptr) return;

    const QString call = AdifLogbook::normalizeCallsign(form->callsign->text());
    const QString grid = form->grid->text().trimmed().left(6).toUpper();
    QPointF homeLonLat;
    QPointF dxLonLat;
    if (call.isEmpty() || grid.size() < 4 ||
        !QsoMapWidget::maidenheadToLonLat(stationLocator(), &homeLonLat) ||
        !QsoMapWidget::maidenheadToLonLat(grid, &dxLonLat)) {
        const auto existing = m_catRotatorController->qsoTarget();
        if (existing.reason.startsWith(QStringLiteral("text-mode"))) {
            resetQsoSignalPeakTracking(QStringLiteral("text-mode QSO target cleared"), false);
            m_catRotatorController->clearQsoTarget();
            if (m_catRotatorSidePanel != nullptr) {
                m_catRotatorSidePanel->updateQsoTarget(mm::CatRotatorController::QsoTarget());
            }
        }
        return;
    }

    mm::CatRotatorController::QsoTarget target;
    target.callsign = call;
    target.grid = grid;
    target.reason = QStringLiteral("text-mode QSO target: %1").arg(reason);
    target.rxFrequencyHz = qsoSignalPeakAudioCenterHz();
    target.qsoActive = true;
    target.updatedUtc = QDateTime::currentDateTimeUtc();
    target.bearingDeg = QsoMapWidget::bearingDeg(homeLonLat, dxLonLat);
    target.distanceKm = QsoMapWidget::distanceKm(homeLonLat, dxLonLat);

    QString band = form->band != nullptr ? form->band->text().trimmed() : QString();
    if (band.isEmpty() && m_lastRigFrequencyHz > 0.0) band = bandFromFrequencyHz(m_lastRigFrequencyHz);
    const QString peakKey = QStringLiteral("%1|%2|%3")
                                .arg(call, grid, band.trimmed().toUpper());
    m_qsoPeakTheoreticalAzDeg = target.bearingDeg;
    m_qsoPeakTheoreticalElDeg = 0.0;
    if (m_qsoPeakCorrectionValid && m_qsoPeakCorrectionKey == peakKey) {
        target.bearingDeg += m_qsoPeakCorrectionAzDeg;
        target.elevationDeg = m_qsoPeakCorrectionElDeg;
    }
    if (m_qsoPeakTargetKey != peakKey) {
        resetQsoSignalPeakTracking(QStringLiteral("text-mode QSO peak target changed"), false);
        m_qsoPeakTargetKey = peakKey;
    }

    // Do not force the operator out of Manual/Moon tracking merely because a
    // QSO form was edited.  While a peak scan owns the mechanics, update only
    // metadata so repeated decoder/form refreshes cannot cancel a probe.
    if (m_qsoPeakSearchActive && peakKey == m_qsoPeakTargetKey) {
        m_catRotatorController->updateQsoTargetMetadata(target);
    } else {
        m_catRotatorController->setQsoTarget(target);
    }
    if (m_catRotatorSidePanel != nullptr) m_catRotatorSidePanel->updateQsoTarget(target);
}

int MainWindow::qsoSignalPeakAudioCenterHz() const
{
    if (ui == nullptr || ui->cmbMode == nullptr) return 0;
    const QString mode = ui->cmbMode->currentText();
    if (mode == CwDecoder::modeName()) return m_spinCwToneHz != nullptr ? m_spinCwToneHz->value() : 700;
    if (mode == RttyDecoder::modeName()) {
        const int mark = m_spinRttyMarkHz != nullptr ? m_spinRttyMarkHz->value() : 2125;
        const int shift = m_spinRttyShiftHz != nullptr ? m_spinRttyShiftHz->value() : 170;
        return mark + shift / 2;
    }
    if (mode == Bpsk31Decoder::modeName()) return m_spinBpsk31ToneHz != nullptr ? m_spinBpsk31ToneHz->value() : 1000;
    if (mode == MfskDecoder::modeName()) return m_spinMfskCenterHz != nullptr ? m_spinMfskCenterHz->value() : 1000;
    if (mode == HellschreiberDecoder::modeName()) return m_spinHellToneHz != nullptr ? m_spinHellToneHz->value() : 1000;
    if (Msk144Mode::isMode(mode)) return m_spinMsk144RxFreq != nullptr ? m_spinMsk144RxFreq->value() : 1500;
    if (Q65Mode::isFamilyMode(mode)) return m_spinQ65RxFreq != nullptr ? m_spinQ65RxFreq->value() : 1500;
    if (Js8Mode::isMode(mode)) return m_spinJs8RxFreq != nullptr ? m_spinJs8RxFreq->value() : 1500;
    if (Ft8Mode::isFamilyMode(mode)) {
        if (m_ftSession.audioFreqHz > 0) return m_ftSession.audioFreqHz;
        return m_spinFt8RxFreq != nullptr ? m_spinFt8RxFreq->value() : m_settings.ft8RxFrequencyHz;
    }
    return 0;
}

bool MainWindow::qsoSignalPeakMetricBand(int *lowHzOut, int *highHzOut) const
{
    if (lowHzOut != nullptr) *lowHzOut = 0;
    if (highHzOut != nullptr) *highHzOut = 0;
    if (ui == nullptr || ui->cmbMode == nullptr) return false;

    const QString mode = ui->cmbMode->currentText();
    const int centerHz = qsoSignalPeakAudioCenterHz();
    if (centerHz <= 0) return false;

    int lowHz = centerHz - 60;
    int highHz = centerHz + 60;
    if (mode == RttyDecoder::modeName()) {
        const int mark = m_spinRttyMarkHz != nullptr ? m_spinRttyMarkHz->value() : 2125;
        const int shift = m_spinRttyShiftHz != nullptr ? m_spinRttyShiftHz->value() : 170;
        lowHz = qMin(mark, mark + shift) - 55;
        highHz = qMax(mark, mark + shift) + 55;
    } else if (mode == CwDecoder::modeName()) {
        const int bw = m_cwDecoder != nullptr ? qRound(m_rxDecoderWorker->cwSnapshot().bandwidth[0]) : 120;
        const int half = qBound(25, bw / 2, 100);
        lowHz = centerHz - half;
        highHz = centerHz + half;
    } else if (Ft8Mode::isFamilyMode(mode)) {
        const QString adif = Ft8Mode::profileForMode(mode).adifMode.toUpper();
        const int half = adif == QStringLiteral("FT4") ? 140 : 90;
        lowHz = centerHz - half;
        highHz = centerHz + half;
    } else if (Q65Mode::isFamilyMode(mode)) {
        const int half = qBound(100, m_spinQ65DfTolerance != nullptr ? m_spinQ65DfTolerance->value() : 400, 800);
        lowHz = centerHz - half;
        highHz = centerHz + half;
    } else if (Msk144Mode::isMode(mode)) {
        lowHz = centerHz - 1000;
        highHz = centerHz + 1000;
    } else if (mode == Bpsk31Decoder::modeName()) {
        lowHz = centerHz - 45;
        highHz = centerHz + 45;
    } else if (mode == MfskDecoder::modeName()) {
        lowHz = centerHz - 300;
        highHz = centerHz + 300;
    }

    lowHz = qMax(20, lowHz);
    highHz = qMax(lowHz + 10, highHz);
    if (lowHzOut != nullptr) *lowHzOut = lowHz;
    if (highHzOut != nullptr) *highHzOut = highHz;
    return true;
}

void MainWindow::configureQsoSignalPeakMetric(bool enabled)
{
    if (m_dspEngine == nullptr) return;

    int lowHz = 0;
    int highHz = 0;
    if (enabled && !qsoSignalPeakMetricBand(&lowHz, &highHz)) enabled = false;

    if (m_qsoPeakMetricWorkerEnabled == enabled &&
        (!enabled || (m_qsoPeakMetricWorkerLowHz == lowHz && m_qsoPeakMetricWorkerHighHz == highHz))) {
        return;
    }

    m_qsoPeakMetricWorkerEnabled = enabled;
    m_qsoPeakMetricWorkerLowHz = enabled ? lowHz : 0;
    m_qsoPeakMetricWorkerHighHz = enabled ? highHz : 0;
    m_qsoPeakLatestMetricValid = false;
    m_qsoPeakLatestMetricMs = 0;
    m_qsoPeakLastMetricConsumedMs = 0;
    QMetaObject::invokeMethod(m_dspEngine,
                              "configureSignalPeakMetric",
                              Qt::QueuedConnection,
                              Q_ARG(bool, enabled),
                              Q_ARG(int, m_qsoPeakMetricWorkerLowHz),
                              Q_ARG(int, m_qsoPeakMetricWorkerHighHz));
}

void MainWindow::resetQsoSignalPeakTracking(const QString &reason, bool clearCorrection)
{
    if (m_qsoPeakSearchActive && !reason.trimmed().isEmpty()) {
        appendLog(QStringLiteral("QSO signal peak search reset: %1").arg(reason));
    }
    m_qsoPeakSearchSession = mm::RotatorPeakSearch::Session();
    m_qsoPeakSearchActive = false;
    m_qsoPeakProbeSettled = false;
    m_qsoPeakSettleUntilMs = 0;
    m_qsoPeakDwellUntilMs = 0;
    m_qsoPeakProbeCommandMs = 0;
    m_qsoPeakDwellMetricsDb.clear();
    m_qsoPeakLastMetricConsumedMs = 0;
    configureQsoSignalPeakMetric(false);
    if (clearCorrection) {
        m_qsoPeakCorrectionValid = false;
        m_qsoPeakCorrectionKey.clear();
        m_qsoPeakCorrectionAzDeg = 0.0;
        m_qsoPeakCorrectionElDeg = 0.0;
    }
}

void MainWindow::pauseQsoSignalPeakForTransmit()
{
    if (!m_qsoPeakSearchActive || m_catRotatorController == nullptr) return;

    // A mechanical peak probe must never continue once local TX is about to
    // start. Stop the current movement before PTT, discard only optimiser
    // state, and return to the logical QSO target after PTT is confirmed off.
    m_catRotatorController->stop();
    m_qsoPeakLastCompletedMs = QDateTime::currentMSecsSinceEpoch();
    resetQsoSignalPeakTracking(QStringLiteral("local TX started"), false);
    m_qsoPeakReturnAfterTx = true;
}

void MainWindow::resumeQsoSignalPeakAfterTransmit()
{
    if (!m_qsoPeakReturnAfterTx) return;
    m_qsoPeakReturnAfterTx = false;
    if (m_catRotatorController == nullptr || !m_catRotatorController->isConnected() ||
        m_catRotatorController->trackingMode() != mm::CatRotatorController::TrackingMode::Qso ||
        !m_catRotatorController->isTrackingQsoTarget()) {
        return;
    }
    m_catRotatorController->trackQsoTargetNow(QStringLiteral("QSO signal peak resume after local TX"));
}

void MainWindow::updateQsoSignalPeakTracking()
{
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    constexpr qint64 kControlTickMs = 50;
    if (m_qsoPeakLastControlTickMs > 0 && nowMs - m_qsoPeakLastControlTickMs < kControlTickMs) return;
    m_qsoPeakLastControlTickMs = nowMs;

    if (m_catRotatorController == nullptr || !m_catRotatorController->isConnected() ||
        !m_catRotatorController->config().trackSelectedQso ||
        m_catRotatorController->trackingMode() != mm::CatRotatorController::TrackingMode::Qso ||
        !m_catRotatorController->isTrackingQsoTarget() || m_txRunning || !m_rxRunning || m_offlineAnalysisActive) {
        configureQsoSignalPeakMetric(false);
        return;
    }

    const mm::CatRotatorController::QsoTarget target = m_catRotatorController->qsoTarget();
    if (target.callsign.trimmed().isEmpty() || target.bearingDeg < 0.0 ||
        (m_catRotatorController->config().trackOnlyWhenQsoActive && !target.qsoActive)) {
        configureQsoSignalPeakMetric(false);
        return;
    }

    const int profileIndex = qBound(0, m_catRotatorController->config().profileIndex, 2);
    const AppSettings::RotatorProfileSettings &profile = m_settings.rotatorProfiles[profileIndex];
    QString band = bandFromFrequencyHz(m_lastRigFrequencyHz);
    if (band.trimmed().isEmpty()) {
        if (QsoFormWidgets *form = activeQsoForm(); form != nullptr && form->band != nullptr) band = form->band->text().trimmed();
    }
    auto normBand = [](QString b) { return b.trimmed().toLower().remove(QChar(' ')); };
    const QString wantedBand = normBand(band);
    const AppSettings::RotatorBandSettings *bandRow = nullptr;
    for (const auto &row : profile.bandSettings) {
        if (normBand(row.band) == wantedBand) {
            bandRow = &row;
            break;
        }
    }
    if (bandRow == nullptr || !bandRow->enabled || !bandRow->autoPeakEnabled || bandRow->azimuthSearchSpanDeg <= 0.0) {
        configureQsoSignalPeakMetric(false);
        return;
    }

    const QString key = QStringLiteral("%1|%2|%3")
                            .arg(target.callsign.trimmed().toUpper(), target.grid.trimmed().toUpper(), band.trimmed().toUpper());
    if (m_qsoPeakTargetKey != key) {
        resetQsoSignalPeakTracking(QStringLiteral("QSO target/band changed"), false);
        m_qsoPeakTargetKey = key;
        // target.bearingDeg may include an old correction only when the keys
        // match, so a genuinely new key starts from its geometric bearing.
        m_qsoPeakTheoreticalAzDeg = target.bearingDeg;
        m_qsoPeakTheoreticalElDeg = target.elevationDeg;
    }

    constexpr qint64 kMinimumCycleIntervalMs = 90000; // no continuous conical motion
    const double beam = qBound(1.0, profile.antennaBeamWidthDeg, 120.0);
    const double safeAzSpan = qMin(qAbs(bandRow->azimuthSearchSpanDeg), qMax(0.5, beam * 0.25));
    const bool useElevation = profile.useElevation && bandRow->elevationSearchSpanDeg > 0.0;
    const double safeElSpan = useElevation
                                  ? qMin(qAbs(bandRow->elevationSearchSpanDeg), qMax(0.5, beam * 0.25))
                                  : 0.0;
    if (safeAzSpan < 0.10) {
        configureQsoSignalPeakMetric(false);
        return;
    }

    if (!m_qsoPeakSearchActive) {
        configureQsoSignalPeakMetric(false);
        if (m_qsoPeakLastCompletedMs > 0 && nowMs - m_qsoPeakLastCompletedMs < kMinimumCycleIntervalMs) return;
        if (m_catRotatorController->isMoving()) return;

        mm::RotatorPeakSearch::SearchLimits limits;
        limits.centerAzimuthDeg = target.bearingDeg;
        limits.centerElevationDeg = useElevation ? target.elevationDeg : 0.0;
        limits.azimuthSpanDeg = safeAzSpan;
        limits.elevationSpanDeg = safeElSpan;
        limits.axisMode = useElevation ? mm::RotatorPeakSearch::AxisMode::AzimuthElevation
                                       : mm::RotatorPeakSearch::AxisMode::AzimuthOnly;
        // Do not ask a mechanical rotator for unrealistic sub-resolution moves.
        limits.toleranceDeg = qBound(0.25, beam * 0.03, 1.0);
        const QString algorithm = mm::RotatorPeakSearch::normalizeAlgorithmId(profile.peakSearchAlgorithm, limits.axisMode);
        mm::RotatorPeakSearch::reset(&m_qsoPeakSearchSession, algorithm, limits);
        const auto rec = mm::RotatorPeakSearch::advance(&m_qsoPeakSearchSession, nullptr);
        if (!rec.valid || rec.finished) return;

        m_qsoPeakSearchActive = true;
        m_qsoPeakProbeSettled = false;
        m_qsoPeakSettleUntilMs = 0;
        m_qsoPeakDwellUntilMs = 0;
        m_qsoPeakDwellMetricsDb.clear();
        m_qsoPeakProbeCommandMs = nowMs;
        configureQsoSignalPeakMetric(true);
        m_catRotatorController->setAzEl(rec.nextAzimuthDeg, rec.nextElevationDeg,
                                        QStringLiteral("QSO signal peak probe"));
        appendLog(QStringLiteral("QSO signal peak %1: start %2 around %3, local span ±%4°%5.")
                      .arg(target.callsign,
                           algorithm,
                           band,
                           QString::number(safeAzSpan, 'f', 1),
                           useElevation ? QStringLiteral(" / ±%1° El").arg(QString::number(safeElSpan, 'f', 1)) : QString()));
        return;
    }

    configureQsoSignalPeakMetric(true);
    const auto pending = mm::RotatorPeakSearch::advance(&m_qsoPeakSearchSession, nullptr);
    if (!pending.valid) {
        resetQsoSignalPeakTracking(QStringLiteral("optimiser state rejected pending point"), false);
        return;
    }
    if (pending.finished) {
        resetQsoSignalPeakTracking(QStringLiteral("optimiser already complete"), false);
        return;
    }

    double azDelta = qAbs(m_catRotatorController->currentAzimuth() - pending.nextAzimuthDeg);
    azDelta = qMin(azDelta, 360.0 - azDelta);
    const double elDelta = qAbs(m_catRotatorController->currentElevation() - pending.nextElevationDeg);
    const double arrivalTolerance = qBound(0.40, m_qsoPeakSearchSession.limits.toleranceDeg * 1.5, 1.25);
    if (azDelta > arrivalTolerance || (useElevation && elDelta > arrivalTolerance)) {
        const int estimatedMs = m_catRotatorController->estimatePointingTimeMs(pending.nextAzimuthDeg, pending.nextElevationDeg);
        const qint64 timeoutMs = qMax<qint64>(qint64{5000}, static_cast<qint64>(estimatedMs) + qint64{5000});
        if (m_qsoPeakProbeCommandMs > 0 && nowMs - m_qsoPeakProbeCommandMs > timeoutMs) {
            appendLog(QStringLiteral("QSO signal peak %1: rotator did not reach probe within %2 ms; aborting search and returning to QSO target.")
                          .arg(target.callsign, QString::number(timeoutMs)));
            m_qsoPeakLastCompletedMs = nowMs;
            resetQsoSignalPeakTracking(QString(), false);
            m_catRotatorController->trackQsoTargetNow(QStringLiteral("QSO signal peak probe timeout"));
        }
        return;
    }
    if (m_catRotatorController->isMoving()) return;

    if (!m_qsoPeakProbeSettled) {
        m_qsoPeakProbeSettled = true;
        m_qsoPeakSettleUntilMs = nowMs + qMax(500, profile.settleDelayMs);
        m_qsoPeakDwellUntilMs = m_qsoPeakSettleUntilMs + 900;
        m_qsoPeakDwellMetricsDb.clear();
        return;
    }
    if (nowMs < m_qsoPeakSettleUntilMs) return;

    // Metric samples arrive from DspEngine's worker thread and reuse its
    // existing waterfall FFT. Consume at most ~5 Hz so QSO peak tracking can
    // never become a high-rate UI or decoder-side workload.
    constexpr qint64 kMetricConsumeIntervalMs = 180;
    const bool freshMetric = m_qsoPeakLatestMetricValid &&
                             std::isfinite(m_qsoPeakLatestMetricDb) &&
                             m_qsoPeakLatestMetricMs >= m_qsoPeakSettleUntilMs &&
                             nowMs - m_qsoPeakLatestMetricMs <= 750 &&
                             (m_qsoPeakLastMetricConsumedMs == 0 ||
                              m_qsoPeakLatestMetricMs - m_qsoPeakLastMetricConsumedMs >= kMetricConsumeIntervalMs);
    if (freshMetric) {
        m_qsoPeakDwellMetricsDb.append(m_qsoPeakLatestMetricDb);
        m_qsoPeakLastMetricConsumedMs = m_qsoPeakLatestMetricMs;
    }
    if (nowMs < m_qsoPeakDwellUntilMs) return;

    if (m_qsoPeakDwellMetricsDb.size() < 3) {
        // Weak/keyed signals may leave a short silence, but a mechanical probe
        // has a hard lifetime: never park the rotator indefinitely waiting for
        // a CW key-down or intermittent digital burst.
        const int estimatedMs = m_catRotatorController->estimatePointingTimeMs(
            pending.nextAzimuthDeg, pending.nextElevationDeg);
        const qint64 hardProbeLifetimeMs = qMax<qint64>(
            qint64{8000}, static_cast<qint64>(estimatedMs) + qint64{8000});
        if (m_qsoPeakProbeCommandMs > 0 &&
            nowMs - m_qsoPeakProbeCommandMs >= hardProbeLifetimeMs) {
            appendLog(QStringLiteral("QSO signal peak %1: insufficient valid signal samples at probe; aborting this cycle and returning to the QSO target.")
                          .arg(target.callsign));
            m_qsoPeakLastCompletedMs = nowMs;
            resetQsoSignalPeakTracking(QString(), false);
            m_catRotatorController->trackQsoTargetNow(QStringLiteral("QSO signal peak insufficient samples"));
            return;
        }
        m_qsoPeakDwellUntilMs = nowMs + 500;
        return;
    }

    std::sort(m_qsoPeakDwellMetricsDb.begin(), m_qsoPeakDwellMetricsDb.end());
    const int p75Index = qBound(0, (m_qsoPeakDwellMetricsDb.size() * 3) / 4, m_qsoPeakDwellMetricsDb.size() - 1);
    const double dwellMetricDb = m_qsoPeakDwellMetricsDb.at(p75Index);
    if (m_qsoPeakSearchSession.evaluations == 0 && dwellMetricDb < 1.5) {
        appendLog(QStringLiteral("QSO signal peak %1: centre metric %2 dB is too weak for safe mechanical search; holding current QSO bearing.")
                      .arg(target.callsign, QString::number(dwellMetricDb, 'f', 1)));
        m_qsoPeakLastCompletedMs = nowMs;
        resetQsoSignalPeakTracking(QString(), false);
        m_catRotatorController->trackQsoTargetNow(QStringLiteral("QSO signal peak weak-signal hold"));
        return;
    }

    mm::RotatorPeakSearch::Sample sample;
    sample.azimuthDeg = pending.nextAzimuthDeg;
    sample.elevationDeg = pending.nextElevationDeg;
    sample.metricDb = dwellMetricDb;
    auto rec = mm::RotatorPeakSearch::advance(&m_qsoPeakSearchSession, &sample);

    constexpr int kMaxAzEvaluations = 5;
    constexpr int kMaxAltAzEvaluations = 7;
    const int maxEvaluations = useElevation ? kMaxAltAzEvaluations : kMaxAzEvaluations;
    if (!rec.valid || rec.finished || rec.evaluations >= maxEvaluations) {
        if (rec.valid && rec.bestMetricDb > -900.0) {
            auto signedDelta = [](double a, double b) {
                double d = a - b;
                while (d > 180.0) d -= 360.0;
                while (d < -180.0) d += 360.0;
                return d;
            };
            m_qsoPeakCorrectionAzDeg = signedDelta(rec.bestAzimuthDeg, m_qsoPeakTheoreticalAzDeg);
            m_qsoPeakCorrectionElDeg = useElevation ? rec.bestElevationDeg - m_qsoPeakTheoreticalElDeg : 0.0;
            m_qsoPeakCorrectionKey = key;
            m_qsoPeakCorrectionValid = true;

            auto held = target;
            held.bearingDeg = rec.bestAzimuthDeg;
            held.elevationDeg = useElevation ? rec.bestElevationDeg : 0.0;
            held.reason = QStringLiteral("QSO signal peak best hold");
            held.updatedUtc = QDateTime::currentDateTimeUtc();
            m_catRotatorController->setQsoTarget(held);
            if (m_catRotatorSidePanel != nullptr) m_catRotatorSidePanel->updateQsoTarget(held);
            appendLog(QStringLiteral("QSO signal peak %1 complete: best az %2°, el %3°, metric %4 dB, correction %5°/%6°, %7 evaluation(s).")
                          .arg(target.callsign,
                               QString::number(rec.bestAzimuthDeg, 'f', 1),
                               QString::number(useElevation ? rec.bestElevationDeg : 0.0, 'f', 1),
                               QString::number(rec.bestMetricDb, 'f', 1),
                               QString::number(m_qsoPeakCorrectionAzDeg, 'f', 1),
                               QString::number(m_qsoPeakCorrectionElDeg, 'f', 1),
                               QString::number(rec.evaluations)));
        }
        m_qsoPeakLastCompletedMs = nowMs;
        resetQsoSignalPeakTracking(QString(), false);
        return;
    }

    m_qsoPeakProbeSettled = false;
    m_qsoPeakSettleUntilMs = 0;
    m_qsoPeakDwellUntilMs = 0;
    m_qsoPeakDwellMetricsDb.clear();
    m_qsoPeakLastMetricConsumedMs = 0;
    m_qsoPeakProbeCommandMs = nowMs;
    m_catRotatorController->setAzEl(rec.nextAzimuthDeg, rec.nextElevationDeg,
                                    QStringLiteral("QSO signal peak probe"));
}



void MainWindow::openSstvImageEditor()
{
    if (m_txRunning) {
        QMessageBox::information(this,
                                 uiTextFromSource("text", "SSTV editor"),
                                 uiTextFromSource("text", "Stop TX before opening the SSTV editor."));
        return;
    }

    SstvImageEditorDialog dialog(this);
    dialog.setTxMode(ui->cmbSstvMode->currentText());
    applyUiLanguageToObjectTree(&dialog);
    const bool sstvMode = (ui->cmbMode != nullptr && ui->cmbMode->currentText() == SstvDecoder::modeName());
    if (!m_sstvTxBaseImage.isNull()) {
        dialog.setBackgroundImage(m_sstvTxBaseImage, m_txImageFileName);
    } else if (sstvMode && !m_txSourceImage.isNull()) {
        dialog.setBackgroundImage(m_txSourceImage, m_txImageFileName);
    }

    if (!m_sstvEditorProject.isEmpty()) dialog.restoreProject(m_sstvEditorProject);
    else dialog.setQsoFields(stationCallsign(),
        m_editSstvTxCall->text(),m_editSstvTxName->text(),m_editSstvTxQth->text(),m_editSstvTxReport->text());
    connect(&dialog, &SstvImageEditorDialog::imageReadyForTx,
            this, [this, &dialog](const QImage &image, const QString &suggestedFileName) {
                if (image.isNull()) {
                    return;
                }
                const QStringList fields=dialog.qsoFields();
                const QSignalBlocker b1(m_editSstvTxCall),b2(m_editSstvTxName),b3(m_editSstvTxQth),b4(m_editSstvTxReport);
                m_editSstvTxCall->setText(fields.value(1));m_editSstvTxName->setText(fields.value(2));
                m_editSstvTxQth->setText(fields.value(3));m_editSstvTxReport->setText(fields.value(4));
                m_sstvEditorProject=dialog.projectData();
                m_sstvTxBaseImage = image.convertToFormat(QImage::Format_RGB32);
                m_txImageOwnerMode = SstvDecoder::modeName();
                m_txImageFileName = QFileInfo(suggestedFileName).fileName();
                if (m_txImageFileName.trimmed().isEmpty()) {
                    m_txImageFileName = QStringLiteral("SSTV_QSO_card.png");
                }
                if (ui->cmbMode != nullptr) {
                    const int idx = ui->cmbMode->findText(SstvDecoder::modeName());
                    if (idx >= 0) {
                        ui->cmbMode->setCurrentIndex(idx);
                    }
                }
                updateSstvTxPreparedImage();
                appendLog("SSTV QSO image updated from editor.");
            });
    dialog.exec();
}

void MainWindow::updateSstvTxPreparedImage()
{
    if (m_lblSstvTxPreview == nullptr) {
        return;
    }

    const bool sstvMode = (ui->cmbMode != nullptr && ui->cmbMode->currentText() == SstvDecoder::modeName());
    const QString call = m_editSstvTxCall != nullptr ? m_editSstvTxCall->text().trimmed() : QString();
    const QString name = m_editSstvTxName != nullptr ? m_editSstvTxName->text().trimmed() : QString();
    const QString qth = m_editSstvTxQth != nullptr ? m_editSstvTxQth->text().trimmed() : QString();
    const QString info = m_editSstvTxReport != nullptr ? m_editSstvTxReport->text().trimmed() : QString();
    const bool hasQsoText = !call.isEmpty() || !name.isEmpty() || !qth.isEmpty() || !info.isEmpty();

    if (!sstvMode) {
        return;
    }

    QImage base = m_sstvTxBaseImage;
    if (base.isNull() && !m_txSourceImage.isNull()) {
        base = m_txSourceImage;
    }

    if (base.isNull() && !hasQsoText) {
        m_lblSstvTxPreview->setPixmap(QPixmap());
        m_lblSstvTxPreview->setText(uiText("preview.noSstv", "No SSTV TX image"));
        m_txSourceImage = QImage();
        m_txPreparedImage = QImage();
        updateTxControlState();
        return;
    }

    if (base.isNull()) {
        base = QImage(960, 744, QImage::Format_RGB32);
        base.fill(Qt::white);
    }

    if (base.format() != QImage::Format_RGB32) {
        base = base.convertToFormat(QImage::Format_RGB32);
    }

    if(!m_sstvEditorProject.isEmpty()) {
        SstvImageEditorDialog document(this);
        if(document.restoreProject(m_sstvEditorProject)) {
            document.setQsoFields(document.qsoFields().value(0),call,name,qth,info);
            base=document.composedImage();
            m_sstvEditorProject=document.projectData();m_sstvTxBaseImage=base;
        }
    }
    QImage composed = base.copy();
    // The editor owns composition. Quick fields are used only for an image
    // that has not been handed off from an editable project.
    if (m_sstvEditorProject.isEmpty() && hasQsoText) {
    QPainter painter(&composed);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    painter.setPen(QPen(Qt::black, qMax(4, composed.width() / 120)));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(14, 14, composed.width() - 28, composed.height() - 28);

    painter.setPen(QPen(Qt::black, qMax(2, composed.width() / 360)));
    painter.drawRect(38, 38, composed.width() - 76, composed.height() - 170);
    painter.drawRect(38, composed.height() - 136, composed.width() - 76, 72);

    QFont titleFont = font();
    titleFont.setBold(true);
    titleFont.setPointSize(qMax(20, composed.height() / 28));
    QFont infoFont = font();
    infoFont.setPointSize(qMax(16, composed.height() / 42));

    painter.setPen(Qt::black);
    if (!call.isEmpty()) {
        painter.setFont(titleFont);
        painter.drawText(QPoint(55, composed.height() - 92), QString("Call: %1").arg(call));
    }
    painter.setFont(infoFont);
    if (!name.isEmpty()) {
        painter.drawText(QPoint(55, composed.height() - 52), QString("Name: %1").arg(name));
    }
    if (!qth.isEmpty()) {
        painter.drawText(QPoint(composed.width() / 2, composed.height() - 92), QString("QTH: %1").arg(qth));
    }
    if (!info.isEmpty()) {
        painter.drawText(QPoint(composed.width() / 2, composed.height() - 52), QString("Info: %1").arg(info));
    }

    painter.end();

    }
    m_txSourceImage = composed;
    m_txImageOwnerMode = SstvDecoder::modeName();
    m_txPreparedImage = SstvTransmitter::prepareImage(m_txSourceImage,
                                                      ui->cmbSstvMode != nullptr ? ui->cmbSstvMode->currentText() : QString());
    const QPixmap px = QPixmap::fromImage(m_txPreparedImage.isNull() ? composed : m_txPreparedImage)
                           .scaled(m_lblSstvTxPreview->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    m_lblSstvTxPreview->setPixmap(px);
    m_lblSstvTxPreview->setText(QString());

    updateTxControlState();
}




void MainWindow::enterWhatsThisMode()
{
    QWhatsThis::enterWhatsThisMode();
}

void MainWindow::showOnlineHelp()
{
    HelpDialog dialog(this);
    applyUiLanguageToObjectTree(&dialog);
    dialog.exec();
}

void MainWindow::showAboutM3()
{
    QDialog dialog(this);
    dialog.setWindowTitle(uiText("action.about", "About MM"));
    dialog.resize(580, 400);
    dialog.setMinimumSize(520, 320);

    QVBoxLayout *outer = new QVBoxLayout(&dialog);
    outer->setContentsMargins(18, 18, 18, 18);
    outer->setSpacing(12);

    QHBoxLayout *header = new QHBoxLayout();
    header->setSpacing(14);

    QLabel *icon = new QLabel(&dialog);
    icon->setPixmap(M3AppIcon::icon().pixmap(48, 48));
    icon->setFixedSize(54, 54);
    header->addWidget(icon, 0, Qt::AlignTop);

    const auto line = [](const QString &label, const QString &text) {
        return QStringLiteral("<b>%1</b> %2").arg(label.toHtmlEscaped(), text.toHtmlEscaped());
    };
    QLabel *title = new QLabel(QStringLiteral("<b>%1 (%2) %3</b><br>%4<br>%5")
        .arg(ProductName::longName(), ProductName::shortName(), QStringLiteral(M3_VERSION_STRING),
             uiText("about_subtitle", "Amateur radio digital modem and station hub.").toHtmlEscaped(),
             uiText("about_based_on", "Based on %1 %2.").arg(ProductName::upstreamName(), QStringLiteral("0.6.5")).toHtmlEscaped()), &dialog);
    title->setTextFormat(Qt::RichText);
    title->setWordWrap(true);
    header->addWidget(title, 1);
    outer->addLayout(header);

    QLabel *body = new QLabel(&dialog);
    body->setTextFormat(Qt::RichText);
    body->setWordWrap(true);
    body->setOpenExternalLinks(true);
    const QString bodyHtml =
        QStringLiteral("<p>") +
        line(uiText("about_fork_label", "MultiModeModem:"),
             uiText("about_fork_text", "fork of %1 maintained by Michael Grigutsch, DO3BOX, github.com/mi-gri/MultiModeModem.").arg(ProductName::upstreamName())) +
        QStringLiteral("<br><b>%1</b> "
                       "<a href=\"https://github.com/mi-gri/multimodemodem\">github.com/mi-gri/MultiModeModem</a> · "
                       "<a href=\"https://git.darc.de/DO3BOX/m3\">git.darc.de/DO3BOX/m3</a>")
            .arg(uiText("about_sources_label", "Source code:").toHtmlEscaped()) +
        QStringLiteral("<br>") +
        line(ProductName::upstreamName() + QLatin1Char(':'),
             uiText("about_madmodem_text", "Papadopol Lucian-Ioan, IZ6NNH, www.madexp.it")) +
        QStringLiteral("<br>") +
        line(uiText("about_license_label", "License:"), QStringLiteral("GNU GPL 3.0 or later")) +
        QStringLiteral("</p><p>") +
        line(uiText("about_credits_label", "Thanks to:"),
             uiText("about_credits_text", "WSJT-X authors (FT8/FT4, MSK144, Q65), JTDX team (decode display, PSK Reporter client), JS8Call (JS8), principal %1 tester IK7IMK Nick.").arg(ProductName::upstreamName())) +
        QStringLiteral("</p><p>") +
        line(uiText("about_modes_label", "Modes:"),
             QStringLiteral("FT8/FT4, JS8, MSK144, Q65, CW, RTTY, BPSK/QPSK, MFSK, SSTV, WEFAX, Feld Hell / FSK-105")) +
        QStringLiteral("</p><p>") +
        line(uiText("about_includes_label", "Includes:"),
             uiText("about_includes_text", "CAT/PTT via Hamlib/HRD, rotator control, radio telescope, ADIF logbook, QSO map, PSK Reporter and Wavelog.")) +
        QStringLiteral("</p><p>") +
        uiText("about_legal", "Full legal notices: LICENSE.md and THIRD_PARTY_NOTICES.md.").toHtmlEscaped() +
        QStringLiteral("</p>");
    body->setText(bodyHtml);
    outer->addWidget(body, 1);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    outer->addWidget(buttons);

    dialog.exec();
}


void MainWindow::showRuntimeLogDialog()
{
    if (m_runtimeLogDialog == nullptr) {
        m_runtimeLogDialog = new QDialog(this, Qt::Window);
        m_runtimeLogDialog->setModal(false);
        m_runtimeLogDialog->setAttribute(Qt::WA_QuitOnClose, false);
        m_runtimeLogDialog->setWindowTitle(uiText("runtime_log", "Runtime log"));
        m_runtimeLogDialog->resize(980, 520);
        QVBoxLayout *layout = new QVBoxLayout(m_runtimeLogDialog);
        layout->setContentsMargins(8, 8, 8, 8);
        layout->setSpacing(6);
        m_runtimeLogText = new QPlainTextEdit(m_runtimeLogDialog);
        m_runtimeLogText->setReadOnly(true);
        m_runtimeLogText->setMaximumBlockCount(5000);
        m_runtimeLogText->setLineWrapMode(QPlainTextEdit::NoWrap);
        layout->addWidget(m_runtimeLogText, 1);
        QHBoxLayout *buttons = new QHBoxLayout();
        QPushButton *clear = new QPushButton(uiText("clear", "Clear"), m_runtimeLogDialog);
        QPushButton *close = new QPushButton(uiText("close", "Close"), m_runtimeLogDialog);
        buttons->addWidget(clear);
        buttons->addStretch(1);
        buttons->addWidget(close);
        layout->addLayout(buttons);
        connect(clear, &QPushButton::clicked, this, [this]() {
            m_runtimeLogBuffer.clear();
            if (m_runtimeLogText != nullptr) m_runtimeLogText->clear();
        });
        connect(close, &QPushButton::clicked, this, [this]() {
            if (m_runtimeLogDialog != nullptr) m_runtimeLogDialog->hide();
        });
        connect(m_runtimeLogDialog, &QDialog::finished, this, [this](int) {
        });
        if (!m_runtimeLogBuffer.isEmpty())
            m_runtimeLogText->setPlainText(m_runtimeLogBuffer.join(QLatin1Char('\n')));
    }
    m_runtimeLogDialog->show();
    m_runtimeLogDialog->raise();
    m_runtimeLogDialog->activateWindow();
}

void MainWindow::appendRuntimeLogLine(const QString &line)
{
    SessionDiagnostics::instance().record("runtime.log",{{"message",line}});
    m_runtimeLogBuffer.append(line);
    constexpr int kMaximumRuntimeLogLines = 5000;
    constexpr int kRuntimeLogRetainedAfterTrim = 4500;
    if (m_runtimeLogBuffer.size() > kMaximumRuntimeLogLines) {
        m_runtimeLogBuffer = m_runtimeLogBuffer.mid(m_runtimeLogBuffer.size() - kRuntimeLogRetainedAfterTrim);
    }
    if (m_runtimeLogText != nullptr)
        m_runtimeLogText->appendPlainText(line);
}


// -----------------------------------------------------------------------------
// Log
// -----------------------------------------------------------------------------

void MainWindow::appendLog(const QString &message)
{
    const QString localized = localizedRuntimeText(QStringLiteral("log"), message);
    const QString timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    const QString line = QString("[%1] %2").arg(timestamp, localized);
    ui->txtLog->appendPlainText(line);
    appendRuntimeLogLine(line);
}

// -----------------------------------------------------------------------------
// Device enumeration
// -----------------------------------------------------------------------------

void MainWindow::refreshDevices()
{
    populateAudioInputs();
    populateAudioOutputs();
    populateSerialPorts();

    selectComboByBackendName(ui->cmbAudioInput, m_settings.audioInputName);
    selectComboByBackendName(ui->cmbAudioOutput, m_settings.audioOutputName);
    selectComboByBackendName(ui->cmbPttPort, m_settings.pttPortName);

    appendLog("Device list refreshed.");
    M3StartupTrace::mark("device lists filled");
}

void MainWindow::refreshDevicesWhenProbed()
{
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    // The combos are compatibility mirrors; RX/TX use the saved device names
    // (selectedAudioInputName), so they may stay empty for the first second.
    populateSerialPorts();
    selectComboByBackendName(ui->cmbPttPort, m_settings.pttPortName);
    QPointer<MainWindow> self(this);
    QThreadPool::globalInstance()->start([self] {
        AudioDeviceCache::devices(QAudio::AudioInput);    // waits for the prefetch
        AudioDeviceCache::devices(QAudio::AudioOutput);
        QMetaObject::invokeMethod(qApp, [self] { if (self) self->refreshDevices(); }, Qt::QueuedConnection);
    });
#else
    refreshDevices();
#endif
}

void MainWindow::populateAudioInputs()
{
    ui->cmbAudioInput->clear();
    ui->cmbAudioInput->addItem("Default", "default");

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)

    const QList<QAudioDevice> devices = QMediaDevices::audioInputs();

    for (const QAudioDevice &device : devices) {
        const QString backendName = device.description();
        ui->cmbAudioInput->addItem(friendlyAudioName(backendName), backendName);
    }

#else

    const QList<QAudioDeviceInfo> devices = AudioDeviceCache::devices(QAudio::AudioInput);

    for (const QAudioDeviceInfo &device : devices) {
        const QString backendName = device.deviceName();
        ui->cmbAudioInput->addItem(friendlyAudioName(backendName), backendName);
    }

#endif

    if (ui->cmbAudioInput->count() == 0) {
        ui->cmbAudioInput->addItem("No audio input found", QString());
    }
}

void MainWindow::populateAudioOutputs()
{
    ui->cmbAudioOutput->clear();
    ui->cmbAudioOutput->addItem("Default", "default");

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)

    const QList<QAudioDevice> devices = QMediaDevices::audioOutputs();

    for (const QAudioDevice &device : devices) {
        const QString backendName = device.description();
        ui->cmbAudioOutput->addItem(friendlyAudioName(backendName), backendName);
    }

#else

    const QList<QAudioDeviceInfo> devices = AudioDeviceCache::devices(QAudio::AudioOutput);

    for (const QAudioDeviceInfo &device : devices) {
        const QString backendName = device.deviceName();
        ui->cmbAudioOutput->addItem(friendlyAudioName(backendName), backendName);
    }

#endif

    if (ui->cmbAudioOutput->count() == 0) {
        ui->cmbAudioOutput->addItem("No audio output found", QString());
    }
}

void MainWindow::populateSerialPorts()
{
    ui->cmbPttPort->clear();

    const QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();

    for (const QSerialPortInfo &port : ports) {
        QString label = port.portName();

        if (!port.description().isEmpty()) {
            label += " - " + port.description();
        }

        ui->cmbPttPort->addItem(label, port.portName());
    }

    if (ui->cmbPttPort->count() == 0) {
        ui->cmbPttPort->addItem("No serial port found", QString());
    }
}

QString MainWindow::selectedAudioInputName() const
{
    if (!m_settings.audioInputName.trimmed().isEmpty()) {
        return m_settings.audioInputName;
    }

    const QString backendName = ui->cmbAudioInput->currentData().toString();

    if (!backendName.isEmpty()) {
        return backendName;
    }

    return "default";
}

QString MainWindow::selectedAudioInputLabel() const
{
    const QString backendName = selectedAudioInputName();
    const int index = ui->cmbAudioInput->findData(backendName);

    if (index >= 0) {
        return ui->cmbAudioInput->itemText(index);
    }

    if (backendName == "default") {
        return "Default";
    }

    return backendName;
}

QString MainWindow::selectedPttPort() const
{
    if (!m_settings.pttPortName.trimmed().isEmpty()) {
        return m_settings.pttPortName;
    }

    return ui->cmbPttPort->currentData().toString();
}

// -----------------------------------------------------------------------------
// RX control
// -----------------------------------------------------------------------------

void MainWindow::toggleRxReady()
{
    if (m_shutdownInProgress || m_runtimeShutdownComplete) {
        return;
    }

    if (m_txRunning || m_txPreparationPending || m_offlineAnalysisActive) {
        return;
    }

    if (m_rxStartPending || m_rxRunning || (m_audioEngine != nullptr && m_audioEngine->isRunning())) {
        stopRx();
        return;
    }

    startRx();
}

void MainWindow::startRx()
{
    if (m_shutdownInProgress || m_runtimeShutdownComplete) {
        return;
    }

    if (m_offlineAnalysisActive) {
        appendLog("RX start blocked: offline analysis is active.");
        return;
    }

    if (m_txRunning || m_txPreparationPending) {
        appendLog("RX start blocked: TX/PTT is active.");
        return;
    }

    if (m_rxStartPending || (m_audioEngine->isRunning() && !m_rxStopPending)) {
        appendLog("RX is already running.");
        return;
    }

    const QString modeName = ui->cmbMode->currentText();
    // The mode restored at start-up may not have passed handleModeChanged().
    if (m_dspEngine != nullptr) QMetaObject::invokeMethod(m_dspEngine, "setTargetBinHz",
        Qt::QueuedConnection, Q_ARG(double, waterfallTargetBinHz(modeName)));
    if (m_dspEngine != nullptr) QMetaObject::invokeMethod(m_dspEngine, "setTargetRowSeconds",
        Qt::QueuedConnection, Q_ARG(double, waterfallRowSecondsForMode(modeName)));
    applyWaterfallRangeForMode(modeName);
    if (m_waterfallWidget != nullptr) m_waterfallWidget->setPeriodMs(Js8Mode::isMode(modeName) ? js8WaterfallPeriodMs() : waterfallPeriodMs(modeName));
    const bool cwRttyMode = modeName == CwDecoder::modeName() ||
                            modeName == RttyDecoder::modeName();
    const bool fastResumeCwRtty = m_fastResumeCwRttyRxPending &&
                                  cwRttyMode &&
                                  modeName == m_fastResumeCwRttyMode;
    if (m_fastResumeCwRttyRxPending && !fastResumeCwRtty) {
        // A mode change invalidates the retained CW/RTTY receiver state.
        m_fastResumeCwRttyRxPending = false;
        m_fastResumeCwRttyMode.clear();
    }

    if (m_ft8RxDecoder != nullptr) {
        const bool enableFtLive = Ft8Mode::isFamilyMode(modeName) &&
                                  Ft8Mode::profileForMode(modeName).interoperableCoreAvailable;
        const Qt::ConnectionType enableConnection =
            (m_ft8RxDecoder->thread() == QThread::currentThread())
                ? Qt::DirectConnection
                : Qt::QueuedConnection;
        QMetaObject::invokeMethod(m_ft8RxDecoder,
                                  "setLiveInputEnabled",
                                  enableConnection,
                                  Q_ARG(bool, enableFtLive));
    }

    if (RadioTelescopeMode::isMode(modeName)) {
        QString rotatorReason;
        if (!radioTelescopeRotatorReadyForScan(&rotatorReason)) {
            appendLog(QStringLiteral("Radio Telescope RX start blocked: ") + rotatorReason);
            if (m_lblRadioTelescopeStatus != nullptr) {
                m_lblRadioTelescopeStatus->setText(rotatorReason);
            }
            if (m_lblRadioTelescopeProgress != nullptr) {
                m_lblRadioTelescopeProgress->setText(uiText("radio_telescope_progress_blocked", "Scan blocked: rotator not ready."));
            }
            return;
        }
    }

    if (modeName == WeatherFaxDecoder::modeName()) {
        applyWeatherFaxSettings();
    } else if (modeName == SstvDecoder::modeName()) {
        applySstvSettings();
    } else if (modeName == RttyDecoder::modeName()) {
        if (!fastResumeCwRtty) applyRttySettings();
    } else if (modeName == Bpsk31Decoder::modeName()) {
        applyBpsk31Settings();
    } else if (modeName == MfskDecoder::modeName()) {
        applyMfskSettings();
    } else if (modeName == CwDecoder::modeName()) {
        if (!fastResumeCwRtty) applyCwSettings();
    } else if (modeName == HellschreiberDecoder::modeName()) {
        applyHellSettings();
    } else if (RadioTelescopeMode::isMode(modeName)) {
        applyRadioTelescopeSettings();
    } else if (Ft8Mode::isFamilyMode(modeName)) {
        applyFt8Settings();
    } else if (Msk144Mode::isMode(modeName)) {
        applyMsk144Settings();
    } else if (Q65Mode::isFamilyMode(modeName)) {
        applyQ65Settings();
    } else if (Js8Mode::isMode(modeName)) {
        applyJs8Settings();
    } else if (WsprMode::isMode(modeName)) {
        // No settings to apply: fixed WSPR-2 periods and 1400-1600 Hz.
    } else {
        appendLog(modeName + " is not implemented yet.");
        return;
    }

    const QString inputName = selectedAudioInputName();
    const QString inputLabel = selectedAudioInputLabel();

    if (inputName.isEmpty() || inputLabel.contains("No audio input", Qt::CaseInsensitive)) {
        appendLog("RX start failed: no valid audio input selected.");
        return;
    }

    if (!fastResumeCwRtty) {
        resetDspEngine();
        m_decoderConditioner.reset();

        // FT/MSK144/Q65 alternate RX and TX every period: keep the waterfall
        // history across the RX restart after each TX, as JTDX/WSJT-X do.
        // Any other mode, or a mode change, starts with an empty waterfall.
        if (m_waterfallWidget != nullptr && !keepWaterfallHistory(modeName)) {
            m_waterfallWidget->clear();
        }
        m_waterfallHistoryMode = modeName;

        if (m_faxImageWidget != nullptr) {
            m_faxImageWidget->clear();
        }
    }

    const bool preserveTextTerminal = m_preserveTextTerminalOnNextRx;
    m_preserveTextTerminalOnNextRx = false;

    if (modeName == WeatherFaxDecoder::modeName()) {
        invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::reset);
    } else if (modeName == SstvDecoder::modeName()) {
        invokeRxDecoder(m_sstvDecoder, &SstvDecoder::reset);
    } else if (modeName == RttyDecoder::modeName()) {
        m_lastRttyDecodedText.clear();
        if (fastResumeCwRtty) {
            invokeRxDecoder(m_rttyDecoder, &RttyDecoder::resumeAfterLocalTransmit);
            if (m_rttyMultiDecoder != nullptr) {
                invokeRxDecoder(m_rttyMultiDecoder, &RttyMultiDecoder::resumeAfterLocalTransmit);
            }
        } else {
            invokeRxDecoder(m_rttyDecoder, &RttyDecoder::reset);
        }
        if (!preserveTextTerminal && m_txtRttyRx != nullptr) {
            m_txtRttyRx->clear();
        }
    } else if (modeName == Bpsk31Decoder::modeName()) {
        m_lastBpsk31DecodedText.clear();
        invokeRxDecoder(m_bpsk31Decoder, &Bpsk31Decoder::reset);
        if (!preserveTextTerminal && m_txtBpsk31Rx != nullptr) {
            m_txtBpsk31Rx->clear();
        }
    } else if (modeName == MfskDecoder::modeName()) {
        invokeRxDecoder(m_mfskDecoder, &MfskDecoder::reset);
        m_mfskPendingRxLineBreak = false;
        if (!preserveTextTerminal && m_txtMfskRx != nullptr) {
            m_txtMfskRx->clear();
        }
    } else if (modeName == CwDecoder::modeName()) {
        if (fastResumeCwRtty) {
            invokeRxDecoder(m_cwDecoder, &CwDecoder::resumeAfterLocalTransmit);
        } else {
            invokeRxDecoder(m_cwDecoder, &CwDecoder::reset);
            m_cwPrimaryLineOpen = false;
            m_cwSecondaryLineOpen = false;
        }
        if (!preserveTextTerminal && m_txtCwRx != nullptr) {
            m_txtCwRx->clear();
        }
        if (!preserveTextTerminal && m_txtCwRxB != nullptr) {
            m_txtCwRxB->clear();
        }
    } else if (modeName == HellschreiberDecoder::modeName()) {
        invokeRxDecoder(m_hellDecoder, &HellschreiberDecoder::reset);
    } else if (WsprMode::isMode(modeName)) {
        if (m_wsprDecoder != nullptr) QMetaObject::invokeMethod(m_wsprDecoder, "reset", Qt::QueuedConnection);
    } else if (RadioTelescopeMode::isMode(modeName)) {
        clearRadioTelescopeHeatmap();
    } else if (Msk144Mode::isMode(modeName)) {
        if (m_msk144Decoder != nullptr) {
            invokeRxDecoder(m_msk144Decoder, &Msk144Decoder::reset);
        }
        if (m_tableMsk144Rx != nullptr && !preserveTextTerminal) {
            m_tableMsk144Rx->setRowCount(0);
        }
        if (m_lblMsk144SequencerStatus != nullptr) {
            m_lblMsk144SequencerStatus->setText(uiText("msk144_seq_idle", "Sequencer: idle"));
        }
        m_msk144PingOverlays.clear();
    } else if (Q65Mode::isFamilyMode(modeName)) {
        if (m_q65Decoder != nullptr) {
            const Qt::ConnectionType resetConnection =
                (m_q65Decoder->thread() == QThread::currentThread())
                    ? Qt::DirectConnection
                    : Qt::QueuedConnection;
            QMetaObject::invokeMethod(m_q65Decoder, "reset", resetConnection);
        }
        if (m_tableQ65Rx != nullptr && !preserveTextTerminal) {
            m_tableQ65Rx->setRowCount(0);
        }
        if (m_lblQ65SequencerStatus != nullptr) {
            m_lblQ65SequencerStatus->setText(uiText("q65_seq_idle", "Sequencer: idle"));
        }
    } else if (Js8Mode::isMode(modeName)) {
        // Band activity and the conversation survive RX restarts (TX turns).
        if (m_js8Decoder != nullptr) invokeRxDecoder(m_js8Decoder, &Js8Decoder::reset);
    } else if (Ft8Mode::isFamilyMode(modeName)) {
        if (m_tableFt8Rx != nullptr && !preserveTextTerminal) {
            m_tableFt8Rx->setRowCount(0);
        }
    }

    ui->lblEstimatedFrequency->setText(uiText("frequency_idle", "Freq: -- Hz"));

    appendLog("Starting RX...");
    appendLog("Audio input: " + inputLabel);
    appendLog("Backend name: " + inputName);
    appendLog("Mode: " + modeName);
    if (modeName == WeatherFaxDecoder::modeName()) {
        appendLog(QString("MeteoFax settings: %1 LPM, black %2 Hz, white %3 Hz, APT start %4, auto tones %5, band-pass %6, stop/end detector %7, auto-save %8.")
                      .arg(ui->cmbFaxLpm->currentText())
                      .arg(ui->spinFaxBlackHz->value())
                      .arg(ui->spinFaxWhiteHz->value())
                      .arg(ui->chkFaxAutoStartPhasing->isChecked() ? "ON" : "OFF")
                      .arg(ui->chkFaxAutoToneTracking->isChecked() ? "ON" : "OFF")
                      .arg(ui->chkFaxInputBandpass->isChecked() ? "ON" : "OFF")
                      .arg(ui->chkFaxEndOfSignal->isChecked() ? "ON" : "OFF")
                      .arg(ui->chkFaxAutoSave->isChecked() ? "ON" : "OFF"));
    } else if (modeName == SstvDecoder::modeName()) {
        appendLog(QString("SSTV settings: %1, auto sync %2.")
                      .arg(ui->cmbSstvMode->currentText())
                      .arg(ui->chkSstvAutoSync->isChecked() ? "ON" : "OFF"));
    } else if (modeName == RttyDecoder::modeName()) {
        appendLog(QString("RTTY settings: %1 baud, mark %2 Hz, space %3 Hz, reverse %4, AFC %5 ±%6 Hz.")
                      .arg(m_spinRttyBaud != nullptr ? m_spinRttyBaud->value() : 45.45, 0, 'f', 2)
                      .arg(m_spinRttyMarkHz != nullptr ? m_spinRttyMarkHz->value() : 2125)
                      .arg((m_spinRttyMarkHz != nullptr ? m_spinRttyMarkHz->value() : 2125) +
                           (m_spinRttyShiftHz != nullptr ? m_spinRttyShiftHz->value() : 170))
                      .arg((m_chkRttyReverse != nullptr && m_chkRttyReverse->isChecked()) ? "ON" : "OFF")
                      .arg((m_chkRttyAfc != nullptr && m_chkRttyAfc->isChecked()) ? "ON" : "OFF")
                      .arg(m_spinRttyAfcRangeHz != nullptr ? m_spinRttyAfcRangeHz->value() : 20));
    } else if (modeName == Bpsk31Decoder::modeName()) {
        const QString variant = (m_cmbBpsk31Variant != nullptr) ? m_cmbBpsk31Variant->currentData().toString() : QString("BPSK31");
        appendLog(QString("%1 settings: tone %2 Hz, AFC %3 ±%4 Hz, invert %5.")
                      .arg(variant.isEmpty() ? QString("BPSK31") : variant)
                      .arg(m_spinBpsk31ToneHz != nullptr ? m_spinBpsk31ToneHz->value() : 1000)
                      .arg((m_chkBpsk31Afc != nullptr && m_chkBpsk31Afc->isChecked()) ? "ON" : "OFF")
                      .arg(m_spinBpsk31AfcRangeHz != nullptr ? m_spinBpsk31AfcRangeHz->value() : 20)
                      .arg((m_chkBpsk31Invert != nullptr && m_chkBpsk31Invert->isChecked()) ? "ON" : "OFF"));
    } else if (modeName == MfskDecoder::modeName()) {
        const QString variant = (m_cmbMfskVariant != nullptr) ? m_cmbMfskVariant->currentData().toString() : QString("MFSK16");
        appendLog(QString("%1 settings: center %2 Hz, AFC %3 ±%4 Hz.")
                      .arg(variant.isEmpty() ? QString("MFSK16") : variant)
                      .arg(m_spinMfskCenterHz != nullptr ? m_spinMfskCenterHz->value() : 1000)
                      .arg((m_chkMfskAfc != nullptr && m_chkMfskAfc->isChecked()) ? "ON" : "OFF")
                      .arg(m_spinMfskAfcRangeHz != nullptr ? m_spinMfskAfcRangeHz->value() : 50));
    } else if (modeName == CwDecoder::modeName()) {
        appendLog(uiText("log_cw_settings_ab", "CW settings: RX A %1 Hz, %2 WPM/%3; RX B %4, %5 WPM/%6; TX %7 WPM.")
                      .arg(m_spinCwToneHz != nullptr ? m_spinCwToneHz->value() : 700)
                      .arg(m_spinCwWpmA != nullptr ? m_spinCwWpmA->value() : 20)
                      .arg((m_chkCwAutoWpmA != nullptr && m_chkCwAutoWpmA->isChecked()) ? "AUTO" : "MAN")
                      .arg(m_cwSecondaryEnabled ? QString::number(m_cwSecondaryToneHz) + QStringLiteral(" Hz") : QStringLiteral("off"))
                      .arg(m_spinCwWpmB != nullptr ? m_spinCwWpmB->value() : 20)
                      .arg((m_chkCwAutoWpmB != nullptr && m_chkCwAutoWpmB->isChecked()) ? "AUTO" : "MAN")
                      .arg(m_spinCwTxWpm != nullptr ? m_spinCwTxWpm->value() : 20));
    } else if (modeName == HellschreiberDecoder::modeName()) {
        const HellschreiberDecoder::Variant variant = (m_cmbHellVariant != nullptr)
                                                         ? HellschreiberDecoder::variantFromKey(m_cmbHellVariant->currentData().toString())
                                                         : HellschreiberDecoder::Variant::FeldHell;
        appendLog(QString("%1 settings: center %2 Hz, column rate %3 col/s, bandwidth %4 Hz, AFC %5 ±%6 Hz.")
                      .arg(HellschreiberDecoder::variantName(variant))
                      .arg(m_spinHellToneHz != nullptr ? m_spinHellToneHz->value() : 1000)
                      .arg(m_spinHellColumnRate != nullptr ? m_spinHellColumnRate->value() : 17.5, 0, 'f', 2)
                      .arg(m_spinHellBandwidthHz != nullptr ? m_spinHellBandwidthHz->value() : 245)
                      .arg((m_chkHellAfc != nullptr && m_chkHellAfc->isChecked()) ? "ON" : "OFF")
                      .arg(m_spinHellAfcRangeHz != nullptr ? m_spinHellAfcRangeHz->value() : 20));
    } else if (RadioTelescopeMode::isMode(modeName)) {
        appendLog(QStringLiteral("Radio Telescope settings: audio slice %1-%2 Hz, beam %3°, dwell %4 ms, settle %5 ms, interpolation %6.")
                      .arg(m_spinRadioTelescopeLowHz != nullptr ? m_spinRadioTelescopeLowHz->value() : RadioTelescopeMode::defaultLowFrequencyHz())
                      .arg(m_spinRadioTelescopeHighHz != nullptr ? m_spinRadioTelescopeHighHz->value() : RadioTelescopeMode::defaultHighFrequencyHz())
                      .arg(m_spinRadioTelescopeBeamWidthDeg != nullptr ? QString::number(m_spinRadioTelescopeBeamWidthDeg->value(), 'f', 1) : QStringLiteral("15.0"))
                      .arg(m_spinRadioTelescopeDwellMs != nullptr ? m_spinRadioTelescopeDwellMs->value() : RadioTelescopeMode::defaultDwellMs())
                      .arg(m_spinRadioTelescopeSettleMs != nullptr ? m_spinRadioTelescopeSettleMs->value() : 0)
                      .arg((m_chkRadioTelescopeInterpolate != nullptr && m_chkRadioTelescopeInterpolate->isChecked()) ? QStringLiteral("ON") : QStringLiteral("OFF")));
    } else if (Msk144Mode::isMode(modeName)) {
        const int period = (m_cmbMsk144Period != nullptr) ? m_cmbMsk144Period->currentData().toInt() : 15;
        const int rx = (m_spinMsk144RxFreq != nullptr) ? m_spinMsk144RxFreq->value() : 1500;
        const int fTol = (m_cmbMsk144FrequencyTolerance != nullptr) ? m_cmbMsk144FrequencyTolerance->currentData().toInt() : 200;
        const int depth = (m_cmbMsk144DecodeDepth != nullptr) ? m_cmbMsk144DecodeDepth->currentData().toInt() : 2;
        const QString depthName = depth <= 1 ? QStringLiteral("Fast") : (depth == 2 ? QStringLiteral("Normal") : QStringLiteral("Deep"));
        const int tx = (m_spinMsk144TxFreq != nullptr) ? m_spinMsk144TxFreq->value() : 1500;
        appendLog(QStringLiteral("MSK144 settings: RX %1 Hz, TX %2 Hz, F Tol ±%3 Hz, period %4 s, decode %5.")
                      .arg(rx).arg(tx).arg(fTol).arg(period).arg(depthName));
    } else if (Q65Mode::isFamilyMode(modeName)) {
        const int period = (m_cmbQ65Period != nullptr) ? m_cmbQ65Period->currentData().toInt() : 60;
        const int rx = (m_spinQ65RxFreq != nullptr) ? m_spinQ65RxFreq->value() : 1500;
        const int tx = (m_spinQ65TxFreq != nullptr) ? m_spinQ65TxFreq->value() : 1500;
        const int dfTol = (m_spinQ65DfTolerance != nullptr) ? m_spinQ65DfTolerance->value() : 100;
        const int depth = (m_cmbQ65DecodeDepth != nullptr) ? m_cmbQ65DecodeDepth->currentData().toInt() : 2;
        const QString depthName = depth <= 1 ? QStringLiteral("Fast") : (depth == 2 ? QStringLiteral("Normal") : QStringLiteral("Deep"));
        appendLog(QStringLiteral("%1 settings: RX %2 Hz, TX %3 Hz, DF ±%4 Hz, period %5 s, decode %6.")
                      .arg(Q65Mode::modeName(currentQ65Submode())).arg(rx).arg(tx).arg(dfTol).arg(period).arg(depthName));
    } else if (Ft8Mode::isFamilyMode(modeName)) {
        const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
        appendLog(QString("%1 settings: RX marker %2 Hz, TX marker %3 Hz, band %4, slot %5 s. %6")
                      .arg(profile.shortLabel)
                      .arg(m_spinFt8RxFreq != nullptr ? m_spinFt8RxFreq->value() : 1500)
                      .arg(m_spinFt8TxFreq != nullptr ? m_spinFt8TxFreq->value() : 1500)
                      .arg(m_cmbFt8Band != nullptr ? m_cmbFt8Band->currentText() : QString("20m"))
                      .arg(static_cast<double>(profile.slotMs) / 1000.0, 0, 'f', profile.slotMs % 1000 == 0 ? 0 : 2)
                      .arg(profile.interoperableCoreAvailable ? QStringLiteral("Live Costas/LDPC decoder active.") : profile.note));
    }

    syncLiveRxConfig();
    QMetaObject::invokeMethod(m_rxDecoderWorker,&RxDecoderWorker::beginCapture,Qt::QueuedConnection);
    m_rxContinuity.reset(); // Offline/UI continuity only.
    if (!requestAudioInputStart(inputName, m_settings.audioSampleRate)) {
        setReceiverRunning(false);
        if (fastResumeCwRtty) {
            m_fastResumeCwRttyRxPending = false;
            m_fastResumeCwRttyMode.clear();
        }
        appendLog("RX start failed.");
        return;
    }
    if (fastResumeCwRtty) {
        m_fastResumeCwRttyRxPending = false;
        m_fastResumeCwRttyMode.clear();
    }
}

void MainWindow::stopRx()
{
    if (m_ft8RxDecoder != nullptr) {
        const Qt::ConnectionType disableConnection =
            (m_ft8RxDecoder->thread() == QThread::currentThread())
                ? Qt::DirectConnection
                : Qt::QueuedConnection;
        QMetaObject::invokeMethod(m_ft8RxDecoder,
                                  "setLiveInputEnabled",
                                  disableConnection,
                                  Q_ARG(bool, false));
    }
    if (!m_rxStartPending && !m_audioEngine->isRunning()) {
        setReceiverRunning(false);
        appendLog("RX already stopped.");
        return;
    }

    requestAudioInputStop();
}

void MainWindow::startRxAudioRecording()
{
    if (m_rxAudioRecordingActive || !m_pendingRxRecordingPath.isEmpty()) {
        return;
    }

    QString directory = QStandardPaths::writableLocation(QStandardPaths::MusicLocation);
    if (directory.isEmpty()) {
        directory = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    }
    if (directory.isEmpty()) {
        directory = QDir::homePath();
    }

    QString mode = ui != nullptr && ui->cmbMode != nullptr
        ? ui->cmbMode->currentText() : QStringLiteral("RX");
    mode.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9_-]+")),
                 QStringLiteral("_"));
    const QString suggested = QDir(directory).filePath(
        QStringLiteral("MultiModeModem_RX_%1_%2.wav")
            .arg(QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd_HHmmss")),
                 mode));
    const QString fileName = QFileDialog::getSaveFileName(
        this,
        uiText("audio_recording_title", "RX audio recording"),
        suggested,
        uiText("audio_recording_filter", "WAV audio (*.wav)"));
    if (fileName.isEmpty()) {
        return;
    }

    m_pendingRxRecordingPath = fileName.endsWith(QStringLiteral(".wav"),
                                                  Qt::CaseInsensitive)
        ? fileName : fileName + QStringLiteral(".wav");
    updateRxAudioRecordingActions();

    if (m_audioEngine != nullptr && m_audioEngine->isRunning()) {
        beginPendingRxAudioRecording();
        return;
    }

    startRx();
    if (m_audioEngine == nullptr || !m_audioEngine->isRunning()) {
        m_pendingRxRecordingPath.clear();
        updateRxAudioRecordingActions();
    }
}

void MainWindow::beginPendingRxAudioRecording()
{
    if (m_pendingRxRecordingPath.isEmpty() || m_rxAudioRecorder == nullptr ||
        m_audioEngine == nullptr || !m_audioEngine->isRunning()) {
        return;
    }
    const QString path = m_pendingRxRecordingPath;
    const int rate = m_audioEngine->sampleRate() > 0
        ? m_audioEngine->sampleRate() : m_settings.audioSampleRate;
    QMetaObject::invokeMethod(m_rxAudioRecorder, "startRecording",
                              Qt::QueuedConnection,
                              Q_ARG(QString, path),
                              Q_ARG(int, rate));
}

void MainWindow::stopRxAudioRecording()
{
    const bool hadPendingOrActive = m_rxAudioRecordingActive ||
                                    !m_pendingRxRecordingPath.isEmpty();
    m_pendingRxRecordingPath.clear();
    if (m_rxAudioRecorder != nullptr && hadPendingOrActive) {
        // startRecording() and stopRecording() are queued to the same worker.
        // This also cancels a start request whose recordingStarted signal has
        // not yet reached the GUI, avoiding a latent recording after Stop.
        QMetaObject::invokeMethod(m_rxAudioRecorder, "stopRecording",
                                  Qt::QueuedConnection);
    }
    updateRxAudioRecordingActions();
}

void MainWindow::updateRxAudioRecordingActions()
{
    const bool pending = !m_pendingRxRecordingPath.isEmpty();
    if (m_actionStartRxRecording != nullptr) {
        m_actionStartRxRecording->setText(uiText(
            "action.start_rx_audio_recording", "Start RX audio recording..."));
        m_actionStartRxRecording->setStatusTip(uiText(
            "tip.start_rx_audio_recording",
            "Record the exact mono audio stream used by the waterfall and decoders."));
        m_actionStartRxRecording->setEnabled(!m_rxAudioRecordingActive && !pending);
    }
    if (m_actionStopRxRecording != nullptr) {
        m_actionStopRxRecording->setText(uiText(
            "action.stop_rx_audio_recording", "Stop RX audio recording"));
        m_actionStopRxRecording->setStatusTip(uiText(
            "tip.stop_rx_audio_recording", "Finalize the current RX WAV file."));
        m_actionStopRxRecording->setEnabled(m_rxAudioRecordingActive || pending);
    }
}

void MainWindow::handleAudioStarted()
{
    m_offlineAnalysisActive = false;
    setReceiverRunning(true);

    appendLog(QString("Audio capture started at %1 Hz.")
                  .arg(m_audioEngine->sampleRate()));
    beginPendingRxAudioRecording();
}

void MainWindow::handleAudioStopped()
{
    if (!m_offlineAnalysisActive) {
        setReceiverRunning(false);
    } else {
        m_rxRunning = false;
        updateMainStateButton();
    }

    if (ui->progressAudioLevel != nullptr) ui->progressAudioLevel->setValue(0);
    if (m_ledVuMeter != nullptr) {
        m_ledVuMeter->setLevelPercent(0);
        m_ledVuMeter->setDbText(QStringLiteral("-inf dB"));
    }
    if (ui->lblAudioLevelDb != nullptr) ui->lblAudioLevelDb->setText("-inf dB");
    if (m_lblVuMeterDb != nullptr) m_lblVuMeterDb->setText("-inf dB");
    ui->lblEstimatedFrequency->setText(uiText("frequency_idle", "Freq: -- Hz"));

    if (m_radioTelescopeScanActive) {
        stopRadioTelescopeScan(false);
    }

    if ((m_rxAudioRecordingActive || !m_pendingRxRecordingPath.isEmpty()) &&
        m_rxAudioRecorder != nullptr) {
        QMetaObject::invokeMethod(m_rxAudioRecorder, "stopRecording",
                                  Qt::QueuedConnection);
    }
    m_pendingRxRecordingPath.clear();
    updateRxAudioRecordingActions();

    appendLog("RX stopped.");

    if (!m_pendingModeName.isEmpty()) {
        finishPendingModeChange();
    }
}

void MainWindow::handleAudioError(const QString &message)
{
    setReceiverRunning(false);
    if ((m_rxAudioRecordingActive || !m_pendingRxRecordingPath.isEmpty()) &&
        m_rxAudioRecorder != nullptr) {
        QMetaObject::invokeMethod(m_rxAudioRecorder, "stopRecording",
                                  Qt::QueuedConnection);
    }
    m_pendingRxRecordingPath.clear();
    updateRxAudioRecordingActions();
    appendLog("Audio error: " + message);
}

void MainWindow::handleAudioLevel(int percent, double db, double rms)
{
    Q_UNUSED(rms)

    if (ui->progressAudioLevel != nullptr) {
        ui->progressAudioLevel->setValue(percent);
    }
    const QString dbText = db <= -119.0
                           ? QStringLiteral("-inf dB")
                           : QStringLiteral("%1 dB").arg(db, 0, 'f', 1);
    if (m_ledVuMeter != nullptr) {
        m_ledVuMeter->setLevelPercent(percent);
        m_ledVuMeter->setDbText(dbText);
    }

    if (ui->lblAudioLevelDb != nullptr) {
        ui->lblAudioLevelDb->setText(dbText);
    }
    if (m_lblVuMeterDb != nullptr) {
        m_lblVuMeterDb->setText(dbText);
    }
}

void MainWindow::handleWaterfallFrequencyChordClicked(double frequencyHz)
{
    if (m_txRunning || m_offlineAnalysisActive || ui == nullptr || ui->cmbMode == nullptr ||
        ui->cmbMode->currentText() != CwDecoder::modeName() || m_spinCwTxToneHz == nullptr) {
        return;
    }

    const int roundedHz = qBound(m_spinCwTxToneHz->minimum(),
                                 static_cast<int>(qRound(frequencyHz)),
                                 m_spinCwTxToneHz->maximum());
    m_spinCwTxToneHz->setValue(roundedHz);
    // valueChanged owns persistence, marker refresh and TX preview through the
    // same linear CW settings path used by direct editing.
    appendLog(uiText("log.cw_tx_from_waterfall", "CW TX tone from waterfall: %1 Hz.").arg(roundedHz));
}


void MainWindow::handleDominantFrequency(double frequencyHz, double levelDb)
{
    if (frequencyHz <= 0.0) {
        ui->lblEstimatedFrequency->setText(uiText("frequency_idle", "Freq: -- Hz"));
        return;
    }

    ui->lblEstimatedFrequency->setText(
        QString("Freq: %1 Hz / %2 dB")
            .arg(frequencyHz, 0, 'f', 0)
            .arg(levelDb, 0, 'f', 1)
        );
}

void MainWindow::handleWeatherFaxStatus(const QString &status)
{
    if (ui->lblDecoderState == nullptr) {
        return;
    }
    ui->lblDecoderState->setText(status);
    ui->lblDecoderState->setToolTip(status);
}

void MainWindow::handleWeatherFaxToneRangeUpdated(double blackHz, double whiteHz)
{
    const int blackValue = qBound(
        ui->spinFaxBlackHz->minimum(),
        static_cast<int>(qRound(blackHz)),
        ui->spinFaxBlackHz->maximum()
        );
    const int whiteValue = qBound(
        ui->spinFaxWhiteHz->minimum(),
        static_cast<int>(qRound(whiteHz)),
        ui->spinFaxWhiteHz->maximum()
        );

    const QSignalBlocker blockBlack(ui->spinFaxBlackHz);
    const QSignalBlocker blockWhite(ui->spinFaxWhiteHz);

    ui->spinFaxBlackHz->setValue(blackValue);
    ui->spinFaxWhiteHz->setValue(whiteValue);

    m_settings.weatherFaxBlackHz = blackValue;
    m_settings.weatherFaxWhiteHz = whiteValue;

    updateWaterfallMarkers();
}

void MainWindow::handleWeatherFaxImageCompleted(const QImage &image, const QString &reason)
{
    SessionDiagnostics::instance().record("rx.image.completed",{{"mode","WEFAX"},{"width",image.width()},{"height",image.height()},{"reason",reason}});
    appendLog("MeteoFax image complete: " + reason);

    if (!ui->chkFaxAutoSave->isChecked()) {
        appendLog("Auto-save disabled; completed image kept on screen.");
        return;
    }

    applyWeatherFaxSettings();

    const QString fileName = makeWeatherFaxAutoSaveFileName();

    if (!saveWeatherFaxImageToFile(FaxImageWidget::rotateLines(image, m_spinFaxLineStart != nullptr ? m_spinFaxLineStart->value() : 0), fileName)) {
        QMessageBox::warning(this,
                             M3I18n::text(QStringLiteral("Auto-save PNG failed")),
                             M3I18n::text(QStringLiteral("Unable to auto-save the completed MeteoFax image.")));
        return;
    }

    appendLog("MeteoFax auto-save complete; decoder is waiting for the next start tone.");
}

void MainWindow::handleSstvImageCompleted(const QImage &image, const QString &reason)
{
    SessionDiagnostics::instance().record("rx.image.completed",{{"mode","SSTV"},{"width",image.width()},{"height",image.height()},{"reason",reason}});
    if(m_shutdownInProgress || m_runtimeShutdownComplete)return;
    Q_UNUSED(image)

    appendLog("SSTV image complete: " + reason);
}

void MainWindow::handleWeatherFaxLinePresetChanged(int index)
{
    if (index < 0) {
        return;
    }

    const QString key = ui->cmbFaxLinePreset->itemData(index).toString();
    const FaxLinePreset preset = presetByKey(key);

    if (preset.key == "CUSTOM") {
        applyWeatherFaxSettings();
        return;
    }

    const QSignalBlocker blockLpm(ui->cmbFaxLpm);
    const QSignalBlocker blockBlack(ui->spinFaxBlackHz);
    const QSignalBlocker blockWhite(ui->spinFaxWhiteHz);
    const QSignalBlocker blockLines(ui->spinFaxImageLines);

    const int lpmIndex = ui->cmbFaxLpm->findText(QString::number(preset.lpm));

    if (lpmIndex >= 0) {
        ui->cmbFaxLpm->setCurrentIndex(lpmIndex);
    }

    ui->spinFaxBlackHz->setValue(preset.blackHz);
    ui->spinFaxWhiteHz->setValue(preset.whiteHz);
    m_settings.weatherFaxImageLines = preset.lines;
    ui->spinFaxImageLines->setValue(preset.lines);
    ui->cmbFaxLinePreset->setToolTip(preset.details);
    ui->cmbFaxLinePreset->setStatusTip(preset.details);

    appendLog("MeteoFax station preset: " + preset.label + " - " + preset.details);

    applyWeatherFaxSettings();
}

void MainWindow::browseWeatherFaxOutputFolder()
{
    const QString currentFolder = ui->editFaxOutputFolder->text().trimmed().isEmpty()
                                      ? defaultWeatherFaxOutputFolder()
                                      : ui->editFaxOutputFolder->text().trimmed();

    const QString folder = QFileDialog::getExistingDirectory(
        this,
        M3I18n::text(QStringLiteral("Select MeteoFax output folder")),
        currentFolder
        );

    if (folder.isEmpty()) {
        return;
    }

    ui->editFaxOutputFolder->setText(folder);
    applyWeatherFaxSettings();
}

void MainWindow::handleFaxImageZoomChanged(int percent, bool fitMode)
{
    if (fitMode) {
        ui->lblFaxZoomStatus->setText(
            uiText("fax_zoom_fit_hint_v2", "Zoom: fit. Mouse wheel over the image zooms in; then drag to pan."));
        return;
    }

    ui->lblFaxZoomStatus->setText(
        uiText("fax_zoom_percent_hint_v2", "Zoom: %1%. Mouse wheel zooms; drag pans when the image is larger than the view (hand cursor).").arg(percent));
}


// -----------------------------------------------------------------------------
// TX image preparation
// -----------------------------------------------------------------------------






void MainWindow::browseSstvOutputFolder()
{
    const QString folder=QFileDialog::getExistingDirectory(this,
        uiText("sstv_choose_folder", "Choose received-image folder"),m_settings.sstvOutputFolder);
    if(folder.isEmpty())return;
    m_settings.sstvOutputFolder=QDir::cleanPath(folder);
    m_editSstvOutputFolder->setText(m_settings.sstvOutputFolder);
    m_editSstvOutputFolder->setToolTip(m_settings.sstvOutputFolder);
    m_sstvImageArchive->configure(m_settings.sstvAutoSave,m_settings.sstvOutputFolder);
    m_sstvArchiveStatus=0;m_sstvArchiveDetail.clear();refreshSstvArchiveStatus();
    savePersistentSettings();
}

void MainWindow::openSstvOutputFolder()
{
    const QString folder=m_settings.sstvOutputFolder;
    if(!QDir(folder).exists()) {
        m_sstvArchiveStatus=4;refreshSstvArchiveStatus();return;
    }
    if(!QDesktopServices::openUrl(QUrl::fromLocalFile(folder))) {
        m_sstvArchiveStatus=5;refreshSstvArchiveStatus();
    }
}

void MainWindow::refreshSstvArchiveStatus()
{
    if(!m_lblSstvArchiveStatus)return;
    QString text;
    switch(m_sstvArchiveStatus) {
    case 1:text=uiText("sstv_save_pending", "Saving received image...");break;
    case 2:text=uiText("sstv_saved", "Saved: %1").arg(QFileInfo(m_sstvArchiveDetail).fileName());break;
    case 3:text=uiText("sstv_save_failed", "Image not saved: %1").arg(m_sstvArchiveDetail);break;
    case 4:text=uiText("sstv_folder_pending", "The folder is created when the first image is saved.");break;
    case 5:text=uiText("sstv_folder_open_failed", "Unable to open the received-image folder.");break;
    default:text=m_settings.sstvAutoSave?uiText("sstv_save_ready", "Ready to save completed images."):uiText("sstv_save_off", "Automatic saving is off.");break;
    }
    m_lblSstvArchiveStatus->setText(text);
    m_lblSstvArchiveStatus->setToolTip(m_sstvArchiveDetail);
}
