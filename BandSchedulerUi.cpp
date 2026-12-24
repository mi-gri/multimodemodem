// QSY plan (band scheduler) of MainWindow: tab, entries, scheduled QSY.
// Split off mainwindow.cpp unchanged (refactoring of mainwindow.cpp, see tools/mainwindow_split.py).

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
#include "widgets/LedVuMeterWidget.h"
#include "widgets/Ft8SlotClockWidget.h"
#include "MainWindowDetail.h"   // after all includes: its helpers use them

using namespace m3mw;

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

    // B 17.12.: switching the plan on is the operator's permission for its marked WSPR beacons - only with Auto TX
    // allowed before. pressed comes before toggled (mouse and keyboard); a programmatic sync never arms.
    connect(m_chkBandSchedulerEnabled, &QCheckBox::pressed, this, [this]() { m_schedulerBoxUserAction = true; });
    connect(m_chkBandSchedulerEnabled, &QCheckBox::toggled, this, [this](bool checked) {
        m_schedulerArmedByOperator = checked && m_schedulerBoxUserAction && m_settings.autoTxAllowed;
        m_schedulerBoxUserAction = false;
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

QString MainWindow::schedulerModeGroup(const QString &modeName) const
{
    // B 22.12. (P-51): no QSY plan with --emcomm - no group hides its panel and keeps every entry from running.
    if (M3Profile::isEmcomm()) return QString();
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
    if (enabled && M3Profile::isEmcomm()) enabled = false;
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
    if (!enabled) m_schedulerArmedByOperator = false;
    m_schedulerWsprTxDeclined = false;
    if (m_schedulerArmedByOperator) m_schedulerWsprTxHeldBySwr = false;
    // B 17.12.: starting the plan puts the TX stage to Manual TX; a stage chosen during the plan holds until the next
    // plan entry.
    if (enabled && currentTxStage() > 0) {
        m_txStageReason = uiText("tx_stage_reason_plan", "QSY plan");
        setAutoModeEnabledFromUi(false);
    }
    syncTxStageUi();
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
    // R-U-P016: an armed JS8/Q65/MSK144 slot counts as TX (the WSPR beacon plans its periods itself).
    if (m_nativeWeakSignalTxPending && !WsprMode::isMode(m_nativeWeakSignalTxMode)) return false;
    if (m_ftSession.qsoActive) {
        return false;
    }
    if (js8QsoRunning(QDateTime::currentMSecsSinceEpoch())) return false;   // B 17.12.: JS8 QSO between its messages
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
    // B 17.12.: a stage the operator chose during the plan holds until the next entry; then Manual TX again - except a
    // WSPR beacon the operator runs (WSPR Auto 1) that goes on into the next WSPR entry.
    const QString nowMode = ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString();
    const bool keepWsprBeacon = WsprMode::isMode(nowMode) && WsprMode::isMode(targetMode) && currentTxStage() == 1 &&
                                m_chkWsprTx != nullptr && m_chkWsprTx->isChecked() && m_schedulerWsprTxBand.isEmpty();
    m_schedulerKeepWsprBeaconUntilMs = keepWsprBeacon ? QDateTime::currentMSecsSinceEpoch() + 20000 : 0;
    if (currentTxStage() > 0 && !keepWsprBeacon) {
        m_txStageReason = uiText("tx_stage_reason_plan_entry", "next QSY plan entry");
        setAutoModeEnabledFromUi(false);
        syncTxStageUi();
    }
    // The beacon permission belongs to one entry: it ends with the next one.
    schedulerWsprTxEnd(QStringLiteral("QSY plan: next entry"));
    m_schedulerWsprTxDeclined = false;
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
    if (M3Profile::isEmcomm()) return;
    showAppSettingsDialogPage(AppSettingsDialog::InitialPage::Scheduler);
}
