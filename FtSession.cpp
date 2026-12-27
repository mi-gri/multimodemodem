// FT8/FT4 QSO session of MainWindow: decode batches to the sequencer, QSO steps, retries, late finals, paused QSOs, double messages.
// Split off mainwindow.cpp unchanged (refactoring of mainwindow.cpp, see tools/mainwindow_split.py).

#include <chrono>
#include <QScopedValueRollback>
#include <QTimeZone>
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

void MainWindow::handleFt8DecodeBatchStarted(qint64 slotStartUtcMs, const QString &phase)
{
    if (!m_offlineAnalysisActive && slotStartUtcMs > 0 && slotStartUtcMs < m_ftHistoryBandChangedUtcMs) return;
    m_ft8DecodeBatchActive = true;
    m_ft8DecodeBatchSlotStartUtcMs = slotStartUtcMs;
    m_ft8DecodeBatchPhase = phase;
    m_ft8PendingSequencerBatch.clear();
    m_ft8PendingDisplayBatch.clear();
    m_ft8DeferredDecodeLogs.clear();
}

int MainWindow::selectBestFt8SequencerDecode(const QVector<Ft8RxDecoder::Decode> &decodes) const
{
    if (m_ft8OperatorStopLatched || decodes.isEmpty()) {
        return -1;
    }

    const QString myCall = stationCallsign();
    FtQsoSequencer::Context context = m_ftSession.makeContext(
        myCall,
        (m_spinFt8RxFreq != nullptr) ? m_spinFt8RxFreq->value() : m_settings.ft8RxFrequencyHz,
        (m_spinFt8TxFreq != nullptr) ? m_spinFt8TxFreq->value() : m_settings.ft8TxFrequencyHz);
    context.txActive = m_txRunning || m_ftTxWorkerRunning ||
                       (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning());
    context.startToleranceHz = 25;
    context.stopToleranceHz = 50;

    auto actionRank = [](FtQsoSequencer::Action action) {
        switch (action) {
        case FtQsoSequencer::Action::StopTx:       return 5000;
        case FtQsoSequencer::Action::InterruptAndArmRow: return 4500;
        case FtQsoSequencer::Action::Complete:     return 4000;
        case FtQsoSequencer::Action::ArmRow:       return 3000;
        case FtQsoSequencer::Action::RetryCurrent: return 2000;
        case FtQsoSequencer::Action::None:         return 0;
        case FtQsoSequencer::Action::Ignore:       return -1000;
        }
        return -1000;
    };

    int bestIndex = -1;
    int bestScore = std::numeric_limits<int>::min();
    for (int i = 0; i < decodes.size(); ++i) {
        FtQsoSequencer::Decode seqDecode;
        seqDecode.message = decodes.at(i).message;
        seqDecode.snrDb = decodes.at(i).snrDb;
        seqDecode.frequencyHz = decodes.at(i).frequencyHz;
        seqDecode.slotStartUtcMs = decodes.at(i).slotStartUtcMs;
        seqDecode.slotPeriodMs = decodes.at(i).slotPeriodMs;
        const FtQsoSequencer::Decision decision = FtQsoSequencer::evaluateDecode(seqDecode, context);
        // The station I called works somebody else (anywhere in the passband): handled like a stop, but a clear reply
        // of the same station to me in the same batch wins.
        const bool targetBusy = decision.action != FtQsoSequencer::Action::StopTx && ftTargetWorksOther(decision.parsed, decodes.at(i));
        if (targetBusy) {
            if (bestScore < 100) { bestScore = 100; bestIndex = i; }
            continue;
        }

        if (decision.action != FtQsoSequencer::Action::StopTx) {
            if (decision.action == FtQsoSequencer::Action::Ignore ||
                !decision.parsed.addressedToMe ||
                decision.parsed.senderCall.isEmpty() ||
                FtDecodedText::callMatches(decision.parsed.senderCall, myCall)) {
                continue;
            }
            if (m_ftSession.qsoActive && !m_ftSession.dxCall.trimmed().isEmpty() &&
                !FtDecodedText::callMatches(decision.parsed.senderCall, m_ftSession.dxCall)) {
                continue;
            }
        }

        // A station that must not be started now does not take the slot away from another caller.
        if (!m_ftSession.qsoActive && !decision.parsed.senderCall.isEmpty() &&
            (ftOperatorBlocked(decision.parsed.senderCall) ||
             const_cast<MainWindow *>(this)->ftAutoStartRefusal(decision.parsed.senderCall, decodes.at(i).slotStartUtcMs, false).size() > 0)) {
            continue;
        }

        // The station I work talks to somebody else near my TX frequency: stop, unless it answers me in the same batch.
        if (decision.action == FtQsoSequencer::Action::StopTx) {
            if (bestScore < 100) { bestScore = 100; bestIndex = i; }
            continue;
        }
        int score = actionRank(decision.action);
        score += static_cast<int>(decision.nextState) * 20;
        if (decision.parsed.addressedToMe) score += 300;
        if (!m_ftSession.dxCall.trimmed().isEmpty() &&
            FtDecodedText::callMatches(decision.parsed.senderCall, m_ftSession.dxCall)) score += 500;
        score += qBound(-30, decodes.at(i).snrDb, 20);
        if (score > bestScore || (score == bestScore && bestIndex >= 0 && decodes.at(i).snrDb > decodes.at(bestIndex).snrDb)) {
            bestScore = score;
            bestIndex = i;
        }
    }
    if (bestScore <= 0) return -1;
    if (!m_ftSession.qsoActive && decodes.at(bestIndex).apDecode) {
        // An a-priori copy starts no QSO: the strongest ordinary copy of the same message does.
        const int apIndex = bestIndex;
        for (int i = 0; i < decodes.size(); ++i)
            if (!decodes.at(i).apDecode && M3::sameFtTransmission(decodes.at(i), decodes.at(apIndex)) &&
                (bestIndex == apIndex || decodes.at(i).snrDb > decodes.at(bestIndex).snrDb)) bestIndex = i;
    }
    return bestIndex;
}

bool MainWindow::ftReplyMayStillChange() const
{
    if (m_ft8OperatorStopLatched || m_ftQsoHeldForOperator || m_shutdownInProgress) return false;
    if (m_txRunning || m_ftTxWorkerRunning || (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning()))
        return m_hasDeferredFt8TxPlan && !m_deferredFt8TxPlan.operatorRequested;   // the one on air stays as it is
    if (m_pendingFt8PttKeyed || m_pendingFt8PttPrearmed || m_txPreparationPending || m_ft8AudioStartRequested) return false;
    if (!m_ft8PendingTxArmed) return !m_hasDeferredFt8TxPlan && m_pendingFt8TxPlan.message.trimmed().isEmpty();   // nothing planned: only the QSO data
    if (m_pendingFt8TxPlan.operatorRequested || m_pendingFt8TxPlan.tune) return false;
    // Only while the PTT lead has not begun and the new plan gets the same slot: the reply never goes out later.
    constexpr int kReplanMarginMs = 250;
    return QDateTime::currentMSecsSinceEpoch() + kFtPttPrearmLeadMs + kReplanMarginMs < m_pendingFt8TxPlan.slotBoundaryUtcMs &&
           selectedFt8TxSlotBoundaryUtcMs(false) == m_pendingFt8TxPlan.slotBoundaryUtcMs;
}

void MainWindow::adoptStrongerFtCopy(const Ft8RxDecoder::Decode &decode)
{
    for (Ft8LateFinal &pending : m_ft8LateFinals)
        if (M3::strongerFtCopy(decode, pending.decode)) pending.decode = decode;

    const bool forDouble = m_doubleTx.valid && M3::strongerFtCopy(decode, m_doubleTx.partner.decode);
    const bool forPartner = m_ftSession.qsoActive && FtDecodedText::callMatches(m_ftSession.dxCall, m_ftPartnerDecodeCall) &&
                            M3::strongerFtCopy(decode, m_ftPartnerDecode);
    if ((!forDouble && !forPartner) || !ftReplyMayStillChange()) return;

    const bool deferred = m_hasDeferredFt8TxPlan;
    const bool planned = deferred || m_ft8PendingTxArmed;
    const FtTxPlan plan = deferred ? m_deferredFt8TxPlan : m_pendingFt8TxPlan;
    const QString plannedMessage = plan.message.trimmed().toUpper();
    QString message = plannedMessage;

    if (forDouble) {
        // The second station of a planned double message: its report is in that text.
        if (!planned || plannedMessage != m_doubleTx.combined) return;
        const QString combined = M3::FtDoubleMessage::build(m_doubleTx.callA, m_doubleTx.partner.call, stationCallsign(), decode.snrDb);
        if (combined.isEmpty()) return;
        m_doubleTx.partner.decode = decode;
        m_doubleTx.combined = combined;
        m_doubleTx.report = M3::FtDoubleMessage::reportText(M3::FtDoubleMessage::fieldReportDb(decode.snrDb));
        m_doubleTx.plainReportMessage = QStringLiteral("%1 %2 %3").arg(m_doubleTx.partner.call.trimmed().toUpper(), stationCallsign(), m_doubleTx.report);
        message = combined;
    } else {
        // The report comes from this message only when the planned transmission is its first answer; a repeat keeps the
        // report the station already has.
        const bool acknowledged = m_ftSession.reportSent.startsWith(QLatin1Char('R'));
        const bool reportFromCopy = planned && plan.tag != QStringLiteral("RETRY") &&
            m_ftSession.state == (acknowledged ? Ft8SequencerState::SendingRReport : Ft8SequencerState::SendingReport) &&
            m_ftSession.reportSent == formatFt8SignalReport(m_ftPartnerDecode.snrDb, acknowledged);
        m_ftPartnerDecode = decode;
        m_ftSession.audioFreqHz = decode.frequencyHz;
        m_ftSession.haveLastSnr = true;
        m_ftSession.lastSnrDb = decode.snrDb;
        m_ftSession.lastSnrMessage = decode.message.trimmed().toUpper();
        updateFt8SignalReportUi();
        // RX follows the stronger copy; TX goes by the operator's TX strategy as for any reply (hold: stays). Before the
        // messages are rebuilt, they carry the TX frequency.
        if (decode.frequencyHz >= 100 && decode.frequencyHz <= 3000)
            applyFt8RuntimeFrequencySelection(decode.frequencyHz, QStringLiteral("stronger copy of %1").arg(m_ftSession.dxCall), true);
        const QString oldReport = m_ftSession.reportSent;
        const int reportRow = acknowledged ? FtStandardMessageSet::Tx4RReport : FtStandardMessageSet::Tx3Report;
        const bool reverseDouble = m_reverseDoubleTx.valid && plannedMessage == m_reverseDoubleTx.combined;
        if (reportFromCopy && (reverseDouble || plannedMessage == m_ftStandardMessages.message(reportRow).trimmed().toUpper())) {
            m_ftSession.reportSent = formatFt8SignalReport(decode.snrDb, acknowledged);
            refreshFt8StandardMessages();
            message = m_ftStandardMessages.message(reportRow).trimmed().toUpper();
            if (reverseDouble) {
                const QString combined = M3::FtDoubleMessage::build(m_reverseDoubleTx.callA, m_reverseDoubleTx.callB, stationCallsign(), decode.snrDb);
                if (combined.isEmpty()) {
                    m_ftSession.reportSent = oldReport;
                    refreshFt8StandardMessages();
                    return;
                }
                m_reverseDoubleTx.plainReportMessage = message;
                m_reverseDoubleTx.combined = combined;
            }
        } else {
            refreshFt8StandardMessages();
        }
    }
    traceFtAutomation("qso.stronger_copy", forDouble ? "double_message" : "partner",
                      {{"rx_message", decode.message}, {"rx_slot_utc_ms", decode.slotStartUtcMs}, {"snr_db", decode.snrDb},
                       {"rx_audio_hz", decode.frequencyHz}, {"tx_message", message}});
    if (planned) scheduleFt8SequencerMessage(message, plan.tag);
    updateFt8SequencerUi();
}

void MainWindow::queueFt8SequencerDecode(const Ft8RxDecoder::Decode &decode)
{
    if (m_ft8DecodeBatchPhase.endsWith(QStringLiteral(" presentation"))) return;
    if (!m_ft8DecodeBatchActive) {
        processFt8SequencerDecode(decode);
        return;
    }

    for (Ft8RxDecoder::Decode &queued : m_ft8PendingSequencerBatch) {
        if (queued.slotStartUtcMs == decode.slotStartUtcMs &&
            queued.message.trimmed().compare(decode.message.trimmed(), Qt::CaseInsensitive) == 0 &&
            qAbs(queued.frequencyHz - decode.frequencyHz) <= 12) {
            if (decode.snrDb > queued.snrDb) {
                queued = decode;
            }
            return;
        }
    }
    m_ft8PendingSequencerBatch.append(decode);
}

void MainWindow::handleFt8DecodeBatchFinished(qint64 slotStartUtcMs, const QString &phase)
{
    if (!m_offlineAnalysisActive && slotStartUtcMs > 0 && slotStartUtcMs < m_ftHistoryBandChangedUtcMs) {
        if (m_ft8DecodeBatchSlotStartUtcMs == slotStartUtcMs) {
            m_ft8PendingDisplayBatch.clear();
            m_ft8PendingSequencerBatch.clear();
            m_ft8DeferredDecodeLogs.clear();
            m_ft8DecodeBatchActive = false;
            m_ft8DecodeBatchSlotStartUtcMs = 0;
            m_ft8DecodeBatchPhase.clear();
        }
        return;
    }

    // Apply all visual rows in one GUI transaction. Decoder rows were queued
    // while the batch was active, so the table, log, overlays and scroll bar do
    // not repaint 20-30 times at the end of a busy FT slot.
    QElapsedTimer uiBatchTimer;
    uiBatchTimer.start();
    const QVector<Ft8RxDecoder::Decode> displayBatch = m_ft8PendingDisplayBatch;
    m_ft8PendingDisplayBatch.clear();
    m_ft8UiBatchApplying = true;
    const bool sortingEnabled = m_tableFt8Rx != nullptr && m_tableFt8Rx->isSortingEnabled();
    if (m_tableFt8Rx != nullptr) {
        m_tableFt8Rx->setUpdatesEnabled(false);
        m_tableFt8Rx->setSortingEnabled(false);
    }
    // U-003 / P-28: where a slow batch spends its time (rows, table end, overlays, report, performance, log).
    qint64 phaseNs[6] = {};
    qint64 phaseMark = uiBatchTimer.nsecsElapsed();
    const auto phaseEnd = [&](int i) { const qint64 now = uiBatchTimer.nsecsElapsed(); phaseNs[i] += now - phaseMark; phaseMark = now; };
    qint64 worstRowNs = 0;
    QString worstRow;
    for (const Ft8RxDecoder::Decode &decode : displayBatch) {
        const qint64 rowStart = uiBatchTimer.nsecsElapsed();
        handleFt8DecodeReady(decode);
        const qint64 rowNs = uiBatchTimer.nsecsElapsed() - rowStart;
        if (rowNs > worstRowNs) { worstRowNs = rowNs; worstRow = decode.message; }
    }
    phaseEnd(0);
    if (m_tableFt8Rx != nullptr) {
        m_tableFt8Rx->setSortingEnabled(sortingEnabled);
        m_tableFt8Rx->setUpdatesEnabled(true);
        m_tableFt8Rx->viewport()->update();
        if (m_chkFt8AutoScroll == nullptr || m_chkFt8AutoScroll->isChecked()) {
            m_tableFt8Rx->scrollToBottom();
        }
    }
    m_ft8UiBatchApplying = false;
    phaseEnd(1);

    updateFt8WaterfallOverlays();
    phaseEnd(2);
    updateFt8SignalReportUi();
    phaseEnd(3);
    updateFt8DecodePerformanceUi();
    phaseEnd(4);
    if (!m_ft8DeferredDecodeLogs.isEmpty()) {
        appendLog(m_ft8DeferredDecodeLogs.join(QLatin1Char('\n')));
        m_ft8DeferredDecodeLogs.clear();
    }
    phaseEnd(5);
    const double uiBatchMs = static_cast<double>(uiBatchTimer.nsecsElapsed()) / 1000000.0;
    M3Runtime::SystemResourceManager::instance().observeGuiFrame(uiBatchMs);
    if (uiBatchMs > 25.0) {
        appendLog(QStringLiteral("FT UI batch: %1 row(s) presented in %2 ms")
                      .arg(displayBatch.size())
                      .arg(uiBatchMs, 0, 'f', 1), M3::LogLevel::Detail);
        const auto ms = [](qint64 ns) { return qRound64(double(ns) / 100000.0) / 10.0; };
        SessionDiagnostics::instance().record("ft.ui.batch", {{"rows", int(displayBatch.size())}, {"total_ms", ms(qint64(uiBatchMs * 1e6))},
            {"rows_ms", ms(phaseNs[0])}, {"table_end_ms", ms(phaseNs[1])}, {"overlays_ms", ms(phaseNs[2])},
            {"report_ms", ms(phaseNs[3])}, {"perf_ms", ms(phaseNs[4])}, {"log_ms", ms(phaseNs[5])},
            {"worst_row_ms", ms(worstRowNs)}, {"worst_row", worstRow.left(40)}});
    }

    const QVector<Ft8RxDecoder::Decode> sequencerBatch = m_ft8PendingSequencerBatch;
    m_ft8PendingSequencerBatch.clear();
    m_ft8DecodeBatchActive = false;
    m_ft8DecodeBatchSlotStartUtcMs = 0;
    m_ft8DecodeBatchPhase.clear();

    // Presentation batches must never choose a caller, arm TX, or end an RX wait.
    if (phase.endsWith(QStringLiteral(" presentation"))) return;

    const int bestIndex = selectBestFt8SequencerDecode(sequencerBatch);
    if (bestIndex >= 0) {
        processFt8SequencerDecode(sequencerBatch.at(bestIndex));
    }

    if (phase == QStringLiteral("boundary") &&
        slotStartUtcMs == m_ftSession.retryReplySlotUtcMs) {
        finishFt8ResponseWait(m_ftSession.retryGeneration, slotStartUtcMs);
    }
    // P-63: whatever led to a QSO without a transmission, it ends with the second slot in a row in which nothing is planned.
    if (phase == QStringLiteral("boundary")) {
        if (!ftQsoWithoutTx()) m_ftQsoWithoutTxSlotMs = 0;
        else if (m_ftQsoWithoutTxSlotMs == 0) m_ftQsoWithoutTxSlotMs = slotStartUtcMs;
        else if (slotStartUtcMs > m_ftQsoWithoutTxSlotMs) { m_ftQsoWithoutTxSlotMs = 0; dropFtQsoWithoutTx(QStringLiteral("two_slots_idle")); }
    }
    if (!m_workQueue.isEmpty()) {
        m_ft8FullAutoCqSelectionTimer.stop();
        processWorkQueue();
    }
    if (phase == QStringLiteral("boundary") && slotStartUtcMs != m_autoTickSlotUtcMs) {
        m_autoTickSlotUtcMs = slotStartUtcMs;
        autoStageSlotTick();
    }
}

void MainWindow::processFt8SequencerDecode(const Ft8RxDecoder::Decode &decode)
{
    if (m_ft8OperatorStopLatched) {
        return;
    }
    const QString myCall = stationCallsign();
    if (myCall.isEmpty()) {
        return;
    }

    const bool autoSeq = true;

    FtQsoSequencer::Decode seqDecode;
    seqDecode.message = decode.message;
    seqDecode.snrDb = decode.snrDb;
    seqDecode.frequencyHz = decode.frequencyHz;
    seqDecode.slotStartUtcMs = decode.slotStartUtcMs;
    seqDecode.slotPeriodMs = decode.slotPeriodMs;

    FtQsoSequencer::Context seqContext = m_ftSession.makeContext(
        myCall,
        (m_spinFt8RxFreq != nullptr) ? m_spinFt8RxFreq->value() : m_settings.ft8RxFrequencyHz,
        (m_spinFt8TxFreq != nullptr) ? m_spinFt8TxFreq->value() : m_settings.ft8TxFrequencyHz);
    seqContext.txActive = m_txRunning || m_ftTxWorkerRunning ||
                          (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning());
    seqContext.startToleranceHz = 25;
    seqContext.stopToleranceHz = 50;

    FtQsoSequencer::Decision decision = FtQsoSequencer::evaluateDecode(seqDecode, seqContext);
    const FtQsoSequencer::ParsedMessage &parsed = decision.parsed;
    if (decision.action != FtQsoSequencer::Action::Ignore || parsed.addressedToMe ||
        (!m_ftSession.dxCall.isEmpty() && FtDecodedText::callMatches(parsed.senderCall,m_ftSession.dxCall)))
        traceFtAutomation("qso.rx_decision",decision.logLine.isEmpty() ? "sequencer_evaluation" : decision.logLine,
            {{"rx_message",decode.message},{"rx_slot_utc_ms",decode.slotStartUtcMs},{"snr_db",decode.snrDb},
             {"decision_action",static_cast<int>(decision.action)},{"tx_row",decision.txRow},{"addressed_to_me",parsed.addressedToMe}},true);

    // Another copy of the message the QSO already acted on, on another frequency: nothing new. A stronger one has been
    // taken over before (adoptStrongerFtCopy) if my transmission had not begun.
    if (m_ftSession.qsoActive && FtDecodedText::callMatches(m_ftSession.dxCall, m_ftPartnerDecodeCall) &&
        M3::sameFtTransmission(decode, m_ftPartnerDecode) && qAbs(decode.frequencyHz - m_ftPartnerDecode.frequencyHz) > 12) return;

    // The station I answered after its CQ starts a QSO with somebody else before it answered me: my call ends, the
    // station goes back to the queue with its marks and waits for a fresh CQ; this is no attempt without reply.
    // Same way out as the sequencer's stop near my TX frequency (it also covers that case for this station).
    const bool targetBusy = ftTargetWorksOther(parsed, decode);
    if (targetBusy) {
        decision.action = FtQsoSequencer::Action::StopTx;
        decision.logLine = uiText("ft_target_busy_log", "FT: %1 is working %2 instead of answering me; my call ends, %1 stays in the queue until a fresh CQ.")
                               .arg(parsed.senderCall, parsed.receiverCall);
    }

    const bool sameAsRecentlyCompleted = !m_lastCompletedFt8Call.isEmpty() &&
        !parsed.senderCall.isEmpty() &&
        FtDecodedText::callMatches(parsed.senderCall, m_lastCompletedFt8Call) &&
        m_lastCompletedFt8Utc.isValid() &&
        qAbs(m_lastCompletedFt8Utc.secsTo(QDateTime::currentDateTimeUtc())) <= 120;
    if (!m_ftSession.qsoActive && sameAsRecentlyCompleted &&
        (parsed.final73 || parsed.rr73 || parsed.rrr || parsed.addressedToMe)) {
        // The partner repeats his R report: he did not hear my RR73. Send it again
        // (twice at most, only with automatic TX permitted); anything else is a late
        // duplicate and ignored.
        const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
        const QString partnerKey = parsed.senderCall.trimmed().toUpper();
        if (m_ftResendCall != partnerKey || nowMs - m_ftResendFirstMs > 180000) {
            m_ftResendCall = partnerKey;
            m_ftResendCount = 0;
            m_ftResendFirstMs = nowMs;
        }
        const bool repeatedReport = parsed.addressedToMe && parsed.rReport && !parsed.final73 && !parsed.rr73 && !parsed.rrr;
        if (!(repeatedReport && m_ftResendCount < 2 && autoTxPermitted() && !m_ft8OperatorStopLatched &&
              ftAutoQsoFilterReason(parsed.senderCall).isEmpty())) {
            appendLog(QString("FT sequencer: ignoring late/repeated post-QSO decode from %1; QSO was already completed.")
                          .arg(parsed.senderCall));
            return;
        }
        ++m_ftResendCount;
        appendLog(QString("FT sequencer: %1 repeats the report; RR73 is sent again (%2/2).").arg(parsed.senderCall).arg(m_ftResendCount));
        m_ftSession.startQso(parsed.senderCall, QString(), decode.frequencyHz);
        m_ftSession.state = FtQsoSession::State::WaitingRReport;
        m_ftSession.autoLogDone = true;   // already logged
        seqContext = m_ftSession.makeContext(
            myCall,
            (m_spinFt8RxFreq != nullptr) ? m_spinFt8RxFreq->value() : m_settings.ft8RxFrequencyHz,
            (m_spinFt8TxFreq != nullptr) ? m_spinFt8TxFreq->value() : m_settings.ft8TxFrequencyHz);
        seqContext.txActive = false;
        seqContext.startToleranceHz = 25;
        seqContext.stopToleranceHz = 50;
        decision = FtQsoSequencer::evaluateDecode(seqDecode, seqContext);
    }

    // The idle time is checked before a decode may start anything.
    if (!m_ftSession.qsoActive) enforceAutoIdle();

    // During my QSO with another station: a paused QSO's R-report goes out with the next report (double message).
    if (m_ftSession.qsoActive && parsed.addressedToMe && !parsed.senderCall.isEmpty() &&
        !FtDecodedText::callMatches(parsed.senderCall, m_ftSession.dxCall) && planReverseDoubleMessage(parsed, decode)) {
        updateFt8SequencerUi();
        return;
    }

    // A late message of a station whose QSO was given up without a reply continues that QSO.
    if (!m_ftSession.qsoActive && parsed.addressedToMe && !parsed.senderCall.isEmpty() &&
        resumePausedFt8Qso(parsed, decode)) {
        seqContext = m_ftSession.makeContext(
            myCall,
            (m_spinFt8RxFreq != nullptr) ? m_spinFt8RxFreq->value() : m_settings.ft8RxFrequencyHz,
            (m_spinFt8TxFreq != nullptr) ? m_spinFt8TxFreq->value() : m_settings.ft8TxFrequencyHz);
        seqContext.txActive = m_txRunning || m_ftTxWorkerRunning ||
                              (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning());
        seqContext.startToleranceHz = 25;
        seqContext.stopToleranceHz = 50;
        decision = FtQsoSequencer::evaluateDecode(seqDecode, seqContext);
        if (decision.action == FtQsoSequencer::Action::Ignore || decision.action == FtQsoSequencer::Action::None) {
            // Nothing to send for this message: do not keep an empty QSO that blocks the automation.
            appendLog(uiText("ft_resume_nothing_log", "QSO with %1 not resumed: his message needs no reply.").arg(parsed.senderCall));
            m_ftSession.clearQso();
            if (m_ft8RxDecoder != nullptr)
                QMetaObject::invokeMethod(m_ft8RxDecoder, "setQsoDeadlineActive", Qt::QueuedConnection, Q_ARG(bool, false));
            updateFt8SequencerUi();
            return;
        }
        m_ftTxOriginHint = uiText("ft_origin_resumed", "QSO with %1 resumed (his late message after the QSO was given up)").arg(parsed.senderCall);
    }

    // A call that would start a QSO while the operator has done nothing (no CQ,
    // no QSO) is an automatic transmission: only with Auto mode, never while the
    // QSY plan runs, and on a band with TX permission.
    if (decision.startsQso && !m_ftSession.qsoActive) {
        // A new QSO never starts from an a-priori (AP) decode or an implausible
        // callsign: AP decodes assume my own call and can produce phantom callers.
        const QString phantom = decode.apDecode ? QStringLiteral("a-priori (AP) decode")
                              : !ftCallerPlausible(parsed.senderCall) ? QStringLiteral("implausible callsign")
                                                                     : QString();
        if (!phantom.isEmpty()) {
            static QString lastPhantom;
            if (lastPhantom != parsed.senderCall) {
                lastPhantom = parsed.senderCall;
                appendLog(QStringLiteral("FT: %1 does not start a QSO automatically (%2); double-click to answer.")
                              .arg(parsed.senderCall, phantom));
            }
            return;
        }
    }
    // Only a CQ or call the operator started answers everybody. A CQ of the automation (also between two CQs and
    // shortly after the series) keeps the country/continent filter and "only wanted stations" (P-53).
    const bool engaged = ftOperatorEngaged();
    if (decision.startsQso && !m_ftSession.qsoActive && !(engaged && m_ftSession.operatorStarted)) {
        // Unsolicited caller: needs automatic TX, the switch "Answer calls without own
        // CQ" (Filter menu) and a country/continent that is not blocked.
        const QString blockReason = waitOnlyBlocks(parsed.senderCall) ? QStringLiteral("only wanted stations are answered")
                                                                     : ftAutoQsoFilterReason(parsed.senderCall);
        const bool answersCalls = m_settings.ftAnswerUnsolicited || m_ftServingSolicitedCaller || ftOwnActivityRecent();
        const bool mayAnswer = engaged || (autoStageActive() && autoTxPermitted() && m_autoPlanner.stage() != 0 && answersCalls);
        if (!mayAnswer || !blockReason.isEmpty()) {
            static QString lastCaller;
            const QString callerKey = parsed.senderCall + QLatin1Char('|') + blockReason;
            if (lastCaller != callerKey) {
                lastCaller = callerKey;
                appendLog(QStringLiteral("FT: the call from %1 is not answered automatically (%2).")
                              .arg(parsed.senderCall,
                                   !blockReason.isEmpty() ? blockReason
                                   : !autoTxPermitted() ? QStringLiteral("automatic TX is off, paused by the QSY plan or not allowed on this band")
                                   : !autoStageActive() ? QStringLiteral("Auto is paused")
                                                        : QStringLiteral("\"Answer calls without own CQ\" is off")));
            }
            return;
        }
    }

    // Every QSO that would start from a decode (unsolicited caller, reply to a CQ): not with a station the operator
    // cleared, and a station that gave no reply only ends that pause a limited number of times.
    if (decision.startsQso && !m_ftSession.qsoActive) {
        const QString refusal = ftAutoStartRefusal(parsed.senderCall, decode.slotStartUtcMs, true);
        if (!refusal.isEmpty()) {
            static QString lastRefused;
            if (lastRefused != parsed.senderCall) {
                lastRefused = parsed.senderCall;
                appendLog(QStringLiteral("FT: the call from %1 is not answered automatically (%2).").arg(parsed.senderCall, refusal));
            }
            return;
        }
    }

    if (decision.action == FtQsoSequencer::Action::StopTx) {
        if (!decision.logLine.isEmpty()) {
            appendLog(decision.logLine);
        }
        if (m_ftSlotScheduler != nullptr) {
            ++m_txRequestGeneration; m_catCommand->cancel();
        QMetaObject::invokeMethod(m_ftSlotScheduler, "cancelTransmission", Qt::QueuedConnection);
        }
        m_ft8PendingTxArmed = false;
        m_ft8AudioStartRequested = false;
        m_ft8PendingTxToken.clear();
        m_pendingFt8TxPlan.message.clear();
        m_pendingFt8TxPlan.tag.clear();
        m_pendingFt8PreparedModulator.reset();
        m_pendingFt8TxPlan = FtTxPlan();
        m_hasDeferredFt8TxPlan = false;
        m_deferredFt8TxPlan.message.clear();
        m_deferredFt8TxPlan.tag.clear();
        m_deferredFt8TxPlan = FtTxPlan();
        m_ftSession.deferredState = Ft8SequencerState::Idle;
        const QString abandonedCall = m_ftSession.dxCall.trimmed().toUpper();
        m_ftSession.clearQso();
        if (m_ft8RxDecoder != nullptr) {
            QMetaObject::invokeMethod(m_ft8RxDecoder, "setQsoDeadlineActive", Qt::QueuedConnection, Q_ARG(bool, false));
        }
        updateCatRotatorQsoTarget(QStringLiteral("FT QSO abandoned: %1 is working another station")
                                      .arg(abandonedCall.isEmpty() ? QStringLiteral("DX") : abandonedCall));
        if (m_pendingFt8PttPrearmed || m_pendingFt8PttKeyed || m_txPreparationPending ||
            m_txRunning || m_ftTxWorkerRunning || (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning())) {
            stopImageTx();
        }
        if (targetBusy) requeueFtTargetWorkingOther(parsed, decode);
        updateFt8SequencerUi();
        return;
    }

    if (decision.action == FtQsoSequencer::Action::Ignore ||
        !parsed.addressedToMe || parsed.senderCall.isEmpty() || FtDecodedText::callMatches(parsed.senderCall, myCall)) {
        return;
    }

    if (m_ftSession.qsoActive && !m_ftSession.dxCall.isEmpty() && !FtDecodedText::callMatches(parsed.senderCall, m_ftSession.dxCall)) {
        // WSJT-X style: while a QSO is active, ignore third-party callers for the
        // auto-sequencer.  They still remain visible in the decode/history table.
        return;
    }

    const bool operatorChoseSender = m_editFt8DxCall != nullptr &&
        FtDecodedText::callMatches(parsed.senderCall, m_editFt8DxCall->text().trimmed().toUpper());
    if (!m_ftSession.qsoActive && !operatorChoseSender) {
        // A new caller after my directed CQ (CQ USA ...) from outside that
        // destination is not answered automatically; a double-click still works.
        const QString targetSkip = ftCqTargetSkipReason(parsed.senderCall);
        if (!targetSkip.isEmpty()) {
            traceFtAutomation("caller.ignore", "outside_cq_destination", {{"candidate_call", parsed.senderCall}, {"rx_message", decode.message}}, true);
            appendLog(QStringLiteral("FT sequencer: caller %1 ignored (%2).").arg(parsed.senderCall, targetSkip));
            return;
        }
    }

    const QString parsedSenderKey = parsed.senderCall.trimmed().toUpper();
    if (!parsedSenderKey.isEmpty() && m_ft8AutoNoResponseCooldown.contains(parsedSenderKey)) {
        m_ft8AutoNoResponseCooldown.remove(parsedSenderKey);
        appendLog(QString("FT sequencer: late reply from %1 received; no-response cooldown cleared and QSO resumed.")
                      .arg(parsedSenderKey));
    }

    if (m_editFt8DxCall != nullptr) {
        const QSignalBlocker blockDxCall(m_editFt8DxCall);
        m_editFt8DxCall->setText(parsed.senderCall);
        m_settings.ft8DxCallsign = parsed.senderCall;
    }
    const bool safeDecodedGrid = !parsed.grid.isEmpty() &&
                                 !parsed.final73 && !parsed.rr73 && !parsed.rrr &&
                                 parsed.report.isEmpty() &&
                                 !isFt8AckLikeGridTrap(parsed.grid);
    if (safeDecodedGrid && m_editFt8DxGrid != nullptr) {
        const QSignalBlocker blockDxGrid(m_editFt8DxGrid);
        m_editFt8DxGrid->setText(parsed.grid.left(4));
        m_settings.ft8DxGrid = parsed.grid.left(4);
    }
    if (decode.frequencyHz >= 100 && decode.frequencyHz <= 3000) {
        // Runtime-only marker tracking: RX focus follows the active target and
        // TX follows the selected TX-frequency strategy without rewriting the
        // full settings profile on every decode.
        applyFt8RuntimeFrequencySelection(decode.frequencyHz,
                                          QStringLiteral("sequencer target %1").arg(parsed.senderCall),
                                          true);
    }

    m_ftSession.haveLastSnr = true;
    m_ftSession.lastSnrDb = decode.snrDb;
    m_ftSession.lastSnrMessage = decode.message.trimmed().toUpper();
    m_ftPartnerDecode = decode;
    m_ftPartnerDecodeCall = parsed.senderCall.trimmed().toUpper();
    updateFt8SignalReportUi();

    // No applyFt8Settings() here: it writes persistent settings and rebuilds UI.
    // Decode-driven QSO advancement must remain a lightweight runtime path.

    if (!autoSeq) {
        refreshFt8StandardMessages();
        updateFt8SequencerUi();
        return;
    }

    const bool wasQsoActive = m_ftSession.qsoActive;
    // The operator's CQ or call counts only while a reply can still be expected (not an old, finished one).
    const bool answerToOperatorCq = m_ftSession.operatorStarted && !wasQsoActive && ftOperatorEngaged();
    if (decision.startsQso && !wasQsoActive) {
        // A decoded reply has turned an unanswered CQ into a real QSO.
        // Stop CQ-repeat state here; after the QSO MM must remain in RX and
        // wait for an explicit operator action, not restart CQ automatically.
        // Auto mode: the series goes on after the QSO (completeFt8Qso).
        m_ftCqResumeAfterQso = m_ftSession.cqRepeatActive && m_chkFt8CqRepeat != nullptr && m_chkFt8CqRepeat->isChecked();
        m_ftSession.cqRepeatActive = false;
        m_ftSession.resumeCqAfterQso = false;
    }
    m_ftSession.applyDecision(decision);
    traceFtAutomation("qso.advance","decoded_reply",{{"rx_message",decode.message},{"decision_action",static_cast<int>(decision.action)}});
    if (!decision.startsQso && m_ftSession.dxCall.isEmpty()) {
        m_ftSession.startQso(parsed.senderCall, parsed.grid, decision.audioFreqHz);
    }
    // A reply to the operator's own CQ is the operator's QSO; every other new QSO from a decode is automatic.
    if (decision.startsQso && !wasQsoActive) m_ftSession.operatorStarted = answerToOperatorCq;
    if (m_ftSession.qsoActive || decision.startsQso) {
        removeFt8QueuedCaller(m_ftSession.dxCall.isEmpty() ? parsed.senderCall : m_ftSession.dxCall);
        if (m_ft8RxDecoder != nullptr) {
            QMetaObject::invokeMethod(m_ft8RxDecoder, "setDxCall", Qt::QueuedConnection, Q_ARG(QString, m_ftSession.dxCall));
            QMetaObject::invokeMethod(m_ft8RxDecoder, "setQsoDeadlineActive", Qt::QueuedConnection, Q_ARG(bool, true));
        }
        updateCatRotatorQsoTarget(QStringLiteral("FT sequencer target %1").arg(m_ftSession.dxCall));
    }
    if (!decision.logLine.isEmpty()) {
        appendLog(decision.logLine);
    }

    if (decision.refreshStandardMessages) {
        refreshFt8StandardMessages();
    } else {
        refreshFt8StandardMessages();
    }

    const auto armRow = [this, &decode](int row, const QString &tag, Ft8SequencerState nextState) {
        QString msg = selectFt8TxRow(row);
        if (msg.trimmed().isEmpty()) {
            return;
        }
        if (row == 4 && nextState == Ft8SequencerState::SendingRr73) msg = maybeDoubleMessage(msg, decode);
        if (m_tableFt8TxMessages != nullptr && m_tableFt8TxMessages->item(row, 0) != nullptr) {
            m_tableFt8TxMessages->scrollToItem(m_tableFt8TxMessages->item(row, 0), QAbstractItemView::PositionAtCenter);
        }
        m_ftSession.state = nextState;
        scheduleFt8SequencerMessage(msg, tag);
    };

    switch (decision.action) {
    case FtQsoSequencer::Action::ArmRow:
        armRow(decision.txRow, decision.tag, decision.nextState);
        return;
    case FtQsoSequencer::Action::InterruptAndArmRow:
        // A newer, higher-priority terminal message arrived while an older
        // FT frame was already on air.  FT symbols cannot be changed in place:
        // stop the obsolete frame, queue exactly one final message, and let
        // handleTxStopped() arm it for the next valid UTC period.
        armRow(decision.txRow, decision.tag, decision.nextState);
        if (m_txRunning || m_ftTxWorkerRunning ||
            (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning())) {
            stopImageTx();
        }
        return;
    case FtQsoSequencer::Action::RetryCurrent:
        m_ftSession.state = decision.nextState;
        scheduleFt8RetryIfNeeded();
        updateFt8SequencerUi();
        return;
    case FtQsoSequencer::Action::Complete:
        m_ftSession.state = decision.nextState;
        completeFt8Qso(decision.completeReason);
        return;
    case FtQsoSequencer::Action::StopTx:
        if (m_ftSlotScheduler != nullptr) {
            ++m_txRequestGeneration; m_catCommand->cancel();
        QMetaObject::invokeMethod(m_ftSlotScheduler, "cancelTransmission", Qt::QueuedConnection);
        }
        m_ft8PendingTxArmed = false;
        m_ft8PendingTxToken.clear();
        m_pendingFt8TxPlan.message.clear();
        m_pendingFt8TxPlan.tag.clear();
        m_pendingFt8PreparedModulator.reset();
        m_pendingFt8TxPlan = FtTxPlan();
        if (m_txRunning || m_ftTxWorkerRunning || (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning())) {
            stopImageTx();
        }
        updateFt8SequencerUi();
        return;
    case FtQsoSequencer::Action::None:
    case FtQsoSequencer::Action::Ignore:
        break;
    }

    updateFt8SequencerUi();
}

void MainWindow::handleFt8TxCompleted()
{
    if (m_ftSession.lastTxPlan.tune) {
        return;
    }
    finishReverseDoubleMessage();   // A's QSO completed by the combined transmission (B goes on below)

    const QString completedTag = m_ftSession.lastTxPlan.tag.trimmed().toUpper();
    const QDateTime now = QDateTime::currentDateTimeUtc();

    if (completedTag == QStringLiteral("CQ") && m_ftSession.cqRepeatActive && !m_ftSession.qsoActive) {
        if(!m_ftSession.noteCqTxCompleted())return;
        if ((m_ftSession.cqRepeatTotal>0 && m_ftSession.cqRepeatRemaining <= 0) ||
            (m_ftSession.cqRepeatDeadlineUtc.isValid() && now >= m_ftSession.cqRepeatDeadlineUtc)) {
            m_ftSession.cqRepeatActive = false;
            m_ftSession.state = Ft8SequencerState::Idle;
            if(m_chkFt8CqRepeat){const QSignalBlocker block(m_chkFt8CqRepeat);m_chkFt8CqRepeat->setChecked(false);}
            m_settings.ft8CqRepeat=false;
            savePersistentSettings();
            appendLog("FT8 CQ retry count reached; staying in RX.");
            updateFt8SequencerUi();
            autoStageCqSeriesUnanswered();
            return;
        }
        m_ftSession.state = Ft8SequencerState::CallingCq;
        scheduleFt8SequencerMessage(selectFt8TxRow(0), QStringLiteral("CQ"));
        return;
    }

    if (!m_ftSession.qsoActive) {
        updateFt8SequencerUi();
        QTimer::singleShot(0, this, [this]() { activateNextFt8QueuedCaller(); });
        return;
    }

    if (m_ftSession.state == Ft8SequencerState::SendingRReport && !m_ftSession.dxCall.isEmpty()) {
        // Both reports are exchanged now. Should the QSO be given up (no answer,
        // the station turns to someone else) and the RR73 still come later,
        // it is a complete QSO: see handleFt8LateFinal().
        Ft8RReportQso &late = m_ft8RReportQsos[AdifLogbook::normalizeCallsign(m_ftSession.dxCall)];
        late.session = m_ftSession;
        late.rReportSentUtc = now;
    }

    const FtQsoSequencer::TxCompleteDecision decision = FtQsoSequencer::onTxCompleted(m_ftSession.state);
    m_ftSession.state = decision.nextState;
    traceFtAutomation("qso.advance","tx_completed");

    if (!decision.logLine.isEmpty()) {
        appendLog(decision.logLine);
    }

    switch (decision.action) {
    case FtQsoSequencer::Action::RetryCurrent:
        scheduleFt8RetryIfNeeded();
        break;
    case FtQsoSequencer::Action::Complete:
        completeFt8Qso(decision.completeReason);
        finishDoubleMessage();   // the second station of a double message continues from here
        return;
    case FtQsoSequencer::Action::None:
    case FtQsoSequencer::Action::Ignore:
    case FtQsoSequencer::Action::ArmRow:
    case FtQsoSequencer::Action::InterruptAndArmRow:
    case FtQsoSequencer::Action::StopTx:
        break;
    }
    updateFt8SequencerUi();
}

void MainWindow::completeFt8Qso(const QString &reason)
{
    if (!m_ftSession.qsoActive && m_ftSession.dxCall.isEmpty()) {
        return;
    }

    m_ftSession.state = Ft8SequencerState::Completed;
    m_ftSession.retryMessage.clear();
    m_ftSession.retryTag.clear();
    m_ftSession.retryRemaining = 0;
    if (m_ftSlotScheduler != nullptr) {
        ++m_txRequestGeneration; m_catCommand->cancel();
        QMetaObject::invokeMethod(m_ftSlotScheduler, "cancelTransmission", Qt::QueuedConnection);
    }
    if (m_pendingFt8PttKeyed && !m_txRunning && !m_ftTxWorkerRunning) {
        unkeyPttAfterTx();
    }
    m_ft8PendingTxArmed = false;
    m_ft8PendingTxToken.clear();
    m_pendingFt8TxPlan.message.clear();
    m_pendingFt8TxPlan.tag.clear();
    m_pendingFt8PreparedModulator.reset();
    m_pendingFt8TxPlan = FtTxPlan();
    m_pendingFt8PttPrearmed = false;
    m_pendingFt8PttKeyed = false;
    m_ft8AudioStartRequested = false;
    m_ftSession.activeTxRow = -1;
    const QString completedCall = m_ftSession.dxCall.trimmed().toUpper();
    const bool countSessionQso = m_ftSession.qsoActive;
    appendLog(currentAdifMode() + " QSO completed: " + (completedCall.isEmpty() ? QStringLiteral("--") : completedCall) + " (" + reason + ")");
    traceFtAutomation("qso.complete",reason);
    autoLogFt8Qso(reason);
    if (countSessionQso) {
        ++m_ftSessionQsoCount;
        updateFt8SessionQueueUi();
    }

    m_ft8RReportQsos.remove(AdifLogbook::normalizeCallsign(completedCall));

    m_lastCompletedFt8Call = completedCall;
    m_lastCompletedFt8Utc = QDateTime::currentDateTimeUtc();
    m_lastCompletedFt8Reason = reason;
    restartAutoIdle();   // a completed QSO is activity
    if (!completedCall.isEmpty()) {
        m_workQueue.clearAttempts(completedCall);
        // A kept station stays visible as worked until the operator removes it; any other entry is done.
        if (m_haveActiveQueueEntry && FtDecodedText::callMatches(m_activeQueueEntry.call, completedCall) && m_activeQueueEntry.kept &&
            m_workQueue.indexOf(completedCall) < 0) {
            M3::FtQueueEntry done = m_activeQueueEntry;
            done.workedUtc = QDateTime::currentDateTimeUtc();
            done.pinned = false;
            done.noReplyUntilUtc = QDateTime();
            m_workQueue.upsert(done, done.workedUtc);
        } else if (const int idx = m_workQueue.indexOf(completedCall); idx >= 0) {
            if (m_workQueue.entries.at(idx).kept) m_workQueue.entries[idx].workedUtc = QDateTime::currentDateTimeUtc();
            else m_workQueue.removeCall(completedCall);
        }
        if (m_haveActiveQueueEntry && FtDecodedText::callMatches(m_activeQueueEntry.call, completedCall)) m_haveActiveQueueEntry = false;
        persistFtQueueKeeps();
        refreshFtCqWorkListUi();
    }
    if (!completedCall.isEmpty() && isWaitedStation(completedCall)) {
        // The station the operator was waiting for is worked: off the list.
        for (int i = m_settings.ftWaitStations.size() - 1; i >= 0; --i)
            if (FtDecodedText::callMatches(completedCall, m_settings.ftWaitStations.at(i))) m_settings.ftWaitStations.removeAt(i);
        m_settings.save();
        if (m_automodesWaitEdit != nullptr) {
            const QSignalBlocker block(m_automodesWaitEdit);
            m_automodesWaitEdit->setText(m_settings.ftWaitStations.join(QStringLiteral(", ")));
        }
        appendLog(uiText("ft_wait_done_log", "%1 is worked: no longer wanted.").arg(completedCall));
    }

    m_ftSession.qsoActive = false;
    m_ftSession.operatorStarted = false;   // what comes next is not the operator's any more
    if (m_ft8RxDecoder != nullptr) {
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setQsoDeadlineActive", Qt::QueuedConnection, Q_ARG(bool, false));
    }
    updateCatRotatorQsoTarget(QStringLiteral("QSO completed: %1").arg(reason));
    m_ftSession.cqRepeatActive = false;
    m_ftSession.resumeCqAfterQso = false;
    m_hasDeferredFt8TxPlan = false;
    m_deferredFt8TxPlan.message.clear();
    m_deferredFt8TxPlan.tag.clear();
    m_deferredFt8TxPlan = FtTxPlan();
    m_ftSession.deferredState = Ft8SequencerState::Idle;
    // Auto stages: the planner may switch between answering and calling CQ after this QSO.
    if (countSessionQso) autoStageQsoCompleted();
    const bool autoQsoArmed = autoTxPermitted() && m_chkFt8FullAutoQso != nullptr && m_chkFt8FullAutoQso->isChecked();
    // Auto mode: a CQ series that was running when the reply came continues
    // after every QSO with a fresh count.  Without Auto mode, or after STOP,
    // m³ stays in RX until the operator starts CQ again.
    const bool resumeCq = m_ftCqResumeAfterQso && !autoQsoArmed && autoTxPermitted() &&
                          m_chkFt8CqRepeat != nullptr && m_chkFt8CqRepeat->isChecked() && !m_ft8OperatorStopLatched;
    m_ftCqResumeAfterQso = false;
    if (autoQsoArmed) {
        appendLog(currentAdifMode() + " QSO complete: Auto QSO remains armed and will answer the next decoded CQ subject to blacklist and decode filters.");
    } else if (resumeCq) {
        appendLog(uiText("ft_cq_series_continues_log", "QSO complete: Auto mode restarts the CQ series with a fresh count."));
    } else {
        appendLog(currentAdifMode() + " QSO complete: CQ auto-resume disabled; staying in RX.");
    }
    updateFt8SequencerUi();
    QTimer::singleShot(0, this, [this, resumeCq]() {
        if (activateNextFt8QueuedCaller()) {
            m_ftCqResumeAfterQso = resumeCq;   // the next QSO also continues the series
            return;
        }
        if (resumeCq && !m_ftSession.qsoActive && !m_ft8OperatorStopLatched && autoTxPermitted() &&
            m_chkFt8CqRepeat != nullptr && m_chkFt8CqRepeat->isChecked()) {
            m_ftTxOriginHint = uiText("ft_origin_cq_resumed_qso", "CQ series continued after the QSO");
            startFt8CqRepeat();
            m_ftTxOriginHint.clear();
        }
    });
}

void MainWindow::scheduleFt8RetryIfNeeded()
{
    const QString retryMessage = m_ftSession.retryMessage.trimmed().toUpper();
    if (!m_ftSession.qsoActive || retryMessage.isEmpty()) {
        return;
    }
    if (m_txRunning || m_ftTxWorkerRunning || (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning())) {
        return;
    }
    if (m_ft8PendingTxArmed && m_pendingFt8TxPlan.message.trimmed().toUpper() == retryMessage) {
        updateFt8SequencerUi();
        return;
    }

    const Ft8Mode::Profile profile = Ft8Mode::profileForMode(ui->cmbMode->currentText());
    m_ftSession.noteRetryTxCompleted(profile.slotMs);
    if (m_ftSession.retryRemaining <= 0) {
        // A transmission is unanswered only after its opposite RX period has
        // been decoded. Keep reports, state and the final-73 path alive until
        // then. Repeated decodes cannot consume another transmission attempt.
        const quint64 generation = m_ftSession.retryGeneration;
        const qint64 replySlot = m_ftSession.retryReplySlotUtcMs;
        if (replySlot > 0) {
            const int decodeGraceMs = profile.slotMs >= 15000 ? 2500 : 2000;
            const qint64 deadline = replySlot + profile.slotMs + decodeGraceMs;
            const int delay = static_cast<int>(qBound<qint64>(qint64{0},
                deadline - QDateTime::currentDateTimeUtc().toMSecsSinceEpoch(), qint64{60000}));
            QTimer::singleShot(delay, this, [this, generation, replySlot] {
                finishFt8ResponseWait(generation, replySlot);
            });
        }
        updateFt8SequencerUi();
        return;
    }

    const QString retryModeLabel = (ui != nullptr && ui->cmbMode != nullptr)
        ? Ft8Mode::profileForMode(ui->cmbMode->currentText()).shortLabel
        : QStringLiteral("FT");
    appendLog(QString("%1 retry armed: %2 unanswered transmission(s) left for %3")
                  .arg(retryModeLabel)
                  .arg(m_ftSession.retryRemaining)
                  .arg(retryMessage));
    traceFtAutomation("qso.retry","unanswered_transmission",{{"retry_message",retryMessage},{"reply_slot_utc_ms",m_ftSession.retryReplySlotUtcMs}});
    scheduleFt8SequencerMessage(retryMessage, QStringLiteral("RETRY"));
}

void MainWindow::finishFt8ResponseWait(quint64 retryGeneration, qint64 replySlotUtcMs)
{
    if (!m_ftSession.qsoActive || m_ftSession.retryRemaining > 0 ||
        m_ftSession.retryGeneration != retryGeneration || replySlotUtcMs <= 0 ||
        m_ftSession.retryReplySlotUtcMs != replySlotUtcMs) return;
    const QString dx = m_ftSession.dxCall.trimmed().toUpper();
    const bool fullAutoEnabled = autoTxPermitted() &&
                                 m_chkFt8FullAutoQso != nullptr &&
                                 m_chkFt8FullAutoQso->isChecked();
    if (fullAutoEnabled && !dx.isEmpty()) {
        m_ft8AutoNoResponseCooldown.insert(dx, QDateTime::currentDateTimeUtc().addSecs(15 * 60));
        // Only an attempt the automation started from the queue counts; the operator's own pick does not.
        markQueueNoReply(dx, !m_ftSession.operatorStarted && m_haveActiveQueueEntry &&
                                 FtDecodedText::callMatches(m_activeQueueEntry.call, dx));
        appendLog(QString("FT Auto QSO: %1 gave no reply; skipping this call for 15 minutes and waiting for another CQ.")
                      .arg(dx));
    }
    traceFtAutomation("qso.timeout","no_reply",{{"cooldown_seconds",fullAutoEnabled ? 900 : 0},{"reply_slot_utc_ms",replySlotUtcMs}});
    pauseFt8QsoForLaterReply();   // a late reply from him resumes this QSO
    // Auto mode: a CQ series that was running when this caller answered goes on
    // after the unanswered attempt, as after a completed QSO (decided before the stop).
    const bool resumeCq = m_ftCqResumeAfterQso && autoTxPermitted() && m_chkFt8CqRepeat != nullptr &&
                          m_chkFt8CqRepeat->isChecked() && !m_ft8OperatorStopLatched;
    stopFt8Sequencer(QString("no response after %1 unanswered transmission(s)%2")
                         .arg(qBound(1, m_settings.ft8NoResponseRetryCount, 12))
                         .arg(dx.isEmpty() ? QString() : QStringLiteral(" from ") + dx));
    if (!m_rxRunning && !m_txRunning && m_audioEngine != nullptr && !m_audioEngine->isRunning()) {
        startFt8RxShell();
    }
    m_ftCqResumeAfterQso = false;
    QTimer::singleShot(0, this, [this, resumeCq]() {
        if (activateNextFt8QueuedCaller()) {
            m_ftCqResumeAfterQso = resumeCq;   // the next QSO also continues the series
            return;
        }
        if (!resumeCq) return;
        // Wait the configured number of slots (a late reply still gets its chance),
        // then check every condition again before calling CQ.
        const int waitSlots = qBound(0, m_settings.ft8CqResumeWaitSlots, 10);
        const QString mode = ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QStringLiteral("FT8");
        const int slotMs = Ft8Mode::profileForMode(mode).slotMs;
        const quint64 gen = m_ftCqResumeGen;   // STOP, Tune, mode/band change or SWR stop cancel it
        QTimer::singleShot(waitSlots * slotMs, this, [this, waitSlots, gen, mode]() {
            const QString nowMode = ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString();
            if (gen != m_ftCqResumeGen || nowMode != mode ||
                m_ftSession.qsoActive || m_ftSession.cqRepeatActive || m_ft8OperatorStopLatched || !autoTxPermitted() ||
                m_txRunning || m_txPreparationPending || m_ft8PendingTxArmed || m_hasDeferredFt8TxPlan || m_pendingFt8TxPlan.tune ||
                m_chkFt8CqRepeat == nullptr || !m_chkFt8CqRepeat->isChecked()) return;
            appendLog(uiText("ft_cq_series_continues_noreply_wait_log", "FT Auto mode: no reply; the CQ series continues after %1 wait slot(s).").arg(waitSlots));
            m_ftTxOriginHint = uiText("ft_origin_cq_resumed_noreply", "CQ series continued (the called station gave no reply)");
            startFt8CqRepeat();
            m_ftTxOriginHint.clear();
        });
    });
    updateFt8SequencerUi();
}

void MainWindow::stopFt8Sequencer(const QString &reason)
{
    m_ftQsoHeldForOperator = false;   // the held QSO is over
    m_ftQsoHoldLogged = false;
    ++m_ftCqResumeGen;
    dropDoubleMessage(true);   // a double message that was not sent: the second station goes back to the queue
    dropReverseDoubleMessage(true);   // a planned RR73 to a paused QSO that was not sent: that QSO stays paused
    traceFtAutomation("sequencer.stop",reason);
    if (m_ft8OperatorStopLatched) { refreshFtCqWorkListUi(); }
    m_ftSession.resetAll();
    if (m_ft8RxDecoder != nullptr) {
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setQsoDeadlineActive", Qt::QueuedConnection, Q_ARG(bool, false));
    }
    updateCatRotatorQsoTarget(reason);
    if (m_ftSlotScheduler != nullptr) {
        ++m_txRequestGeneration; m_catCommand->cancel();
        QMetaObject::invokeMethod(m_ftSlotScheduler, "cancelTransmission", Qt::QueuedConnection);
    }
    if (m_pendingFt8PttKeyed && !m_txRunning && !m_ftTxWorkerRunning) {
        unkeyPttAfterTx();
    }
    m_ft8PendingTxArmed = false;
    m_ft8PendingTxToken.clear();
    m_pendingFt8TxPlan.message.clear();
    m_pendingFt8TxPlan.tag.clear();
    m_pendingFt8PreparedModulator.reset();
    m_pendingFt8TxPlan = FtTxPlan();
    m_pendingFt8PttPrearmed = false;
    m_pendingFt8PttKeyed = false;
    m_ft8AudioStartRequested = false;
    m_ftSession.activeTxRow = -1;
    m_hasDeferredFt8TxPlan = false;
    m_deferredFt8TxPlan.message.clear();
    m_deferredFt8TxPlan.tag.clear();
    m_deferredFt8TxPlan = FtTxPlan();
    m_ftSession.deferredState = Ft8SequencerState::Idle;
    if (m_ft8OperatorStopLatched ||
        (!m_keepAutoCqEntriesOnStop && !(m_autoStagePaused && m_autoPauseKeepsQueue) && !canCollectFt8FullAutoCqs())) {
        m_workQueue.removeSource(M3::QueueSource::AutoCq);
        m_ft8AutoCqBusySlots.clear();
    }
    m_ft8FullAutoCqSelectionTimer.stop();
    if (!reason.trimmed().isEmpty()) {
        appendLog(uiText("log.ft8_sequencer_stopped", "FT8 sequencer stopped:")
                      .replace(QStringLiteral("FT8"), Ft8Mode::profileForMode(ui->cmbMode->currentText()).shortLabel) +
                  QLatin1Char(' ') + reason.trimmed());
    }
    updateFt8SequencerUi();
}

void MainWindow::clearFt8Dx()
{
    const QString dx = m_ftSession.dxCall.trimmed().toUpper().isEmpty() && m_editFt8DxCall != nullptr
        ? m_editFt8DxCall->text().trimmed().toUpper()
        : m_ftSession.dxCall.trimmed().toUpper();
    const bool txActive = m_txRunning || m_ftTxWorkerRunning ||
                          (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning());
    traceFtAutomation("operator.clear_dx", dx.isEmpty() ? QStringLiteral("no DX") : dx, {{"tx_active", txActive}});

    if (txActive) {
        // Same TX cancel path as STOP, but Auto QSO, CQ repeat and the queue
        // stay on and continue after the cleared QSO.
        stopFt8ShellImpl(true);
    } else {
        stopFt8Sequencer(QStringLiteral("Clear DX") + (dx.isEmpty() ? QString() : QStringLiteral(" (%1)").arg(dx)));
    }
    if (!dx.isEmpty()) {
        // Like a given-up QSO: no automatic answer to this station for 15 minutes.
        m_ft8AutoNoResponseCooldown.insert(dx, QDateTime::currentDateTimeUtc().addSecs(15 * 60));
        m_ftOperatorBlocks.insert(dx.trimmed().toUpper(), QDateTime::currentDateTimeUtc().addSecs(15 * 60));   // only you end this
        markQueueNoReply(dx);
        removeFt8QueuedCaller(dx);
    }
    if (m_editFt8DxCall != nullptr) m_editFt8DxCall->clear();
    if (m_editFt8DxGrid != nullptr) m_editFt8DxGrid->clear();
    applyFt8Settings();
    refreshFt8StandardMessages();
    if (!m_ft8PendingTxArmed && !m_txRunning) setFt8ActiveTxRow(FtStandardMessageSet::Tx1Cq);   // no report to nobody
    appendLog(uiText("ft_clear_dx_log", "Clear DX: QSO ended, messages reset."));

    // Serve the next caller once the transmitter is really free (a stopped
    // TX unwinds asynchronously); give up quietly after about 3 s.
    auto attempt = std::make_shared<std::function<void(int)>>();
    *attempt = [this, attempt](int left) {
        const bool busy = m_txRunning || m_ftTxWorkerRunning ||
                          (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning());
        if (!busy) {
            if (!activateNextFt8QueuedCaller()) startFt8CqRepeatIfIdle(QStringLiteral("Clear DX"));
            return;
        }
        if (left > 0) QTimer::singleShot(250, this, [attempt, left]() { (*attempt)(left - 1); });
    };
    QTimer::singleShot(0, this, [attempt]() { (*attempt)(12); });
}

void MainWindow::handleFt8LateFinal(const Ft8RxDecoder::Decode &decode, const QString &senderCall)
{
    const QString call = AdifLogbook::normalizeCallsign(senderCall);
    if (call.isEmpty()) return;
    if (m_ftSession.qsoActive && FtDecodedText::callMatches(call, m_ftSession.dxCall)) {
        return;   // the running QSO: the normal sequencer handles it
    }
    const QDateTime now = QDateTime::currentDateTimeUtc();
    constexpr qint64 kLateFinalMaxAgeSeconds = 15 * 60;
    for (auto it = m_ft8RReportQsos.begin(); it != m_ft8RReportQsos.end();) {
        if (!it->rReportSentUtc.isValid() || it->rReportSentUtc.secsTo(now) > kLateFinalMaxAgeSeconds) it = m_ft8RReportQsos.erase(it);
        else ++it;
    }
    auto it = m_ft8RReportQsos.find(call);
    if (it == m_ft8RReportQsos.end()) return;

    FtQsoSession session = it->session;
    m_ft8RReportQsos.erase(it);
    session.autoLogDone = false;
    autoLogFt8QsoFor(session, QStringLiteral("late final acknowledgement received"));
    appendLog(QStringLiteral("FT late final: %1 sent %2 after the QSO had been given up; both reports were exchanged, QSO logged. A 73 follows after the current QSO.")
                  .arg(call, decode.message.trimmed().toUpper()));
    traceFtAutomation("qso.late_final","logged",{{"candidate_call",call},{"rx_message",decode.message},{"rx_slot_utc_ms",decode.slotStartUtcMs}},true);

    // Answer the RR73 (not a plain 73) with one 73, as the normal sequencer does.
    if (!parsed73IsReplyWorthy(decode.message)) return;
    Ft8LateFinal pending;
    pending.session = session;
    pending.session.autoLogDone = true;
    pending.decode = decode;
    pending.receivedUtc = now;
    for (int i = m_ft8LateFinals.size() - 1; i >= 0; --i) {
        if (FtDecodedText::callMatches(m_ft8LateFinals.at(i).session.dxCall, call)) m_ft8LateFinals.removeAt(i);
    }
    m_ft8LateFinals.append(pending);
    QTimer::singleShot(0, this, [this]() { activateNextFt8QueuedCaller(); });
}

bool MainWindow::parsed73IsReplyWorthy(const QString &message)
{
    // RR73/RRR expect a final 73; a plain 73 ends the QSO without reply.
    const QStringList parts = message.trimmed().toUpper().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    return !parts.isEmpty() && (parts.last() == QStringLiteral("RR73") || parts.last() == QStringLiteral("RRR"));
}

bool MainWindow::activateNextFt8LateFinal()
{
    if (m_ft8OperatorStopLatched || !Ft8Mode::isFamilyMode(ui->cmbMode->currentText())) return false;
    const QDateTime now = QDateTime::currentDateTimeUtc();
    // A 73 is only worth sending while the station may still listen for it.
    constexpr qint64 kLate73MaxAgeSeconds = 120;
    while (!m_ft8LateFinals.isEmpty()) {
        const Ft8LateFinal pending = m_ft8LateFinals.takeFirst();
        if (!pending.receivedUtc.isValid() || pending.receivedUtc.secsTo(now) > kLate73MaxAgeSeconds) {
            appendLog(QStringLiteral("FT late final: no 73 to %1, its RR73 is more than 2 minutes old (QSO is logged).")
                          .arg(pending.session.dxCall));
            continue;
        }
        if (!pending.session.operatorStarted && !autoTxPermitted()) {
            appendLog(QStringLiteral("FT late final: no 73 to %1, automatic transmissions are off (QSO is logged).")
                          .arg(pending.session.dxCall));
            continue;
        }
        // Restore the given-up QSO in its "waiting for RR73" state and hand the
        // RR73 to the normal sequencer: it sends the 73 in the right period and
        // completes the QSO (already logged, so no second log entry).
        selectFt8OppositePeriodFromDecode(pending.decode);
        m_ftPartnerDecode = Ft8RxDecoder::Decode();
        m_ftSession.clearQso();
        m_ftSession.startQso(pending.session.dxCall, pending.session.dxGrid, pending.session.audioFreqHz,
                             pending.session.qsoStartUtc.isValid() ? pending.session.qsoStartUtc : now);
        m_ftSession.reportSent = pending.session.reportSent;
        m_ftSession.reportReceived = pending.session.reportReceived;
        m_ftSession.autoLogDone = true;
        m_ftSession.operatorStarted = pending.session.operatorStarted;
        m_ftSession.state = Ft8SequencerState::WaitingFinal73;
        m_ft8AutoNoResponseCooldown.remove(pending.session.dxCall.trimmed().toUpper());
        appendLog(QStringLiteral("FT late final: sending 73 to %1.").arg(pending.session.dxCall));
        traceFtAutomation("qso.late_final","send_73",{{"candidate_call",pending.session.dxCall},{"rx_message",pending.decode.message}});
        processFt8SequencerDecode(pending.decode);
        if (m_ftSession.qsoActive || m_ft8PendingTxArmed || m_hasDeferredFt8TxPlan) return true;
    }
    return false;
}

void MainWindow::pauseFt8QsoForLaterReply()
{
    if (!m_ftSession.qsoActive || m_ftSession.dxCall.trimmed().isEmpty()) return;
    using State = FtQsoSession::State;
    const State st = m_ftSession.state;
    if (st != State::SendingLocator && st != State::WaitingReport && st != State::SendingReport && st != State::WaitingRReport)
        return;   // later states are covered by the late-final handling
    Ft8PausedQso paused;
    paused.call = m_ftSession.dxCall.trimmed().toUpper();
    paused.grid = m_ftSession.dxGrid;
    paused.audioHz = m_ftSession.audioFreqHz;
    paused.reportSent = m_ftSession.reportSent;
    paused.reportReceived = m_ftSession.reportReceived;
    paused.state = st;
    paused.operatorStarted = m_ftSession.operatorStarted;
    paused.startUtc = m_ftSession.qsoStartUtc;
    paused.pausedUtc = QDateTime::currentDateTimeUtc();
    paused.autoTx = autoTxPermitted() || (m_haveActiveQueueEntry && FtDecodedText::callMatches(m_activeQueueEntry.call, paused.call));
    const QDateTime now = paused.pausedUtc;
    for (auto it = m_ft8PausedQsos.begin(); it != m_ft8PausedQsos.end();) {
        if (it->pausedUtc.secsTo(now) > 15 * 60) it = m_ft8PausedQsos.erase(it);
        else ++it;   // QHash iterators have no operator+ (macOS Qt)
    }
    m_ft8PausedQsos.insert(AdifLogbook::normalizeCallsign(paused.call), paused);
    traceFtAutomation("qso.paused", "no_reply", {{"candidate_call", paused.call}});
}

bool MainWindow::resumePausedFt8Qso(const FtQsoSequencer::ParsedMessage &parsed, const Ft8RxDecoder::Decode &decode)
{
    if (m_ft8PausedQsos.isEmpty() || m_ft8OperatorStopLatched || m_offlineAnalysisActive || m_shutdownInProgress) return false;
    if (decode.apDecode) return false;   // a phantom must not revive a QSO
    const QString key = AdifLogbook::normalizeCallsign(parsed.senderCall.trimmed().toUpper());
    auto it = m_ft8PausedQsos.find(key);
    if (it == m_ft8PausedQsos.end()) return false;
    if (it->pausedUtc.secsTo(QDateTime::currentDateTimeUtc()) > 15 * 60) { m_ft8PausedQsos.erase(it); return false; }
    // His message must continue the exchange (report, R-report, RR73/73), not start a new one.
    const bool continues = parsed.rReport || parsed.rr73 || parsed.rrr || parsed.final73 || !parsed.report.trimmed().isEmpty();
    if (!continues) return false;
    // Gates: a known frequency on a band with TX permission; an Auto-started QSO resumes only while Auto mode may
    // transmit (not in stage 0), a manually started one may also resume without Auto mode.
    if (!txBandPermitted(false) || isFtCallBlacklisted(parsed.senderCall)) return false;
    if (it->autoTx && !(autoStageActive() && autoTxPermitted() && m_autoPlanner.stage() != 0 && ftAutoQsoFilterReason(parsed.senderCall).isEmpty() &&
                        !waitOnlyBlocks(parsed.senderCall))) return false;
    if (!ftAutoStartRefusal(parsed.senderCall, decode.slotStartUtcMs, true).isEmpty()) return false;
    const Ft8PausedQso paused = it.value();
    m_ft8PausedQsos.erase(it);
    m_ftSession.clearQso();
    m_ftSession.cqRepeatActive = false;
    m_ftSession.startQso(paused.call, paused.grid, decode.frequencyHz > 0 ? decode.frequencyHz : paused.audioHz, paused.startUtc);
    m_ftSession.reportSent = paused.reportSent;
    m_ftSession.reportReceived = paused.reportReceived;
    m_ftSession.state = paused.state;
    m_ftSession.operatorStarted = paused.operatorStarted;
    if (m_editFt8DxCall != nullptr) {
        const QSignalBlocker blockDxCall(m_editFt8DxCall);
        m_editFt8DxCall->setText(paused.call);
        m_settings.ft8DxCallsign = paused.call;
    }
    if (m_editFt8DxGrid != nullptr && !paused.grid.isEmpty()) {
        const QSignalBlocker blockDxGrid(m_editFt8DxGrid);
        m_editFt8DxGrid->setText(paused.grid);
        m_settings.ft8DxGrid = paused.grid;
    }
    if (m_ft8RxDecoder != nullptr) {
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setDxCall", Qt::QueuedConnection, Q_ARG(QString, paused.call));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setQsoDeadlineActive", Qt::QueuedConnection, Q_ARG(bool, true));
    }
    updateCatRotatorQsoTarget(QStringLiteral("QSO resumed: %1").arg(paused.call));
    appendLog(uiText("ft_resume_log", "QSO with %1 resumed: his message arrived after the QSO had been given up.").arg(paused.call));
    traceFtAutomation("qso.resume", "late_reply", {{"candidate_call", paused.call}, {"rx_message", decode.message}});
    return true;
}

// ---------------------------------------------------------------------------
// Double message: when RR73 goes to A and a regular caller B is waiting whose call arrived in the same
// kind of slot, ONE transmission carries both: "A RR73; B <MYCALL> -nn". A's QSO is complete with it, B has his
// report and continues like after a plain report. FT8 only; independent of Auto mode (it only adds B to a
// transmission that happens anyway); B must pass the same checks as any queued caller.
// ---------------------------------------------------------------------------
QString MainWindow::maybeDoubleMessage(const QString &rr73Message, const Ft8RxDecoder::Decode &decode)
{
    if (!m_settings.ftDoubleMessage || m_ft8OperatorStopLatched) return rr73Message;
    if (m_doubleTx.valid) {
        // The same RR73 planned again (the plan was replaced by an equal one): keep the combined text.
        const QString same = rr73Message.trimmed().toUpper();
        if (QDateTime::currentMSecsSinceEpoch() - m_doubleTx.createdMs < 45000 && same.contains(m_doubleTx.callA)) return m_doubleTx.combined;
        dropDoubleMessage(true);   // a plan that never ran: B goes back to the queue
    }
    const QString modeName = ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString();
    const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
    if (profile.shortLabel.compare(QStringLiteral("FT8"), Qt::CaseInsensitive) != 0) return rr73Message;
    QStringList words = rr73Message.trimmed().toUpper().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (words.size() != 3 || words.at(2) != QStringLiteral("RR73")) return rr73Message;
    QString plainA = words.at(0);
    plainA.remove(QLatin1Char('<')).remove(QLatin1Char('>'));
    const QString callA = plainA.trimmed().toUpper();   // a portable call (DL1ABC/P) is not a standard call: no double message
    const QString myCall = stationCallsign();
    if (!M3::FtDoubleMessage::isStandardCall(callA) || myCall.isEmpty()) return rr73Message;

    const QDateTime now = QDateTime::currentDateTimeUtc();
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    for (int idx : m_workQueue.order(now)) {
        const M3::FtQueueEntry entry = m_workQueue.entries.at(idx);
        if (entry.source != M3::QueueSource::Caller || entry.noReply(now) || entry.pinned) continue;
        const QString callB = entry.call.trimmed().toUpper();
        if (FtDecodedText::callMatches(callB, callA) || isFtCallBlacklisted(callB) || !ftCallerPlausible(callB) ||
            !ftAutoQsoFilterReason(callB).isEmpty() || !ftCqTargetSkipReason(callB).isEmpty() || waitOnlyBlocks(callB) || ftOperatorBlocked(callB)) continue;
        // B called me with his locator (a first call), recently, and in a slot of the same parity as A's.
        const ParsedFt8Message pb = parseFt8MessageText(entry.decode.message, myCall);
        if (!pb.addressedToMe || pb.grid.trimmed().isEmpty() || FtDecodedText::isAckLikeGridTrap(pb.grid) ||
            !pb.report.isEmpty() || pb.rr73 || pb.rrr || pb.final73) continue;
        if (nowMs - entry.decode.slotStartUtcMs > 3 * profile.slotMs) continue;
        if (!M3::FtDoubleMessage::sameParity(decode.slotStartUtcMs, entry.decode.slotStartUtcMs, profile.slotMs)) continue;
        const QString combined = M3::FtDoubleMessage::build(callA, callB, myCall, entry.decode.snrDb);
        if (combined.isEmpty()) continue;
        m_doubleTx.valid = true;
        m_doubleTx.createdMs = QDateTime::currentMSecsSinceEpoch();
        m_doubleTx.callA = callA;
        m_doubleTx.combined = combined;
        m_doubleTx.modeName = modeName;
        m_doubleTx.band = m_cmbFt8Band ? m_cmbFt8Band->currentText().trimmed().toLower() : m_settings.ft8Band;
        m_doubleTx.partner = entry;
        m_doubleTx.report = M3::FtDoubleMessage::reportText(M3::FtDoubleMessage::fieldReportDb(entry.decode.snrDb));
        m_doubleTx.plainReportMessage = QStringLiteral("%1 %2 %3").arg(callB, myCall, m_doubleTx.report);
        m_workQueue.removeCall(callB);
        updateFt8SessionQueueUi();
        refreshFtCqWorkListUi();
        appendLog(uiText("ft_double_log", "Double message: RR73 to %1 and the report for %2 in one transmission.").arg(callA, callB));
        traceFtAutomation("tx.double_message", "rr73_plus_report", {{"candidate_call", callB}, {"tx_message", combined}});
        m_ftTxOriginHint = uiText("ft_origin_double", "QSO sequence with %1 plus the answer to %2 (double message)").arg(callA, callB);
        return combined;
    }
    return rr73Message;
}

// ---------------------------------------------------------------------------
// Reverse double message: my QSO with B is at the report (B gets "B MYCALL -nn") and A, whose QSO I had left with my
// report (paused: double-click to another station, no-reply limit), answers with his R-report. Instead of making A
// wait until B is done, the next report to B carries A's RR73: "A RR73; B <MYCALL> -nn". A is complete and logged,
// B continues unchanged. Same conditions as the double message (switch on, FT8, standard calls) and the gates of a
// resumed QSO; A must have sent in the slot parity of B (both listen when I transmit).
// ---------------------------------------------------------------------------
bool MainWindow::planReverseDoubleMessage(const FtQsoSequencer::ParsedMessage &parsed, const Ft8RxDecoder::Decode &decode)
{
    if (!m_settings.ftDoubleMessage || m_ft8OperatorStopLatched || m_offlineAnalysisActive || m_shutdownInProgress) return false;
    if (decode.apDecode || !parsed.rReport || m_doubleTx.valid || m_reverseDoubleTx.valid) return false;
    if (!m_ftSession.qsoActive) return false;
    using State = FtQsoSession::State;
    if (m_ftSession.state != State::SendingReport && m_ftSession.state != State::WaitingRReport) return false;
    const QString modeName = ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString();
    const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
    if (profile.shortLabel.compare(QStringLiteral("FT8"), Qt::CaseInsensitive) != 0) return false;
    const QString callA = parsed.senderCall.trimmed().toUpper();
    const QString callB = m_ftSession.dxCall.trimmed().toUpper();
    const QString myCall = stationCallsign();
    if (myCall.isEmpty() || FtDecodedText::callMatches(callA, callB) ||
        !M3::FtDoubleMessage::isStandardCall(callA) || !M3::FtDoubleMessage::isStandardCall(callB)) return false;
    auto it = m_ft8PausedQsos.find(AdifLogbook::normalizeCallsign(callA));
    if (it == m_ft8PausedQsos.end() || it->reportSent.trimmed().isEmpty()) return false;   // A must have my report
    if (it->pausedUtc.secsTo(QDateTime::currentDateTimeUtc()) > 15 * 60) return false;
    // Gates of a resumed QSO.
    if (!txBandPermitted(false) || isFtCallBlacklisted(callA) || ftOperatorBlocked(callA)) return false;
    if (it->autoTx && !(autoStageActive() && autoTxPermitted() && m_autoPlanner.stage() != 0 && ftAutoQsoFilterReason(callA).isEmpty() &&
                        !waitOnlyBlocks(callA))) return false;
    // A transmitted in the slot parity opposite to mine, so he listens when I transmit.
    const bool txFirst = (m_radioFt8TxFirst != nullptr) ? m_radioFt8TxFirst->isChecked() : true;
    const int myParity = txFirst ? 0 : 1;
    if (profile.slotMs <= 0 || decode.slotStartUtcMs <= 0 || (decode.slotStartUtcMs / profile.slotMs) % 2 == myParity) return false;
    // B gets the report he is getting anyway.
    const QString reportB = m_ftSession.reportSent.trimmed().isEmpty() ? QStringLiteral("-10") : cleanFt8Report(m_ftSession.reportSent);
    bool ok = false;
    const int reportDb = reportB.toInt(&ok);
    const QString combined = M3::FtDoubleMessage::build(callA, callB, myCall, ok ? reportDb : -10);
    if (combined.isEmpty()) return false;
    m_reverseDoubleTx = ReverseDoubleTx();
    m_reverseDoubleTx.valid = true;
    m_reverseDoubleTx.createdMs = QDateTime::currentMSecsSinceEpoch();
    m_reverseDoubleTx.callA = callA;
    m_reverseDoubleTx.callB = callB;
    m_reverseDoubleTx.plainReportMessage = m_ftStandardMessages.message(FtStandardMessageSet::Tx3Report);
    m_reverseDoubleTx.combined = combined;
    m_reverseDoubleTx.reportReceivedA = cleanFt8Report(parsed.report);
    m_reverseDoubleTx.modeName = modeName;
    m_reverseDoubleTx.band = m_cmbFt8Band ? m_cmbFt8Band->currentText().trimmed().toLower() : m_settings.ft8Band;
    m_reverseDoublePausedA = it.value();
    m_ft8PausedQsos.erase(it);
    removeFt8QueuedCaller(callA);   // he is served by this transmission, not later from the queue
    appendLog(uiText("ft_reverse_double_log", "Double message: %1 sent R-report; RR73 to %1 goes with the report for %2 in one transmission.")
                  .arg(callA, callB));
    traceFtAutomation("tx.double_message", "rr73_to_paused_plus_report", {{"candidate_call", callA}, {"tx_message", combined}});
    // A plan for B that is armed but not keyed yet carries it now; otherwise the next report to B does.
    if (m_ft8PendingTxArmed && !m_pendingFt8PttKeyed && !m_txRunning && !m_ftTxWorkerRunning &&
        m_pendingFt8TxPlan.message.trimmed().toUpper() == m_reverseDoubleTx.plainReportMessage) {
        m_ftTxOriginHint = uiText("ft_origin_reverse_double", "RR73 to %1 (his late R-report) with the report for %2 (double message)").arg(callA, callB);
        scheduleFt8SequencerMessage(m_reverseDoubleTx.plainReportMessage, m_pendingFt8TxPlan.tag.isEmpty() ? QStringLiteral("SEQ") : m_pendingFt8TxPlan.tag);
    }
    return true;
}

// The report to B becomes the double message while one is planned (and recent).
QString MainWindow::applyReverseDoubleMessage(const QString &txMessage)
{
    if (!m_reverseDoubleTx.valid) return txMessage;
    if (QDateTime::currentMSecsSinceEpoch() - m_reverseDoubleTx.createdMs > 45000) {
        dropReverseDoubleMessage(true);
        return txMessage;
    }
    const QString modeName = ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString();
    const QString band = m_cmbFt8Band ? m_cmbFt8Band->currentText().trimmed().toLower() : m_settings.ft8Band;
    if (modeName != m_reverseDoubleTx.modeName || band != m_reverseDoubleTx.band ||
        !FtDecodedText::callMatches(m_ftSession.dxCall, m_reverseDoubleTx.callB)) {
        dropReverseDoubleMessage(true);
        return txMessage;
    }
    return txMessage.trimmed().toUpper() == m_reverseDoubleTx.plainReportMessage ? m_reverseDoubleTx.combined : txMessage;
}

// After the combined transmission: A's QSO is complete and logged; B's QSO goes on as after a plain report.
void MainWindow::finishReverseDoubleMessage()
{
    if (!m_reverseDoubleTx.valid) return;
    if (m_ftSession.lastTxPlan.message.trimmed().toUpper() != m_reverseDoubleTx.combined.trimmed().toUpper()) return;
    const ReverseDoubleTx tx = m_reverseDoubleTx;
    const Ft8PausedQso a = m_reverseDoublePausedA;
    m_reverseDoubleTx = ReverseDoubleTx();
    FtQsoSession sessionA;
    sessionA.dxCall = a.call;
    sessionA.dxGrid = a.grid;
    sessionA.audioFreqHz = a.audioHz;
    sessionA.reportSent = a.reportSent;
    sessionA.reportReceived = tx.reportReceivedA;
    sessionA.qsoStartUtc = a.startUtc;
    sessionA.lastTxPlan = m_ftSession.lastTxPlan;
    sessionA.lastTxPlan.dxCall = a.call;   // this transmission went to A as well: its dial counts for the log
    sessionA.lastTxDialHz = m_ftSession.lastTxDialHz;
    sessionA.autoLogDone = false;
    autoLogFt8QsoFor(sessionA, QStringLiteral("RR73 sent (double message)"));
    m_lastCompletedFt8Call = a.call;
    m_lastCompletedFt8Utc = QDateTime::currentDateTimeUtc();
    appendLog(uiText("ft_reverse_double_done_log", "QSO with %1 complete (RR73 in the double message); the QSO with %2 goes on.").arg(a.call, tx.callB));
    traceFtAutomation("qso.complete", "reverse_double_message", {{"candidate_call", a.call}});
}

// The combined transmission did not happen: A's QSO stays paused (his next message may still continue it).
void MainWindow::dropReverseDoubleMessage(bool restorePausedQso)
{
    if (!m_reverseDoubleTx.valid) return;
    m_reverseDoubleTx = ReverseDoubleTx();
    if (restorePausedQso && !m_reverseDoublePausedA.call.isEmpty())
        m_ft8PausedQsos.insert(AdifLogbook::normalizeCallsign(m_reverseDoublePausedA.call), m_reverseDoublePausedA);
    m_reverseDoublePausedA = Ft8PausedQso();
}

// After the transmission: A is complete (the caller did that); B continues as if his plain report had just been sent.
void MainWindow::finishDoubleMessage()
{
    if (!m_doubleTx.valid) return;
    const DoubleTx tx = m_doubleTx;
    m_doubleTx = DoubleTx();
    if (m_ft8OperatorStopLatched || m_shutdownInProgress) return;
    // Only the QSO the double message belonged to may start B's QSO: the completed QSO is A's, the transmission was
    // the combined text, it is recent and nothing (mode, band) has changed since.
    const QString nowMode = ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString();
    const QString nowBand = m_cmbFt8Band ? m_cmbFt8Band->currentText().trimmed().toLower() : m_settings.ft8Band;
    const bool genuine = FtDecodedText::callMatches(m_lastCompletedFt8Call, tx.callA) &&
                         m_ftSession.lastTxPlan.message.trimmed().toUpper() == tx.combined.trimmed().toUpper() &&
                         QDateTime::currentMSecsSinceEpoch() - tx.createdMs < 120000 &&
                         nowMode == tx.modeName && nowBand == tx.band;
    if (!genuine) {
        m_workQueue.upsert(tx.partner, QDateTime::currentDateTimeUtc());   // B was only borrowed
        refreshFtCqWorkListUi();
        return;
    }
    const QString call = tx.partner.call.trimmed().toUpper();
    m_ftSession.clearQso();
    m_ftSession.cqRepeatActive = false;
    m_ftSession.startQso(call, tx.partner.grid, tx.partner.decode.frequencyHz);
    m_ftSession.reportSent = tx.report;
    m_ftSession.reportReceived.clear();
    m_ftSession.state = FtQsoSession::State::SendingReport;
    if (m_editFt8DxCall != nullptr) {
        const QSignalBlocker blockDxCall(m_editFt8DxCall);
        m_editFt8DxCall->setText(call);
        m_settings.ft8DxCallsign = call;
    }
    if (m_editFt8DxGrid != nullptr && !tx.partner.grid.isEmpty()) {
        const QSignalBlocker blockDxGrid(m_editFt8DxGrid);
        m_editFt8DxGrid->setText(tx.partner.grid.left(4).toUpper());
        m_settings.ft8DxGrid = tx.partner.grid.left(4).toUpper();
    }
    if (m_ft8RxDecoder != nullptr) {
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setDxCall", Qt::QueuedConnection, Q_ARG(QString, call));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setQsoDeadlineActive", Qt::QueuedConnection, Q_ARG(bool, true));
    }
    updateCatRotatorQsoTarget(QStringLiteral("double message to %1").arg(call));
    // The plain report counts as the last transmission: the normal retry/wait logic takes over.
    m_ftSession.lastTxPlan.message = tx.plainReportMessage;
    m_ftSession.lastTxPlan.tag = QStringLiteral("SEQ");
    m_ftSession.beginRetry(tx.plainReportMessage, QStringLiteral("SEQ"), m_settings.ft8NoResponseRetryCount);
    m_ftSession.retryLastCompletedTxSlotUtcMs = 0;
    const FtQsoSequencer::TxCompleteDecision next = FtQsoSequencer::onTxCompleted(m_ftSession.state);
    m_ftSession.state = next.nextState;
    appendLog(uiText("ft_double_follow_log", "QSO with %1 continues after the double message (report %2 sent).").arg(call, tx.report));
    traceFtAutomation("qso.double_follow", "report_sent", {{"candidate_call", call}});
    updateFt8SequencerUi();
    scheduleFt8RetryIfNeeded();
}

// The transmission did not happen (STOP, abort): B was only borrowed from the queue.
void MainWindow::dropDoubleMessage(bool restorePartner)
{
    if (!m_doubleTx.valid) return;
    const DoubleTx tx = m_doubleTx;
    m_doubleTx = DoubleTx();
    if (restorePartner && !m_ft8OperatorStopLatched) m_workQueue.upsert(tx.partner, QDateTime::currentDateTimeUtc());
    refreshFtCqWorkListUi();
}

void MainWindow::scheduleFt8SequencerMessage(const QString &message,
                                             const QString &tag,
                                             bool allowManualLatePartial)
{
    if (m_ft8OperatorStopLatched || m_shutdownInProgress || m_runtimeShutdownComplete ||
        !Ft8Mode::isFamilyMode(ui->cmbMode->currentText())) return;
    // TX design 16.12. rule 4 (P U-P015 point 2): after a CAT loss or an unconfirmed PTT OFF the running QSO is kept but
    // nothing is sent by itself - no repeat, no reply, no deferred start - until the operator acts on it (double-click
    // on the partner's message or a Tx row). Reconnect, decodes or the confirmed OFF alone release nothing.
    const QString heldPartner = m_ftSession.dxCall.trimmed().toUpper();
    if (m_ftQsoHeldForOperator) {
        if (!allowManualLatePartial) {
            if (!m_ftQsoHoldLogged) {
                m_ftQsoHoldLogged = true;
                appendLog(uiText("ft_qso_hold_refused_log", "FT: nothing sent by itself after the CAT/PTT problem; continue with a double-click on the last message of %1.")
                              .arg(heldPartner.isEmpty() ? QStringLiteral("--") : heldPartner));
            }
            m_ftTxOriginHint.clear();
            return;
        }
        // R-U-P016 3: the hold ends only with a send action that is accepted below, for the held QSO and with the
        // PTT release confirmed; a refused action keeps it.
        if (m_ftSplitRestoreFailed || m_directPttReleaseFailed || m_catCommand->faulted()) {
            appendLog(uiText("ft_qso_hold_ptt_refused_log", "FT TX refused: PTT OFF of the radio is not confirmed yet; the QSO with %1 stays held.")
                          .arg(heldPartner.isEmpty() ? QStringLiteral("--") : heldPartner), M3::LogLevel::Safety);
            m_ftTxOriginHint.clear();
            return;
        }
        bool forPartner = false;
        for (QString token : message.trimmed().toUpper().split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
            token.remove(QLatin1Char('<')).remove(QLatin1Char('>'));
            if (!heldPartner.isEmpty() && token == heldPartner) { forPartner = true; break; }
        }
        if (!m_ftSession.qsoActive || !forPartner) {
            appendLog(uiText("ft_qso_hold_other_refused_log", "FT TX refused: the QSO with %1 is held; continue it with a double-click on its last message, or end it with Stop.")
                          .arg(heldPartner.isEmpty() ? QStringLiteral("--") : heldPartner));
            m_ftTxOriginHint.clear();
            return;
        }
    }
    if (message.trimmed().toUpper().split(QLatin1Char(' '), Qt::SkipEmptyParts).contains(QStringLiteral("DXCALL"))) {
        // The placeholder of an empty DX field (after Clear DX or a band change) is never transmitted.
        appendLog(uiText("ft_tx_placeholder_refused", "FT TX refused: no DX call set (\"%1\"). Choose a station or select the CQ (Tx6).").arg(message.trimmed().toUpper()));
        m_ftTxOriginHint.clear();
        return;
    }
    if (!confirmTxBand(ui->cmbMode->currentText())) {
        m_ft8OperatorStopLatched = true;
        stopFt8Sequencer(txBandRefusalReason());
        return;
    }
    const QString txMessage = applyReverseDoubleMessage(message.trimmed().toUpper());
    const QString txTag = tag.trimmed().isEmpty() ? QStringLiteral("TX") : tag.trimmed().toUpper();
    if (txMessage.isEmpty()) {
        appendLog("FT8 sequencer: empty message not scheduled.");
        m_ftTxOriginHint.clear();
        return;
    }
    if (allowManualLatePartial) m_ft8TxStartFailureCount = 0;
    if (m_ftQsoHeldForOperator) {   // accepted operator action for the held QSO: it goes on through the normal checks
        m_ftQsoHeldForOperator = false;
        m_ftQsoHoldLogged = false;
        appendLog(uiText("ft_qso_hold_released_log", "FT: QSO continued by the operator."));
        SessionDiagnostics::instance().record("ft.qso_hold_released", {{"partner", heldPartner}});
    }
    {
        // Why does this transmission happen? One line per transmission, same wording in the log,
        // the session diagnostics and (later) the Automodes overview.
        QString origin = m_ftTxOriginHint;
        m_ftTxOriginHint.clear();
        if (origin.isEmpty()) origin = ftTxOriginText(txTag);
        const QString line = uiText("ft_tx_origin_log", "TX reason: %1 -> %2").arg(origin, txMessage);
        const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
        if (line != m_lastFtTxOriginLine || nowMs - m_lastFtTxOriginMs > 20000) {
            appendLog(line);
            traceFtAutomation("tx.origin", txTag, {{"origin", origin}, {"tx_message", txMessage}});
            noteRecentTxOrigin(origin, txMessage);
        }
        m_lastFtTxOriginLine = line;
        m_lastFtTxOriginMs = nowMs;
    }

    if (m_spinFt8TxFreq != nullptr) {
        const int correspondentHz = (m_ftSession.audioFreqHz > 0)
            ? m_ftSession.audioFreqHz
            : ((m_spinFt8RxFreq != nullptr) ? m_spinFt8RxFreq->value() : m_settings.ft8RxFrequencyHz);
        QString why;
        const int txHz = resolveFt8TxFrequencyForStrategy(correspondentHz, &why);
        if (txHz >= m_spinFt8TxFreq->minimum() && txHz <= m_spinFt8TxFreq->maximum() &&
            m_spinFt8TxFreq->value() != txHz) {
            const QSignalBlocker blockTx(m_spinFt8TxFreq);
            m_spinFt8TxFreq->setValue(txHz);
            m_settings.ft8TxFrequencyHz = txHz;
            updateWaterfallMarkers();
            appendLog(QString("FT frequency: TX marker prepared at %1 Hz (%2).").arg(txHz).arg(why));
        }
    }

    if (m_txRunning || (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning()) || m_ftTxWorkerRunning) {
        // WSJT-X can change the selected next message while a transmission is
        // already in progress; the current audio cannot be replaced safely, but
        // the next slot must not be lost.  Keep a deferred TX plan and arm it as
        // soon as the active FT worker stops, before any old retry logic runs.
        if (allowManualLatePartial && m_pendingFt8TxPlan.message == txMessage &&
            m_pendingFt8TxPlan.audioFrequencyHz == m_settings.ft8TxFrequencyHz) return;
        const bool operatorReplacement = allowManualLatePartial ||
            (m_hasDeferredFt8TxPlan && m_deferredFt8TxPlan.operatorRequested);
        m_hasDeferredFt8TxPlan = true;
        m_deferredFt8TxPlan.message = txMessage;
        m_deferredFt8TxPlan.tag = txTag;
        m_deferredFt8TxPlan = m_ftStandardMessages.makePlanForMessage(txMessage, m_deferredFt8TxPlan.tag);
        m_deferredFt8TxPlan.operatorRequested = operatorReplacement;
        if (m_deferredFt8TxPlan.audioFrequencyHz <= 0) {
            m_deferredFt8TxPlan.audioFrequencyHz = (m_spinFt8TxFreq != nullptr) ? m_spinFt8TxFreq->value() : m_settings.ft8TxFrequencyHz;
        }
        m_ftSession.deferredState = m_ftSession.state;
        traceFtAutomation("tx.defer","previous_tx_active",{{"next_message",txMessage},{"operator_requested",operatorReplacement}});
        appendLog("FT sequencer: TX is active; queued next-slot message: " + txMessage);
        updateFt8TxBannerUi();
        if (allowManualLatePartial) {
            appendLog(QStringLiteral("FT operator TX: stopping the previous waveform before switching to the selected message."));
            stopImageTx();
        }
        return;
    }

    const qint64 armCheckNowMs = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
    const int requestedTxHz = (m_spinFt8TxFreq != nullptr)
        ? m_spinFt8TxFreq->value()
        : m_settings.ft8TxFrequencyHz;
    const bool sameValidArm = m_ft8PendingTxArmed &&
                              (!allowManualLatePartial || m_pendingFt8TxPlan.operatorRequested) &&
                              m_pendingFt8TxPlan.message.trimmed().toUpper() == txMessage &&
                              pendingFt8AudioStartDeadlineUtcMs() > armCheckNowMs &&
                              m_pendingFt8TxPlan.audioFrequencyHz == requestedTxHz;
    if (sameValidArm) {
        // The message/boundary/frequency identify the physical TX plan.  The
        // source tag is metadata only; an explicit operator TX may take
        // ownership of an already armed identical retry without creating a
        // second timer or skipping to another slot.
        m_pendingFt8TxPlan.tag = txTag;
        updateFt8TxBannerUi();
        updateTxControlState();
        updateFt8SequencerUi();
        return;
    }

    // One accepted plan supersedes every older rotator retry callback.

    if (m_ftSlotScheduler != nullptr) {
        ++m_txRequestGeneration; m_catCommand->cancel();
        QMetaObject::invokeMethod(m_ftSlotScheduler, "cancelTransmission", Qt::QueuedConnection);
    }
    if (m_pendingFt8PttKeyed && !m_txRunning && !m_ftTxWorkerRunning) {
        unkeyPttAfterTx();
    }
    m_txPreparationPending = false;
    m_ft8PendingTxArmed = false;
    m_ft8PendingTxToken.clear();
    m_pendingFt8PttPrearmed = false;
    m_pendingFt8PttKeyed = false;
    m_ft8AudioStartRequested = false;

    m_pendingFt8TxPlan.tune = false;
    m_pendingFt8TxPlan.latePartial = false;
    m_pendingFt8TxPlan.message = txMessage;
    m_pendingFt8TxPlan.tag = txTag;
    m_pendingFt8TxPlan = m_ftStandardMessages.makePlanForMessage(txMessage, m_pendingFt8TxPlan.tag);
    m_pendingFt8TxPlan.operatorRequested = allowManualLatePartial;
    if (m_pendingFt8TxPlan.audioFrequencyHz <= 0) {
        m_pendingFt8TxPlan.audioFrequencyHz = (m_spinFt8TxFreq != nullptr) ? m_spinFt8TxFreq->value() : m_settings.ft8TxFrequencyHz;
    }

    if (m_tableFt8TxMessages != nullptr) {
        int matchedRow = m_ftStandardMessages.findRow(txMessage);
        if (matchedRow < 0) {
            for (int r = 0; r < m_tableFt8TxMessages->rowCount(); ++r) {
                QTableWidgetItem *msgItem = m_tableFt8TxMessages->item(r, 2);
                if (msgItem != nullptr && msgItem->text().trimmed().toUpper() == txMessage) {
                    matchedRow = r;
                    break;
                }
            }
        }
        if (matchedRow >= 0) {
            m_pendingFt8TxPlan.row = matchedRow;
            setFt8ActiveTxRow(matchedRow);
        }
    }

    if (m_pendingFt8TxPlan.tag != QStringLiteral("RETRY") &&
        m_pendingFt8TxPlan.tag != QStringLiteral("CQ") &&
        m_pendingFt8TxPlan.tag != QStringLiteral("TUNE")) {
        // Keep the current exchange sticky, but not forever.  Count the first
        // transmission plus automatic retries; if the DX never answers, MM must
        // return to RX standby instead of calling the same station indefinitely.
        m_ftSession.beginRetry(txMessage, m_pendingFt8TxPlan.tag,
                               m_settings.ft8NoResponseRetryCount);
    }

    const QString modeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);

    // Select the boundary once and derive every timer from that immutable arm
    // target. Calling the selector twice near the safe-window threshold could
    // otherwise produce a delay for one slot and a token for the next one.
    m_pendingFt8TxPlan.slotBoundaryUtcMs = selectedFt8TxSlotBoundaryUtcMs(allowManualLatePartial);
    const qint64 armNowUtcMs = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
    const int delayMs = static_cast<int>(qBound<qint64>(
        qint64{0}, m_pendingFt8TxPlan.slotBoundaryUtcMs - armNowUtcMs, qint64{60000}));
    // Keep one immutable boundary, but give an operator request made after that
    // boundary a new audio target in the same slot. Automatic plans are admitted
    // only while a complete frame fits. An explicit TX/double-click may instead
    // send a visible partial burst that is hard-stopped before the period flips.
    const bool ft4Timing = (profile.shortLabel.compare(QStringLiteral("FT4"), Qt::CaseInsensitive) == 0);
    const int normalAudioTargetDelayMs = ft4Timing ? 300 : 500;
    const qint64 elapsedAfterBoundaryMs = qMax<qint64>(
        qint64{0}, armNowUtcMs - m_pendingFt8TxPlan.slotBoundaryUtcMs);
    m_pendingFt8TxPlan.latePartial = allowManualLatePartial &&
                              elapsedAfterBoundaryMs > latestFtFullFrameArmMs(profile) &&
                              elapsedAfterBoundaryMs <= latestFtManualPartialArmMs(profile);
    m_pendingFt8TxPlan.audioTargetDelayMs = normalAudioTargetDelayMs;
    if (elapsedAfterBoundaryMs > 0 && !allowManualLatePartial) {
        m_pendingFt8TxPlan.audioTargetDelayMs = static_cast<int>(qMin<qint64>(
            static_cast<qint64>(profile.slotMs),
            elapsedAfterBoundaryMs + kFtLateStartPreparationMs));
    }
    // CAT backend calls may take hundreds of milliseconds in the CAT worker.
    // Assert PTT in the protocol's quiet RX tail so the audio path reaches the
    // selected boundary without waiting for CAT. Capture itself remains alive
    // until the boundary and is stopped by the single audio-start owner.
    m_pendingFt8TxPlan.pttLeadMs = kFtPttPrearmLeadMs;

    m_pendingFt8PreparedModulator.reset();

    const quint64 armGeneration = ++m_ft8TxArmGeneration;
    m_ft8PendingTxToken = QStringLiteral("%1:%2:%3:%4")
        .arg(armGeneration)
        .arg(m_pendingFt8TxPlan.slotBoundaryUtcMs)
        .arg(m_pendingFt8TxPlan.tag)
        .arg(QString::number(qHash(m_pendingFt8TxPlan.message)));
    m_ft8PendingTxArmed = true;
    traceFtAutomation("tx.arm","utc_scheduler",{{"audio_deadline_utc_ms",pendingFt8AudioStartDeadlineUtcMs()},{"operator_requested",m_pendingFt8TxPlan.operatorRequested}});
    const QString preparedToken = m_ft8PendingTxToken;
    const auto requestGeneration = m_txRequestGeneration;
    const int logicalTxHz = m_spinFt8TxFreq ? m_spinFt8TxFreq->value() : 1500;
    m_ft8ArmedLogicalTxHz = logicalTxHz;
    m_txWaveformPreparer->prepare(profile.modeName, txMessage,
        ftEffectiveTxAudioFrequency(logicalTxHz),
        [this, preparedToken, requestGeneration](std::unique_ptr<TxModulator> waveform, const QString &error) {
            if (m_shutdownInProgress || m_ft8OperatorStopLatched ||
                requestGeneration != m_txRequestGeneration || preparedToken != m_ft8PendingTxToken ||
                !m_ft8PendingTxArmed) return;
            if (!waveform) {
                traceFtAutomation("tx.prepare","waveform_failed",{{"error",error}});
                appendLog(QStringLiteral("FT waveform preparation failed: ") + error);
                stopImageTx();
                return;
            }
            m_pendingFt8PreparedModulator = std::move(waveform);
            traceFtAutomation("tx.prepare","waveform_ready");
            if (m_ft8AudioStartRequested) startFtPreparedSlotTransmit();
        });


    if (m_ftSlotScheduler != nullptr) {
        QMetaObject::invokeMethod(m_ftSlotScheduler,
                                  "configure",
                                  Qt::QueuedConnection,
                                  Q_ARG(QString, profile.modeName),
                                  Q_ARG(bool, m_settings.ft8TxFirstPeriod));
        QMetaObject::invokeMethod(m_ftSlotScheduler,
                                  "armTransmission",
                                  Qt::QueuedConnection,
                                  Q_ARG(QString, m_ft8PendingTxToken),
                                  Q_ARG(qint64, m_pendingFt8TxPlan.slotBoundaryUtcMs),
                                  Q_ARG(int, m_pendingFt8TxPlan.audioTargetDelayMs),
                                  Q_ARG(int, m_pendingFt8TxPlan.pttLeadMs));
        appendLog(QString("FT timing: %1 %2 armed by UTC scheduler; next selected slot in %3 ms, PTT/audio pre-arm %4 ms before boundary: %5")
                      .arg(profile.shortLabel, m_pendingFt8TxPlan.tag)
                      .arg(delayMs)
                      .arg(m_pendingFt8TxPlan.pttLeadMs)
                      .arg(txMessage));

        const QString watchdogToken = m_ft8PendingTxToken;
        const qint64 watchdogBoundary = m_pendingFt8TxPlan.slotBoundaryUtcMs;
        const int watchdogAudioDelay = m_pendingFt8TxPlan.audioTargetDelayMs;
        const int watchdogPttLead = m_pendingFt8TxPlan.pttLeadMs;
        const int watchdogDelay = qBound(0, delayMs + 250, 60000);
        QTimer::singleShot(watchdogDelay, this, [this, watchdogToken, watchdogBoundary, watchdogAudioDelay, watchdogPttLead]() {
            if (m_txRunning || m_ftTxWorkerRunning || m_ft8AudioStartRequested) {
                return;
            }
            if (m_pendingFt8TxPlan.message.trimmed().isEmpty()) {
                return;
            }
            if (!m_ft8PendingTxArmed) {
                // A hard guard such as rotator pointing may have intentionally
                // disarmed this UTC slot while leaving the pending message around
                // for the next valid slot.  The watchdog must not resurrect it.
                return;
            }
            if (m_ft8PendingTxToken != watchdogToken || m_pendingFt8TxPlan.slotBoundaryUtcMs != watchdogBoundary) {
                return;
            }
            const qint64 nowMs = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
            if (watchdogBoundary > 0 && nowMs + 25 < watchdogBoundary) {
                return;
            }
            appendLog("FT timing watchdog: scheduler audio-start was not observed; forcing pending FT TX for the armed UTC slot.");
            m_ft8AudioStartRequested = true;
            m_pendingFt8TxPlan.audioTargetDelayMs = qMax(0, watchdogAudioDelay);
            m_pendingFt8TxPlan.pttLeadMs = qMax(0, watchdogPttLead);
            startFtPreparedSlotTransmit();
        });
    } else {
        appendLog("FT timing: scheduler unavailable, starting immediately as fallback.");
        beginScheduledFt8Transmit();
        QTimer::singleShot(0, this, [this]() {
            if (!m_txRunning && !m_ftTxWorkerRunning && !m_pendingFt8TxPlan.message.trimmed().isEmpty()) {
                startFtPreparedSlotTransmit();
            }
        });
    }

    updateTxControlState();
    updateFt8SequencerUi();
}

QString MainWindow::selectFt8TxRow(int row)
{
    if (m_tableFt8TxMessages == nullptr) {
        return QString();
    }
    row = qBound(0, row, m_tableFt8TxMessages->rowCount() - 1);
    setFt8ActiveTxRow(row);

    const QString generated = m_ftStandardMessages.message(row);
    if (!generated.trimmed().isEmpty()) {
        return generated.trimmed().toUpper();
    }

    QTableWidgetItem *item = m_tableFt8TxMessages->item(row, 2);
    return item != nullptr ? item->text().trimmed().toUpper() : QString();
}

QString MainWindow::ftTxOriginText(const QString &tag) const
{
    const QString dx = m_ftSession.dxCall.trimmed().toUpper();
    if (tag == QStringLiteral("CQ"))
        return uiText("ft_origin_cq_series", "CQ series (%1 CQs per series)").arg(qMax(1, m_ftSession.cqRepeatTotal));
    if (tag == QStringLiteral("RETRY"))
        return uiText("ft_origin_retry", "repeat to %1 (no reply, %2 attempts left)").arg(dx).arg(m_ftSession.retryRemaining);
    if (tag == QStringLiteral("SEQ"))
        return uiText("ft_origin_qso", "QSO sequence with %1 (answer to his message)").arg(dx);
    if (tag == QStringLiteral("CQ-LIST"))
        return uiText("ft_origin_cq_list", "CQ list: call to %1").arg(dx);
    if (tag == QStringLiteral("AUTO"))
        return uiText("ft_origin_auto", "Auto: call to %1").arg(dx);
    if (tag == QStringLiteral("TX"))
        return uiText("ft_origin_manual", "manual (operator)");
    return tag;
}

void MainWindow::updateFt8SequencerUi()
{
    updateFt8ControlStates();
    refreshQrzStationPanel();
    if(m_chkFt8CqRepeat){
        const int done=qMax(0,m_ftSession.cqRepeatTotal-m_ftSession.cqRepeatRemaining);
        m_chkFt8CqRepeat->setText(m_ftSession.cqRepeatActive && m_ftSession.cqRepeatTotal>0
            ? uiText("ft_cq_repeat_progress","Repeat CQ (%1/%2)").arg(done).arg(m_ftSession.cqRepeatTotal)
            : uiText("ft8_cq_retry","CQ retry"));
    }
    QString stateText;
    switch (m_ftSession.state) {
    case Ft8SequencerState::Idle:
        stateText = uiText("ft8_seq_idle", "Sequencer: idle");
        break;
    case Ft8SequencerState::CallingCq:
        stateText = uiText("ft8_seq_calling_cq", "Sequencer: calling CQ");
        break;
    case Ft8SequencerState::WaitingDxReply:
        stateText = uiText("ft8_seq_waiting_reply", "Sequencer: waiting for reply");
        break;
    case Ft8SequencerState::SendingLocator:
        stateText = uiText("ft8_seq_sending_locator", "Sequencer: sending locator");
        break;
    case Ft8SequencerState::WaitingReport:
        stateText = uiText("ft8_seq_waiting_report", "Sequencer: waiting for report");
        break;
    case Ft8SequencerState::SendingReport:
        stateText = uiText("ft8_seq_sending_report", "Sequencer: sending report");
        break;
    case Ft8SequencerState::WaitingRReport:
        stateText = uiText("ft8_seq_waiting_r_report", "Sequencer: waiting for R-report");
        break;
    case Ft8SequencerState::SendingRReport:
        stateText = uiText("ft8_seq_sending_r_report", "Sequencer: sending R-report");
        break;
    case Ft8SequencerState::WaitingFinal73:
        stateText = uiText("ft8_seq_waiting_73", "Sequencer: waiting for 73/RR73");
        break;
    case Ft8SequencerState::SendingRr73:
        stateText = uiText("ft8_seq_sending_rr73", "Sequencer: sending RR73/73");
        break;
    case Ft8SequencerState::Completed:
        stateText = uiText("ft8_seq_completed", "Sequencer: QSO completed");
        break;
    }

    QStringList details;
    if (m_ft8AutoModeEnabled && m_chkFt8FullAutoQso != nullptr && m_chkFt8FullAutoQso->isChecked() && !m_ftSession.qsoActive) {
        details << uiText("ft8_auto_qso_waiting", "Auto QSO: waiting for CQ");
    }
    if (m_ftSession.cqRepeatActive) {
        if (m_ftSession.cqRepeatRemaining > 0) {
            details << uiText("ft8_cq_retry_remaining", "CQ retry: %1 transmission(s) remaining").arg(m_ftSession.cqRepeatRemaining);
        } else if (m_ftSession.cqRepeatDeadlineUtc.isValid()) {
            const qint64 remaining = qMax<qint64>(qint64{0}, QDateTime::currentDateTimeUtc().secsTo(m_ftSession.cqRepeatDeadlineUtc));
            details << uiText("ft8_cq_repeat_remaining", "CQ repeat: %1 s remaining").arg(remaining);
        }
    }
    if (m_ftSession.qsoActive || !m_ftSession.dxCall.isEmpty()) {
        details << uiText("ft8_seq_dx", "DX: %1 %2").arg(m_ftSession.dxCall.isEmpty() ? QStringLiteral("--") : m_ftSession.dxCall,
                                                           m_ftSession.dxGrid.isEmpty() ? QStringLiteral("--") : m_ftSession.dxGrid);
    }
    if (!m_ftSession.reportSent.isEmpty() || !m_ftSession.reportReceived.isEmpty()) {
        details << uiText("ft8_seq_reports", "Sent %1 / Rcvd %2").arg(m_ftSession.reportSent.isEmpty() ? QStringLiteral("--") : m_ftSession.reportSent,
                                                                        m_ftSession.reportReceived.isEmpty() ? QStringLiteral("--") : m_ftSession.reportReceived);
    }

    if (m_ftSession.activeTxRow >= 0 && m_tableFt8TxMessages != nullptr) {
        QTableWidgetItem *messageItem = m_tableFt8TxMessages->item(m_ftSession.activeTxRow, 2);
        if (messageItem != nullptr) {
            details << uiText("ft8_next_standard_message", "Next TX%1: %2")
                           .arg(m_ftSession.activeTxRow + 1)
                           .arg(messageItem->text().trimmed().isEmpty() ? QStringLiteral("--") : messageItem->text().trimmed());
        }
    }

    // Preserve detailed state on hover without moving the clock as the
    // sequence changes or the translated message wraps onto extra lines.
    if (m_grpFt8UtcClock != nullptr) {
        m_grpFt8UtcClock->setToolTip(details.isEmpty()
            ? stateText
            : stateText + QStringLiteral("\n") + details.join(QStringLiteral(" · ")));
    }
    setFt8ActiveTxRow(m_ftSession.activeTxRow);
    updateFt8TxBannerUi();
}

void MainWindow::setFt8ActiveTxRow(int row, bool clearWhenIdle)
{
    if (m_tableFt8TxMessages == nullptr) {
        m_ftSession.activeTxRow = row;
        return;
    }

    const QSignalBlocker blockTxTable(m_tableFt8TxMessages);

    if (clearWhenIdle) {
        row = -1;
    }
    if (row >= m_tableFt8TxMessages->rowCount()) {
        row = -1;
    }
    m_ftSession.activeTxRow = row;

    for (int r = 0; r < m_tableFt8TxMessages->rowCount(); ++r) {
        QTableWidgetItem *arrow = m_tableFt8TxMessages->item(r, 0);
        if (arrow == nullptr) {
            arrow = new QTableWidgetItem();
            arrow->setTextAlignment(Qt::AlignCenter);
            arrow->setFlags(arrow->flags() & ~Qt::ItemIsEditable);
            m_tableFt8TxMessages->setItem(r, 0, arrow);
        }
        arrow->setText(r == row ? QStringLiteral("▶") : QString());
        QFont f = arrow->font();
        f.setBold(r == row);
        arrow->setFont(f);
        for (int c = 1; c < m_tableFt8TxMessages->columnCount(); ++c) {
            QTableWidgetItem *it = m_tableFt8TxMessages->item(r, c);
            if (it == nullptr) {
                continue;
            }
            QFont itemFont = it->font();
            itemFont.setBold(r == row);
            it->setFont(itemFont);
        }
    }
    if (row >= 0) {
        m_tableFt8TxMessages->selectRow(row);
        QTableWidgetItem *arrow = m_tableFt8TxMessages->item(row, 0);
        if (arrow != nullptr) {
            m_tableFt8TxMessages->scrollToItem(arrow, QAbstractItemView::PositionAtCenter);
        }
    }
}

void MainWindow::updateFt8TxBannerUi()
{
    if (m_lblFt8TxBanner == nullptr) {
        return;
    }

    const QString activeModeName = (ui != nullptr && ui->cmbMode != nullptr)
        ? ui->cmbMode->currentText()
        : QString();
    const bool ftMode = Ft8Mode::isFamilyMode(activeModeName);
    m_lblFt8TxBanner->setVisible(ftMode);
    if (!ftMode) {
        return;
    }

    auto rowLabelForMessage = [this](const QString &message) -> QString {
        const QString wanted = message.trimmed().toUpper();
        if (wanted.isEmpty() || m_tableFt8TxMessages == nullptr) {
            return QString();
        }
        for (int r = 0; r < m_tableFt8TxMessages->rowCount(); ++r) {
            QTableWidgetItem *msgItem = m_tableFt8TxMessages->item(r, 2);
            if (msgItem != nullptr && msgItem->text().trimmed().toUpper() == wanted) {
                QTableWidgetItem *labelItem = m_tableFt8TxMessages->item(r, 1);
                const QString label = labelItem != nullptr ? labelItem->text().trimmed() : QString();
                return label.isEmpty() ? QStringLiteral("TX%1").arg(r + 1) : label;
            }
        }
        return QString();
    };

    auto utcTextForBoundary = [](qint64 boundaryMs) -> QString {
        if (boundaryMs <= 0) {
            return QStringLiteral("--");
        }
        return QDateTime::fromMSecsSinceEpoch(boundaryMs, QTimeZone::utc())
            .toString(QStringLiteral("HH:mm:ss 'UTC'"));
    };

    const bool onAir = (m_txRunning || m_ftTxWorkerRunning) && !m_ftSession.lastTxPlan.tune && !m_ftSession.lastTxPlan.message.trimmed().isEmpty();
    const bool schedulerArmed = m_ft8PendingTxArmed && !m_pendingFt8TxPlan.message.trimmed().isEmpty() && !m_pendingFt8TxPlan.tune;
    const bool sequencerReady = !schedulerArmed && !m_pendingFt8TxPlan.message.trimmed().isEmpty() && !m_pendingFt8TxPlan.tune;
    const Ft8Mode::Profile activeFtProfile = Ft8Mode::profileForMode(activeModeName);
    const QDateTime bannerNowUtc = QDateTime::currentDateTimeUtc();
    const qint64 schedulerWaitMs = (m_pendingFt8TxPlan.slotBoundaryUtcMs > 0)
        ? qMax<qint64>(qint64{0}, m_pendingFt8TxPlan.slotBoundaryUtcMs - bannerNowUtc.toMSecsSinceEpoch())
        : qint64{0};
    const int bannerSlotMs = qMax(1000, activeFtProfile.slotMs);
    const int bannerCycleMs = qMax(bannerSlotMs * 2, activeFtProfile.cycleMs);
    const bool bannerTxFirst = (m_radioFt8TxFirst != nullptr) ? m_radioFt8TxFirst->isChecked() : true;
    const QTime bannerTime = bannerNowUtc.time();
    const int bannerMsOfDay = (((bannerTime.hour() * 60 + bannerTime.minute()) * 60) + bannerTime.second()) * 1000 + bannerTime.msec();
    const int bannerCyclePosMs = bannerMsOfDay % bannerCycleMs;
    const int bannerSelectedStartMs = bannerTxFirst ? 0 : bannerSlotMs;
    const bool bannerInsideSelectedPeriod = bannerCyclePosMs >= bannerSelectedStartMs &&
                                            bannerCyclePosMs < bannerSelectedStartMs + bannerSlotMs;
    const int bannerSafeImmediateMs = qMax(0,
        (activeFtProfile.shortLabel.compare(QStringLiteral("FT4"), Qt::CaseInsensitive) == 0 ? 300 : 500) - 120);
    const bool immediateSelectedPeriodMissed = schedulerArmed && bannerInsideSelectedPeriod &&
        (bannerCyclePosMs - bannerSelectedStartMs) > bannerSafeImmediateMs;

    QString text;
    QString bannerState;
    QString toolTip;

    auto compactText = [](const QString &state, const QString &row, const QString &message) {
        const QString heading = state + (row.isEmpty() ? QString() : QStringLiteral(" · ") + row);
        return QStringLiteral("<b>%1</b><br><span style='font-size:11pt;'>%2</span>")
            .arg(htmlEscaped(heading), htmlEscaped(message));
    };
    if (onAir) {
        text = compactText(QStringLiteral("TX"), rowLabelForMessage(m_ftSession.lastTxPlan.message), m_ftSession.lastTxPlan.message);
        bannerState = QStringLiteral("tx");
        toolTip = uiText("ft_tx_banner_on_air_tip", "The FT transmitter is on air now. This is the exact message currently being sent.");
    } else if (schedulerArmed) {
        const QString state = uiText("ft_tx_countdown_short", "TX in %1 s")
            .arg(QString::number(static_cast<double>(schedulerWaitMs) / 1000.0, 'f', 1));
        text = compactText(state, rowLabelForMessage(m_pendingFt8TxPlan.message), m_pendingFt8TxPlan.message);
        bannerState = QStringLiteral("armed");
        toolTip = uiText("ft_tx_banner_armed_tip", "The TX scheduler is armed: PTT/audio will become mutex with RX only at the selected UTC transmit boundary.");
        toolTip += QStringLiteral("\n") + utcTextForBoundary(m_pendingFt8TxPlan.slotBoundaryUtcMs);
        if(immediateSelectedPeriodMissed) toolTip += QStringLiteral("\n") + uiText("ft_tx_banner_next_valid", "Current slot already started; next TX in %1 s.")
            .arg(QString::number(static_cast<double>(schedulerWaitMs) / 1000.0, 'f', 1));
    } else if (sequencerReady) {
        text = compactText(uiText("ft_wait_short", "Waiting"), rowLabelForMessage(m_pendingFt8TxPlan.message), m_pendingFt8TxPlan.message);
        bannerState = QStringLiteral("ready");
        toolTip = uiText("ft_tx_banner_seq_ready_tip", "The QSO sequencer has selected the next message, but the TX scheduler is intentionally not armed yet; RX continues to collect and decode the current slot.");
        toolTip += QStringLiteral("\n") + utcTextForBoundary(m_pendingFt8TxPlan.slotBoundaryUtcMs);
    } else if (!m_ftSession.lastTxPlan.message.trimmed().isEmpty() && !m_ftSession.lastTxPlan.tune) {
        text = compactText(uiText("ft_last_tx_short", "RX · Last TX"), rowLabelForMessage(m_ftSession.lastTxPlan.message), m_ftSession.lastTxPlan.message);
        bannerState = QStringLiteral("monitor");
        toolTip = uiText("ft_tx_banner_rx_last_tip", "Receiver is active. The banner shows the last completed FT transmission.");
    } else {
        text = QStringLiteral("<b>%1</b>").arg(htmlEscaped(uiText("ft_tx_banner_rx", "RX")));
        bannerState = QStringLiteral("idle");
        toolTip = uiText("ft_tx_banner_idle_tip", "FT receiver monitor is active and no TX message is currently armed.");
    }

    m_lblFt8TxBanner->setText(text);
    if (m_lblFt8TxBanner->property("ftBannerState").toString() != bannerState) {
        m_lblFt8TxBanner->setProperty("ftBannerState", bannerState);
        if (m_lblFt8TxBanner->style() != nullptr) {
            m_lblFt8TxBanner->style()->unpolish(m_lblFt8TxBanner);
            m_lblFt8TxBanner->style()->polish(m_lblFt8TxBanner);
        }
        m_lblFt8TxBanner->update();
    }
    m_lblFt8TxBanner->setToolTip(toolTip);
}
