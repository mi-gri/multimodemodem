// FT8/FT4 decode table of MainWindow: row colours from the logbook state, filters, scrolling.
// Split off mainwindow.cpp unchanged (stage 1 of the mainwindow.cpp refactoring).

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
#include "MainWindowDetail.h"   // after all includes: its helpers use them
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
        messageItem->setData(kFtLogKeyRole, query.value(QStringLiteral("cacheKey")));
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

// Decodium/Raptor-style table hygiene: keep the best copy of the same
// decode within the same UTC slot/frequency neighborhood instead of
// flooding the operator with near-identical rows from multiple candidates
// or the second subtraction pass.
// A dense preview may contain more than 80 rows. Search the bounded
// table (at most 600 rows), so the final batch updates every preview.
int MainWindow::findFt8DecodeTableRow(const Ft8RxDecoder::Decode &decode) const
{
    const QString normalizedMessage = decode.message.trimmed().toUpper();
    for (int row = 0; row < m_tableFt8Rx->rowCount(); ++row) {
        const QTableWidgetItem *utcItem = m_tableFt8Rx->item(row, 0);
        if (utcItem == nullptr || utcItem->text() != decode.utc) continue;

        const QTableWidgetItem *snrItem = m_tableFt8Rx->item(row, 1);
        const QTableWidgetItem *dtItem = m_tableFt8Rx->item(row, 2);
        const QTableWidgetItem *freqItem = m_tableFt8Rx->item(row, 3);
        const QTableWidgetItem *msgItem = m_tableFt8Rx->item(row, 4);
        if (snrItem == nullptr || dtItem == nullptr || freqItem == nullptr || msgItem == nullptr) {
            continue;
        }
        const QString storedMessage = msgItem->data(kFtOriginalMessageRole).toString().trimmed().toUpper();
        const QString compareMessage = storedMessage.isEmpty() ? msgItem->text().trimmed().toUpper() : storedMessage;
        if (compareMessage == normalizedMessage &&
            qAbs(freqItem->text().toInt() - decode.frequencyHz) <= 12) {
            return row;
        }
    }
    return -1;
}

bool MainWindow::updateFt8DecodeTableRow(int row, const Ft8RxDecoder::Decode &decode, const Ft8DecodeRowText &text,
                                         bool presentationOnly)
{
    QTableWidgetItem *snrItem = m_tableFt8Rx->item(row, 1);
    QTableWidgetItem *dtItem = m_tableFt8Rx->item(row, 2);
    QTableWidgetItem *freqItem = m_tableFt8Rx->item(row, 3);
    QTableWidgetItem *msgItem = m_tableFt8Rx->item(row, 4);
    msgItem->setData(kFtDecodeRole, QVariant::fromValue(decode));
    const bool wasPresentation = msgItem->data(kFtPresentationOnlyRole).toBool();
    if (!presentationOnly) {
        msgItem->setData(kFtPresentationOnlyRole, false);
    }
    if (decode.snrDb > snrItem->text().toInt()) {
        snrItem->setText(QString::number(decode.snrDb));
        dtItem->setText(QString::number(decode.dt, 'f', 1));
        freqItem->setText(QString::number(decode.frequencyHz));
    }
    msgItem->setText(text.message);
    if (QTableWidgetItem *callItem = m_tableFt8Rx->item(row, 5)) {
        callItem->setText(text.callsign);
    }
    if (QTableWidgetItem *locItem = m_tableFt8Rx->item(row, 6)) {
        locItem->setText(text.locator);
    }
    if (QTableWidgetItem *bearingItem = m_tableFt8Rx->item(row, 7)) {
        bearingItem->setText(text.bearing);
        bearingItem->setToolTip(uiText("ft_bearing_tooltip", "Bearing from your configured home locator to the decoded station or DXCC reference grid."));
    }
    if (QTableWidgetItem *countryItem = m_tableFt8Rx->item(row, 8)) {
        countryItem->setText(text.country);
        countryItem->setToolTip(text.countryTooltip);
    }
    return wasPresentation;
}

void MainWindow::appendFt8DecodeTableRow(const Ft8RxDecoder::Decode &decode, const Ft8DecodeRowText &text, bool presentationOnly)
{
    const int row = m_tableFt8Rx->rowCount();
    m_tableFt8Rx->insertRow(row);
    QList<QTableWidgetItem *> items;
    items << new QTableWidgetItem(decode.utc)
          << new QTableWidgetItem(QString::number(decode.snrDb))
          << new QTableWidgetItem(QString::number(decode.dt, 'f', 1))
          << new QTableWidgetItem(QString::number(decode.frequencyHz))
          << new QTableWidgetItem(text.message)
          << new QTableWidgetItem(text.callsign)
          << new QTableWidgetItem(text.locator)
          << new QTableWidgetItem(text.bearing)
          << new QTableWidgetItem(text.country);
    if (!items.isEmpty()) {
        if (QTableWidgetItem *messageItem = items.value(4, nullptr)) {
            messageItem->setData(kFtOriginalMessageRole, decode.message.trimmed().toUpper());
            messageItem->setData(kFtDecodeRole, QVariant::fromValue(decode));
            messageItem->setData(kFtPresentationOnlyRole, presentationOnly);
            if (decode.apDecode) messageItem->setToolTip(uiText("ft_ap_row_tip", "A-priori (AP) decode: the decoder assumed your call (or CQ). It can be a false decode; it is never answered automatically, never reported to PSK Reporter."));
        }
        if (QTableWidgetItem *bearingItem = items.value(7, nullptr)) {
            bearingItem->setTextAlignment(Qt::AlignCenter);
            bearingItem->setToolTip(uiText("ft_bearing_tooltip", "Bearing from your configured home locator to the decoded station or DXCC reference grid."));
        }
        if (QTableWidgetItem *countryItem = items.value(8, nullptr)) {
            countryItem->setToolTip(text.countryTooltip);
        }
        if (QTableWidgetItem *locItem = items.value(6, nullptr)) {
            locItem->setToolTip(text.locator.isEmpty()
                                    ? uiText("ft_locator_missing_tooltip", "No reliable locator was decoded for this line.")
                                    : uiText("ft_locator_tooltip", "Decoded or previously observed Maidenhead locator for this callsign."));
        }
        if (QTableWidgetItem *callItem = items.value(5, nullptr)) {
            callItem->setToolTip(uiText("ft_call_tooltip", "Primary callsign extracted from the decoded FT message."));
        }
    }

    for (int col = 0; col < items.size(); ++col) {
        m_tableFt8Rx->setItem(row, col, items.at(col));
    }
    {
        // JTDX colours and the filters; a logbook state still missing is
        // queued and the row is restyled when it arrives.
        QVariantList missingQueries;
        QSet<QString> queuedKeys;
        styleFt8DecodeRow(row, &missingQueries, &queuedKeys);
        queueFtLogbookQueries(missingQueries);
    }
}

void MainWindow::trimFt8DecodeTable()
{
    while (m_tableFt8Rx->rowCount() > 600) {
        m_tableFt8Rx->removeRow(0);
    }
}

void MainWindow::refreshFt8DecodeRowsForCalls(const QSet<QString> &calls)
{
    if (m_tableFt8Rx == nullptr || calls.isEmpty()) return;

    QVariantList missingQueries;
    QSet<QString> queuedKeys;
    m_tableFt8Rx->setUpdatesEnabled(false);
    for (int row = 0; row < m_tableFt8Rx->rowCount(); ++row) {
        const QTableWidgetItem *messageItem = m_tableFt8Rx->item(row, 4);
        if (messageItem == nullptr) continue;
        // The row was styled with this station's key; a new key of the same station (grid learned later) is
        // computed again when the row is restyled.
        const QString key = messageItem->data(kFtLogKeyRole).toString();
        if (key.isEmpty() || !calls.contains(FtLogbookLookup::callOfKey(key))) continue;
        styleFt8DecodeRow(row, &missingQueries, &queuedKeys);
    }
    m_tableFt8Rx->setUpdatesEnabled(true);
    queueFtLogbookQueries(missingQueries);
    if (m_chkFt8AutoScroll == nullptr || m_chkFt8AutoScroll->isChecked()) {
        m_tableFt8Rx->scrollToBottom();
    }
}
