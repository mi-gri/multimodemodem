// FT8/FT4 decode table of MainWindow: row colours from the logbook state, filters, scrolling.
// Split off mainwindow.cpp unchanged (stage 1 of the mainwindow.cpp refactoring).

#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "MainWindowFtDetail.h"
#include "dxcc/CtyCountryFile.h"
#include "modems/ft8/FtDecodeColours.h"
#include "modems/ft8/FtDecodeFilter.h"
#include "utils/RuntimeI18n.h"

#include <QCheckBox>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>

using namespace m3mw;

void MainWindow::scheduleFt8DecodeScroll()
{
    if (m_ft8ScrollPending || m_tableFt8Rx == nullptr) return;
    m_ft8ScrollPending = true;
    QTimer::singleShot(0, this, [this]() {
        m_ft8ScrollPending = false;
        if (m_tableFt8Rx != nullptr && (m_chkFt8AutoScroll == nullptr || m_chkFt8AutoScroll->isChecked()))
            m_tableFt8Rx->scrollToBottom();
    });
}

void MainWindow::refreshFt8DecodeWorkedHighlights()
{
    if (m_tableFt8Rx == nullptr) return;

    QVariantList missingQueries;
    QSet<QString> queuedKeys;
    m_tableFt8Rx->setUpdatesEnabled(false);
    for (int row = 0; row < m_tableFt8Rx->rowCount(); ++row) {
        styleFt8DecodeRow(row, &missingQueries, &queuedKeys);
    }
    m_tableFt8Rx->setUpdatesEnabled(true);
    queueFtLogbookQueries(missingQueries);
    if (m_chkFt8AutoScroll == nullptr || m_chkFt8AutoScroll->isChecked()) {
        m_tableFt8Rx->scrollToBottom();
    }
}

// Colours one decode row as JTDX does (see FtDecodeColours.h) from the
// logbook state of the station the line is about, and applies the filters.
// A missing logbook state is queued; the row is restyled when it arrives.
void MainWindow::styleFt8DecodeRow(int row, QVariantList *missingQueries, QSet<QString> *queuedKeys)
{
    using namespace FtDecodeColours;
    if (m_tableFt8Rx == nullptr || row < 0 || row >= m_tableFt8Rx->rowCount()) return;
    QTableWidgetItem *messageItem = m_tableFt8Rx->item(row, 4);
    QTableWidgetItem *dbItem = m_tableFt8Rx->item(row, 1);
    if (messageItem == nullptr || dbItem == nullptr) return;   // separator
    bool numericDb = false;
    dbItem->text().toInt(&numericDb);
    if (!numericDb) return;                                     // my TX line

    QString message = messageItem->data(kFtOriginalMessageRole).toString().trimmed().toUpper();
    if (message.isEmpty()) message = messageItem->text().trimmed().toUpper();
    const QString myCall = stationCallsign();
    const ParsedFt8Message parsed = parseFt8MessageText(message, myCall);

    // The station the line is about: the CQ caller or the sender (JTDX).
    QString station = parsed.cq ? ft8CqCallsignFromMessage(parsed) : parsed.senderCall;
    if (station.trimmed().isEmpty()) station = ft8PrimaryCallsignForDisplay(parsed, myCall);
    station = AdifLogbook::normalizeCallsign(station);

    bool blacklisted = false;
    QStringList filterCalls = ft8HighlightCandidateCallsigns(parsed, myCall);
    filterCalls << station << parsed.senderCall;
    for (const QString &call : std::as_const(filterCalls)) {
        if (!call.trimmed().isEmpty() && isFtCallBlacklisted(call)) {
            blacklisted = true;
            break;
        }
    }

    LogStatus log;
    QString country;
    QString grid4;
    if (!station.isEmpty()) {
        QString grid = (FtDecodedText::callMatches(station, parsed.senderCall) || parsed.cq) ? parsed.grid : QString();
        if (!FtDecodedText::isGrid(grid.left(4)) || FtDecodedText::isAckLikeGridTrap(grid.left(4))) {
            grid = m_ftSession.knownGridFor(station);
        }
        grid4 = ft8MaidenheadGrid4(grid);
        const CtyCountryFile::LookupResult cty = CtyCountryFile::instance().lookupCallsign(station);
        if (cty.valid) country = cty.entity.name;
        messageItem->setData(kFtCountryPrefixRole, cty.valid ? cty.entity.primaryPrefix : QString());
        messageItem->setData(kFtContinentRole, cty.valid ? cty.entity.continent : QString());
        const QString band = (m_cmbFt8Band != nullptr) ? m_cmbFt8Band->currentText().trimmed().toLower()
                                                       : m_settings.ft8Band.trimmed().toLower();
        const QVariantMap query = makeFtLogbookQuery(station, band, currentAdifMode().trimmed().toUpper(),
                                                     cty.valid ? cty.entity.dxcc : QString(), grid,
                                                     kFtLogbookRecentHours, 0);
        QVariantMap status = cachedFtLogbookStatus(query);
        if (status.isEmpty()) {
            const QString key = query.value(QStringLiteral("cacheKey")).toString();
            if (missingQueries != nullptr && !key.isEmpty() &&
                (queuedKeys == nullptr || !queuedKeys->contains(key))) {
                if (queuedKeys != nullptr) queuedKeys->insert(key);
                missingQueries->push_back(query);
            }
            // After a logged QSO every row is asked again: until the answer comes the row keeps its last one, so the
            // "hide worked" filter does not hide all rows at once (the table jumped to the top and back).
            const QVariantMap previous = messageItem->data(kFtLastLogStatusRole).toMap();
            if (previous.value(QStringLiteral("cacheKey")).toString() == key) status = previous;
        } else {
            messageItem->setData(kFtLastLogStatusRole, status);
        }
        if (!status.isEmpty()) {
            log.known = true;
            log.callWorked = status.value(QStringLiteral("worked")).toBool();
            log.callWorkedBandMode = status.value(QStringLiteral("latestBandModeUtc")).toDateTime().isValid();
            log.dxccKnown = cty.valid && !cty.entity.dxcc.trimmed().isEmpty();
            log.dxccWorked = status.value(QStringLiteral("countryWorkedAny")).toBool();
            log.dxccWorkedBand = status.value(QStringLiteral("countryWorkedBand")).toBool();
            log.gridKnown = !grid4.isEmpty();
            log.gridWorked = status.value(QStringLiteral("gridWorkedAny")).toBool();
            log.gridWorkedBand = status.value(QStringLiteral("gridWorkedBand")).toBool();
            log.lastQsoUtc = status.value(QStringLiteral("latestCallUtc")).toDateTime();
        }
    }

    FtDecodeFilter::LineKind kind = FtDecodeFilter::lineKind(message, myCall);
    if (isFt8DirectReplyToMyCall(parsed, myCall)) kind = FtDecodeFilter::LineKind::MyCall;
    else if (parsed.cq) kind = FtDecodeFilter::LineKind::Cq;
    const bool standard = kind == FtDecodeFilter::LineKind::Standard;

    Options options;
    options.newDxcc = m_settings.ftHighlightNewDxcc;
    options.newGrid = m_settings.ftHighlightNewGrid;
    options.newCall = m_settings.ftHighlightNewCall;
    const Novelty n = novelty(log, options);

    const QColor base = m_tableFt8Rx->palette().color(QPalette::Base);
    const bool dark = isDark(base);
    QColor newBackground;
    QString tip;
    const QString when = log.lastQsoUtc.isValid() ? log.lastQsoUtc.toUTC().toString(QStringLiteral("yyyy-MM-dd")) : QString();
    switch (n) {
    case Novelty::NewDxcc:
        newBackground = mmColourFromSetting(m_settings.ftHighlightNewDxccBackground, QColor(0xc0, 0x00, 0xc0));
        tip = uiText("ft_new_dxcc_country_tooltip", "New DXCC country not present in logbook: %1").arg(country);
        break;
    case Novelty::NewDxccBand:
        newBackground = mmColourFromSetting(m_settings.ftHighlightNewDxccBandBackground, QColor(0xd0, 0x80, 0xd0));
        tip = uiText("ft_new_dxcc_band_tooltip", "New DXCC on this band: %1").arg(country);
        break;
    case Novelty::NewGrid:
        newBackground = mmColourFromSetting(m_settings.ftHighlightNewGridBackground, QColor(0x00, 0xa0, 0xa0));
        tip = uiText("ft_new_grid_tooltip", "New grid square: %1").arg(grid4);
        break;
    case Novelty::NewGridBand:
        newBackground = mmColourFromSetting(m_settings.ftHighlightNewGridBandBackground, QColor(0x80, 0xd0, 0xd0));
        tip = uiText("ft_new_grid_band_tooltip", "New grid square on this band: %1").arg(grid4);
        break;
    case Novelty::NewCall:
        newBackground = mmColourFromSetting(m_settings.ftHighlightNewCallBackground, QColor(0xa0, 0xa0, 0x30));
        tip = M3I18n::text(QStringLiteral("Needed station: %1 is not in the ADIF logbook yet. You can call it after the current QSO/73, even if this line is not CQ.")).arg(station);
        break;
    case Novelty::NewCallBand:
        newBackground = mmColourFromSetting(m_settings.ftHighlightNewCallBandBackground, QColor(0xe0, 0xe0, 0x70));
        tip = uiText("ft_new_call_band_tooltip", "%1 is not yet worked on this band and mode (last QSO %2)").arg(station, when);
        break;
    case Novelty::Worked:
        tip = uiText("ft_worked_last_tooltip", "Worked before: %1, last QSO %2").arg(station, when);
        break;
    default:
        break;
    }
    if (newBackground.isValid()) newBackground = forTheme(newBackground, dark);

    QColor text;
    if (kind == FtDecodeFilter::LineKind::MyCall) text = mmColourFromSetting(m_settings.ftHighlightMyCallForeground, QColor(255, 0, 0));
    else if (standard) text = mmColourFromSetting(m_settings.ftHighlightStandardForeground, QColor(0x70, 0x70, 0x70));
    else text = mmColourFromSetting(m_settings.ftHighlightCqForeground, QColor(0, 0, 0));

    QColor rowBackground = (!standard && newBackground.isValid()) ? newBackground : base;
    bool bold = kind == FtDecodeFilter::LineKind::MyCall || (!standard && newBackground.isValid());
    const bool strike = n == Novelty::Worked && !standard && m_settings.logbookStrikeWorkedCalls;
    if (blacklisted) {
        rowBackground = QColor(82, 0, 0);
        text = QColor(255, 92, 92);
        bold = true;
        tip = uiText("ft_blacklisted_decode_tooltip",
                     "Blacklisted call: decoded and shown with a skull, but ignored by AutoQSO and the sequencer.");
    }
    const bool redOutline = !blacklisted && m_settings.ftHighlightNewCountryEnabled &&
                            log.known && log.dxccKnown && !log.dxccWorked;

    for (int col = 0; col < m_tableFt8Rx->columnCount(); ++col) {
        QTableWidgetItem *it = m_tableFt8Rx->item(row, col);
        if (it == nullptr) continue;
        // Other traffic keeps a plain row; its call cell shows what the
        // station is new for (JTDX marker).
        const QColor bg = (!blacklisted && standard && col == 5 && newBackground.isValid()) ? newBackground : rowBackground;
        it->setBackground(QBrush(bg));
        it->setForeground(QBrush(readable(text, bg)));
        QFont f = m_tableFt8Rx->font();
        f.setBold(bold);
        f.setStrikeOut(strike);
        it->setFont(f);
        it->setData(kFtRowRedOutlineRole, redOutline);
    }
    messageItem->setToolTip(tip);
    messageItem->setData(kFtWorkedRole, log.known && log.callWorked);
    messageItem->setData(kFtLastQsoUtcRole, log.lastQsoUtc);
    messageItem->setData(kFtWatchedRole, !station.isEmpty() && isFtCallWatched(station));
    if (log.known || station.isEmpty()) {
        messageItem->setData(kFtLogPendingSinceRole, QVariant());
    } else if (messageItem->data(kFtLogPendingSinceRole).toLongLong() <= 0) {
        messageItem->setData(kFtLogPendingSinceRole, QDateTime::currentMSecsSinceEpoch());
        scheduleFt8PendingFilterRecheck();
    }
    applyFt8DecodeFilterToRow(row);
}
