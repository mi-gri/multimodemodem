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

inline QColor mmColourFromSetting(const QString &name, const QColor &fallback)
{
    const QColor colour(name);
    return colour.isValid() ? colour : fallback;
}

} // namespace m3mw
