// FT8/FT4 automation of MainWindow: Auto mode and its stages, idle pause, CQ candidates, work and caller queue.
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
#include "utils/AutoStageBadge.h"
#include "modems/ft8/FtWaitList.h"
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

// ---------------------------------------------------------------------------
// TX design 16.12.2026 (P U-P015): one selector top right. 0 = Manual TX; 1..n = the Auto stages of the current mode.
// Only an operator action selects a stage above 0; start, profile/mode change, Settings and internal syncs never do.
// A pause (STOP, CAT loss, band change, idle ...) shows Manual TX with its reason; the stage is chosen again.
// ---------------------------------------------------------------------------
QVector<int> MainWindow::txStagesForMode(const QString &mode) const
{
    if (Ft8Mode::isFamilyMode(mode)) return {0, 1, 2, 3, 4};
    if (Js8Mode::isMode(mode)) return {0, 1, 2, 3};
    if (WsprMode::isMode(mode)) return {0, 1};
    return {0};
}

QString MainWindow::txStageText(const QString &mode, int stage, bool withNumber) const
{
    if (stage <= 0) return uiText("tx_stage_manual", "Manual TX");
    QString what;
    if (Ft8Mode::isFamilyMode(mode)) {
        static const char *keys[] = {"", "ft_auto_stage_1", "ft_auto_stage_2", "ft_auto_stage_3", "ft_auto_stage_4"};
        static const char *texts[] = {"", "Respond (CQ/RR73/73)", "Call CQ", "CQ and respond alternately", "Answer, CQ when idle"};
        if (stage <= 4) what = uiText(QString::fromLatin1(keys[stage]), QString::fromLatin1(texts[stage]));
    } else if (Js8Mode::isMode(mode)) {
        if (stage == 1) what = uiText("tx_stage_js8_1", "HB beacon");
        else if (stage == 2) what = uiText("tx_stage_js8_2", "HB beacon and replies to HB");
        else what = uiText("tx_stage_js8_3", "all automatic transmissions");
    } else if (WsprMode::isMode(mode)) {
        what = uiText("tx_stage_wspr_1", "Beacon");
    }
    if (!withNumber && !what.isEmpty()) return what;
    return uiText("tx_stage_auto", "Auto %1").arg(stage) + (what.isEmpty() ? QString() : QStringLiteral(": ") + what);
}

int MainWindow::currentTxStage() const
{
    if (!m_ft8AutoModeEnabled || m_autoStagePaused || m_ft8OperatorStopLatched || ui == nullptr || ui->cmbMode == nullptr) return 0;
    const QString mode = ui->cmbMode->currentText();
    if (Ft8Mode::isFamilyMode(mode)) return qMax(0, m_autoPlanner.stage());
    return txStagesForMode(mode).contains(m_txStageOther) ? m_txStageOther : 0;
}

// P-58 (B 24.12.): the stage selector and the box "Transmit as beacon" always say the same. A beacon run by the QSY plan
// is shown as WSPR Auto 1. This is display only: currentTxStage() stays 0 there, so nothing else is permitted by it.
bool MainWindow::wsprPlanBeaconOn() const
{
    return ui != nullptr && ui->cmbMode != nullptr && WsprMode::isMode(ui->cmbMode->currentText()) &&
           m_chkWsprTx != nullptr && m_chkWsprTx->isChecked() && currentTxStage() == 0 && m_settings.autoTxAllowed &&
           m_settings.schedulerEnabled && !m_schedulerWsprTxBand.isEmpty() && m_schedulerArmedByOperator;
}

int MainWindow::displayedTxStage() const
{
    return wsprPlanBeaconOn() ? 1 : currentTxStage();
}

void MainWindow::declineSchedulerWsprTx()
{
    if (!m_settings.schedulerEnabled || m_schedulerWsprTxBand.isEmpty()) return;
    m_schedulerWsprTxDeclined = true;
    appendLog(uiText("scheduler_wspr_tx_declined_log", "QSY plan: WSPR beacon switched off by you; it stays off until the next plan entry marked for it."));
    schedulerWsprTxEnd(QStringLiteral("switched off by the operator"));
}

// WSPR Auto 1 is the beacon: when the beacon ends for any reason, the stage goes back to Manual TX.
void MainWindow::endWsprStageWithoutBeacon(const QString &stageReason)
{
    if (ui == nullptr || ui->cmbMode == nullptr || !WsprMode::isMode(ui->cmbMode->currentText()) ||
        m_chkWsprTx == nullptr || m_chkWsprTx->isChecked() || currentTxStage() == 0) return;
    m_txStageReason = stageReason;
    m_txStageOther = 0;
    setAutoModeEnabledFromUi(false);
}

void MainWindow::applyTxStageFromUser(int stage)
{
    if (ui == nullptr || ui->cmbMode == nullptr) return;
    const QString mode = ui->cmbMode->currentText();
    if (stage > 0 && (!m_settings.autoTxAllowed || m_offlineAnalysisActive || !txStagesForMode(mode).contains(stage))) {
        syncTxStageUi();
        return;
    }
    if (stage == 1 && wsprPlanBeaconOn()) {   // already running for the QSY plan, nothing to change
        syncTxStageUi();
        return;
    }
    if (stage > 0) m_schedulerWsprTxHeldBySwr = false;   // the operator starts automatic operation again
    m_txStageReason.clear();
    if (stage <= 0) {
        if (WsprMode::isMode(mode)) declineSchedulerWsprTx();
        if (m_ft8AutoModeEnabled) setAutoModeEnabledFromUi(false);
        m_txStageOther = 0;
    } else if (Ft8Mode::isFamilyMode(mode)) {
        if (m_cmbAutoStage != nullptr) {
            const int idx = m_cmbAutoStage->findData(stage);
            const QSignalBlocker block(m_cmbAutoStage);
            if (idx >= 0) m_cmbAutoStage->setCurrentIndex(idx);
        }
        if (!m_ft8AutoModeEnabled) setAutoModeEnabledFromUi(true);   // arms the stage (STOP latch / pause end)
        else rearmAutoStage();
    } else {
        m_txStageOther = stage;
        if (!m_ft8AutoModeEnabled) setAutoModeEnabledFromUi(true);
        else { m_autoStagePaused = false; m_ft8OperatorStopLatched = false; }
        appendLog(uiText("tx_stage_selected_log", "TX stage selected: %1.").arg(txStageText(mode, stage)));
        if (Js8Mode::isMode(mode)) js8ResumeByStage();
        if (WsprMode::isMode(mode)) {
            // WSPR Auto 1 = the beacon (B 16.12.): choosing it ticks the beacon box (which plans the next period).
            if (stage == 1 && m_chkWsprTx != nullptr && !m_chkWsprTx->isChecked()) {
                updateWsprTxAvailability();
                if (m_chkWsprTx->isEnabled()) m_chkWsprTx->setChecked(true);
            }
            endWsprStageWithoutBeacon(uiText("tx_stage_reason_beacon", "beacon off"));   // it could not be switched on
        }
    }
    syncTxStageUi();
}

void MainWindow::syncTxStageUi()
{
    dropJs8PendingAutoTxIfNotPermitted(QStringLiteral("TX stage changed"));   // R-U-P016: stage menu, plan start/entry
    syncAutomodesMenuStages();
    if (m_cmbTxStage == nullptr || ui == nullptr || ui->cmbMode == nullptr) return;
    const QString mode = ui->cmbMode->currentText();
    const QVector<int> stages = txStagesForMode(mode);
    const QString key = mode + QLatin1Char('|') + m_uiLanguageCode;
    const QSignalBlocker block(m_cmbTxStage);
    if (key != m_txStageComboKey) {
        m_txStageComboKey = key;
        m_cmbTxStage->clear();
        // B 25.12.: number mark and short text instead of "Auto 2: ...", as in the Automodes menu.
        m_cmbTxStage->setIconSize(QSize(18, 18));
        for (int stage : stages) {
            m_cmbTxStage->addItem(M3AutoStage::badge(stage), txStageText(mode, stage, false), stage);
            m_cmbTxStage->setItemData(m_cmbTxStage->count() - 1, txStageText(mode, stage), Qt::AccessibleTextRole);
        }
        int widest = 0;
        for (int i = 0; i < m_cmbTxStage->count(); ++i)
            widest = qMax(widest, m_cmbTxStage->fontMetrics().horizontalAdvance(m_cmbTxStage->itemText(i)));
        m_cmbTxStage->view()->setMinimumWidth(widest + 36 + m_cmbTxStage->iconSize().width() + 6);
    }
    const int stage = displayedTxStage();
    const int idx = m_cmbTxStage->findData(stage);
    m_cmbTxStage->setCurrentIndex(idx >= 0 ? idx : 0);
    m_cmbTxStage->setAccessibleName(txStageText(mode, stage));
    m_cmbTxStage->setEnabled(stages.size() > 1 && !m_offlineAnalysisActive);
    m_cmbTxStage->setProperty("autoActive", stage > 0);
    m_cmbTxStage->style()->unpolish(m_cmbTxStage);
    m_cmbTxStage->style()->polish(m_cmbTxStage);
    {   // the bold Auto text must fit the closed field (it was cut: "Auto 2: CQ")
        QFont bold = m_cmbTxStage->font(); bold.setBold(true);
        const QFontMetrics fm(bold);
        int widest = 0;
        for (int i = 0; i < m_cmbTxStage->count(); ++i) widest = qMax(widest, fm.horizontalAdvance(m_cmbTxStage->itemText(i)));
        m_cmbTxStage->setMinimumWidth(qMin(widest + 48 + m_cmbTxStage->iconSize().width() + 6, 420));
        m_cmbTxStage->updateGeometry();
        // the open list: normal font, all entries visible (the last one was cut)
        QFont normal = m_cmbTxStage->font(); normal.setBold(false);
        m_cmbTxStage->view()->setFont(normal);
        const int rows = m_cmbTxStage->count();
        const int rowH = rows > 0 ? qMax(m_cmbTxStage->view()->sizeHintForRow(0), QFontMetrics(normal).height() + 6) : 0;
        m_cmbTxStage->view()->setMinimumHeight(rows * rowH + 2 * m_cmbTxStage->view()->frameWidth() + 2);
    }
    m_cmbTxStage->setToolTip(uiText("tx_stage_tooltip", "TX stage: Manual TX sends only on your action; an Auto stage lets m³ transmit by itself in this mode. After a start and after a pause (STOP, mode or band change, CAT loss, idle) it stands on Manual TX; choose the stage again to continue."));
    if (m_lblTxStageReason != nullptr) {
        const bool showReason = stage == 0 && !m_txStageReason.isEmpty();
        m_lblTxStageReason->setText(showReason ? m_txStageReason : QString());
        m_lblTxStageReason->setVisible(showReason);
    }
    m_cmbTxStage->setVisible(m_settings.autoTxAllowed);
    // The corner also carries the profile label (--cb, --emcomm), which is always shown.
    if (m_txStageCorner != nullptr) m_txStageCorner->setVisible(m_settings.autoTxAllowed || !M3Profile::isStandard());
    // WSPR: Manual TX switches the beacon off (unless a QSY plan entry the operator armed runs it).
    if (WsprMode::isMode(mode) && stage == 0 && m_chkWsprTx != nullptr && m_chkWsprTx->isChecked()) {
        QTimer::singleShot(0, this, [this]() {
            if (m_chkWsprTx != nullptr && m_chkWsprTx->isChecked() && displayedTxStage() == 0)
                m_chkWsprTx->setChecked(false);   // stops the beacon
        });
    }
}

void MainWindow::holdFtQsoForOperator(const QString &why)
{
    if (!m_ftSession.qsoActive || m_ftQsoHeldForOperator) return;
    m_ftQsoHeldForOperator = true;
    m_ftQsoHoldLogged = false;
    SessionDiagnostics::instance().record("ft.qso_hold", {{"partner", m_ftSession.dxCall}, {"reason", why}});
    // Withdraw what would start by itself; a running transmission is ended by its own path (PTT recovery, STOP).
    m_hasDeferredFt8TxPlan = false;
    m_deferredFt8TxPlan = FtTxPlan();
    if (!m_txRunning && (m_ft8PendingTxArmed || m_pendingFt8PttPrearmed)) stopImageTx();
}

void MainWindow::sendFt8TxRowFromUser(int row)
{
    if (m_tableFt8TxMessages == nullptr || row < 0 || row >= m_tableFt8TxMessages->rowCount() || ui == nullptr ||
        ui->cmbMode == nullptr || !Ft8Mode::isFamilyMode(ui->cmbMode->currentText()) || m_offlineAnalysisActive) return;
    if (m_ft8PendingTxArmed || m_txRunning || m_txPreparationPending) {
        appendLog(uiText("ft_tx_row_busy_log", "FT: a transmission is already armed or running; Stop first to send another message."));
        return;
    }
    m_tableFt8TxMessages->selectRow(row);
    setFt8ActiveTxRow(row);
    SessionDiagnostics::instance().record("ft.tx_row_doubleclick", {{"row", row}});
    startFt8TxShell();
}

void MainWindow::setAutoTxAllowedFromUi(bool on)
{
    if (on == m_settings.autoTxAllowed || (on && M3Profile::isEmcomm())) { syncAutoModeUi(); return; }
    if (on && !AutoModeNotice::confirm(this, [this](const QString &source) { return uiTextFromSource(QStringLiteral("text"), source); })) {
        syncAutoModeUi();
        return;
    }
    m_settings.autoTxAllowed = on;
    if (!on) m_schedulerArmedByOperator = false;
    if (!on && m_ft8AutoModeEnabled) {
        m_txStageReason = uiText("tx_stage_reason_settings", "Auto TX off in Settings");
        setAutoModeEnabledFromUi(false);
    }
    m_settings.save();
    appendLog(on ? uiText("auto_tx_allowed_log", "Auto TX allowed (notice confirmed): choose a stage top right; it stands on Manual TX now.")
                 : uiText("auto_tx_not_allowed_log", "Auto TX not allowed: no automatic transmissions."));
    syncAutoModeUi();
}

void MainWindow::syncAutoModeUi()
{
    syncTxStageUi();
    if (m_btnAutoMode != nullptr) {
        const QSignalBlocker block(m_btnAutoMode);
        m_btnAutoMode->setChecked(m_ft8AutoModeEnabled);
        QFont f = m_btnAutoMode->font();
        f.setBold(m_ft8AutoModeEnabled);
        m_btnAutoMode->setFont(f);
    }
    if (m_actAutoMode != nullptr) {
        const QSignalBlocker block(m_actAutoMode);
        m_actAutoMode->setChecked(m_settings.autoTxAllowed);
    }
}

// Auto mode was switched off: what the automation started ends at once - the QSO, a CQ series it restarted, an armed
// or running transmission. A QSO or CQ the operator started by hand goes on.
void MainWindow::endAutomaticFtActivity()
{
    if (m_shutdownInProgress || m_runtimeShutdownComplete || ui == nullptr || ui->cmbMode == nullptr ||
        !Ft8Mode::isFamilyMode(ui->cmbMode->currentText()) || m_ftSession.operatorStarted) return;
    const bool txActive = m_txRunning || m_ftTxWorkerRunning || (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning());
    const bool pending = m_ft8PendingTxArmed || m_hasDeferredFt8TxPlan || m_pendingFt8PttKeyed || m_txPreparationPending;
    if (m_pendingFt8TxPlan.tune || (txActive && m_ftSession.lastTxPlan.tune)) return;   // Tune is the operator's
    if (!m_ftSession.qsoActive && !m_ftSession.cqRepeatActive && !pending && !txActive) return;
    // TX design rule 3: Manual TX (stage 0) completes a running QSO, however it started; only a CQ series ends.
    if (m_ftSession.qsoActive) {
        appendLog(uiText("ft_manual_qso_continues_log", "Manual TX: the running QSO with %1 is completed; no new automatic calls.")
                      .arg(m_ftSession.dxCall.trimmed().toUpper()));
        if (m_chkFt8CqRepeat != nullptr && m_chkFt8CqRepeat->isChecked()) m_chkFt8CqRepeat->setChecked(false);
        m_ftCqResumeAfterQso = false;
        return;
    }
    const QString dx = m_ftSession.qsoActive ? m_ftSession.dxCall.trimmed().toUpper() : QString();
    appendLog(uiText("ft_auto_off_end_log", "Auto mode off: the automatic transmit sequence ends (%1).")
                  .arg(dx.isEmpty() ? QStringLiteral("CQ") : dx));
    stopFt8ShellImpl(true, "Auto mode off");   // armed, being prepared or on air
}

void MainWindow::setAutoModeEnabledFromUi(bool on)
{
    if (on == m_ft8AutoModeEnabled || (on && M3Profile::isEmcomm())) {
        syncAutoModeUi();
        return;
    }
    if (on && !m_settings.autoTxAllowed) {
        // TX design 16.12.: the notice is confirmed once, then Auto TX stays allowed (Settings) until switched off there.
        if (!AutoModeNotice::confirm(this, [this](const QString &source) { return uiTextFromSource(QStringLiteral("text"), source); })) {
            syncAutoModeUi();   // notice declined
            return;
        }
        m_settings.autoTxAllowed = true;
    }
    m_settings.ftAutoModeEnabled = on;
    m_ft8AutoModeEnabled = on;
    if (!on && m_autoStagePaused && m_autoPauseKeepsQueue) {   // Auto off clears what the idle pause kept
        m_workQueue.removeSource(M3::QueueSource::AutoCq);
        m_ft8AutoCqBusySlots.clear();
    }
    m_autoPauseKeepsQueue = false;
    if (on) {
        // Switched on by the operator (notice confirmed): this is the explicit action
        // that arms the selected stage; the STOP latch and a pause end here.
        m_autoStagePaused = false;
        m_ft8OperatorStopLatched = false;
    }
    configureAutoPlanner();
    restartAutoIdle();
    applyAutoPhase();   // off: both models off; on: the stage's first phase
    updateFt8AutoModeVisibility();
    appendLog(on ? QStringLiteral("Auto TX switched on (stage selected by the operator).")
                 : QStringLiteral("Auto TX off (Manual TX); Auto QSO is off."));
    if (!on) endAutomaticFtActivity();
    if (!on) dropJs8PendingAutoTxIfNotPermitted(QStringLiteral("Auto TX off"));
    m_settings.save();
    syncAutoModeUi();
}

bool MainWindow::autoTxPermitted(bool wsprBeacon) const
{
    if (M3Profile::isEmcomm()) return false;   // P-51: --emcomm never transmits automatically, whatever the settings say
    // Automatic transmissions (JS8 heartbeat/CQ/replies, FT Auto QSO, WSPR
    // beacon) need Auto mode, and never run while the QSY plan is on: the plan
    // switches modes unattended and must not key the rig. Manual TX stays.
    // Only exception: the WSPR beacon of a plan entry the user marked for TX,
    // on that entry's band.  And never on a band without TX permission or
    // without a known frequency (Settings > Bands).
    // TX design 16.12.: a WSPR beacon of a QSY plan entry marked for TX needs Auto TX allowed and the plan switched on
    // (or WSPR Auto 1 chosen) by the operator in this session - never by itself after a start.
    // B 17.12.: during a QSY plan an Auto stage the operator chose is valid until the next plan entry (the plan sets
    // Manual TX at its start and at every entry); the plan's own beacons need the plan switched on with Auto TX allowed.
    const bool planBeacon = wsprBeacon && m_settings.schedulerEnabled && !m_schedulerWsprTxBand.isEmpty() &&
                            !(m_ft8AutoModeEnabled && currentTxStage() == 1);
    if (planBeacon) {
        if (m_schedulerWsprTxHeldBySwr || !(m_settings.autoTxAllowed && m_schedulerArmedByOperator) || currentTxBand() != m_schedulerWsprTxBand) return false;
    } else if (!m_ft8AutoModeEnabled) {
        return false;
    }
    if (!txBandPermitted(true)) {
        logAutoTxBandRefusal(currentTxBand() + QLatin1Char('|') + QString::number(txReferenceDialHz() > 0.0));
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Auto mode stages. FtAutoPlanner decides only what is due (answer / call CQ);
// every transmission still passes the existing gates (autoTxPermitted, STOP latch,
// block lists, ...). The planner drives the two hidden models: the Auto QSO box
// (answer other stations' CQs) and the CQ retry box (a CQ series).
// ---------------------------------------------------------------------------
void MainWindow::configureAutoPlanner()
{
    M3::FtAutoPlanner::Config config;
    config.stage = m_cmbAutoStage != nullptr ? m_cmbAutoStage->currentData().toInt() : m_settings.ftAutoStage;
    config.alternateCount = m_spinAutoAlternate != nullptr ? m_spinAutoAlternate->value() : m_settings.ftAutoAlternateCount;
    config.noTargetSlots = m_spinAutoNoTarget != nullptr ? m_spinAutoNoTarget->value() : m_settings.ftAutoNoTargetSlots;
    m_autoPlanner.configure(config);
    m_settings.ftAutoStage = m_autoPlanner.stage();
}

bool MainWindow::autoStageActive() const
{
    return m_ft8AutoModeEnabled && !m_autoStagePaused && !m_ft8OperatorStopLatched &&
           !m_offlineAnalysisActive && !m_shutdownInProgress && !m_runtimeShutdownComplete &&
           ui != nullptr && ui->cmbMode != nullptr && Ft8Mode::isFamilyMode(ui->cmbMode->currentText());
}

void MainWindow::applyAutoPhase()
{
    if (m_applyingAutoPhase || m_chkFt8FullAutoQso == nullptr || m_chkFt8CqRepeat == nullptr) return;
    QScopedValueRollback<bool> guard(m_applyingAutoPhase, true);
    // A phase change of the running stage keeps the CQs heard so far in the queue (they expire after 5 minutes or are
    // refreshed when the station calls again); STOP, a pause or Auto off still clear them.
    QScopedValueRollback<bool> keep(m_keepAutoCqEntriesOnStop, m_keepAutoCqEntriesOnStop || autoStageActive());
    bool wantAnswer = false;
    bool wantCq = false;
    if (autoStageActive() && autoTxPermitted() && m_autoPlanner.phase() != M3::FtAutoPlanner::Phase::None) {
        (m_autoPlanner.phase() == M3::FtAutoPlanner::Phase::Cq ? wantCq : wantAnswer) = true;
    }
    // Switch the phase that is no longer wanted off first (the handlers keep them exclusive).
    if (!wantAnswer && m_chkFt8FullAutoQso->isChecked()) m_chkFt8FullAutoQso->setChecked(false);
    if (!wantCq && m_chkFt8CqRepeat->isChecked()) m_chkFt8CqRepeat->setChecked(false);
    if (wantAnswer && !m_chkFt8FullAutoQso->isChecked()) m_chkFt8FullAutoQso->setChecked(true);
    if (wantCq && !m_chkFt8CqRepeat->isChecked()) m_chkFt8CqRepeat->setChecked(true);
    updateAutoStageStatus();
}

void MainWindow::rearmAutoStage()
{
    m_autoLeaveCqPending = false;
    if (m_cmbAutoStage == nullptr) return;
    m_settings.save();
    // Choosing the stage is the explicit operator action that ends a pause (STOP, mode or band change).
    if (m_ft8AutoModeEnabled) {
        m_autoStagePaused = false;
        m_ft8OperatorStopLatched = false;
    }
    configureAutoPlanner();
    restartAutoIdle();
    m_settings.save();
    if (m_ft8AutoModeEnabled) {
        m_txStageReason.clear();
        appendLog(uiText("ft_auto_stage_selected_log", "Auto stage %1 selected.").arg(m_autoPlanner.stage()));
    }
    applyAutoPhase();
    syncTxStageUi();
}

void MainWindow::pauseAutoStage(const QString &reason, bool keepQueue)
{
    m_autoLeaveCqPending = false;
    // U-028: stage 0 ("no automatic transmitting") has nothing to pause; no message there.
    if (m_ft8AutoModeEnabled && !m_autoStagePaused && currentTxStage() != 0) {
        m_autoStagePaused = true;
        m_txStageReason = reason;
        appendLog(uiText("ft_auto_stage_paused_log", "Auto stage paused (%1): select the stage again to continue.").arg(reason));
    }
    // The idle pause only stops automatic TX: the queue stays for the operator (entries still expire by their age);
    // STOP, a mode or band change clear the CQs heard so far as before.
    m_autoPauseKeepsQueue = m_autoStagePaused && keepQueue;
    const QScopedValueRollback<bool> keep(m_keepAutoCqEntriesOnStop, m_keepAutoCqEntriesOnStop || m_autoPauseKeepsQueue);
    applyAutoPhase();
    syncTxStageUi();
}

bool MainWindow::isWaitedStation(const QString &call) const
{
    for (const QString &waited : m_settings.ftWaitStations)
        if (FtDecodedText::callMatches(call, waited)) return true;
    return false;
}

bool MainWindow::waitingForStation() const
{
    return m_autoPlanner.stage() == 1 && !m_settings.ftWaitStations.isEmpty();
}

// Stage 1 with "answer only these": nobody else is answered; with an empty list Auto answers nobody (a visible pause
// until the operator adds a station or lifts the rule).
bool MainWindow::waitOnlyActive() const
{
    return m_autoPlanner.stage() == 1 && m_settings.ftWaitOnlyThese;
}

bool MainWindow::waitOnlyBlocks(const QString &call) const
{
    return waitOnlyActive() && !isWaitedStation(call);
}

void MainWindow::setFtWaitStations(const QStringList &calls)
{
    m_settings.ftWaitStations = calls;
    m_settings.save();
    if (m_automodesWaitEdit != nullptr) {
        const QSignalBlocker block(m_automodesWaitEdit);
        m_automodesWaitEdit->setText(calls.join(QStringLiteral(", ")));
    }
    restartAutoIdle();
    updateAutoStageStatus();
    refreshFtCqWorkListUi();
}

void MainWindow::setFtWaitOnlyThese(bool on)
{
    m_settings.ftWaitOnlyThese = on;
    m_settings.save();
    for (QCheckBox *box : {m_automodesWaitOnly, m_ftQueueWaitOnly}) {
        if (box == nullptr || box->isChecked() == on) continue;
        const QSignalBlocker block(box);
        box->setChecked(on);
    }
    restartAutoIdle();
    updateAutoStageStatus();
    refreshFtCqWorkListUi();
}

// Kept stations survive a restart, but only on the band (and mode) they were kept on; a band change clears them.
void MainWindow::persistFtQueueKeeps()
{
    if (!m_ftQueueKeepsRestored) {   // not restored yet (started in another mode): restore first, never overwrite
        restoreFtQueueKeeps();
        return;
    }
    QStringList kept;
    for (const M3::FtQueueEntry &e : std::as_const(m_workQueue.entries)) {
        if (!e.kept) continue;
        kept << QStringList{e.call, e.band, e.mode, e.grid,
                            e.workedUtc.isValid() ? e.workedUtc.toString(Qt::ISODate) : QString(),
                            e.autoBlocked ? QStringLiteral("manual") : QString()}.join(QLatin1Char('|'));
    }
    if (kept == m_settings.ftQueueKept) return;
    m_settings.ftQueueKept = kept;
    m_settings.save();
}

void MainWindow::restoreFtQueueKeeps()
{
    m_workQueue.valuableKeepSecs = qint64(m_settings.ftQueueValuableKeepMinutes) * 60;
    if (m_ftQueueKeepsRestored || !m_ftQueueRestoreAllowed || ui == nullptr || ui->cmbMode == nullptr || !Ft8Mode::isFamilyMode(ui->cmbMode->currentText()))
        return;   // only in FT8/FT4, where band and mode of the kept stations can be compared
    m_ftQueueKeepsRestored = true;
    const QString band = m_cmbFt8Band ? m_cmbFt8Band->currentText().trimmed().toLower() : m_settings.ft8Band.trimmed().toLower();
    const QString mode = currentAdifMode().trimmed().toUpper();
    const QDateTime now = QDateTime::currentDateTimeUtc();
    int restored = 0;
    for (const QString &line : std::as_const(m_settings.ftQueueKept)) {
        const QStringList f = line.split(QLatin1Char('|'));
        if (f.size() < 5 || !M3::isWaitListCall(f.at(0)) || f.at(1) != band || f.at(2) != mode) continue;
        M3::FtQueueEntry e;
        e.call = f.at(0).trimmed().toUpper();
        e.band = band;
        e.mode = mode;
        e.grid = FtDecodedText::isGrid(f.at(3)) ? f.at(3) : QString();
        e.valid = true;
        e.cq = false;   // nothing heard since the restart: a fresh CQ is needed
        e.kept = true;
        e.source = M3::QueueSource::Manual;
        e.workedUtc = QDateTime::fromString(f.at(4), Qt::ISODate);
        e.autoBlocked = f.size() > 5 && f.at(5) == QLatin1String("manual");
        e.priorityText = uiText("ft_queue_kept_text", "kept by the operator");
        if (m_workQueue.indexOf(e.call) < 0 && m_workQueue.upsert(e, now)) ++restored;
    }
    persistFtQueueKeeps();   // what belongs to another band is gone
    if (restored > 0)
        appendLog(uiText("ft_queue_restored_log", "FT queue: %1 kept station(s) restored.").arg(restored));
}

// A caller the dispatcher would take now. Callers it skips (no-reply pause, too old, or refused: waiting list, Clear DX,
// filter, switch off) must not block a new CQ series.
bool MainWindow::servableCallerWaiting() const
{
    if (m_chkFt8CallerQueue == nullptr || !m_chkFt8CallerQueue->isChecked()) return false;
    const QStringList ready = m_workQueue.readyCallers(QDateTime::currentDateTimeUtc(), 5 * 60);
    for (const M3::FtQueueEntry &entry : m_workQueue.entries)
        if (entry.source == M3::QueueSource::Caller && ready.contains(entry.call) &&
            ftQueuedCallerRefusal(entry.decode, entry.call, entry.calledDuringActivity).isEmpty()) return true;
    return false;
}

void MainWindow::restartAutoIdle()
{
    m_autoIdle.restart(autoIdleClockMs());
}

// Idle pause: no COMPLETED QSO for the set time pauses the stage, so neither a quiet band nor a signal nobody hears can
// keep the transmitter calling for hours. Attempts do not count; a running QSO is finished first. Only waiting ONLY for
// listed stations (stage 1) suspends the pause: without "only these" Auto answers everybody.
bool MainWindow::enforceAutoIdle()
{
    if (!autoStageActive()) return false;
    if (waitOnlyActive() || !m_autoIdle.running()) {
        restartAutoIdle();
        return false;
    }
    if (m_ftSession.qsoActive || !m_autoIdle.expired(autoIdleClockMs(), m_settings.ftAutoIdleMinutes)) return false;
    appendLog(uiText("ft_auto_idle_log", "Auto paused: no QSO for %1 minutes. Select the stage again to continue.").arg(m_settings.ftAutoIdleMinutes));
    traceFtAutomation("auto.idle_pause", "no_qso", {{"minutes", m_settings.ftAutoIdleMinutes}});
    pauseAutoStage(uiText("ft_auto_idle_reason", "no QSO for %1 min").arg(m_settings.ftAutoIdleMinutes), true);
    return true;
}

bool MainWindow::ftOperatorBlocked(const QString &call) const
{
    const QDateTime now = QDateTime::currentDateTimeUtc();
    for (auto it = m_ftOperatorBlocks.constBegin(); it != m_ftOperatorBlocks.constEnd(); ++it)
        if (it.value() > now && FtDecodedText::callMatches(it.key(), call)) return true;
    return false;
}

void MainWindow::releaseFtOperatorBlock(const QString &call)
{
    const QString wanted = call.trimmed().toUpper();
    if (wanted.isEmpty()) return;
    for (auto it = m_ftOperatorBlocks.begin(); it != m_ftOperatorBlocks.end();) {
        if (FtDecodedText::callMatches(it.key(), wanted)) it = m_ftOperatorBlocks.erase(it);
        else ++it;
    }
    m_ft8AutoNoResponseCooldown.remove(wanted);
}

QString MainWindow::ftAutoStartRefusal(const QString &call, qint64 slotUtcMs, bool consume)
{
    const QString key = call.trimmed().toUpper();
    if (key.isEmpty()) return QString();
    if (ftOperatorBlocked(key)) return QStringLiteral("cleared by you (Clear DX), 15 minutes");
    const QDateTime now = QDateTime::currentDateTimeUtc();
    const auto cooldown = m_ft8AutoNoResponseCooldown.constFind(key);
    if (cooldown == m_ft8AutoNoResponseCooldown.constEnd() || cooldown.value() <= now) return QString();
    const bool allowed = consume ? m_workQueue.allowNoReplyLift(key, slotUtcMs, now) : m_workQueue.canLiftNoReply(key, slotUtcMs, now);
    // A lift ends the pause as a whole: further calls while the station waits for its turn do not count again.
    if (allowed && consume) m_ft8AutoNoResponseCooldown.remove(key);
    return allowed ? QString() : QStringLiteral("gave no reply repeatedly, waiting");
}

void MainWindow::autoStageSlotTick()
{
    if (!autoStageActive() || enforceAutoIdle()) {
        updateAutoStageStatus();
        return;
    }
    const bool busy = m_ftSession.qsoActive || m_ftSession.cqRepeatActive || m_txRunning || m_ftTxWorkerRunning ||
                      m_ft8PendingTxArmed || m_hasDeferredFt8TxPlan || m_txPreparationPending;
    bool target = false;
    const QDateTime tickNow = QDateTime::currentDateTimeUtc();
    // A CQ counts as a target only while it could still be answered (heard in the last two slots, as the dispatcher wants).
    const qint64 tickMs = tickNow.toMSecsSinceEpoch();
    const qint64 tickSlotMs = (ui != nullptr && ui->cmbMode != nullptr) ? Ft8Mode::profileForMode(ui->cmbMode->currentText()).slotMs : 15000;
    for (const auto &entry : std::as_const(m_workQueue.entries)) {
        if (entry.noReply(tickNow)) continue;
        const bool freshCq = entry.cq && entry.decode.slotStartUtcMs > 0 && tickMs - entry.decode.slotStartUtcMs <= 2 * tickSlotMs + 1000;
        if (entry.source == M3::QueueSource::Caller ? ftQueuedCallerRefusal(entry.decode, entry.call, entry.calledDuringActivity).isEmpty()
                                                    : freshCq) target = true;
    }
    if (m_autoLeaveCqPending) leaveAutoCqPhaseForTarget(m_autoLeaveCqCall, true);
    const auto before = m_autoPlanner.phase();
    m_autoPlanner.slotPassed(target, busy);
    keepAnsweringForOperatorPick();
    if (m_autoPlanner.phase() != before)
        appendLog(uiText("ft_auto_phase_log", "Auto stage %1: now %2.").arg(m_autoPlanner.stage())
                      .arg(m_autoPlanner.phase() == M3::FtAutoPlanner::Phase::Cq
                               ? uiText("ft_auto_phase_cq", "calling CQ") : uiText("ft_auto_phase_answer", "answering CQs")));
    applyAutoPhase();
    if (m_autoPlanner.phase() == M3::FtAutoPlanner::Phase::Cq && m_chkFt8CqRepeat != nullptr && m_chkFt8CqRepeat->isChecked() && !busy)
        startFt8CqRepeatIfIdle(QStringLiteral("Auto stage"));
    updateAutoStageStatus();
}

void MainWindow::scheduleFtEarlyCatPrep()
{
    const QString mode = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QString();
    const qint64 slotMs = Ft8Mode::isFamilyMode(mode) ? qMax(1000, Ft8Mode::profileForMode(mode).slotMs) : 15000;
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    m_ftEarlyCatTimer.start(static_cast<int>((nowMs / slotMs + 1) * slotMs - nowMs + 15));
}

// P-34: Auto decides a CQ start only after the boundary decode (+1.2 s); the CAT split preparation and the PTT then
// ran one after the other and the audio could start after its deadline. When Auto is active with nothing running
// and this slot is a TX slot, the split (and the pre-TX mode snapshot) is prepared right at the boundary. Only the read-only form (Fake It
// without dial shift: VFO and dial readback) is done early; nothing is keyed. Unused, it is restored after the window.
void MainWindow::ftEarlyCatPrepTick()
{
    scheduleFtEarlyCatPrep();
    const QString mode = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QString();
    if (!Ft8Mode::isFamilyMode(mode) || m_shutdownInProgress || m_offlineAnalysisActive) return;
    // Stage 3/4 switches to CQ only in the tick after the boundary decode: prepare in every Auto phase.
    if (!autoStageActive()) return;
    if (m_ftSession.qsoActive || m_ftSession.cqRepeatActive || m_txRunning || m_ftTxWorkerRunning ||
        m_ft8PendingTxArmed || m_hasDeferredFt8TxPlan || m_txPreparationPending || m_ft8OperatorStopLatched) return;
    if (!m_settings.hamlibCatEnabled || m_rigController == nullptr || ftSplitOperationKey() != QStringLiteral("fake_it") ||
        m_ftSplitPreparedForTx || m_ftSplitRestoreFailed || m_catCommand->busy() || !autoTxPermitted()) return;
    int shift = 0;
    ftEffectiveTxAudioFrequency(m_spinFt8TxFreq != nullptr ? m_spinFt8TxFreq->value() : m_settings.ft8TxFrequencyHz, &shift);
    if (shift != 0) return;   // that would retune the dial: only when TX is decided
    const Ft8Mode::Profile profile = Ft8Mode::profileForMode(mode);
    const qint64 slotMs = qMax(1000, profile.slotMs);
    const qint64 boundary = QDateTime::currentMSecsSinceEpoch() / slotMs * slotMs;
    if (selectedFt8TxSlotBoundaryUtcMs(false) != boundary) return;   // not a TX slot
    traceFtAutomation("tx.cat_early", "split_prepare", {{"slot_utc_ms", boundary}});
    const int windowMs = latestFtFullFrameArmMs(profile) + 1500;
    prepareFtSplitForTx([this, boundary, windowMs](bool ok) {
        if (!ok) return;
        const qint64 restoreInMs = qMax<qint64>(qint64{0}, boundary + windowMs - QDateTime::currentMSecsSinceEpoch());
        QTimer::singleShot(static_cast<int>(restoreInMs), this, [this] {
            // Nothing took it over: back to the plain RX CAT state.
            if (m_ftSplitPreparedForTx && !m_ft8PendingTxArmed && !m_txRunning && !m_ftTxWorkerRunning &&
                !m_txPreparationPending && !m_hasDeferredFt8TxPlan && !m_pendingFt8PttKeyed && !m_pendingFt8PttPrearmed)
                restoreFtSplitAfterTx();
        });
    });
}

// Stage 3/4 is about to call CQ while a station the operator put in the queue (or marked "Next") in the last two minutes
// waits: answering goes on, so the pick is worked as soon as it calls. An old, forgotten entry does not block CQ.
void MainWindow::keepAnsweringForOperatorPick()
{
    if (m_autoPlanner.phase() != M3::FtAutoPlanner::Phase::Cq || (m_autoPlanner.stage() != 3 && m_autoPlanner.stage() != 4)) return;
    const QDateTime now = QDateTime::currentDateTimeUtc();
    for (const auto &entry : std::as_const(m_workQueue.entries)) {
        if (entry.source != M3::QueueSource::Manual && !entry.pinned) continue;
        if (entry.noReply(now) || !entry.lastSeenUtc.isValid() || entry.lastSeenUtc.secsTo(now) > 120) continue;
        if (m_autoPlanner.targetHeard())
            appendLog(uiText("ft_auto_stay_answer_log", "Auto stage %1: %2 from the queue is waiting; answering goes on instead of CQ.")
                          .arg(m_autoPlanner.stage()).arg(entry.call));
        return;
    }
}

void MainWindow::autoStageQsoCompleted()
{
    if (!autoStageActive()) return;
    const auto before = m_autoPlanner.phase();
    m_autoPlanner.qsoCompleted();
    keepAnsweringForOperatorPick();
    if (m_autoPlanner.phase() != before)
        appendLog(uiText("ft_auto_phase_log", "Auto stage %1: now %2.").arg(m_autoPlanner.stage())
                      .arg(m_autoPlanner.phase() == M3::FtAutoPlanner::Phase::Cq
                               ? uiText("ft_auto_phase_cq", "calling CQ") : uiText("ft_auto_phase_answer", "answering CQs")));
    applyAutoPhase();
}

void MainWindow::autoStageCqSeriesUnanswered()
{
    if (!autoStageActive()) return;
    const auto before = m_autoPlanner.phase();
    m_autoPlanner.cqSeriesUnanswered();
    if (m_autoPlanner.phase() != before) {
        appendLog(uiText("ft_auto_phase_log", "Auto stage %1: now %2.").arg(m_autoPlanner.stage())
                      .arg(uiText("ft_auto_phase_answer", "answering CQs")));
        applyAutoPhase();
        return;
    }
    if (m_autoPlanner.phase() != M3::FtAutoPlanner::Phase::Cq) return;
    // Stage 2: the unanswered series is followed by a new one after the wait slots (at least one).
    const QString mode = ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    const int slotMs = Ft8Mode::profileForMode(mode).slotMs;
    const int waitSlots = qBound(1, m_settings.ft8CqResumeWaitSlots, 10);
    const quint64 gen = m_ftCqResumeGen;   // STOP, Tune, mode/band change or SWR stop cancel it
    QTimer::singleShot(waitSlots * slotMs, this, [this, gen, mode]() {
        const QString nowMode = ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString();
        if (gen != m_ftCqResumeGen || nowMode != mode || !autoStageActive() ||
            m_autoPlanner.phase() != M3::FtAutoPlanner::Phase::Cq || m_ftSession.qsoActive || m_ftSession.cqRepeatActive ||
            m_txRunning || m_txPreparationPending || m_ft8PendingTxArmed || m_hasDeferredFt8TxPlan) return;
        applyAutoPhase();   // checks the CQ model again; its handler starts the series
        if (m_chkFt8CqRepeat != nullptr && m_chkFt8CqRepeat->isChecked()) startFt8CqRepeatIfIdle(QStringLiteral("Auto stage"));
    });
}

// P U-P018: a second click lifts the FT STOP lock only after 800 ms and only while nothing transmits, is armed or waits
// for a release (PTT OFF unconfirmed, split prepared, CW KEY, PTT test).
bool MainWindow::ftStopLatchMayRelease() const
{
    if (!m_ft8OperatorStopLatched || m_ft8StopLatchedSinceMs <= 0 ||
        QDateTime::currentMSecsSinceEpoch() - m_ft8StopLatchedSinceMs <= 800) return false;
    const bool txActive = m_txRunning || m_txPreparationPending || m_ftTxWorkerRunning ||
                          (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning()) || m_ft8PendingTxArmed ||
                          m_pendingFt8PttPrearmed || m_pendingFt8PttKeyed || m_hasDeferredFt8TxPlan ||
                          m_nativeWeakSignalTxPending || m_pttTestTimer.isActive() || m_lastRigPttOn || m_cwSerialActive;
    const bool releasePending = m_directPttReleaseFailed || m_ftSplitRestoreFailed || m_ftSplitPreparedForTx ||
                                m_cwKeyReleaseFailed || m_settings.pttReleasePending ||
                                (m_catCommand != nullptr && (m_catCommand->faulted() || m_catCommand->busy()));
    return !txActive && !releasePending;
}

void MainWindow::releaseFtStopLatch()
{
    m_ft8OperatorStopLatched = false;
    m_ft8StopLatchedSinceMs = 0;
    appendLog(m_ft8AutoModeEnabled
                  ? uiText("ft_stop_released_auto_log", "STOP released. Automatic transmissions stay paused until the Auto stage is selected again.")
                  : uiText("ft_stop_released_log", "STOP released. Manual operation continues."));
    updateStopLatchIndicator();
    updateAutoStageStatus();
}

void MainWindow::updateStopLatchIndicator()
{
    // The FT STOP button stays red while STOP is active (automatic transmissions locked).
    // Red only while it matters: STOP is active and Auto mode runs a stage (otherwise only the flash on the click).
    const bool red = m_ft8OperatorStopLatched && m_ft8AutoModeEnabled && m_autoPlanner.stage() != 0;
    M3ButtonFeedback::setLatched(ui != nullptr ? ui->btnTxTone : nullptr, red,
        uiText("ft_stop_latched_tooltip", "STOP is active: nothing is sent automatically. Click again to release STOP; with Auto mode on, select the Auto stage again."));
}

void MainWindow::updateAutoStageStatus()
{
    updateStopLatchIndicator();
    QTimer::singleShot(0, this, [this]() { refreshAutomodesDialog(); });
    if (m_lblAutoStageStatus == nullptr) return;
    QString text;
    if (!m_ft8AutoModeEnabled) {
        text = uiText("ft_auto_status_off", "Manual TX: the queue sends nothing by itself; double-click a station to answer.");
    } else if (m_autoStagePaused || m_ft8OperatorStopLatched) {
        text = uiText("ft_auto_status_paused", "Auto paused (STOP, mode or band change): select the stage again to continue.");
    } else if (m_autoPlanner.phase() == M3::FtAutoPlanner::Phase::None) {
        text = uiText("ft_auto_status_none", "Auto stage 0: No automatic transmitting (manual QSOs only).");
    } else if (m_autoPlanner.phase() == M3::FtAutoPlanner::Phase::Cq) {
        text = uiText("ft_auto_status_cq", "Auto stage %1: calling CQ (QSOs in this phase: %2)")
                   .arg(m_autoPlanner.stage()).arg(m_autoPlanner.qsosInPhase());
    } else {
        text = uiText("ft_auto_status_answer", "Auto stage %1: answering CQ / RR73 / 73 (QSOs in this phase: %2)")
                   .arg(m_autoPlanner.stage()).arg(m_autoPlanner.qsosInPhase());
    }
    if (m_ft8AutoModeEnabled && !m_autoStagePaused && !m_ft8OperatorStopLatched && m_autoPlanner.stage() != 0) {
        if (waitingForStation())
            text += QStringLiteral(" - ") + uiText("ft_wait_status", "wanted: %1").arg(m_settings.ftWaitStations.join(QStringLiteral(", ")));
        else if (waitOnlyActive())
            text += QStringLiteral(" - ") + uiText("ft_wait_empty_status", "paused: \"only wanted stations\" without a wanted station (add stations in the queue)");
        const bool idleSuspended = waitOnlyActive();
        if (!idleSuspended && m_settings.ftAutoIdleMinutes > 0 && m_autoIdle.running()) {
            text += QStringLiteral(" - ") + uiText("ft_idle_status", "pause in %1 min without a QSO")
                        .arg(m_autoIdle.remainingMinutes(autoIdleClockMs(), m_settings.ftAutoIdleMinutes));
        }
    }
    m_lblAutoStageStatus->setText(text);
}

void MainWindow::handleFt8FullAutoQsoToggled(bool enabled)
{
    if (enabled) {
        m_ft8OperatorStopLatched = false;
    }
    if (m_chkFt8FullAutoQso == nullptr) {
        return;
    }

    if (enabled && !m_ft8AutoModeEnabled) {
        const QSignalBlocker block(m_chkFt8FullAutoQso);
        m_chkFt8FullAutoQso->setChecked(false);
        updateFt8AutoModeVisibility();
        return;
    }

    // Leaving the CQ phase of stage 4 for a target heard there keeps what was heard (the target is answered next).
    if (!m_keepAutoCqEntriesOnStop) m_ft8AutoCqBusySlots.clear();
    if (enabled) {
        if (!m_keepAutoCqEntriesOnStop) m_workQueue.removeSource(M3::QueueSource::AutoCq);
        m_ft8FullAutoCqSelectionTimer.stop();
        if (m_chkFt8CqRepeat != nullptr && m_chkFt8CqRepeat->isChecked()) {
            const QSignalBlocker blockAutoCq(m_chkFt8CqRepeat);
            m_chkFt8CqRepeat->setChecked(false);
            m_settings.ft8CqRepeat = false;
        }
        if (m_chkFt8AutoLog != nullptr && !m_chkFt8AutoLog->isChecked()) {
            const QSignalBlocker blockAutoLog(m_chkFt8AutoLog);
            m_chkFt8AutoLog->setChecked(true);
            m_settings.ft8AutoLog = true;
        }
        if (m_ftSession.cqRepeatActive) {
            m_ftSession.cqRepeatActive = false;
            m_ftSession.resumeCqAfterQso = false;
        }
        if (!m_rxRunning && !m_txRunning && m_audioEngine != nullptr && !m_audioEngine->isRunning()) {
            startFt8RxShell();
        }
        appendLog("FT Auto QSO enabled: decoded CQs are buffered briefly and ranked by new country, new grid square, new band, new mode, distance, then SNR before answering. STOP disables it.");
        if (!autoTxPermitted())   // armed, but the plan / band blocks it for now
            appendLog(uiText("ft_auto_qso_paused_log", "Auto QSO stays paused for now: %1")
                          .arg(m_settings.schedulerEnabled
                                   ? uiText("ft_auto_qso_paused_plan", "the QSY plan is on (no automatic TX while it runs).")
                                   : txBandRefusalReason()));
    } else {
        if (!m_keepAutoCqEntriesOnStop) m_workQueue.removeSource(M3::QueueSource::AutoCq);   // a stage's CQ phase keeps them
        m_ft8FullAutoCqSelectionTimer.stop();
        appendLog("FT Auto QSO disabled: no new CQ will be answered automatically.");
    }

    traceFtAutomation("control", enabled ? "auto_qso_enabled" : "auto_qso_disabled",
        {{"worked_filter",m_settings.ftDecodeFilterWorked},{"worked_filter_days",m_settings.ftDecodeFilterWorkedDays},
         {"no_response_limit",m_settings.ft8NoResponseRetryCount},{"auto_log",m_chkFt8AutoLog && m_chkFt8AutoLog->isChecked()}});
    refreshFtCqWorkListUi();
    updateFt8SequencerUi();
    updateTxControlState();
}

void MainWindow::selectFt8OppositePeriodFromDecode(const Ft8RxDecoder::Decode &decode)
{
    if (m_radioFt8TxFirst == nullptr || m_radioFt8TxSecond == nullptr) {
        return;
    }

    const QString modeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
    const int slotMs = qMax(1000, profile.slotMs);
    const int cycleMs = qMax(slotMs * 2, profile.cycleMs);

    bool haveSlot = false;
    int cyclePosMs = 0;
    if (decode.slotStartUtcMs > 0) {
        const QTime decodedTime = QDateTime::fromMSecsSinceEpoch(decode.slotStartUtcMs, QTimeZone::utc()).time();
        const int msOfDay = (((decodedTime.hour() * 60 + decodedTime.minute()) * 60) + decodedTime.second()) * 1000 + decodedTime.msec();
        cyclePosMs = msOfDay % cycleMs;
        haveSlot = true;
    } else if (!decode.utc.trimmed().isEmpty()) {
        QTime decodedTime = QTime::fromString(decode.utc.trimmed().left(6), QStringLiteral("HHmmss"));
        if (decodedTime.isValid()) {
            const int msOfDay = (((decodedTime.hour() * 60 + decodedTime.minute()) * 60) + decodedTime.second()) * 1000 + decodedTime.msec();
            cyclePosMs = msOfDay % cycleMs;
            haveSlot = true;
        }
    }

    if (!haveSlot) {
        return;
    }

    const bool decodedWasFirstPeriod = cyclePosMs < slotMs;
    const QSignalBlocker blockFirst(m_radioFt8TxFirst);
    const QSignalBlocker blockSecond(m_radioFt8TxSecond);
    m_radioFt8TxFirst->setChecked(!decodedWasFirstPeriod);
    m_radioFt8TxSecond->setChecked(decodedWasFirstPeriod);
    m_settings.ft8TxFirstPeriod = m_radioFt8TxFirst->isChecked();
    updateFt8TxPeriodButton();   // signals of the radios are blocked here

    if (m_ftSlotScheduler != nullptr) {
        QMetaObject::invokeMethod(m_ftSlotScheduler,
                                  "configure",
                                  Qt::QueuedConnection,
                                  Q_ARG(QString, profile.modeName),
                                  Q_ARG(bool, m_settings.ft8TxFirstPeriod));
    }
    updateFt8SlotStatus();
}

bool MainWindow::canCollectFt8FullAutoCqs() const
{
    // Stage 4 also listens in its CQ phase: a target heard there ends the phase ("CQ only while nobody is there").
    return !m_ft8OperatorStopLatched && !m_shutdownInProgress && !m_runtimeShutdownComplete &&
        !m_offlineAnalysisActive && autoTxPermitted() && m_chkFt8FullAutoQso &&
        (m_chkFt8FullAutoQso->isChecked() || autoStageListensDuringCq()) && ui && ui->cmbMode &&
        Ft8Mode::isFamilyMode(ui->cmbMode->currentText());
}

bool MainWindow::autoStageListensDuringCq() const
{
    return autoStageActive() && m_autoPlanner.stage() == 4 && m_autoPlanner.phase() == M3::FtAutoPlanner::Phase::Cq;
}

// A target appeared while the stage calls CQ: end the CQ phase and answer. A CQ already on air is finished first
// (the slot tick comes back); one that is only armed is withdrawn. @p operatorPick: the operator's queue entry.
void MainWindow::leaveAutoCqPhaseForTarget(const QString &call, bool operatorPick)
{
    if (!autoStageActive() || m_autoPlanner.phase() != M3::FtAutoPlanner::Phase::Cq ||
        (!operatorPick && m_autoPlanner.stage() != 4) || m_ftSession.qsoActive) {   // a QSO with a caller goes first
        m_autoLeaveCqPending = false;   // an old wish must never end a later CQ series
        return;
    }
    // On air or about to be (PTT lead, CAT preparation, audio running): finish it, the slot tick comes back.
    if (m_txRunning || m_ftTxWorkerRunning || m_pendingFt8PttKeyed || m_pendingFt8PttPrearmed || m_txPreparationPending ||
        (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning())) {
        m_autoLeaveCqPending = true;
        m_autoLeaveCqCall = call;
        return;
    }
    m_autoLeaveCqPending = false;
    if (!m_autoPlanner.targetHeard()) return;
    appendLog(uiText("ft_auto_leave_cq_log", "Auto stage %1: %2 is there to be answered; the CQ series ends.")
                  .arg(m_autoPlanner.stage()).arg(call));
    traceFtAutomation("cq.leave", operatorPick ? "operator_pick" : "target_heard", {{"candidate_call", call}}, true);
    {
        const QScopedValueRollback<bool> keep(m_keepAutoCqEntriesOnStop, true);   // the target stays in the queue
        applyAutoPhase();
    }
    QTimer::singleShot(0, this, [this]() { processWorkQueue(); });
}

void MainWindow::observeFt8AutoCqActivity(const Ft8RxDecoder::Decode &decode)
{
    if (!canCollectFt8FullAutoCqs() || decode.slotStartUtcMs <= 0) return;
    const auto parsed = parseFt8MessageText(decode.message, stationCallsign());
    if (parsed.cq || parsed.senderCall.isEmpty()) return;
    if (!ft8QsoEndSender(parsed).isEmpty()) return;   // ending his QSO frees him, it is no traffic with another station
    const qint64 oldest = QDateTime::currentMSecsSinceEpoch() -
        2 * Ft8Mode::profileForMode(ui->cmbMode->currentText()).slotMs - 1000;
    for (auto it=m_ft8AutoCqBusySlots.begin(); it!=m_ft8AutoCqBusySlots.end();) {
        if (it.value()<oldest) it=m_ft8AutoCqBusySlots.erase(it); else ++it;
    }
    if (m_ft8AutoCqBusySlots.size() >= 128 && !m_ft8AutoCqBusySlots.contains(parsed.senderCall))
        m_ft8AutoCqBusySlots.erase(std::min_element(m_ft8AutoCqBusySlots.begin(), m_ft8AutoCqBusySlots.end()));
    auto &slot = m_ft8AutoCqBusySlots[parsed.senderCall];
    slot = qMax(slot, decode.slotStartUtcMs);
    for (auto &candidate : m_workQueue.entries) {
        if (candidate.source == M3::QueueSource::Caller) continue;
        if (FtDecodedText::callMatches(candidate.call, parsed.senderCall) &&
            decode.slotStartUtcMs >= candidate.decode.slotStartUtcMs) {
            if (candidate.cq) traceFtAutomation("candidate.wait", "directed_traffic",
                {{"candidate_call",candidate.call},{"rx_message",decode.message},{"rx_slot_utc_ms",decode.slotStartUtcMs}},true);
            candidate.cq = false;
        }
    }
}

bool MainWindow::canStartFt8FullAutoQsoNow() const
{
    if (!canCollectFt8FullAutoCqs() || m_chkFt8FullAutoQso == nullptr || !m_chkFt8FullAutoQso->isChecked()) {
        return false;   // listening in the CQ phase of stage 4 does not start answers
    }
    if (m_offlineAnalysisActive || ui == nullptr || ui->cmbMode == nullptr ||
        !Ft8Mode::isFamilyMode(ui->cmbMode->currentText())) {
        return false;
    }
    if (m_ftSession.qsoActive || m_ft8PendingTxArmed || m_hasDeferredFt8TxPlan ||
        m_txRunning || m_ftTxWorkerRunning ||
        (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning()) ||
        m_pendingFt8TxPlan.tune || m_pendingFt8PttKeyed) {
        return false;
    }
    // Callers have priority over CQs through the order of the queue (processWorkQueue).
    const QString myCall = stationCallsign();
    const QString myGrid = stationLocator();
    return !myCall.trimmed().isEmpty() && !myGrid.trimmed().isEmpty();
}

QString MainWindow::ftCqDirectiveSkipReason(const QStringList &cqParts, const QString &cqCall) const
{
    if (!m_settings.ftAutoQsoRespectCqDirective) return QString();
    const QString directive = FtCqDirective::modifier(cqParts, cqCall);
    const FtCqDirective::Target target = ftCqTargetFor(directive);
    if (target.scope == FtCqDirective::Scope::Any) return QString();
    const FtCqDirective::DxRule rule = m_settings.ftAutoQsoCqDxRule == QStringLiteral("country")
        ? FtCqDirective::DxRule::Country : FtCqDirective::DxRule::Continent;
    const FtCqDirective::Fit fit = FtCqDirective::fits(target, ftCqStationForCall(stationCallsign()),
                                                       ftCqStationForCall(cqCall), rule);
    return fit == FtCqDirective::Fit::No
        ? QStringLiteral("CQ %1 is not for my station").arg(directive)
        : QString();
}

QString MainWindow::ftCqTargetSkipReason(const QString &call) const
{
    const QString destination = m_settings.ft8CqTarget.trimmed().toUpper();
    if (!m_settings.ftAutoQsoOnlyCqTarget || destination.isEmpty()) return QString();
    // The destination does not fit beside my callsign: a general CQ goes out, so everybody may answer (B 28.12.).
    const auto form = FtStandardMessageSet::cqForm(destination, stationCallsign());
    if (form == FtStandardMessageSet::CqForm::TooLong || form == FtStandardMessageSet::CqForm::Invalid) return QString();
    const FtCqDirective::Target target = ftCqTargetFor(destination);
    if (target.scope == FtCqDirective::Scope::Any) return QString();
    const FtCqDirective::DxRule rule = m_settings.ftAutoQsoCqDxRule == QStringLiteral("country")
        ? FtCqDirective::DxRule::Country : FtCqDirective::DxRule::Continent;
    const FtCqDirective::Fit fit = FtCqDirective::fits(target, ftCqStationForCall(call),
                                                       ftCqStationForCall(stationCallsign()), rule);
    return fit == FtCqDirective::Fit::No
        ? QStringLiteral("outside my CQ destination %1").arg(destination)
        : QString();
}

Ft8FullAutoCqCandidate MainWindow::buildFt8FullAutoCqCandidate(const Ft8RxDecoder::Decode &decode,
                                                                    const QVariantMap &logbookStatus) const
{
    Ft8FullAutoCqCandidate candidate;
    candidate.decode = decode;
    candidate.queuedUtc = QDateTime::currentDateTimeUtc();
    candidate.band = (m_cmbFt8Band != nullptr) ? m_cmbFt8Band->currentText().trimmed().toLower()
                                             : m_settings.ft8Band.trimmed().toLower();
    candidate.mode = currentAdifMode().trimmed().toUpper();

    const QString myCall = stationCallsign();
    const ParsedFt8Message parsed = parseFt8MessageText(decode.message, myCall);
    const QString endSender = ft8QsoEndSender(parsed);   // a station ending its QSO with RR73/73
    if ((!parsed.cq && endSender.isEmpty()) || logbookStatus.isEmpty()) return candidate;

    candidate.call = (parsed.cq ? ft8CqCallsignFromMessage(parsed) : endSender).trimmed().toUpper();
    if (candidate.call.isEmpty() || FtDecodedText::callMatches(candidate.call, myCall)) return candidate;

    const QString autoFilterReason = ftOperatorBlocked(candidate.call) ? QStringLiteral("cleared by the operator (Clear DX)")
                                                                      : ftAutoQsoFilterReason(candidate.call);
    if (!autoFilterReason.isEmpty()) {
        candidate.priorityText = autoFilterReason;
        return candidate;
    }

    const QString directiveSkip = parsed.cq ? ftCqDirectiveSkipReason(parsed.parts, candidate.call) : QString();
    if (!directiveSkip.isEmpty()) {
        candidate.priorityText = directiveSkip;
        return candidate;
    }
    const QString targetSkip = ftCqTargetSkipReason(candidate.call);
    if (!targetSkip.isEmpty()) {
        candidate.priorityText = targetSkip;
        return candidate;
    }

    const auto cooldownIt = m_ft8AutoNoResponseCooldown.constFind(candidate.call);
    if (cooldownIt != m_ft8AutoNoResponseCooldown.constEnd() &&
        cooldownIt.value().isValid() && cooldownIt.value() > QDateTime::currentDateTimeUtc()) {
        candidate.priorityText = QStringLiteral("no-response cooldown");
        return candidate;
    }

    candidate.workedCall = logbookStatus.value(QStringLiteral("worked")).toBool();
    // Duplicates follow the decode filter "hide worked stations (N days)":
    // what the table hides is not called automatically either.
    if (m_settings.ftDecodeFilterWorked &&
        FtDecodeFilter::hiddenAsWorked(candidate.workedCall,
                                       logbookStatus.value(QStringLiteral("latestCallUtc")).toDateTime(),
                                       m_settings.ftDecodeFilterWorkedDays, QDateTime::currentDateTimeUtc())) {
        candidate.priorityText = m_settings.ftDecodeFilterWorkedDays > 0
            ? QStringLiteral("worked filter (%1 days)").arg(m_settings.ftDecodeFilterWorkedDays)
            : QStringLiteral("worked filter");
        return candidate;
    }

    if (!m_lastCompletedFt8Call.isEmpty() && FtDecodedText::callMatches(candidate.call, m_lastCompletedFt8Call) &&
        m_lastCompletedFt8Utc.isValid() &&
        qAbs(m_lastCompletedFt8Utc.secsTo(QDateTime::currentDateTimeUtc())) <= 120) {
        candidate.priorityText = QStringLiteral("fresh duplicate after completed QSO");
        return candidate;
    }

    QString grid = parsed.grid.left(4).toUpper();
    if (!FtDecodedText::isGrid(grid) || FtDecodedText::isAckLikeGridTrap(grid)) {
        grid = m_ftSession.knownGridFor(candidate.call).left(4).toUpper();
    }
    if (FtDecodedText::isGrid(grid) && !FtDecodedText::isAckLikeGridTrap(grid)) {
        candidate.grid = grid;
        candidate.distanceGrid = grid;
    }

    const CtyCountryFile::LookupResult cty = CtyCountryFile::instance().lookupCallsign(candidate.call);
    if (cty.valid) {
        candidate.country = cty.entity.name;
        candidate.dxcc = cty.entity.dxcc;
        if (candidate.distanceGrid.isEmpty() && FtDecodedText::isGrid(cty.entity.referenceGrid.left(4))) {
            candidate.distanceGrid = cty.entity.referenceGrid.left(4).toUpper();
        }
    }

    QPointF homeLonLat;
    QPointF dxLonLat;
    if (ft8MaidenheadToLonLat(stationLocator(), &homeLonLat) &&
        ft8MaidenheadToLonLat(candidate.distanceGrid, &dxLonLat)) {
        candidate.distanceKm = ft8DistanceKm(homeLonLat, dxLonLat);
    }

    const QString targetDxcc = candidate.dxcc.trimmed();
    const QString targetGrid = ft8MaidenheadGrid4(candidate.grid);
    const bool countryWorkedAny = logbookStatus.value(QStringLiteral("countryWorkedAny")).toBool();
    const bool countryWorkedBand = logbookStatus.value(QStringLiteral("countryWorkedBand")).toBool();
    const bool countryWorkedMode = logbookStatus.value(QStringLiteral("countryWorkedMode")).toBool();
    const bool gridWorkedAny = logbookStatus.value(QStringLiteral("gridWorkedAny")).toBool();
    const bool gridWorkedBand = logbookStatus.value(QStringLiteral("gridWorkedBand")).toBool();
    const bool gridWorkedMode = logbookStatus.value(QStringLiteral("gridWorkedMode")).toBool();

    candidate.newCountry = !targetDxcc.isEmpty() && !countryWorkedAny;
    candidate.newGrid = !targetGrid.isEmpty() && !gridWorkedAny;
    candidate.newBand = (!targetDxcc.isEmpty() && !countryWorkedBand) ||
                        (!targetGrid.isEmpty() && !gridWorkedBand);
    candidate.newMode = (!targetDxcc.isEmpty() && !countryWorkedMode) ||
                        (!targetGrid.isEmpty() && !gridWorkedMode);
    candidate.newCountryBand = !targetDxcc.isEmpty() && !countryWorkedBand;

    QStringList flags;
    if (candidate.newCountry) flags << QStringLiteral("new country");
    if (candidate.newGrid) flags << QStringLiteral("new grid");
    if (candidate.newBand) flags << QStringLiteral("new band");
    if (candidate.newMode) flags << QStringLiteral("new mode");
    if (!candidate.country.isEmpty()) flags << candidate.country;
    if (candidate.distanceKm >= 0.0) flags << QStringLiteral("%1 km").arg(QString::number(candidate.distanceKm, 'f', 0));
    if (flags.isEmpty()) flags << (candidate.workedCall ? QStringLiteral("worked before") : QStringLiteral("new call"));
    if (!parsed.cq) flags << QStringLiteral("after %1").arg(parsed.parts.at(2));   // same rank as a CQ, only marked
    candidate.priorityText = flags.join(QStringLiteral(", "));
    candidate.valid = true;
    return candidate;
}

bool MainWindow::queueFt8FullAutoCqCandidate(const Ft8RxDecoder::Decode &decode, const QVariantMap &logbookStatus)
{
    // Collection survives an active QSO; only dispatch needs an idle transmitter.
    if (!canCollectFt8FullAutoCqs()) return false;
    if (decode.apDecode) { traceFtAutomation("candidate.reject", "ap_decode", {{"rx_message",decode.message}}, true); return false; }   // phantom CQs
    auto candidate = buildFt8FullAutoCqCandidate(decode, logbookStatus);
    const QJsonObject evidence{{"candidate_call",candidate.call},{"rx_message",decode.message},
        {"rx_slot_utc_ms",decode.slotStartUtcMs},{"rx_audio_hz",decode.frequencyHz},{"snr_db",decode.snrDb}};
    if (!candidate.valid) {
        traceFtAutomation("candidate.reject", candidate.priorityText.isEmpty() ? "invalid_cq" : candidate.priorityText, evidence,true);
        return false;
    }
    if (m_ftSession.qsoActive && FtDecodedText::callMatches(candidate.call, m_ftSession.dxCall)) {
        traceFtAutomation("candidate.reject", "active_correspondent",evidence,true); return false;
    }
    if (const int known = m_workQueue.indexOf(candidate.call); known >= 0 && M3::strongerFtCopy(m_workQueue.entries.at(known).decode, decode))
        candidate = buildFt8FullAutoCqCandidate(Ft8RxDecoder::Decode(m_workQueue.entries.at(known).decode), logbookStatus);   // a weaker copy of this CQ
    for (auto it=m_ft8AutoCqBusySlots.cbegin(); it!=m_ft8AutoCqBusySlots.cend(); ++it)
        if (FtDecodedText::callMatches(it.key(),candidate.call) && candidate.decode.slotStartUtcMs<=it.value()) {traceFtAutomation("candidate.reject","directed_traffic",evidence,true);return false;}
    const auto now = QDateTime::currentDateTimeUtc();
    for (int i=m_workQueue.entries.size()-1;i>=0;--i) {
        const auto &old=m_workQueue.entries.at(i);
        if (old.source==M3::QueueSource::Caller) continue;
        if (old.mode!=candidate.mode || old.band!=candidate.band ||
            (!old.held() && !old.worked() && (!old.queuedUtc.isValid() || old.queuedUtc.secsTo(now)>300)))
            {traceFtAutomation("candidate.remove","expired_or_band_mode_changed",{{"candidate_call",old.call}},true);m_workQueue.entries.removeAt(i);}
    }
    const int existing = m_workQueue.indexOf(candidate.call);
    const bool replaced = existing >= 0;
    if (replaced && candidate.decode.slotStartUtcMs < m_workQueue.entries.at(existing).decode.slotStartUtcMs) {
        traceFtAutomation("candidate.reject","older_cq",evidence,true);return false;
    }
    M3::FtQueueEntry entry;
    static_cast<Ft8FullAutoCqCandidate &>(entry) = candidate;
    entry.source = M3::QueueSource::AutoCq;
    entry.autoKept = candidate.newCountry || candidate.newCountryBand;   // valuable: kept longer (P-2026-12-01-10)
    if (!m_workQueue.upsert(entry, now)) {
        traceFtAutomation("candidate.reject","queue_full",evidence,true);
        return false;
    }
    QJsonObject ranked=evidence;
    ranked.insert("priority",candidate.priorityText);ranked.insert("new_country",candidate.newCountry);
    ranked.insert("new_grid",candidate.newGrid);ranked.insert("new_band",candidate.newBand);ranked.insert("new_mode",candidate.newMode);
    ranked.insert("distance_km",candidate.distanceKm);
    traceFtAutomation(replaced ? "candidate.refresh" : "candidate.enqueue","ranked_cq",ranked,true);
    leaveAutoCqPhaseForTarget(candidate.call, false);   // stage 4 in its CQ phase: answer instead
    const auto profile=Ft8Mode::profileForMode(ui->cmbMode->currentText());
    if (!m_ft8FullAutoCqSelectionTimer.isActive()) m_ft8FullAutoCqSelectionTimer.start(profile.slotMs<=8000?280:420);
    if (!m_ft8UiBatchApplying) refreshFtCqWorkListUi();
    return true;
}

void MainWindow::processFt8FullAutoCqCandidates()
{
    processWorkQueue();
}

void MainWindow::processFtCqWorkList()
{
    processWorkQueue();
}

// The one dispatcher of the queue: takes the next entry in policy order that may be worked now (callers first, FIFO;
// CQs by value; the operator's "Next" before all) and starts the QSO through the normal sequencer. All gates are the
// ones that always applied (STOP latch, autoTxPermitted, stage, block lists ...).
// P-63: a QSO in which nothing is planned, on air or awaited. It would block the queue, the CQ series and Auto for good.
// A QSO held for the operator (CAT loss, unconfirmed PTT) is none: it waits on purpose.
bool MainWindow::ftQsoWithoutTx() const
{
    return m_ftSession.qsoActive && !m_ftQsoHeldForOperator &&
           (m_ftSession.state == Ft8SequencerState::Idle || m_ftSession.state == Ft8SequencerState::Completed) &&
           !m_ft8PendingTxArmed && !m_hasDeferredFt8TxPlan && m_pendingFt8TxPlan.message.trimmed().isEmpty() && !m_pendingFt8TxPlan.tune &&
           !m_pendingFt8PttPrearmed && !m_pendingFt8PttKeyed && !m_txPreparationPending && !m_txRunning && !m_ftTxWorkerRunning &&
           !(m_txAudioEngine != nullptr && m_txAudioEngine->isRunning());
}

void MainWindow::dropFtQsoWithoutTx(const QString &why)
{
    const QString call = m_ftSession.dxCall.trimmed().toUpper();
    appendLog(uiText("ft_empty_qso_log", "FT: the QSO with %1 has no message to send and is dropped; the queue goes on.").arg(call));
    traceFtAutomation("qso.empty_dropped", why, {{"candidate_call", call}});
    m_ftSession.clearQso();
    if (m_ft8RxDecoder != nullptr)
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setQsoDeadlineActive", Qt::QueuedConnection, Q_ARG(bool, false));
    updateFt8SequencerUi();
}

bool MainWindow::processWorkQueue()
{
    {
        const bool busyForLate73 = m_ftSession.qsoActive || m_txRunning || m_ftTxWorkerRunning ||
                                   (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning()) ||
                                   m_ft8PendingTxArmed || m_hasDeferredFt8TxPlan ||
                                   !m_pendingFt8TxPlan.message.trimmed().isEmpty();
        if (!busyForLate73 && !m_ft8LateFinals.isEmpty() && activateNextFt8LateFinal()) return true;
    }
    if (m_ft8OperatorStopLatched || m_shutdownInProgress || m_runtimeShutdownComplete || m_offlineAnalysisActive ||
        ui == nullptr || ui->cmbMode == nullptr || !Ft8Mode::isFamilyMode(ui->cmbMode->currentText())) {
        return false;
    }
    const QDateTime now = QDateTime::currentDateTimeUtc();
    const int sizeBefore = m_workQueue.size();
    m_workQueue.expire(now, 5 * 60);
    if (m_workQueue.size() != sizeBefore) updateFt8SessionQueueUi();
    if (m_workQueue.isEmpty()) return false;
    // Serving the queue starts a QSO by itself: automatic TX. Not while the stage is paused (STOP, mode or band change,
    // idle time over: checked here, before the next QSO would start).
    if (enforceAutoIdle()) return false;
    if (!autoStageActive() || !autoTxPermitted() || m_autoPlanner.stage() == 0) return false;
    const bool busy = m_ftSession.qsoActive || m_txRunning || m_ftTxWorkerRunning ||
                      (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning()) ||
                      m_ft8PendingTxArmed || m_hasDeferredFt8TxPlan ||
                      !m_pendingFt8TxPlan.message.trimmed().isEmpty() ||
                      m_pendingFt8TxPlan.tune || m_pendingFt8PttKeyed;
    if (busy) return false;

    const bool callersAllowed = m_chkFt8CallerQueue != nullptr && m_chkFt8CallerQueue->isChecked();
    const bool answersAllowed = canStartFt8FullAutoQsoNow();
    const QString mode = currentAdifMode().trimmed().toUpper();
    const QString band = m_cmbFt8Band ? m_cmbFt8Band->currentText().trimmed().toLower() : m_settings.ft8Band.trimmed().toLower();
    const int slotMs = Ft8Mode::profileForMode(ui->cmbMode->currentText()).slotMs;
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();

    // Work on a snapshot in policy order: the queue itself changes while entries are removed in the loop.
    QVector<M3::FtQueueEntry> snapshot;
    for (int idx : m_workQueue.order(now)) snapshot.append(m_workQueue.entries.at(idx));
    if (waitingForStation()) {
        // Stage 1 with a station the operator waits for: his calls come first (right after "Next").
        std::stable_partition(snapshot.begin(), snapshot.end(), [this](const M3::FtQueueEntry &e) { return isWaitedStation(e.call); });
        std::stable_partition(snapshot.begin(), snapshot.end(), [](const M3::FtQueueEntry &e) { return e.pinned; });
    }
    for (const M3::FtQueueEntry &listed : std::as_const(snapshot)) {
        M3::FtQueueEntry entry = listed;
        if (m_workQueue.indexOf(entry.call) < 0) continue;   // removed meanwhile
        if (entry.noReply(now)) continue;
        if (waitOnlyBlocks(entry.call)) continue;            // stage 1: only the stations waited for
        if (entry.source != M3::QueueSource::Caller && (entry.worked() || m_workQueue.manualOnly(entry, now))) continue;   // the operator's choice only
        if (entry.source == M3::QueueSource::Caller) {
            if (!callersAllowed) continue;
            // A caller leaves the queue only when it may be answered; each refusal is written to the log.
            const QString refusal = ftQueuedCallerRefusal(entry.decode, entry.call, entry.calledDuringActivity);
            if (!refusal.isEmpty()) {
                const QString key = entry.call + QLatin1Char('|') + refusal;
                if (nowMs - m_ftCallerRefusalLogged.value(key, 0) > 5 * 60000) {
                    m_ftCallerRefusalLogged.insert(key, nowMs);
                    appendLog(QStringLiteral("FT caller queue: %1 stays in the queue and is not answered (%2).").arg(entry.call, refusal));
                }
                continue;
            }
            m_workQueue.removeCall(entry.call);
            updateFt8SessionQueueUi();
            const QScopedValueRollback<bool> solicited(m_ftServingSolicitedCaller, entry.calledDuringActivity);
            if (activateQueuedCaller(entry)) { m_activeQueueEntry = entry; m_haveActiveQueueEntry = true; return true; }
            return false;   // the queue changed under us; the next tick continues
        }
        if (!answersAllowed) continue;
        // CQs of Auto mode and picks of the operator: a recently heard CQ is required before calling.
        if (entry.mode != mode || entry.band != band || !entry.queuedUtc.isValid() || entry.queuedUtc.secsTo(now) > 300) {
            if (!entry.pinned && !entry.held() && entry.source != M3::QueueSource::Manual) {
                traceFtAutomation("candidate.remove","expired_or_band_mode_changed",{{"candidate_call",entry.call}},true);
                m_workQueue.removeCall(entry.call);
            }
            continue;
        }
        const qint64 slot = entry.decode.slotStartUtcMs;
        // The operator's "Next" pick is called on its stored CQ (or QSO end) even when that is older than two slots,
        // unless the station was decoded in traffic with another station since then (entry.cq is cleared for that).
        // All other checks stay: band and mode, the 5-minute age above, Auto/STOP, no-reply pause, attempt limit, TX
        // permission. "Keep" alone does not do this.
        const bool operatorNextOnOlderCq = entry.pinned && entry.cq && slot > 0 && slot <= nowMs;
        if (!entry.cq || slot <= 0 || slot > nowMs || (nowMs - slot > 2 * slotMs + 1000 && !operatorNextOnOlderCq)) {
            traceFtAutomation("candidate.wait", entry.cq ? "fresh_cq_required" : "directed_traffic",
                              {{"candidate_call",entry.call},{"rx_slot_utc_ms",slot}},true);
            continue;
        }
        const auto query = makeFtLogbookQuery(entry.call, entry.band, entry.mode, entry.dxcc, entry.grid, kFtLogbookRecentHours, 0);
        const auto status = cachedFtLogbookStatus(query);
        if (status.isEmpty()) { queueFtLogbookQueriesForDecode(entry.decode, true); continue; }
        Ft8FullAutoCqCandidate candidate = buildFt8FullAutoCqCandidate(entry.decode, status);
        if (!candidate.valid) {
            if (entry.source == M3::QueueSource::Manual || entry.pinned || entry.held()) {
                // The operator's pick stays in the queue, but the checks (blocked, CQ target, pause after no reply, duplicates)
                // still apply: it is worked as soon as they allow.
                traceFtAutomation("candidate.skip",candidate.priorityText,{{"candidate_call",entry.call}},true);
            } else {
                traceFtAutomation("candidate.remove",candidate.priorityText,{{"candidate_call",entry.call}},true);
                m_workQueue.removeCall(entry.call);
            }
            continue;
        }
        // The ranking follows the current logbook cache.
        const int cur = m_workQueue.indexOf(entry.call);
        if (cur >= 0) {
            static_cast<Ft8FullAutoCqCandidate &>(m_workQueue.entries[cur]) = candidate;
            m_workQueue.entries[cur].decode = entry.decode;
            m_workQueue.entries[cur].cq = entry.cq;
        }
        traceFtAutomation("candidate.select", entry.pinned ? "operator_next" : "queue_policy",
                          {{"candidate_call",candidate.call},{"priority",candidate.priorityText},{"rx_slot_utc_ms",candidate.decode.slotStartUtcMs},
                           {"rx_audio_hz",candidate.decode.frequencyHz},{"snr_db",candidate.decode.snrDb}},true);
        appendLog(QStringLiteral("FT queue: selected %1 [%2]; %3 other entr%4 waiting.")
                      .arg(candidate.call, candidate.priorityText).arg(m_workQueue.size() - 1).arg(m_workQueue.size() == 2 ? QStringLiteral("y") : QStringLiteral("ies")));
        if (startFt8FullAutoQsoFromCandidate(candidate)) {
            m_activeQueueEntry = entry;
            m_haveActiveQueueEntry = true;
            m_workQueue.removeCall(entry.call);
            refreshFtCqWorkListUi();
            return true;
        }
    }
    refreshFtCqWorkListUi();
    return false;
}

bool MainWindow::tryStartFt8FullAutoQso(const Ft8RxDecoder::Decode &decode, const QVariantMap &logbookStatus)
{
    // Auto QSO is a CQ responder only.  Do not ever start an unattended
    // sequence from ordinary directed traffic, reports, 73/RR73, or stations
    // that are already working somebody else.
    const ParsedFt8Message parsed = parseFt8MessageText(decode.message, stationCallsign());
    if (!parsed.cq && ft8QsoEndSender(parsed).isEmpty()) {
        return false;   // a station ending its QSO with RR73/73 is answered like a CQ
    }
    return queueFt8FullAutoCqCandidate(decode, logbookStatus);
}

bool MainWindow::startFt8FullAutoQsoFromCandidate(const Ft8FullAutoCqCandidate &candidate, bool fromCqWorkList)
{
    const bool plannedAllowed = false;   // the operator's CQ list is part of the one queue now (processWorkQueue)
    if (!candidate.valid || !(fromCqWorkList ? plannedAllowed : canStartFt8FullAutoQsoNow())) {
        traceFtAutomation("qso.start_rejected",candidate.valid ? ftAutomationWaitReason() : "invalid_candidate",{{"candidate_call",candidate.call}},true);
        return false;
    }

    const QString call = candidate.call.trimmed().toUpper();
    const QString grid = candidate.grid.trimmed().left(4).toUpper();
    if (call.isEmpty() || isFtCallBlacklisted(call) || FtDecodedText::callMatches(call, stationCallsign())) {
        return false;
    }
    if (!fromCqWorkList) {
        const QString filterReason = ftAutoQsoFilterReason(call);
        if (!filterReason.isEmpty()) {
            traceFtAutomation("qso.start_rejected", filterReason, {{"candidate_call", call}}, true);
            return false;
        }
    }

    if (!fromCqWorkList && m_chkFt8AutoLog != nullptr && !m_chkFt8AutoLog->isChecked()) {
        const QSignalBlocker blockAutoLog(m_chkFt8AutoLog);
        m_chkFt8AutoLog->setChecked(true);
        m_settings.ft8AutoLog = true;
    }

    selectFt8OppositePeriodFromDecode(candidate.decode);

    if (m_editFt8DxCall != nullptr) {
        const QSignalBlocker blockDxCall(m_editFt8DxCall);
        m_editFt8DxCall->setText(call);
        m_settings.ft8DxCallsign = call;
    }
    if (m_editFt8DxGrid != nullptr) {
        const QSignalBlocker blockDxGrid(m_editFt8DxGrid);
        m_editFt8DxGrid->setText(grid);
        m_settings.ft8DxGrid = grid;
    }
    if (candidate.decode.frequencyHz >= 100 && candidate.decode.frequencyHz <= 3000) {
        // TX follows the operator's TX strategy: Hold TX frequency (fixed)
        // keeps the marker, follow-RX moves to the correspondent and
        // auto-free picks a clear slot.  Auto QSO never overrides it.
        const int correspondentHz = qBound(100, candidate.decode.frequencyHz, 3000);
        applyFt8RuntimeFrequencySelection(correspondentHz,
                                          QStringLiteral("AutoQSO selected CQ from %1").arg(call),
                                          true);
    }

    m_ftSession.clearQso();
    m_ftSession.cqRepeatActive = false;
    m_ftSession.resumeCqAfterQso = false;
    m_ftSession.startQso(call, grid, candidate.decode.frequencyHz);
    m_ftPartnerDecode = candidate.decode;
    m_ftPartnerDecodeCall = call;
    if (m_ft8RxDecoder != nullptr) {
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setDxCall", Qt::QueuedConnection, Q_ARG(QString, call));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setQsoDeadlineActive", Qt::QueuedConnection, Q_ARG(bool, true));
    }
    updateCatRotatorQsoTarget(QStringLiteral("AutoQSO selected CQ from %1").arg(call));
    const int answerRow = ft8AnswerStartRow(call);   // Tx2, or Tx3 with Tx2 skipped
    m_ftSession.state = answerRow == FtStandardMessageSet::Tx3Report ? Ft8SequencerState::SendingReport
                                                                      : Ft8SequencerState::SendingLocator;
    m_ftSession.haveLastSnr = true;
    m_ftSession.lastSnrDb = candidate.decode.snrDb;
    m_ftSession.lastSnrMessage = candidate.decode.message.trimmed().toUpper();
    if (answerRow == FtStandardMessageSet::Tx3Report) m_ftSession.reportSent = formatFt8SignalReport(candidate.decode.snrDb, false);

    refreshFt8StandardMessages();
    const QString answer = selectFt8TxRow(answerRow);
    if (answer.trimmed().isEmpty()) {
        appendLog("FT FULL AUTO QSO: CQ selected but no Tx2 answer could be generated; check My Call/My Locator.");
        m_ftSession.clearQso();
        if (m_ft8RxDecoder != nullptr) {
            QMetaObject::invokeMethod(m_ft8RxDecoder, "setQsoDeadlineActive", Qt::QueuedConnection, Q_ARG(bool, false));
        }
        updateFt8SequencerUi();
        return false;
    }

    if (!m_rxRunning && !m_txRunning && m_audioEngine != nullptr && !m_audioEngine->isRunning()) {
        startFt8RxShell();
    }

    appendLog(QString("FT CQ: answering selected CQ from %1 %2 at %3 Hz with %4 [%5].")
                  .arg(call, grid.isEmpty() ? QStringLiteral("--") : grid)
                  .arg(candidate.decode.frequencyHz)
                  .arg(answer, candidate.priorityText));
    if (fromCqWorkList) appendLog(QStringLiteral("FT CQ list: fresh CQ confirmed, calling %1 via the normal sequencer.").arg(call));
    traceFtAutomation("qso.start",fromCqWorkList ? "manual_queue" : "selected_cq",{{"candidate_call",call},{"rx_message",candidate.decode.message},{"rx_slot_utc_ms",candidate.decode.slotStartUtcMs},{"answer",answer}});
    m_ftTxOriginHint = fromCqWorkList
        ? uiText("ft_origin_cq_list_start", "CQ list (started by the operator): call to %1").arg(call)
        : uiText("ft_origin_answer", "Auto (stage %1, answering): reply to the CQ of %2 [%3]")
              .arg(m_autoPlanner.stage()).arg(call, candidate.priorityText);
    scheduleFt8SequencerMessage(answer, fromCqWorkList ? QStringLiteral("CQ-LIST") : QStringLiteral("AUTO"));
    return true;
}

void MainWindow::handleFt8CqRepeatCountChanged(int count)
{
    if(m_ftSession.cqRepeatActive && !m_ftSession.qsoActive && m_ftSession.cqRepeatTotal>0){
        const int done=qMax(0,m_ftSession.cqRepeatTotal-m_ftSession.cqRepeatRemaining);
        m_ftSession.cqRepeatTotal=qBound(1,count,99);
        m_ftSession.cqRepeatRemaining=qMax(0,m_ftSession.cqRepeatTotal-done);
        if(!m_ftSession.cqRepeatRemaining){
            const bool busy=m_txRunning||m_ftTxWorkerRunning||(m_txAudioEngine&&m_txAudioEngine->isRunning());
            if(!busy)stopFt8Sequencer(QStringLiteral("CQ series count reached after count update"));
            else m_ftSession.cqRepeatActive=false;
            if(m_hasDeferredFt8TxPlan && m_deferredFt8TxPlan.tag==QStringLiteral("CQ")){
                m_hasDeferredFt8TxPlan=false;m_deferredFt8TxPlan=FtTxPlan();
                m_ftSession.deferredState=Ft8SequencerState::Idle;
            }
            const QSignalBlocker block(m_chkFt8CqRepeat);m_chkFt8CqRepeat->setChecked(false);
        }
    }
    applyFt8Settings();
}

void MainWindow::startFt8CqRepeat()
{
    m_ft8OperatorStopLatched = false;
    if (m_chkFt8CqRepeat == nullptr || !m_chkFt8CqRepeat->isChecked()) {
        appendLog("FT CQ retry ignored: CQ retry is disabled.");
        return;
    }
    applyFt8Settings();
    if (m_editFt8DxCall != nullptr) {
        m_editFt8DxCall->clear();
    }
    if (m_editFt8DxGrid != nullptr) {
        m_editFt8DxGrid->clear();
    }
    applyFt8Settings();
    refreshFt8StandardMessages();

    const QString cq = selectFt8TxRow(0);
    if (!isFt8CqMessage(cq)) {
        QMessageBox::information(this,
                                 M3I18n::text(QStringLiteral("FT8 CQ repeat")),
                                 uiText("ft8_cq_message_missing", "Generate/select a CQ message before starting CQ repeat."));
        return;
    }

    const int repeatCount = (m_spinFt8CqTimeoutMin != nullptr) ? m_spinFt8CqTimeoutMin->value() : m_settings.ft8CqRepeatCount;
    m_ftSession.resetForCqRepeatCount(stationCallsign(), stationLocator(), qBound(1, repeatCount, 99));
    // CQ repeat is only an unanswered-CQ helper.  Once a QSO starts or
    // completes, MM must not silently go back to calling CQ unless the
    // operator explicitly starts CQ repeat again.
    m_ftSession.resumeCqAfterQso = false;

    if (!m_rxRunning && !m_txRunning && m_audioEngine != nullptr && !m_audioEngine->isRunning()) {
        startFt8RxShell();
    }

    appendLog(uiText("ft_cq_retry_started_log", "%1 CQ retry started: %2 CQ transmission(s).")
                  .arg(Ft8Mode::profileForMode(ui->cmbMode->currentText()).shortLabel)
                  .arg(qBound(1, repeatCount, 99)));
    scheduleFt8SequencerMessage(cq, QStringLiteral("CQ"));
}

bool MainWindow::startFt8CqRepeatIfIdle(const QString &reason)
{
    if (ui == nullptr || ui->cmbMode == nullptr || !Ft8Mode::isFamilyMode(ui->cmbMode->currentText())) return false;
    if (m_chkFt8CqRepeat == nullptr || !m_chkFt8CqRepeat->isChecked() || m_ft8OperatorStopLatched) return false;
    if (m_ftSession.cqRepeatActive || m_ftSession.qsoActive || m_txRunning || m_ftTxWorkerRunning || m_ft8PendingTxArmed)
        return false;
    if (enforceAutoIdle()) return false;
    // Stations that called us directly are served before a new CQ series starts.
    if (servableCallerWaiting())
        return false;
    traceFtAutomation("cq.start", reason);
    m_ftTxOriginHint = reason == QStringLiteral("Auto stage")
        ? uiText("ft_origin_cq_auto", "Auto (stage %1): CQ series started (%2 CQs)").arg(m_autoPlanner.stage())
              .arg(m_spinFt8CqTimeoutMin != nullptr ? m_spinFt8CqTimeoutMin->value() : 0)
        : uiText("ft_origin_cq_started", "CQ series started (%1)").arg(reason);
    startFt8CqRepeat();
    m_ftTxOriginHint.clear();
    if (reason == QStringLiteral("CQ retry enabled")) m_ftSession.operatorStarted = m_ftSession.cqRepeatActive;   // the operator's box
    return true;
}

void MainWindow::handleFt8AutoCqToggled(bool enabled)
{
    if(enabled)m_ft8OperatorStopLatched=false;
    if (m_chkFt8CqRepeat == nullptr) {
        return;
    }

    applyFt8Settings();

    if (!enabled) {
        if (m_ftSession.cqRepeatActive && !m_ftSession.qsoActive) {
            stopFt8Sequencer(QStringLiteral("Auto CQ disabled"));
        }
        appendLog("FT CQ retry disabled.");
        updateFt8SequencerUi();
        return;
    }

    if (m_chkFt8FullAutoQso != nullptr && m_chkFt8FullAutoQso->isChecked()) {
        const QSignalBlocker blockAutoQso(m_chkFt8FullAutoQso);
        m_chkFt8FullAutoQso->setChecked(false);
    }

    appendLog(uiText("ft_cq_series_active_log", "CQ series active: m³ calls the selected CQ up to %1 times, then stays in RX.").arg(m_spinFt8CqTimeoutMin != nullptr ? m_spinFt8CqTimeoutMin->value() : m_settings.ft8CqRepeatCount));
    const bool liveCq=(m_txRunning||m_ftTxWorkerRunning) && isFt8CqMessage(m_ftSession.lastTxPlan.message);
    const bool pendingCq=m_ft8PendingTxArmed && isFt8CqMessage(m_pendingFt8TxPlan.message);
    if(!m_ftSession.qsoActive && (liveCq||pendingCq)) {
        // A CQ the stage turns into a series keeps who started it; without a running stage it is the operator's.
        const bool byOperator = m_ftSession.operatorStarted || !autoStageActive();
        m_ftSession.resetForCqRepeatCount(stationCallsign(),stationLocator(),m_spinFt8CqTimeoutMin->value());
        if(liveCq){m_ftSession.lastTxPlan.tag=QStringLiteral("CQ");m_ftSession.cqLastCompletedSlotUtcMs=0;}
        if(pendingCq)m_pendingFt8TxPlan.tag=QStringLiteral("CQ");
        m_ftSession.operatorStarted = byOperator;
        setFt8ActiveTxRow(0);
        updateFt8SequencerUi();
        return;
    }


    if (m_ftSession.qsoActive) {
        appendLog(QStringLiteral("FT CQ retry starts after the QSO with %1 (Clear DX ends it now).")
                      .arg(m_ftSession.dxCall.trimmed().toUpper()));
    } else {
        const QString startReason = autoStageActive() ? QStringLiteral("Auto stage") : QStringLiteral("CQ retry enabled");
        QTimer::singleShot(0, this, [this, startReason]() { startFt8CqRepeatIfIdle(startReason); });
    }

    updateFt8SequencerUi();
}

void MainWindow::updateFt8AutoModeVisibility()
{
    const bool visible = m_settings.autoTxAllowed;

    // JS8: the automation options are usable with Auto TX allowed; what is sent follows the stage top right.
    if (m_grpJs8Auto != nullptr) {
        for (QWidget *child : m_grpJs8Auto->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly))
            if (child != m_lblJs8AutoModeOff) child->setEnabled(visible);
    }
    if (m_lblJs8AutoModeOff != nullptr) m_lblJs8AutoModeOff->setVisible(!visible);
    if (m_grpJs8Auto != nullptr && M3Profile::isEmcomm()) m_grpJs8Auto->setVisible(false);
    if (!m_ft8AutoModeEnabled) m_js8TxQueue.clear();

    if (m_chkFt8CqRepeat != nullptr) {
        m_chkFt8CqRepeat->setVisible(false);   // model only; the stage selector drives it
    }
    if (m_cmbAutoStage != nullptr) m_cmbAutoStage->setEnabled(!m_offlineAnalysisActive);
    // The CQ series length and the no-response limit live in the Automodes dialog (visible once it exists).
    const bool movedVisible = m_automodesDialog != nullptr;
    if (m_lblFt8CqTimeout != nullptr) {
        m_lblFt8CqTimeout->setVisible(movedVisible);
    }
    if (m_spinFt8CqTimeoutMin != nullptr) {
        m_spinFt8CqTimeoutMin->setVisible(movedVisible);
        m_spinFt8CqTimeoutMin->setEnabled(!m_offlineAnalysisActive);
    }
    if (m_lblFt8NoResponseLimit != nullptr) {
        m_lblFt8NoResponseLimit->setVisible(movedVisible);
    }
    if (m_spinFt8NoResponseLimit != nullptr) {
        m_spinFt8NoResponseLimit->setVisible(movedVisible);
        m_spinFt8NoResponseLimit->setEnabled(!m_offlineAnalysisActive);
    }
    if (m_chkFt8FullAutoQso != nullptr) {
        m_chkFt8FullAutoQso->setVisible(false);   // model only; the button is shown
        m_chkFt8FullAutoQso->setEnabled(visible && !m_offlineAnalysisActive);
        if (m_btnFt8AutoQso != nullptr) {
            m_btnFt8AutoQso->setVisible(false);
            m_btnFt8AutoQso->setEnabled(visible && !m_offlineAnalysisActive);
        }
        if (!visible && m_chkFt8FullAutoQso->isChecked()) {
            const QSignalBlocker block(m_chkFt8FullAutoQso);
            m_chkFt8FullAutoQso->setChecked(false);
        }
    }

    updateFt8SequencerUi();
    updateWsprTxAvailability();
}

void MainWindow::updateFt8SessionQueueUi()
{
    refreshFt8CallerQueueUi();
    if (m_lblFt8SessionQueue == nullptr) {
        return;
    }
    m_lblFt8SessionQueue->setText(
        uiText("ft8_session_stats", "Session QSOs: %1 · Queued callers: %2")
            .arg(m_ftSessionQsoCount)
            .arg(m_workQueue.count(M3::QueueSource::Caller)));
}

void MainWindow::showFt8CallerQueue()
{
    showFtCqWorkList();   // callers, Auto CQs and the operator's picks share one queue
}

void MainWindow::refreshFt8CallerQueueUi()
{
    refreshFtCqWorkListUi();
}

void MainWindow::clearFt8CallerQueue(const QString &reason)
{
    const int removed = m_workQueue.count(M3::QueueSource::Caller);
    m_workQueue.removeSource(M3::QueueSource::Caller);
    updateFt8SessionQueueUi();
    if (removed > 0 && !reason.trimmed().isEmpty()) {
        appendLog(QString("FT caller queue: cleared %1 waiting caller(s): %2")
                      .arg(removed)
                      .arg(reason.trimmed()));
    }
}

void MainWindow::removeFt8QueuedCaller(const QString &call)
{
    const QString wanted = call.trimmed().toUpper();
    if (wanted.isEmpty()) {
        return;
    }
    bool changed = false;
    for (int i = m_workQueue.entries.size() - 1; i >= 0; --i) {
        if (m_workQueue.entries.at(i).source == M3::QueueSource::Caller &&
            FtDecodedText::callMatches(m_workQueue.entries.at(i).call, wanted)) {
            m_workQueue.entries.removeAt(i);
            changed = true;
        }
    }
    if (changed) {
        updateFt8SessionQueueUi();
    }
}

void MainWindow::considerFt8CallerForQueue(const Ft8RxDecoder::Decode &decode, bool blacklistedDecode)
{
    if (blacklistedDecode || m_chkFt8CallerQueue == nullptr || !m_chkFt8CallerQueue->isChecked()) {
        return;
    }

    const QString myCall = stationCallsign();
    if (myCall.isEmpty()) {
        return;
    }
    const ParsedFt8Message parsed = parseFt8MessageText(decode.message, myCall);
    if (decode.apDecode) return;   // an AP decode never puts a caller into the queue
    if (!isFt8DirectReplyToMyCall(parsed, myCall) || parsed.senderCall.isEmpty()) {
        return;
    }

    const QString call = parsed.senderCall.trimmed().toUpper();
    if (call.isEmpty() || FtDecodedText::callMatches(call, myCall)) {
        return;
    }
    if (m_reverseDoubleTx.valid && FtDecodedText::callMatches(call, m_reverseDoubleTx.callA)) {
        return;   // his R-report is answered by the planned double message, not later from the queue
    }
    if (!ftCqTargetSkipReason(call).isEmpty()) {
        return;
    }

    if (m_doubleTx.valid && M3::sameFtTransmission(decode, m_doubleTx.partner.decode)) return;   // another copy of the call the double message answers

    // The active correspondent is already owned by the linear sequencer and is
    // never duplicated in the passive waiting queue.
    if (m_ftSession.qsoActive && !m_ftSession.dxCall.trimmed().isEmpty() &&
        FtDecodedText::callMatches(call, m_ftSession.dxCall)) {
        removeFt8QueuedCaller(call);
        return;
    }

    // Terminal acknowledgements from a QSO that is already over are not new
    // callers. They must never resurrect a completed contact through the queue.
    if (parsed.final73 || parsed.rr73 || parsed.rrr || parsed.contestAck) {
        removeFt8QueuedCaller(call);
        return;
    }

    const QDateTime now = QDateTime::currentDateTimeUtc();
    if (!m_lastCompletedFt8Call.isEmpty() &&
        FtDecodedText::callMatches(call, m_lastCompletedFt8Call) &&
        m_lastCompletedFt8Utc.isValid() &&
        qAbs(m_lastCompletedFt8Utc.secsTo(now)) <= 120) {
        return;
    }

    // Cleared by the operator, or no reply too often: neither queued nor released from its pause.
    if (!ftAutoStartRefusal(call, decode.slotStartUtcMs, true).isEmpty()) return;

    const int known = m_workQueue.indexOf(call);
    if (known >= 0 && m_workQueue.entries.at(known).source == M3::QueueSource::Caller) {
        // Already waiting as a caller: refresh what we know of him.
        auto &queued = m_workQueue.entries[known];
        M3::FtQueueEntry heard = queued;
        heard.decode = decode;
        if (M3::FtWorkQueue::endsNoReplyPause(queued, heard) &&
            m_workQueue.allowNoReplyLift(call, decode.slotStartUtcMs, now)) {
            queued.noReplyUntilUtc = QDateTime();
            queued.firstSeenUtc = now;
            traceFtAutomation("candidate.enqueue","called_after_no_reply",{{"candidate_call",call},{"rx_message",decode.message},{"rx_slot_utc_ms",decode.slotStartUtcMs}},true);
        }
        if (!M3::strongerFtCopy(queued.decode, decode)) queued.decode = decode;
        if (!parsed.grid.trimmed().isEmpty() && !FtDecodedText::isAckLikeGridTrap(parsed.grid)) {
            queued.grid = parsed.grid.left(4).toUpper();
        }
        queued.lastSeenUtc = now;
        queued.calledDuringActivity = queued.calledDuringActivity || ftOwnActivityRecent();
        updateFt8SessionQueueUi();
        return;
    }

    constexpr int kMaxQueuedCallers = 12;
    if (m_workQueue.count(M3::QueueSource::Caller) >= kMaxQueuedCallers) {
        appendLog(QString("FT caller queue: full (%1); ignoring additional caller %2.")
                      .arg(kMaxQueuedCallers)
                      .arg(call));
        return;
    }

    M3::FtQueueEntry queued;
    queued.source = M3::QueueSource::Caller;
    queued.valid = true;
    queued.cq = false;
    queued.decode = decode;
    queued.call = call;
    queued.mode = ui->cmbMode->currentText().trimmed().toUpper();
    queued.band = m_cmbFt8Band ? m_cmbFt8Band->currentText().trimmed().toLower() : m_settings.ft8Band;
    queued.queuedUtc = now;
    queued.priorityText = uiText("ft_queue_caller_text", "called me");
    if (!parsed.grid.trimmed().isEmpty() && !FtDecodedText::isAckLikeGridTrap(parsed.grid)) {
        queued.grid = parsed.grid.left(4).toUpper();
    }
    queued.calledDuringActivity = ftOwnActivityRecent();
    if (known >= 0) queued.firstSeenUtc = m_workQueue.entries.at(known).firstSeenUtc;   // a CQ station that now calls me keeps his place
    if (!m_workQueue.upsert(queued, now)) {
        appendLog(QString("FT caller queue: full; ignoring additional caller %1.").arg(call));
        return;
    }
    traceFtAutomation("candidate.enqueue","direct_caller_fifo",{{"candidate_call",call},{"rx_message",decode.message},{"rx_slot_utc_ms",decode.slotStartUtcMs}},true);
    updateFt8SessionQueueUi();
    int position = 0;
    for (const auto &e : std::as_const(m_workQueue.entries))
        if (e.source == M3::QueueSource::Caller && e.firstSeenUtc <= m_workQueue.entries.at(m_workQueue.indexOf(call)).firstSeenUtc) ++position;
    appendLog(QString("FT caller queue: %1 queued in FIFO position %2 (%3 dB, %4 Hz).")
                  .arg(call)
                  .arg(position)
                  .arg(decode.snrDb)
                  .arg(decode.frequencyHz));
}

// The operator has a CQ running or waits for an answer to a call of theirs.
bool MainWindow::ftOperatorEngaged() const
{
    if (m_ftSession.qsoActive || m_ftSession.cqRepeatActive) return true;
    if (m_ftSession.state != Ft8SequencerState::CallingCq &&
        m_ftSession.state != Ft8SequencerState::WaitingDxReply) return false;
    // A single manual CQ or call leaves the state standing: it only counts
    // while a reply can still be expected (three slots after our last
    // transmission), not for hours (audit 2026-11-17).
    const qint64 last = m_ftSession.lastTxPlan.slotBoundaryUtcMs;
    return last > 0 && QDateTime::currentMSecsSinceEpoch() - last <= 45000;
}

// "Answer calls without own CQ" is about calls out of the blue. A station that calls while a QSO or CQ of mine runs
// answers my activity.
bool MainWindow::ftOwnActivityRecent() const
{
    if (m_ftSession.qsoActive || m_ftSession.cqRepeatActive) return true;
    return m_ftLastOwnTxMs > 0 && QDateTime::currentMSecsSinceEpoch() - m_ftLastOwnTxMs <= 60000;
}

QString MainWindow::ftQueuedCallerRefusal(const Ft8RxDecoder::Decode &decode, const QString &call, bool calledDuringActivity) const
{
    if (decode.apDecode) return QStringLiteral("a-priori (AP) decode");
    if (waitOnlyBlocks(call)) return QStringLiteral("only wanted stations are answered");
    if (ftOperatorBlocked(call)) return QStringLiteral("cleared by you (Clear DX), 15 minutes");
    if (!ftCallerPlausible(call)) return QStringLiteral("implausible callsign");
    const QString filter = ftAutoQsoFilterReason(call);
    if (!filter.isEmpty()) return filter;
    if (!calledDuringActivity && !m_settings.ftAnswerUnsolicited) return QStringLiteral("\"Answer calls without own CQ\" is off");
    return QString();
}

// He stays in the queue, grey, at the end, until the 15-minute pause is over.
void MainWindow::markQueueNoReply(const QString &dx, bool countAttempt)
{
    const QDateTime nowUtc = QDateTime::currentDateTimeUtc();
    M3::FtQueueEntry gone;
    if (m_haveActiveQueueEntry && FtDecodedText::callMatches(m_activeQueueEntry.call, dx)) {
        gone = m_activeQueueEntry;
    } else {
        gone.call = dx.trimmed().toUpper();
        gone.valid = true;
        gone.cq = true;
        gone.source = M3::QueueSource::AutoCq;
        gone.queuedUtc = nowUtc;
        gone.mode = currentAdifMode().trimmed().toUpper();
        gone.band = m_cmbFt8Band ? m_cmbFt8Band->currentText().trimmed().toLower() : m_settings.ft8Band;
        gone.priorityText = uiText("ft_queue_noreply_text", "gave no reply");
    }
    m_workQueue.markNoReply(gone, nowUtc.addSecs(15 * 60), nowUtc);
    if (countAttempt) {
        // An automatic attempt without reply. After the second one the station is left to the operator's choice.
        const int attempts = m_workQueue.noteFailedAttempt(gone.call, gone.band, gone.mode, nowUtc);
        traceFtAutomation("queue.attempt_failed", gone.call, {{"attempts", attempts}, {"max", M3::FtWorkQueue::MaxAutoAttempts}}, true);
        if (attempts >= M3::FtWorkQueue::MaxAutoAttempts) {
            if (const int idx = m_workQueue.indexOf(gone.call); idx >= 0) m_workQueue.entries[idx].autoBlocked = true;
            persistFtQueueKeeps();
        }
        if (attempts >= M3::FtWorkQueue::MaxAutoAttempts)
            appendLog(uiText("ft_queue_manual_only_log", "FT queue: %1 gave no reply %2 times; no further automatic attempt, only your manual choice.")
                          .arg(gone.call).arg(attempts));
    }
    refreshFtCqWorkListUi();
}

bool MainWindow::activateNextFt8QueuedCaller()
{
    return processWorkQueue();
}

// A caller of the queue is activated through the same single sequencer used by a normal live decode.
bool MainWindow::activateQueuedCaller(const M3::FtQueueEntry &queued)
{
    // A queued caller is activated through the same single sequencer used by a
    // normal live decode. Select only the opposite UTC period here; no second
    // QSO state machine and no parallel TX path are introduced.
    selectFt8OppositePeriodFromDecode(queued.decode);
    m_ftPartnerDecode = Ft8RxDecoder::Decode();

    // Drop the completed correspondent's retained UI/session context before the
    // next FIFO item is fed to the normal sequencer. Known grids are maintained
    // by the decoder/session cache independently.
    if (!m_ftSession.qsoActive) {
        m_ftSession.clearQso();
    }
    m_ft8AutoNoResponseCooldown.remove(queued.call);
    appendLog(QString("FT caller queue: activating %1 (FIFO; %2 caller(s) remain).")
                  .arg(queued.call)
                  .arg(m_workQueue.count(M3::QueueSource::Caller)));
    traceFtAutomation("candidate.select","direct_caller_fifo",{{"candidate_call",queued.call},{"rx_message",queued.decode.message}});
    m_ftTxOriginHint = uiText("ft_origin_queue", "caller queue: %1 called us and was waiting").arg(queued.call);
    processFt8SequencerDecode(queued.decode);
    m_ftTxOriginHint.clear();
    if (ftQsoWithoutTx() && !m_ft8OperatorStopLatched) {
        // The queued caller's last message (e.g. a late R-report) gave the sequencer nothing to send:
        // a QSO without a pending transmission would block CQ resume and Auto mode for good.
        appendLog(QString("FT caller queue: nothing to send to %1; the empty QSO is dropped.").arg(queued.call));
        traceFtAutomation("queue.empty_qso_dropped","no_tx_plan",{{"candidate_call",queued.call}});
        m_ftSession.clearQso();
        updateFt8SequencerUi();
        return false;
    }
    return m_ftSession.qsoActive || m_ft8PendingTxArmed || m_hasDeferredFt8TxPlan;
}

// P-2026-12-01-10: my answer to a CQ waits for the first reply, and the station I called starts or continues a QSO
// with another call. Only a current, clearly directed decode from that station counts: not an older slot, not an
// a-priori decode, not a message in which it is only the receiver, not its RR73/73 to somebody else (it may answer me
// next). Audio offsets play no part (split keeps RX and TX apart anyway).
bool MainWindow::ftTargetWorksOther(const FtQsoSequencer::ParsedMessage &parsed, const Ft8RxDecoder::Decode &decode) const
{
    if (!m_ftSession.qsoActive || m_ftSession.operatorStarted || !m_haveActiveQueueEntry || decode.apDecode) return false;
    const QString dx = m_ftSession.dxCall.trimmed().toUpper();
    if (dx.isEmpty() || !FtDecodedText::callMatches(m_activeQueueEntry.call, dx) || !m_activeQueueEntry.cq) return false;
    const auto state = m_ftSession.state;
    if (!m_ftSession.reportReceived.trimmed().isEmpty() ||
        (state != Ft8SequencerState::SendingLocator && state != Ft8SequencerState::SendingReport &&
         state != Ft8SequencerState::WaitingReport && state != Ft8SequencerState::WaitingRReport))
        return false;
    if (!parsed.directed || !FtDecodedText::callMatches(parsed.senderCall, dx) || parsed.receiverCall.isEmpty() ||
        !FtDecodedText::isCallsign(parsed.receiverCall) || FtDecodedText::callMatches(parsed.receiverCall, stationCallsign()) ||
        parsed.final73 || parsed.rr73 || parsed.rrr) return false;
    // Newer than the CQ (or QSO end) the call answers - also a decode of the slot right before the selection that
    // arrives late, and the reports after an older CQ the operator picked with "Next" (P-17) - and still current.
    const qint64 slotMs = decode.slotPeriodMs > 0 ? decode.slotPeriodMs : 15000;
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    return decode.slotStartUtcMs > m_activeQueueEntry.decode.slotStartUtcMs && decode.slotStartUtcMs <= nowMs &&
           nowMs - decode.slotStartUtcMs <= 2 * slotMs + 1000;
}

void MainWindow::requeueFtTargetWorkingOther(const FtQsoSequencer::ParsedMessage &parsed, const Ft8RxDecoder::Decode &decode)
{
    if (!m_haveActiveQueueEntry) return;
    M3::FtQueueEntry entry = m_activeQueueEntry;
    m_haveActiveQueueEntry = false;
    entry.cq = false;            // waits for a fresh CQ (or his RR73/73 to the other station)
    entry.busyOther = true;
    entry.noReplyUntilUtc = QDateTime();
    const QDateTime now = QDateTime::currentDateTimeUtc();
    m_workQueue.upsert(entry, now);
    m_ft8AutoCqBusySlots.insert(entry.call, decode.slotStartUtcMs);   // his CQs heard before this message do not count
    traceFtAutomation("queue.target_busy", entry.call, {{"other_call", parsed.receiverCall}, {"rx_message", decode.message},
                                                        {"rx_slot_utc_ms", decode.slotStartUtcMs}}, true);
    updateFt8SessionQueueUi();
    refreshFtCqWorkListUi();
}
