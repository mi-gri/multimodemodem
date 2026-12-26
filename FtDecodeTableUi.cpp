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
#include <QAudioDevice>
#include <QMediaDevices>
#include "MainWindowDetail.h"   // after all includes: its helpers use them
using namespace m3mw;

namespace {
void appendFtBandSeparator(QTableWidget *table, const QString &band)
{
    const int row = table->rowCount();
    table->insertRow(row);
    auto *item = new QTableWidgetItem(band.isEmpty() ? QStringLiteral("────────")
                                                     : QStringLiteral("──── %1 ────").arg(band));
    item->setFlags(item->flags() & ~Qt::ItemIsEditable & ~Qt::ItemIsSelectable);
    item->setData(kFtSlotSeparatorRole, true);
    item->setForeground(QBrush(M3Ui::themeColor(M3Ui::ThemeColorRole::MutedText)));
    QFont font = table->font();
    font.setBold(true);
    item->setFont(font);
    table->setItem(row, 0, item);
    table->setSpan(row, 0, 1, table->columnCount());
}
}

void MainWindow::styleOldFtBandRow(QTableWidget *table, int row)
{
    const QBrush foreground(M3Ui::themeColor(M3Ui::ThemeColorRole::MutedText));
    for (int col = 0; col < table->columnCount(); ++col) {
        if (auto *item = table->item(row, col)) {
            item->setForeground(foreground);
            item->setData(Qt::BackgroundRole, QVariant());
            item->setData(kFtRowRedOutlineRole, QVariant());
            if (item->font().bold()) {
                QFont font = item->font();
                font.setBold(false);
                item->setFont(font);
            }
        }
    }
}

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
    if (messageItem->data(kFtOtherBandRole).isValid()) {
        styleOldFtBandRow(m_tableFt8Rx, row);
        applyFt8DecodeFilterToRow(row);
        return;
    }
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
    QColor newDefault;   // the built-in colour of that kind (only that one is darkened in a dark theme)
    QString tip;
    const QString when = log.lastQsoUtc.isValid() ? log.lastQsoUtc.toUTC().toString(QStringLiteral("yyyy-MM-dd")) : QString();
    switch (n) {
    case Novelty::NewDxcc:
        newDefault = QColor(0xc0, 0x00, 0xc0);
        newBackground = mmColourFromSetting(m_settings.ftHighlightNewDxccBackground, newDefault);
        tip = uiText("ft_new_dxcc_country_tooltip", "New DXCC country not present in logbook: %1").arg(country);
        break;
    case Novelty::NewDxccBand:
        newDefault = QColor(0xd0, 0x80, 0xd0);
        newBackground = mmColourFromSetting(m_settings.ftHighlightNewDxccBandBackground, newDefault);
        tip = uiText("ft_new_dxcc_band_tooltip", "New DXCC on this band: %1").arg(country);
        break;
    case Novelty::NewGrid:
        newDefault = QColor(0x00, 0xa0, 0xa0);
        newBackground = mmColourFromSetting(m_settings.ftHighlightNewGridBackground, newDefault);
        tip = uiText("ft_new_grid_tooltip", "New grid square: %1").arg(grid4);
        break;
    case Novelty::NewGridBand:
        newDefault = QColor(0x80, 0xd0, 0xd0);
        newBackground = mmColourFromSetting(m_settings.ftHighlightNewGridBandBackground, newDefault);
        tip = uiText("ft_new_grid_band_tooltip", "New grid square on this band: %1").arg(grid4);
        break;
    case Novelty::NewCall:
        newDefault = QColor(0xa0, 0xa0, 0x30);
        newBackground = mmColourFromSetting(m_settings.ftHighlightNewCallBackground, newDefault);
        tip = M3I18n::text(QStringLiteral("Needed station: %1 is not in the ADIF logbook yet. You can call it after the current QSO/73, even if this line is not CQ.")).arg(station);
        break;
    case Novelty::NewCallBand:
        newDefault = QColor(0xe0, 0xe0, 0x70);
        newBackground = mmColourFromSetting(m_settings.ftHighlightNewCallBandBackground, newDefault);
        tip = uiText("ft_new_call_band_tooltip", "%1 is not yet worked on this band and mode (last QSO %2)").arg(station, when);
        break;
    case Novelty::Worked:
        tip = uiText("ft_worked_last_tooltip", "Worked before: %1, last QSO %2").arg(station, when);
        break;
    default:
        break;
    }
    if (newBackground.isValid()) newBackground = themed(newBackground, newDefault, dark);

    QColor text;
    QColor textDefault;
    if (kind == FtDecodeFilter::LineKind::MyCall) textDefault = QColor(255, 0, 0), text = mmColourFromSetting(m_settings.ftHighlightMyCallForeground, textDefault);
    else if (standard) textDefault = QColor(0x70, 0x70, 0x70), text = mmColourFromSetting(m_settings.ftHighlightStandardForeground, textDefault);
    else textDefault = QColor(0, 0, 0), text = mmColourFromSetting(m_settings.ftHighlightCqForeground, textDefault);
    bool textIsDefault = text == textDefault;

    QColor rowBackground = (!standard && newBackground.isValid()) ? newBackground : base;
    bool bold = kind == FtDecodeFilter::LineKind::MyCall || (!standard && newBackground.isValid());
    const bool strike = n == Novelty::Worked && !standard && m_settings.logbookStrikeWorkedCalls;
    if (blacklisted) {
        rowBackground = QColor(82, 0, 0);
        text = QColor(255, 92, 92);
        textIsDefault = true;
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
        it->setForeground(QBrush(readable(text, bg, textIsDefault)));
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
        if (snrItem == nullptr || dtItem == nullptr || freqItem == nullptr || msgItem == nullptr ||
            msgItem->data(kFtOtherBandRole).isValid()) {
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

int MainWindow::strongestFt8CopyRow(int row) const
{
    const auto decodeOf = [this](int r) {
        const QTableWidgetItem *item = m_tableFt8Rx->item(r, 4);
        return item != nullptr && !item->data(kFtOtherBandRole).isValid() ? item->data(kFtDecodeRole).value<Ft8RxDecoder::Decode>()
                                                                          : Ft8RxDecoder::Decode();
    };
    int best = row;
    Ft8RxDecoder::Decode strongest = decodeOf(row);
    if (strongest.slotStartUtcMs <= 0) return row;   // own TX, history of another band
    for (int r = 0; r < m_tableFt8Rx->rowCount(); ++r) {
        const Ft8RxDecoder::Decode other = decodeOf(r);
        if (M3::strongerFtCopy(other, strongest)) { strongest = other; best = r; }
    }
    return best;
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

void MainWindow::handleFt8QsoHistoryDoubleClicked(QTableWidgetItem *item)
{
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
    if (msgItem->data(kFtOtherBandRole).isValid()) {
        appendLog(uiText("ft_old_band_decode_log", "Decode from previous band %1: no reply sent.").arg(msgItem->data(kFtOtherBandRole).toString()));
        return;
    }
    const QString message = msgItem->text().trimmed().toUpper();
    if (message.isEmpty() || message.startsWith(QChar(0x2500))) {
        return;
    }
    m_ft8OperatorStopLatched = false;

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
            if (rxMsg == nullptr || rxMsg->data(kFtOtherBandRole).isValid() ||
                rxMsg->text().trimmed().toUpper() != message) {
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
    if (item == nullptr || m_tableFt8Rx == nullptr) {
        return;
    }

    const int row = strongestFt8CopyRow(item->row());
    QTableWidgetItem *messageItem = m_tableFt8Rx->item(row, 4);
    if (messageItem == nullptr) {
        return;
    }
    if (messageItem->data(kFtOtherBandRole).isValid()) {
        appendLog(uiText("ft_old_band_decode_log", "Decode from previous band %1: no reply sent.").arg(messageItem->data(kFtOtherBandRole).toString()));
        return;
    }
    m_ft8OperatorStopLatched = false;
    restartAutoIdle();   // the operator picks a station: activity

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
            preferredTxRow = ft8AnswerStartRow(call);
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

void MainWindow::discardFtSlotsAfterChange(const QString &reason, qint64 settleMs)
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    m_ftHistoryBandChangedUtcMs = now + settleMs;
    if (m_ft8RxDecoder) m_ft8RxDecoder->discardLiveSlotsBefore(m_ftHistoryBandChangedUtcMs);
    if (!Ft8Mode::isFamilyMode(ui->cmbMode->currentText())) return;
    const auto profile = Ft8Mode::profileForMode(ui->cmbMode->currentText());
    const qint64 firstSlot = now - now % profile.slotMs;
    for (qint64 slot = firstSlot; slot < m_ftHistoryBandChangedUtcMs; slot += profile.slotMs) {
        SessionDiagnostics::instance().record("ft.slot.discarded", {{"reason", reason},
            {"slot_utc_ms", QString::number(slot)}, {"cutoff_utc_ms", QString::number(m_ftHistoryBandChangedUtcMs)}});
    }
}

void MainWindow::retireFtBandHistory(const QString &previousBand, const QString &newBand)
{
    const QString oldBand = m_ftHistoryBand.isEmpty() ? previousBand : m_ftHistoryBand;
    const QString band = newBand.isEmpty() ? QStringLiteral("--") : newBand;
    if (oldBand == band) return; // A CAT readback can follow the same band selection.

    m_ftHistoryBand = band;
    discardFtSlotsAfterChange(QStringLiteral("band_change"), 1000);
    m_lastFt8RxTableUtc.clear();
    m_ft8RecentLiveDecodeMs.clear();
    m_ft8RecentLiveDecodeSlots.clear();
    m_ft8RecentLiveDecodeModeName.clear();
    m_ft8PendingDisplayBatch.clear();
    m_ft8PendingSequencerBatch.clear();
    m_ft8FullAutoCqSelectionTimer.stop();
    m_ft8WaterfallCallouts.clear();
    updateFt8WaterfallOverlays();

    ++m_ftCqResumeGen;
    dropDoubleMessage(true);
    clearFt8CallerQueue(QStringLiteral("FT band changed"));
    m_workQueue.removeSource(M3::QueueSource::AutoCq);
    m_workQueue.removeSource(M3::QueueSource::Manual);
    m_ft8AutoCqBusySlots.clear();
    if (m_ftQueueRestoreAllowed && !m_settings.ftWaitStations.isEmpty()) {
        appendLog(uiText("ft_wait_band_log", "Band changed: the wanted stations (%1) are cleared.")
                      .arg(m_settings.ftWaitStations.join(QStringLiteral(", "))));
        setFtWaitStations({});
    }
    persistFtQueueKeeps();
    refreshFtCqWorkListUi();

    for (auto *table : {m_tableFt8Rx, m_tableFt8QsoHistory}) {
        if (table == nullptr || table->rowCount() == 0) continue;
        const int messageColumn = table == m_tableFt8Rx ? 4 : 5;
        const bool updatesEnabled = table->updatesEnabled();
        table->setUpdatesEnabled(false);
        table->clearSelection();
        for (int row = 0; row < table->rowCount(); ++row) {
            auto *message = table->item(row, messageColumn);
            if (message == nullptr || message->data(kFtSlotSeparatorRole).toBool() ||
                message->data(kFtOtherBandRole).isValid()) continue;
            message->setData(kFtOtherBandRole, oldBand.isEmpty() ? QStringLiteral("--") : oldBand);
            message->setToolTip(QString()); // Current-band novelty and call suggestions no longer apply.
            styleOldFtBandRow(table, row);
        }
        appendFtBandSeparator(table, newBand);
        const int limit = table == m_tableFt8Rx ? 600 : 250;
        while (table->rowCount() > limit) table->removeRow(0);
        table->setUpdatesEnabled(updatesEnabled);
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
    // The RX focus (±10 Hz) is shown unfiltered in the QSO/RX window on the right; the decode table follows the
    // view filters there too.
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
        const bool hidden = !ft8DecodeRowPassesFilter(row);
        m_tableFt8Rx->setRowHidden(row, hidden);
        if (hidden) armFt8WorkedExpiry(row);
    }
}

void MainWindow::armFt8WorkedExpiry(int row)
{
    const int days = m_settings.ftDecodeFilterWorkedDays;
    if (!m_settings.ftDecodeFilterWorked || days <= 0 || m_tableFt8Rx == nullptr) return;
    const QTableWidgetItem *messageItem = m_tableFt8Rx->item(row, 4);
    if (messageItem == nullptr || !messageItem->data(kFtWorkedRole).toBool()) return;
    const QDateTime last = messageItem->data(kFtLastQsoUtcRole).toDateTime();
    const QDateTime now = QDateTime::currentDateTimeUtc();
    if (!FtDecodeFilter::hiddenAsWorked(true, last, days, now)) return;   // hidden for another reason
    const qint64 expiryMs = last.toMSecsSinceEpoch() + qint64{days} * 86400000 + 1000;
    if (m_ft8WorkedExpiryAtMs != 0 && m_ft8WorkedExpiryAtMs <= expiryMs) return;   // an earlier check is armed
    m_ft8WorkedExpiryAtMs = expiryMs;
    const quint64 generation = ++m_ft8WorkedExpiryGeneration;
    // At most one day ahead: a later moment is armed again by the check itself (rows still hidden re-arm it).
    const qint64 delayMs = qBound(qint64{0}, expiryMs - now.toMSecsSinceEpoch(), qint64{86400000});
    QTimer::singleShot(int(delayMs), this, [this, generation]() {
        if (generation != m_ft8WorkedExpiryGeneration) return;
        m_ft8WorkedExpiryAtMs = 0;
        recheckFt8HiddenRows();
    });
}

void MainWindow::recheckFt8HiddenRows()
{
    if (m_tableFt8Rx == nullptr) return;
    bool shown = false;
    for (int row = 0; row < m_tableFt8Rx->rowCount(); ++row) {
        if (!m_tableFt8Rx->isRowHidden(row)) continue;
        applyFt8DecodeFilterToRow(row);
        shown = shown || !m_tableFt8Rx->isRowHidden(row);
    }
    if (shown && (m_chkFt8AutoScroll == nullptr || m_chkFt8AutoScroll->isChecked())) scheduleFt8DecodeScroll();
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
    const QColor txBackground = FtDecodeColours::themed(mmColourFromSetting(m_settings.ftHighlightTxBackground, QColor(0xee, 0xee, 0x00)),
                                                        QColor(0xee, 0xee, 0x00),
                                                        FtDecodeColours::isDark(m_tableFt8Rx->palette().color(QPalette::Base)));
    const QColor txText = mmColourFromSetting(m_settings.ftHighlightTxForeground, QColor(0, 0, 0));
    const QColor txForeground = FtDecodeColours::readable(txText, txBackground, txText == QColor(0, 0, 0));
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
    // A worker can publish its previous slot after the dial has moved.
    if (!m_offlineAnalysisActive && decode.slotStartUtcMs > 0 &&
        decode.slotStartUtcMs < m_ftHistoryBandChangedUtcMs) return;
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
    if (!presentationOnly) adoptStrongerFtCopy(decode);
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
                if (!M3::strongerFtCopy(e.decode, decode)) e.decode = decode;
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
                                                         m_tableFt8QsoHistory != nullptr ? m_tableFt8QsoHistory->palette().color(QPalette::Base) : QColor(Qt::white),
                                                         mmColourFromSetting(m_settings.ftHighlightMyCallForeground, QColor(255, 0, 0)) == QColor(255, 0, 0)));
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
