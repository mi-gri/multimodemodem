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

inline QString htmlEscaped(const QString &text)
{
    QString out = text;
    out.replace(QChar('&'), QStringLiteral("&amp;"));
    out.replace(QChar('<'), QStringLiteral("&lt;"));
    out.replace(QChar('>'), QStringLiteral("&gt;"));
    return out;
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

// Headless test runs (offscreen/minimal platform) share settings.m3cfg with the
// operator's build; they must neither change nor follow the remembered session.
inline bool sessionMemoryEnabled()
{
    const QString platform = QGuiApplication::platformName();
    return platform != QLatin1String("offscreen") && platform != QLatin1String("minimal");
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
