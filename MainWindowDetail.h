#pragma once
// Helpers of MainWindow shared by mainwindow.cpp and the files split off it (FtDecodeTableUi.cpp and others).
// Moved unchanged out of the anonymous namespace of mainwindow.cpp; only "inline" was added.

#include "modems/ft8/FtDecodedText.h"
#include "widgets/QsoMapWidget.h"

#include <QColor>
#include <QString>
#include <QStringList>
#include <Qt>

namespace m3mw {

inline const QRegularExpression kRegexNotCallsignChars(QStringLiteral("[^A-Z0-9/]+"));

inline const QRegularExpression kRegexDigit(QStringLiteral("\\d"));

inline const QRegularExpression kRegexRReportWord(QStringLiteral("\\bR[+-]?[0-9]{2}\\b"));

inline const QRegularExpression kRegexReportWord(QStringLiteral("\\b[+-]?[0-9]{2}\\b"));

inline const QRegularExpression kRegexWhitespaceRun(QStringLiteral("\\s+"));

inline const QRegularExpression kRegexGridCi(QStringLiteral("^[A-R]{2}[0-9]{2}([A-X]{2})?$"), QRegularExpression::CaseInsensitiveOption);

inline const QRegularExpression kRegexReport(QStringLiteral("^[+-]\\d{2}$"));

inline const QRegularExpression kRegexRReport(QStringLiteral("^R[+-]\\d{2}$"));

inline const QRegularExpression kRegexTrailingRReport(QStringLiteral("\\sR[+-]\\d{2}$"));

inline const QRegularExpression kRegexContestLocator(QStringLiteral("^[A-R]{2}\\d{2}(?:[A-X]{2})?$"));

inline const QRegularExpression kRegexContestRst(QStringLiteral("^[1-5][1-9][1-9]$"));

inline const QRegularExpression kRegexContestSerial(QStringLiteral("^\\d{1,6}$"));

inline const QRegularExpression kRegexContestZone(QStringLiteral("^\\d{1,2}$"));

inline const QRegularExpression kRegexContestYear(QStringLiteral("^(?:19|20)?\\d{2}$"));

inline const QRegularExpression kRegexContestTime(QStringLiteral("^\\d{4}$"));

inline const QRegularExpression kRegexContestAge(QStringLiteral("^\\d{1,3}$"));

inline const QRegularExpression kRegexContestName(QStringLiteral("^[A-Z]{2,12}$"));

// Waterfall FFT resolution per mode (DspEngine::setTargetBinHz); 0 = default.
inline double waterfallTargetBinHz(const QString &modeName)
{
    if (modeName == QStringLiteral("FT8")) return 1.5;  // ~JTDX/WSJT-X FT8 wide graph
    if (modeName == QStringLiteral("FT4")) return 3.0;  // shorter symbols, wider tones
    // WSPR: tones 1.46 Hz apart, a signal is about 6 Hz wide; 65536 points at
    // 48 kHz (0.73 Hz) over 600 Hz give a bin per one or two pixels.
    if (WsprMode::isMode(modeName)) return 0.7;
    return 0.0;
}

// Waterfall settings key of a mode (Settings > Appearance > Waterfall).
inline QString waterfallModeKey(const QString &modeName)
{
    if (RadioTelescopeMode::isMode(modeName)) return QStringLiteral("RT");
    return M3StandardFrequencies::listModeForName(modeName);
}

// T/R period whose starts the waterfall marks with a line and the UTC; 0 = none.
inline int waterfallPeriodMs(const QString &modeName)
{
    if (modeName == QStringLiteral("FT8")) return 15000;
    if (modeName == QStringLiteral("FT4")) return 7500;
    if (WsprMode::isMode(modeName)) return 120000;
    return 0;
}

// FT TX timing ownership. CAT/PTT is deliberately armed during the quiet tail
// of the preceding RX slot. Automatic plans require
// the full waveform plus the final guard to fit; an explicit operator action
// may instead resume at the sample position of the current UTC period.
constexpr int kFtPttPrearmLeadMs = M3FtTiming::pttPrearmLeadMs;

constexpr int kFtLateStartPreparationMs = M3FtTiming::lateStartPreparationMs;

constexpr int kFtSlotEndGuardMs = M3FtTiming::slotEndGuardMs;

constexpr int kFtMinimumLatePartialToneMs = 600;

inline int latestFtFullFrameArmMs(const Ft8Mode::Profile &profile)
{
    return M3FtTiming::latestFullFrameArmMs(profile.slotMs, profile.signalMs);
}

inline int latestFtManualPartialStartMs(const Ft8Mode::Profile &profile)
{
    const int nominalDelay = profile.shortLabel == QStringLiteral("FT4") ? 300 : 500;
    return qMax(0, qMin(profile.slotMs-kFtSlotEndGuardMs,
                        nominalDelay+profile.signalMs)-kFtMinimumLatePartialToneMs);
}

inline int latestFtManualPartialArmMs(const Ft8Mode::Profile &profile)
{
    return qMax(0, latestFtManualPartialStartMs(profile)-kFtLateStartPreparationMs);
}

inline void hardenPopupMenuForFullscreen(QMenu *menu)
{
    if (menu == nullptr) {
        return;
    }

#if defined(Q_OS_LINUX)
    // This workaround exists only for true frameless fullscreen on selected
    // X11/Wayland window managers.  Applying WindowStaysOnTop/Frameless to a
    // native Windows QMenu can leave the menu behind a maximized top-level
    // window or make it lose activation, which made the Mode menu appear
    // unusable until the operator restored the window.  Windows and macOS keep
    // Qt's native popup flags untouched.
    menu->setWindowFlags(menu->windowFlags() | Qt::Popup | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    QObject::connect(menu, &QMenu::aboutToShow, menu, [menu]() {
        QTimer::singleShot(0, menu, [menu]() {
            if (menu != nullptr) {
                menu->raise();
                menu->activateWindow();
            }
        });
    });
#else
    Q_UNUSED(menu)
#endif
}

inline QString catSettingsKey(const AppSettings &s)
{
    return QStringList{
        s.hamlibCatEnabled ? QStringLiteral("cat1") : QStringLiteral("cat0"),
        s.hamlibPttEnabled ? QStringLiteral("ptt1") : QStringLiteral("ptt0"),
        QString::number(s.hamlibRigModel), s.hamlibRigPath, s.hamlibSerialPath, s.hamlibTcpAddress,
        QString::number(s.hamlibBaudRate), QString::number(s.hamlibDataBits), QString::number(s.hamlibStopBits),
        s.hamlibHandshake, s.hamlibForceDtr, s.hamlibForceRts, QString::number(s.hamlibPollIntervalMs),
        s.hamlibTxAudioRoute, s.hamlibTransmitAudioSource, s.pttMethod, s.pttPortName
    }.join(QStringLiteral("\x1f"));
}

inline QString rotatorSettingsKey(const AppSettings &s)
{
    QStringList parts;
    parts << (s.rotatorEnabled ? QStringLiteral("1") : QStringLiteral("0"))
          << (s.rotatorAutoConnect ? QStringLiteral("1") : QStringLiteral("0"))
          << (s.rotatorTrackSelectedQso ? QStringLiteral("1") : QStringLiteral("0"))
          << (s.rotatorTrackOnlyWhenQsoActive ? QStringLiteral("1") : QStringLiteral("0"))
          << QString::number(s.rotatorActiveProfile);
    for (int i = 0; i < 3; ++i) {
        const auto &p = s.rotatorProfiles[i];
        parts << p.label << p.bandsCsv << p.peakSearchAlgorithm << QString::number(p.hamlibModel)
              << p.path << QString::number(p.baudRate) << QString::number(p.pollIntervalMs)
              << (p.useElevation ? QStringLiteral("1") : QStringLiteral("0"))
              << (p.overlap ? QStringLiteral("1") : QStringLiteral("0"))
              << p.azimuthGeometryPreset << QString::number(p.azimuthStopDeg, 'f', 3)
              << (p.autoReverseOnStall ? QStringLiteral("1") : QStringLiteral("0"))
              << QString::number(p.noMovementTimeoutMs) << QString::number(p.noMovementThresholdDeg, 'f', 3)
              << QString::number(p.parkAzimuth, 'f', 3) << QString::number(p.parkElevation, 'f', 3)
              << QString::number(p.targetToleranceDeg) << QString::number(p.antennaBeamWidthDeg, 'f', 3)
              << QString::number(p.azimuthMinDeg, 'f', 3) << QString::number(p.azimuthMaxDeg, 'f', 3)
              << QString::number(p.elevationMinDeg, 'f', 3) << QString::number(p.elevationMaxDeg, 'f', 3)
              << QString::number(p.azimuthMsPerDeg, 'f', 3) << QString::number(p.elevationMsPerDeg, 'f', 3)
              << QString::number(p.startupDelayMs) << QString::number(p.settleDelayMs)
              << QString::number(p.txGuardMarginMs);
        for (const auto &b : p.bandSettings) {
            parts << b.band << (b.enabled ? QStringLiteral("1") : QStringLiteral("0"))
                  << QString::number(b.azimuthSearchSpanDeg, 'f', 3)
                  << QString::number(b.elevationSearchSpanDeg, 'f', 3)
                  << (b.autoPeakEnabled ? QStringLiteral("1") : QStringLiteral("0"));
        }
    }
    return parts.join(QStringLiteral("\x1f"));
}

inline bool uiAppearanceSettingsChanged(const AppSettings &a, const AppSettings &b)
{
    return a.uiTheme != b.uiTheme || a.uiUseThemeFont != b.uiUseThemeFont ||
           a.uiFontFamily != b.uiFontFamily || a.uiFontPointSize != b.uiFontPointSize;
}

inline bool decodeTableSettingsChanged(const AppSettings &a, const AppSettings &b)
{
    return a.decodeTablePreset != b.decodeTablePreset ||
           a.decodeTableFontFamily != b.decodeTableFontFamily ||
           a.decodeTableFontPointSize != b.decodeTableFontPointSize ||
           a.decodeTableRowHeightPx != b.decodeTableRowHeightPx;
}

constexpr int kFtRowRedOutlineRole = Qt::UserRole + 427;

constexpr int kFtOriginalMessageRole = Qt::UserRole + 428;

constexpr int kFtPresentationOnlyRole = Qt::UserRole + 429;

constexpr int kFtDecodeRole = Qt::UserRole + 430;

constexpr int kFtWorkedRole = Qt::UserRole + 431;      // station already in the log

constexpr int kFtLastQsoUtcRole = Qt::UserRole + 432;  // its latest QSO (UTC)

constexpr int kFtSlotSeparatorRole = Qt::UserRole + 433;  // "──── 2m ────" row (band)

constexpr int kFtLogPendingSinceRole = Qt::UserRole + 434; // logbook status asked at (ms since epoch), 0 = known

constexpr int kFtLastLogStatusRole = Qt::UserRole + 439;   // last logbook answer of the row, kept while it is asked again

constexpr int kFtLogbookRecentHours = 24;            // logbook lookup "recent" window (diagnostics only)

constexpr int kFtCountryPrefixRole = Qt::UserRole + 435;   // DXCC primary prefix of the station (cty.dat)

constexpr int kFtWatchedRole = Qt::UserRole + 436;         // station is on the watch list

constexpr int kFtContinentRole = Qt::UserRole + 437;       // cty.dat continent of the station
constexpr int kFtLogKeyRole = Qt::UserRole + 440;          // logbook query key of the row's station (FtLogbookLookup)

// With the "worked" filter on, a new row stays hidden while its logbook status
// is pending, so it does not flash up and vanish again; after this time it is
// shown anyway (logbook slow or unavailable).
constexpr qint64 kFtLogPendingHideMs = 2500;

constexpr int kFtRxFocusHz = 10;   // lines within this distance of the RX marker pass every view filter (WSJT-X Rx window)

inline QString normalizeFtFilterCall(QString call)
{
    call = call.trimmed().toUpper();
    call.remove(kRegexNotCallsignChars);
    return call;
}

inline QColor mmColourFromSetting(const QString &name, const QColor &fallback)
{
    const QColor colour(name);
    return colour.isValid() ? colour : fallback;
}

inline double bpskSymbolRateForVariant(const QString &variant)
{
    const QString v = variant.trimmed().toUpper();
    if (v.endsWith(QStringLiteral("1000"))) {
        return 1000.0;
    }
    if (v.endsWith(QStringLiteral("500"))) {
        return 500.0;
    }
    if (v.endsWith(QStringLiteral("250"))) {
        return 250.0;
    }
    if (v.endsWith(QStringLiteral("125"))) {
        return 125.0;
    }
    if (v.endsWith(QStringLiteral("63"))) {
        return 62.5;
    }
    return 31.25;
}

inline bool pskVariantIsQpsk(const QString &variant)
{
    return variant.trimmed().toUpper().startsWith(QStringLiteral("QPSK"));
}

inline int safeDocumentEndPosition(QTextDocument *document)
{
    if (document == nullptr) {
        return 0;
    }
    QTextCursor cursor(document);
    cursor.movePosition(QTextCursor::End);
    return qMax(0, cursor.position());
}

inline bool moveCursorToDocumentPosition(QTextCursor &cursor, int position)
{
    const int target = qMax(0, position);
    cursor.clearSelection();
    cursor.movePosition(QTextCursor::Start);
    int remaining = target;
    while (remaining > 0) {
        const int step = qMin(remaining, 256);
        if (!cursor.movePosition(QTextCursor::Right, QTextCursor::MoveAnchor, step)) {
            return false;
        }
        remaining -= step;
    }
    return true;
}

inline bool selectDocumentRange(QTextCursor &cursor, int start, int end)
{
    if (end <= start) {
        cursor.clearSelection();
        return false;
    }
    if (!moveCursorToDocumentPosition(cursor, start)) {
        return false;
    }
    int remaining = end - start;
    while (remaining > 0) {
        const int step = qMin(remaining, 256);
        if (!cursor.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor, step)) {
            cursor.clearSelection();
            return false;
        }
        remaining -= step;
    }
    return true;
}

inline QString ft8StatusColour(const QString &state)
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

inline QString htmlEscaped(const QString &text)
{
    QString out = text;
    out.replace(QChar('&'), QStringLiteral("&amp;"));
    out.replace(QChar('<'), QStringLiteral("&lt;"));
    out.replace(QChar('>'), QStringLiteral("&gt;"));
    return out;
}

/**
 * @brief Builds a shorter display name for long PulseAudio/ALSA device names.
 *
 * Purpose:
 * - Keep combo boxes readable.
 * - Preserve the original backend name in itemData().
 */
inline QString friendlyAudioName(const QString &backendName)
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

inline QList<FaxLinePreset> weatherFaxLinePresets()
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

inline FaxLinePreset presetByKey(const QString &key)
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
struct RttyPreset
{
    QString key;
    QString label;
    double baud = 45.45;
    int shiftHz = 170;
    int markHz = 2125;
    bool reverse = false;
    QString details;
};

inline QList<RttyPreset> rttyPresets()
{
    return {
        {
            "HAM_45_170_HIGH",
            "Amateur 45.45 / 170 / high",
            45.45,
            170,
            2125,
            false,
            "Common amateur HF AFSK RTTY: 45.45 baud, 170 Hz shift, high tones 2125/2295 Hz."
        },
        {
            "HAM_45_170_LOW",
            "Amateur 45.45 / 170 / low",
            45.45,
            170,
            1275,
            false,
            "Low-tone AFSK RTTY: 45.45 baud, 170 Hz shift, tones 1275/1445 Hz."
        },
        {
            "EU_50_170_HIGH",
            "50 baud / 170 / high",
            50.0,
            170,
            2125,
            false,
            "50 baud, 170 Hz shift, high tones. Useful for many utility and test recordings."
        },
        {
            "WIDE_50_425_HIGH",
            "50 baud / 425 / high",
            50.0,
            425,
            2125,
            false,
            "50 baud, 425 Hz shift. Wider-shift utility-style RTTY."
        },
        {
            "DWD_50_450_HIGH",
            "DWD weather 50 / 450 / high",
            50.0,
            450,
            2125,
            false,
            "Deutscher Wetterdienst maritime weather RTTY: 50 baud, 450 Hz shift, tones 2125/2575 Hz. Frequencies in Settings → Frequencies (RTTY, outside the amateur bands)."
        },
        {
            "WIDE_75_425_HIGH",
            "75 baud / 425 / high",
            75.0,
            425,
            2125,
            false,
            "75 baud, 425 Hz shift. Faster RTTY mode for stronger channels."
        },
        {
            "WIDE_100_850_HIGH",
            "100 baud / 850 / high",
            100.0,
            850,
            2125,
            false,
            "100 baud, 850 Hz shift. Wide and fast compatibility/test mode."
        },
        {
            "CUSTOM",
            "Custom / manual",
            45.45,
            170,
            2125,
            false,
            "Manual RTTY settings. Adjust baud, shift, mark tone and reverse polarity by hand."
        }
    };
}

inline RttyPreset rttyPresetByKey(const QString &key)
{
    for (const RttyPreset &preset : rttyPresets()) {
        if (preset.key == key) {
            return preset;
        }
    }

    return rttyPresets().first();
}

/**
 * @brief Returns a single-line hint that cannot grow beyond the useful hover area.
 *
 * The complete explanation remains available through What's This. Tooltips and
 * the status bar are operational hints, not a second copy of the manual.
 */
inline QString compactHelpHint(const QString &text)
{
    QString hint = text.simplified();
    constexpr int kMaximumHintCharacters = 132;
    if (hint.size() <= kMaximumHintCharacters) {
        return hint;
    }

    int cut = hint.lastIndexOf(QLatin1Char(' '), kMaximumHintCharacters - 1);
    if (cut < kMaximumHintCharacters / 2) {
        cut = kMaximumHintCharacters - 1;
    }
    return hint.left(cut).trimmed() + QChar(0x2026);
}

/**
 * @brief Applies compact hover/status help and preserves full context help.
 */
inline void setHelpText(QWidget *widget, const QString &text)
{
    if (widget == nullptr) {
        return;
    }

    // Help texts are looked up by their English source (text.<source> keys);
    // the hint is shortened after translation.  The source stays on the
    // widget, so a language change translates it again (translateObjectTree).
    // Callers often pass uiText(...) already translated; keep its English source.
    const QString source = M3I18n::sourceText(text);
    widget->setProperty("i18nHelpSource", source);
    const QString translated = M3I18n::text(source);
    const QString hint = compactHelpHint(translated);
    widget->setToolTip(hint);
    widget->setStatusTip(hint);
    widget->setWhatsThis(translated);
}

/**
 * @brief Makes ordinary tooltips available through the old-school What's This help mode too.
 */
inline void promoteToolTipsToContextHelp(QWidget *root)
{
    if (root == nullptr) {
        return;
    }

    const QList<QWidget *> widgets = root->findChildren<QWidget *>();
    for (QWidget *widget : widgets) {
        if (widget == nullptr) {
            continue;
        }
        const QString tip = widget->toolTip().trimmed();
        if (!tip.isEmpty()) {
            if (widget->statusTip().trimmed().isEmpty()) {
                widget->setStatusTip(tip);
            }
            if (widget->whatsThis().trimmed().isEmpty()) {
                widget->setWhatsThis(tip);
            }
        }
    }
}

struct ParsedFt8Message
{
    QString text;
    QStringList parts;
    QString firstCall;
    QString secondCall;
    QString senderCall;
    QString grid;
    QString report;
    QString contestExchange;
    bool cq = false;
    bool addressedToMe = false;
    bool final73 = false;
    bool rr73 = false;
    bool rrr = false;
    bool contestExchangeLike = false;
    bool contestAck = false;
};

inline bool isFt8CallsignToken(const QString &token)
{
    return FtDecodedText::isCallsign(token);
}

inline bool isFt8AckLikeGridTrap(const QString &token)
{
    return FtDecodedText::isAckLikeGridTrap(token);
}

inline bool isFt8GridToken(const QString &token)
{
    return FtDecodedText::isGrid(token);
}

inline QString cleanFt8Report(QString report)
{
    return FtDecodedText::cleanReport(report);
}

inline QString formatFt8SignalReport(int snrDb, bool acknowledged)
{
    return FtDecodedText::formatSignalReport(snrDb, acknowledged);
}

inline ParsedFt8Message parseFt8MessageText(const QString &message, const QString &myCall)
{
    const FtDecodedText::ParsedMessage common = FtDecodedText::parse(message, myCall);

    ParsedFt8Message parsed;
    parsed.text = common.cleanText;
    parsed.parts = common.parts;
    parsed.firstCall = common.firstCall;
    parsed.secondCall = common.secondCall;
    parsed.senderCall = common.senderCall;
    parsed.grid = common.grid;
    parsed.report = common.report;
    parsed.contestExchange = common.contestExchange;
    parsed.cq = common.cq;
    parsed.addressedToMe = common.addressedToMe;
    parsed.final73 = common.final73;
    parsed.rr73 = common.rr73;
    parsed.rrr = common.rrr;
    parsed.contestExchangeLike = common.contestExchangeLike;
    parsed.contestAck = common.contestAck;
    return parsed;
}

// "X Y RR73" / "X Y 73" of two other stations: Y ends his QSO and is free (answered like a CQ by Auto mode,
// as "call the station ending a QSO" in WSJT-X/JTDX). Empty for anything else, also for lines to me, double messages and
// an unresolved hash as sender (an unresolved partner does not matter: the sender is a full call).
inline QString ft8QsoEndSender(const ParsedFt8Message &parsed)
{
    if (parsed.cq || parsed.addressedToMe || parsed.rrr || !(parsed.rr73 || parsed.final73)) return QString();
    if (parsed.parts.size() != 3 || parsed.text.contains(QLatin1Char(';'))) return QString();
    const QString last = parsed.parts.at(2);
    if (last != QStringLiteral("RR73") && last != QStringLiteral("73")) return QString();
    const QString sender = parsed.senderCall.trimmed().toUpper();
    if (sender.isEmpty() || !FtDecodedText::isCallsign(sender) || sender != parsed.parts.at(1)) return QString();
    return sender;
}

// The number of a standard message as WSJT-X/JTDX show it: Tx1 locator, Tx2 report, Tx3 R-report, Tx4 RR73, Tx5 73,
// Tx6 CQ (m³'s message index 0 is the CQ).
inline int ftTxNumber(int messageIndex)
{
    return messageIndex == 0 ? 6 : messageIndex;
}

inline bool isFt8CqMessage(const QString &message)
{
    return message.trimmed().toUpper().startsWith(QStringLiteral("CQ "));
}

inline QString ft8CqCallsignFromMessage(const ParsedFt8Message &parsed)
{
    if (!parsed.cq) {
        return QString();
    }

    for (const QString &part : parsed.parts) {
        if (part == QStringLiteral("CQ") || part.size() <= 2) {
            continue;
        }
        // FT8 allows directed CQs such as "CQ DX", "CQ NA" and "CQ POTA".
        // The first actual callsign after any such qualifier is the station to
        // label on the waterfall.
        if (isFt8CallsignToken(part)) {
            return part;
        }
    }

    return parsed.firstCall;
}

inline bool isFt8DirectReplyToMyCall(const ParsedFt8Message &parsed, const QString &myCall)
{
    const QString my = myCall.trimmed().toUpper();
    if (my.isEmpty() || parsed.cq || !parsed.addressedToMe || parsed.senderCall.isEmpty()) {
        return false;
    }

    return !FtDecodedText::callMatches(parsed.senderCall, my);
}

struct Ft8DecodeDisplayInfo
{
    QString callsign;
    QString locator;
    QString country;
    QString countryDxcc;
    QString countryTooltip;
};

inline QString ft8PrimaryCallsignForDisplay(const ParsedFt8Message &parsed, const QString &myCall)
{
    QString call;
    if (parsed.cq) {
        call = ft8CqCallsignFromMessage(parsed);
    } else if (!parsed.senderCall.isEmpty()) {
        call = parsed.senderCall;
    }

    if (call.isEmpty()) {
        const QString my = myCall.trimmed().toUpper();
        for (const QString &part : parsed.parts) {
            if (part == QStringLiteral("CQ") || FtDecodedText::callMatches(part, my)) {
                continue;
            }
            if (isFt8CallsignToken(part)) {
                call = part;
                break;
            }
        }
    }
    return call.trimmed().toUpper();
}

inline QStringList ft8HighlightCandidateCallsigns(const ParsedFt8Message &parsed, const QString &myCall)
{
    const QString my = myCall.trimmed().toUpper();
    QStringList calls;
    auto addCall = [&](QString call) {
        call = call.trimmed().toUpper();
        if (call.isEmpty() || !isFt8CallsignToken(call) || FtDecodedText::callMatches(call, my)) {
            return;
        }
        for (const QString &existing : calls) {
            if (FtDecodedText::callMatches(existing, call)) {
                return;
            }
        }
        calls << call;
    };

    if (parsed.cq) {
        addCall(ft8CqCallsignFromMessage(parsed));
    }
    addCall(parsed.senderCall);
    addCall(parsed.firstCall);
    addCall(parsed.secondCall);
    addCall(ft8PrimaryCallsignForDisplay(parsed, myCall));
    for (const QString &part : parsed.parts) {
        addCall(part);
    }
    return calls;
}

inline bool ft8GridIsDisplaySafe(const ParsedFt8Message &parsed)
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

inline QString ft8MaidenheadGrid4(const QString &grid)
{
    return QsoMapWidget::maidenheadGrid4(grid);
}

inline bool ft8MaidenheadToLonLat(const QString &grid, QPointF *lonLat)
{
    return QsoMapWidget::maidenheadToLonLat(grid, lonLat);
}

inline double ft8DistanceKm(const QPointF &aLonLat, const QPointF &bLonLat)
{
    return QsoMapWidget::distanceKm(aLonLat, bLonLat);
}

inline Ft8DecodeDisplayInfo makeFt8DecodeDisplayInfo(const ParsedFt8Message &parsed,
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

// Headless test runs (offscreen/minimal platform) share settings.m3cfg with the
// operator's build; they must neither change nor follow the remembered session.
inline bool sessionMemoryEnabled()
{
    const QString platform = QGuiApplication::platformName();
    return platform != QLatin1String("offscreen") && platform != QLatin1String("minimal");
}

inline QString rttyContestCleanToken(QString token)
{
    token = token.trimmed().toUpper();
    while (!token.isEmpty() && !token.front().isLetterOrNumber() && token.front() != QLatin1Char('+') && token.front() != QLatin1Char('-')) {
        token.remove(0, 1);
    }
    while (!token.isEmpty() && !token.back().isLetterOrNumber()) {
        token.chop(1);
    }
    return token;
}

inline bool rttyContestRegexMatches(const QString &pattern, const QString &value)
{
    if (pattern.trimmed().isEmpty()) {
        return false;
    }
    const QRegularExpression re(pattern, QRegularExpression::CaseInsensitiveOption);
    return re.isValid() && re.match(value.trimmed().toUpper()).hasMatch();
}

inline QString rttyContestCallArea(const QString &call)
{
    const QString normalized = AdifLogbook::normalizeCallsign(call);
    const QStringList pieces = normalized.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    QString base = pieces.isEmpty() ? normalized : pieces.first();

    const QRegularExpression prefixRe(QStringLiteral("^([A-Z0-9]*?\\d)"));
    auto prefixOf = [&prefixRe](const QString &value) {
        const QRegularExpressionMatch match = prefixRe.match(value);
        return match.hasMatch() ? match.captured(1) : QString();
    };

    QString prefix = prefixOf(base);
    // Portable calls such as K5DJ/1, YB1AR/2 or W1ABC/KH6 must use
    // the actual operating call area. This is generic contest plumbing,
    // not a contest-specific exception.
    if (pieces.size() > 1) {
        for (int i = 1; i < pieces.size(); ++i) {
            const QString suffix = pieces.at(i).trimmed().toUpper();
            if (suffix.size() == 1 && suffix.at(0).isDigit() && !prefix.isEmpty()) {
                const int lastDigit = prefix.lastIndexOf(kRegexDigit);
                if (lastDigit >= 0) {
                    prefix[lastDigit] = suffix.at(0);
                }
                return prefix;
            }
            const QString suffixPrefix = prefixOf(suffix);
            if (!suffixPrefix.isEmpty() && suffix.size() <= 5) {
                return suffixPrefix;
            }
        }
    }
    return !prefix.isEmpty() ? prefix : base.left(3);
}

inline QString rttyContestPeriodId(const RttyContestProfile &profile, const QDateTime &utc)
{
    if (!utc.isValid()) {
        return QString();
    }
    const QDateTime instant = utc.toUTC();
    for (const RttyContestPeriodRule &period : profile.periods) {
        QDateTime start = QDateTime::fromString(period.startUtc, Qt::ISODate);
        QDateTime end = QDateTime::fromString(period.endUtc, Qt::ISODate);
        if (!start.isValid() || !end.isValid()) {
            continue;
        }
        start = start.toUTC();
        end = end.toUTC();
        if (instant >= start && instant <= end) {
            return period.id;
        }
    }
    return QString();
}

inline QString rttyContestWpxPrefix(const QString &call)
{
    QString normalized = AdifLogbook::normalizeCallsign(call);
    const QStringList pieces = normalized.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    if (pieces.size() > 1) {
        for (const QString &piece : pieces) {
            if (piece.contains(kRegexDigit) && piece.size() <= 4) {
                normalized = piece;
                break;
            }
        }
    }
    const QRegularExpression re(QStringLiteral("^([A-Z0-9]*?\\d)"));
    const QRegularExpressionMatch match = re.match(normalized);
    if (!match.hasMatch()) {
        return normalized.left(3);
    }
    QString prefix = match.captured(1);
    if (prefix.size() == 1 && prefix.at(0).isDigit()) {
        prefix.prepend(QLatin1Char('0'));
    }
    return prefix;
}

class RttyScoreExpression
{
public:
    RttyScoreExpression(const QString &expression, const QHash<QString, double> &variables)
        : m_expression(expression.toUpper()), m_variables(variables)
    {
    }

    double evaluate(bool *ok)
    {
        m_pos = 0;
        m_ok = true;
        const double value = parseExpression();
        skipSpace();
        if (m_pos != m_expression.size()) {
            m_ok = false;
        }
        if (ok != nullptr) {
            *ok = m_ok;
        }
        return m_ok ? value : 0.0;
    }

private:
    void skipSpace()
    {
        while (m_pos < m_expression.size() && m_expression.at(m_pos).isSpace()) {
            ++m_pos;
        }
    }

    double parseExpression()
    {
        double value = parseTerm();
        while (m_ok) {
            skipSpace();
            if (m_pos >= m_expression.size()) {
                break;
            }
            const QChar op = m_expression.at(m_pos);
            if (op != QLatin1Char('+') && op != QLatin1Char('-')) {
                break;
            }
            ++m_pos;
            const double rhs = parseTerm();
            value = (op == QLatin1Char('+')) ? value + rhs : value - rhs;
        }
        return value;
    }

    double parseTerm()
    {
        double value = parseFactor();
        while (m_ok) {
            skipSpace();
            if (m_pos >= m_expression.size()) {
                break;
            }
            const QChar op = m_expression.at(m_pos);
            if (op != QLatin1Char('*') && op != QLatin1Char('/')) {
                break;
            }
            ++m_pos;
            const double rhs = parseFactor();
            if (op == QLatin1Char('/')) {
                if (qFuzzyIsNull(rhs)) {
                    m_ok = false;
                    return 0.0;
                }
                value /= rhs;
            } else {
                value *= rhs;
            }
        }
        return value;
    }

    double parseFactor()
    {
        skipSpace();
        if (m_pos >= m_expression.size()) {
            m_ok = false;
            return 0.0;
        }
        if (m_expression.at(m_pos) == QLatin1Char('(')) {
            ++m_pos;
            const double value = parseExpression();
            skipSpace();
            if (m_pos >= m_expression.size() || m_expression.at(m_pos) != QLatin1Char(')')) {
                m_ok = false;
                return 0.0;
            }
            ++m_pos;
            return value;
        }
        if (m_expression.at(m_pos) == QLatin1Char('-')) {
            ++m_pos;
            return -parseFactor();
        }
        if (m_expression.at(m_pos).isDigit() || m_expression.at(m_pos) == QLatin1Char('.')) {
            const int start = m_pos;
            while (m_pos < m_expression.size() && (m_expression.at(m_pos).isDigit() || m_expression.at(m_pos) == QLatin1Char('.'))) {
                ++m_pos;
            }
            bool ok = false;
            const double value = m_expression.mid(start, m_pos - start).toDouble(&ok);
            m_ok = m_ok && ok;
            return value;
        }
        const int start = m_pos;
        while (m_pos < m_expression.size() && (m_expression.at(m_pos).isLetterOrNumber() || m_expression.at(m_pos) == QLatin1Char('_'))) {
            ++m_pos;
        }
        const QString name = m_expression.mid(start, m_pos - start);
        if (name.isEmpty() || !m_variables.contains(name)) {
            m_ok = false;
            return 0.0;
        }
        return m_variables.value(name);
    }

    QString m_expression;
    QHash<QString, double> m_variables;
    int m_pos = 0;
    bool m_ok = true;
};

inline int activeContestProfileCount(const RttyContestRules &rules)
{
    int count = 0;
    for (const RttyContestProfile &profile : rules.profiles()) {
        if (profile.status == QStringLiteral("active")) ++count;
    }
    return count;
}

// QLCDNumber digit geometry (as Qt draws it, qlcdnumber.cpp drawString):
// segment length from width and height, digits centred, small decimal points
// take two fifths of a segment.  Index 0 is the leftmost digit.
inline void lcdDigitGeometry(const QLCDNumber *lcd, int *xOffset, int *xAdvance, int *segLen, int *yOffset)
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

// Monotonic milliseconds for the idle clock: a wall-clock step (NTP) must not delay or advance the pause.
inline qint64 autoIdleClockMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count() + 1;
}

inline FtCqDirective::Station ftCqStationForCall(const QString &call)
{
    FtCqDirective::Station station;
    const CtyCountryFile::LookupResult cty = CtyCountryFile::instance().lookupCallsign(call);
    if (cty.valid) {
        station.continent = cty.entity.continent.trimmed().toUpper();
        station.dxcc = cty.entity.dxcc.trimmed();
    }
    return station;
}

// DXCC number of a destination in a directed CQ ("CQ PA", "CQ 9A"). Letters must be a prefix exactly as in cty (TEST, POTA
// and WW are none); with a digit the longest prefix counts (HB9 is not in the list, HB is).
inline QString ftCqPrefixDxcc(const QString &token)
{
    static const QRegularExpression shape(QStringLiteral("^(?=.*[A-Z])[A-Z0-9]{1,4}$")), digit(QStringLiteral("[0-9]"));
    if (!shape.match(token).hasMatch()) return QString();
    const CtyCountryFile &cty = CtyCountryFile::instance();
    const bool exact = !cty.primaryPrefixForFilterToken(token).isEmpty();
    if (!exact && !digit.match(token).hasMatch()) return QString();
    const CtyCountryFile::LookupResult found = cty.lookupCallsign(token);
    return found.valid ? found.entity.dxcc.trimmed() : QString();
}

inline FtCqDirective::Target ftCqTargetFor(const QString &modifier) { return FtCqDirective::targetFor(modifier, ftCqPrefixDxcc); }

// A caller that may start a QSO automatically must look like a real callsign:
// prefix + number(s) + suffix in one '/'-part, and a DXCC entity in cty.dat.
// Catches garbage such as 929OZS or QE0AHG (a-priori false decodes).
inline bool ftCallerPlausible(const QString &call)
{
    const QString c = call.trimmed().toUpper();
    if (c.isEmpty() || c.contains(QLatin1Char('<')) || c.contains(QStringLiteral("..."))) return false;
    static const QRegularExpression structure(QStringLiteral("^(?:[A-Z]{1,2}|[A-Z][0-9]|[0-9][A-Z])[0-9]{1,4}[A-Z]{1,4}$"));
    bool shaped = false;
    for (const QString &part : c.split(QLatin1Char('/'), Qt::SkipEmptyParts))
        if (structure.match(part).hasMatch()) shaped = true;
    if (!shaped) return false;
    const CtyCountryFile &cty = CtyCountryFile::instance();
    return !cty.isLoaded() || cty.lookupCallsign(c).valid;
}

} // namespace m3mw
