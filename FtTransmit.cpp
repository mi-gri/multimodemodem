// FT8/FT4 transmission of MainWindow: slot scheduler signals, TX slot choice, start and stop of FT TX, FT Tune.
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
        m_lcdFt8UtcClock->display(QDateTime::fromMSecsSinceEpoch(nowUtcMs, QTimeZone::utc()).time().toString("HH:mm:ss"));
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
