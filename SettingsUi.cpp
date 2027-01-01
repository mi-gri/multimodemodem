// Settings dialog of MainWindow: opening, applying (also deferred while transmitting) and merging the accepted settings.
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
#include "logbook/LogbookMessages.h"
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
#include <QStatusBar>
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

void MainWindow::showAppSettingsDialog()
{
    showAppSettingsDialogPage(AppSettingsDialog::InitialPage::AudioPtt);
}

// Applying settings reconfigures CAT/PTT, audio devices, TX level and band permissions. That must not happen under a
// running transmission (a changed PTT line would never be released): OK during TX applies after it.
bool MainWindow::settingsApplyMustWait() const
{
    // The rig reports PTT on: a transmission of m³ - unless it is the PTT test of Settings itself, which only its
    // own PTT OFF or the restore ends (both must not wait for it).
    return runtimeTxActive() || (m_lastRigPttOn && !(m_settingsRigTestActive && m_settingsTestPttOn));
}

bool MainWindow::runtimeTxActive() const
{
    // As for a scheduled QSY, plus everything that keys or is about to key (armed FT slot, weak-signal TX pending,
    // Tune, VOX audio, serial PTT line, CAT command or split in flight).
    return m_txRunning || m_txPreparationPending || m_ftTxWorkerRunning ||
           m_cwSerialActive || m_cwSerialFinishing || m_cwKeyReleaseFailed ||
           m_ft8PendingTxArmed || m_pendingFt8PttKeyed || m_nativeWeakSignalTxPending || m_tuneTxRunning ||
           m_ftSplitPreparedForTx || m_ftSplitRestoreFailed || m_pttSerial.isOpen() ||
           (m_catCommand != nullptr && m_catCommand->busy()) ||
           (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning());
}

// Only what the operator changed in the dialog (accepted against the state it opened with), over the settings as they
// are now: values changed meanwhile (main window, QSY plan, rotor calibration) are kept.
AppSettings MainWindow::mergeChangedSettings(const AppSettings &opened, const AppSettings &accepted) const
{
    QTemporaryDir dir;   // owner-only: the files hold the QRZ password and the Wavelog key
    if (!dir.isValid()) return accepted;
    const QString openedFile = dir.filePath(QStringLiteral("opened.ini"));
    const QString acceptedFile = dir.filePath(QStringLiteral("accepted.ini"));
    const QString currentFile = dir.filePath(QStringLiteral("current.ini"));
    if (!opened.save(openedFile) || !accepted.save(acceptedFile) || !m_settings.save(currentFile)) return accepted;
    {
        QSettings before(openedFile, QSettings::IniFormat), after(acceptedFile, QSettings::IniFormat);
        QSettings current(currentFile, QSettings::IniFormat);
        QStringList keys = before.allKeys() + after.allKeys();
        keys.removeDuplicates();
        for (const QString &key : std::as_const(keys)) {
            if (after.value(key) == before.value(key)) continue;
            if (after.contains(key)) current.setValue(key, after.value(key));
            else current.remove(key);
        }
        current.sync();
    }
    AppSettings merged = m_settings;   // fields save() does not write keep their current value
    merged.load(currentFile);
    // Auto mode is never written to the file (load() always turns it off): keep the running state, unless the
    // dialog itself changed it. Before, settings confirmed during a transmission switched a running Auto mode off.
    merged.ftAutoModeEnabled = accepted.ftAutoModeEnabled != opened.ftAutoModeEnabled ? accepted.ftAutoModeEnabled
                                                                                     : m_settings.ftAutoModeEnabled;
    return merged;
}

// PTT OFF on the controller as the test left it (old port/model), queued before any new configuration.
void MainWindow::releaseSettingsTestPtt()
{
    if (m_rigController == nullptr) return;
    QMetaObject::invokeMethod(m_rigController, [controller = m_rigController]() { controller->setPtt(false); },
                              Qt::QueuedConnection);
}

void MainWindow::restoreRigAfterSettingsTest()
{
    m_settingsRigTestActive = false;
    m_settingsTestPttOn = false;
    if (m_rigController == nullptr) return;
    const AppSettings saved = m_settings;
    QMetaObject::invokeMethod(m_rigController, [controller = m_rigController, saved]() {
        controller->setPtt(false);
        controller->configureFromSettings(saved);
    }, Qt::QueuedConnection);
    appendLog(QStringLiteral("Settings: CAT/PTT test state restore queued."));
}

void MainWindow::applyDeferredSettingsWhenIdle()
{
    if ((!m_deferredSettings && !m_deferredRigRestore) || m_shutdownInProgress || m_runtimeShutdownComplete) return;
    if (settingsApplyMustWait()) {
        QTimer::singleShot(500, this, &MainWindow::applyDeferredSettingsWhenIdle);
        return;
    }
    if (m_deferredSettings) {
        if (m_deferredRigRestore) releaseSettingsTestPtt();   // before the new rig configuration is queued
        const DeferredSettings deferred = *m_deferredSettings;
        m_deferredSettings.reset();
        appendLog(uiText("settings_applied_after_tx", "Settings from OK during the transmission are applied now."));
        // A plan the dialog did not change stays as it is now.
        const bool planEdited = BandSchedulerDialog::serializeEntries(deferred.schedulerEntries) != deferred.opened.schedulerQsyPlanJson;
        applyAcceptedSettings(mergeChangedSettings(deferred.opened, deferred.settings),
                              planEdited ? deferred.schedulerEntries : schedulerEntries(),
                              deferred.logbookPath, deferred.oldLogbookPath);
    }
    if (m_deferredRigRestore) {
        m_deferredRigRestore = false;
        restoreRigAfterSettingsTest();
    }
}

void MainWindow::showAppSettingsDialogPage(AppSettingsDialog::InitialPage page)
{
    if (m_cwKeyReleaseFailed) {
        QMessageBox::information(
            this,
            uiTextFromSource("text", "Settings"),
            uiTextFromSource("text", "Stop TX before changing settings.")
            );
        return;
    }
    if (m_deferredSettings) {
        QMessageBox::information(this, uiTextFromSource("text", "Settings"),
            uiText("settings_wait_deferred", "The settings from the last OK are applied when the transmission has ended. Open Settings again after that."));
        return;
    }

    QString currentPath = m_logbook.fileName().trimmed();
    if (currentPath.isEmpty()) {
        currentPath = AdifLogbook::defaultPath();
    }

    QElapsedTimer settingsOpenTimer;
    settingsOpenTimer.start();

    AppSettingsDialog dialog(
        m_settings,
        currentPath,
        AdifLogbook::defaultPath(),
        schedulerEntries(),
        [this](const QString &source) { return uiTextFromSource("text", source); },
        [this](const QString &key, const QString &fallback) { return uiText(key, fallback); },
        page,
        this);

    const qint64 settingsConstructMs = settingsOpenTimer.elapsed();

    // Also translate late-created editor widgets such as the visual MM/AutoQSO
    // flow editor.  Widgets remember their original source text via properties
    // so repeated language passes do not corrupt labels.
    applyUiLanguageToObjectTree(&dialog);
    connect(&dialog, &AppSettingsDialog::pageBuilt, this, [this](QWidget *page) { applyUiLanguageToObjectTree(page); });

    QPointer<AppSettingsDialog> dialogPtr(&dialog);
    bool settingsCatRuntimeTouched = false;
    bool settingsRotatorRuntimeTouched = false;
    connect(&dialog, &AppSettingsDialog::catTestRequested, this, [this, dialogPtr, &settingsCatRuntimeTouched](const HamlibController::Config &cfg) {
        if (settingsApplyMustWait()) {
            if (dialogPtr) dialogPtr->setExternalCatTestStatus(uiText("settings_test_during_tx", "Not during a transmission"), false);
            return;
        }
        settingsCatRuntimeTouched = true;
        m_settingsRigTestActive = true;
        appendLog(QStringLiteral("CAT TEST: queued on isolated worker."));
        if (m_rigController == nullptr) {
            if (dialogPtr) dialogPtr->setExternalCatTestStatus(M3I18n::text(QStringLiteral("TEST FAILED — no CAT controller")), false);
            return;
        }
        QMetaObject::invokeMethod(m_rigController, [controller = m_rigController, cfg, dialogPtr]() {
            controller->configure(cfg);
            const bool okOpen = controller->connectRig();
            if (okOpen) {
                controller->pollNow();
            }
            const double hz = controller->lastFrequencyHz();
            const QString message = (okOpen && hz > 0.0)
                ? M3I18n::text(QStringLiteral("TEST OK — frequency: %1 MHz")).arg(hz / 1000000.0, 0, 'f', 6)
                : M3I18n::text(QStringLiteral("TEST FAILED — %1")).arg(controller->lastStatus().isEmpty() ? M3I18n::text(QStringLiteral("no valid frequency returned")) : controller->lastStatus());
            QMetaObject::invokeMethod(qApp, [dialogPtr, message, ok = (okOpen && hz > 0.0)]() {
                if (dialogPtr) dialogPtr->setExternalCatTestStatus(message, ok);
            }, Qt::QueuedConnection);
        }, Qt::QueuedConnection);
    });
    connect(&dialog, &AppSettingsDialog::pttTestRequested, this, [this, dialogPtr, &settingsCatRuntimeTouched](const HamlibController::Config &cfg, bool enabled) {
        // ON never during a transmission; OFF not under one of m³ (it would reconfigure the controller), but always
        // after an own PTT ON test.
        if (enabled ? settingsApplyMustWait() : runtimeTxActive()) {
            if (dialogPtr) dialogPtr->setExternalCatTestStatus(uiText("settings_test_during_tx", "Not during a transmission"), false);
            return;
        }
        settingsCatRuntimeTouched = true;
        m_settingsRigTestActive = true;   // the controller runs the dialog's configuration: nothing else keys
        // Once a test keyed, the reported PTT is the test's own until the restore (its OFF may fail): never wait for it.
        m_settingsTestPttOn = m_settingsTestPttOn || enabled;
        appendLog(enabled ? QStringLiteral("PTT TEST: ON queued on isolated worker.")
                          : QStringLiteral("PTT TEST: OFF queued on isolated worker."));
        if (enabled && !ensureStationIdentityForTx(QStringLiteral("PTT TEST"))) {
            if (dialogPtr) dialogPtr->setExternalCatTestStatus(uiText("station_identity_required", "Station identity required"), false);
            return;
        }
        if (enabled && !confirmTxBand(QStringLiteral("PTT TEST"))) {
            if (dialogPtr) dialogPtr->setExternalCatTestStatus(txBandRefusalReason(), false);
            return;
        }
        if (m_rigController == nullptr) {
            if (dialogPtr) dialogPtr->setExternalCatTestStatus(M3I18n::text(QStringLiteral("PTT TEST FAILED — no CAT controller")), false);
            return;
        }
        if (enabled && m_txBlockedForShutdown) return;
        // The same locks as every other keying: no test on top of a transmission or over an unconfirmed release.
        if (enabled && (m_txPreparationPending || m_txRunning || m_ftTxWorkerRunning ||
                        (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning()) || m_directPttReleaseFailed ||
                        m_cwKeyReleaseFailed || m_ftSplitRestoreFailed || m_catCommand->faulted() || m_catCommand->busy())) {
            if (dialogPtr) dialogPtr->setExternalCatTestStatus(
                M3I18n::text(QStringLiteral("PTT TEST blocked — TX/PTT is active, CAT is busy or a PTT release is unconfirmed")), false);
            return;
        }
        // CAT switched on only in the dialog: no dial of that rig was ever read and checked against the bands.
        if (enabled && cfg.catEnabled && !m_settings.hamlibCatEnabled) {
            if (dialogPtr) dialogPtr->setExternalCatTestStatus(
                M3I18n::text(QStringLiteral("PTT TEST FAILED — CAT is not running yet (save the settings, then retry)")), false);
            return;
        }
        // The band check above used the dial of the running connection; key only if the (possibly new) configuration
        // reads back that same dial right now.
        const double authorizedDial = m_settings.hamlibCatEnabled ? txReferenceDialHz() : -1.0;
        QMetaObject::invokeMethod(m_rigController, [controller = m_rigController, cfg, enabled, dialogPtr, authorizedDial]() {
            controller->configure(cfg);
            if (enabled && authorizedDial >= 0.0 && !controller->confirmTxDialForKeying(authorizedDial)) {
                QMetaObject::invokeMethod(qApp, [dialogPtr]() {
                    if (dialogPtr) dialogPtr->setExternalCatTestStatus(
                        M3I18n::text(QStringLiteral("PTT TEST FAILED — the rig did not confirm the checked dial frequency (save the settings, then retry)")), false);
                }, Qt::QueuedConnection);
                return;
            }
            const bool ok = controller->setPtt(enabled);
            const QString message = ok
                ? (enabled ? M3I18n::text(QStringLiteral("PTT TEST OK — TX requested")) : M3I18n::text(QStringLiteral("PTT TEST OK — RX requested")))
                : M3I18n::text(QStringLiteral("PTT TEST FAILED — %1")).arg(controller->lastStatus().isEmpty() ? M3I18n::text(QStringLiteral("no detailed error returned")) : controller->lastStatus());
            QMetaObject::invokeMethod(qApp, [dialogPtr, message, ok]() {
                if (dialogPtr) dialogPtr->setExternalCatTestStatus(message, ok);
            }, Qt::QueuedConnection);
        }, Qt::QueuedConnection);
    });

    if (m_catRotatorController != nullptr) {
        const mm::CatRotatorController::Config initialRotCfg = m_catRotatorController->config();
        dialog.setRotatorConnectionStatus(initialRotCfg.profileIndex,
                                          m_catRotatorController->isConnected(),
                                          m_catRotatorController->isConnected()
                                              ? uiText("rotator_connected", "Connected")
                                              : uiText("rotator_disconnected", "Disconnected"));
        connect(m_catRotatorController, &mm::CatRotatorController::connectionChanged,
                &dialog, [this, dialogPtr](bool connected) {
            if (dialogPtr && m_catRotatorController != nullptr) {
                const mm::CatRotatorController::Config cfg = m_catRotatorController->config();
                dialogPtr->setRotatorConnectionStatus(cfg.profileIndex,
                                                       connected,
                                                       connected ? uiText("rotator_connected", "Connected")
                                                                 : uiText("rotator_disconnected", "Disconnected"));
            }
        });
        connect(m_catRotatorController, &mm::CatRotatorController::statusChanged,
                &dialog, [this, dialogPtr](const QString &message) {
            if (dialogPtr && m_catRotatorController != nullptr) {
                const mm::CatRotatorController::Config cfg = m_catRotatorController->config();
                dialogPtr->setRotatorConnectionStatus(cfg.profileIndex,
                                                       m_catRotatorController->isConnected(),
                                                       message.trimmed().isEmpty()
                                                           ? (m_catRotatorController->isConnected() ? uiText("rotator_connected", "Connected") : uiText("rotator_disconnected", "Disconnected"))
                                                           : message.trimmed());
            }
        });
        connect(m_catRotatorController, &mm::CatRotatorController::calibrationFinished,
                &dialog, [dialogPtr](const mm::CatRotatorController::Config &cfg, const QString &message) {
            if (dialogPtr) {
                dialogPtr->setRotatorCalibrationResult(cfg.profileIndex,
                                                       cfg.azimuthMsPerDeg,
                                                       cfg.elevationMsPerDeg,
                                                       cfg.calibrationStampUtc,
                                                       message);
            }
        });
    }

    connect(&dialog, &AppSettingsDialog::rotatorConnectionRequested,
            this, [this, dialogPtr, &settingsRotatorRuntimeTouched](int profileIndex, bool connectRequested) {
        settingsRotatorRuntimeTouched = true;
        if (!dialogPtr) return;
        if (m_catRotatorController == nullptr) {
            setupCatRotatorModule();
        }
        if (m_catRotatorController == nullptr) return;

        AppSettings requested = dialogPtr->settings();
        const int idx = qBound(0, profileIndex, 2);
        requested.rotatorEnabled = true;
        requested.rotatorActiveProfile = idx;
        const AppSettings::RotatorProfileSettings &rp = requested.rotatorProfiles[idx];

        mm::CatRotatorController::Config cfg;
        cfg.enabled = true;
        cfg.stationIdentityOk = stationIdentityReady(nullptr);
        cfg.autoConnect = requested.rotatorAutoConnect;
        cfg.showWindowOnStart = false;
        cfg.profileIndex = idx;
        cfg.label = rp.label.trimmed().isEmpty() ? QStringLiteral("Rotator %1").arg(idx + 1) : rp.label.trimmed();
        cfg.bandsCsv = rp.bandsCsv;
        cfg.hamlibModel = qMax(1, rp.hamlibModel);
        cfg.path = rp.path.trimmed();
        cfg.baudRate = qBound(300, rp.baudRate, 1000000);
        cfg.pollIntervalMs = qBound(250, rp.pollIntervalMs, 10000);
        cfg.useElevation = rp.useElevation;
        cfg.overlap = rp.overlap;
        cfg.azimuthGeometryPreset = rp.azimuthGeometryPreset;
        cfg.azimuthStopDeg = rp.azimuthStopDeg;
        cfg.autoReverseOnStall = rp.autoReverseOnStall;
        cfg.noMovementTimeoutMs = rp.noMovementTimeoutMs;
        cfg.noMovementThresholdDeg = rp.noMovementThresholdDeg;
        cfg.parkAzimuth = qBound(0.0, rp.parkAzimuth, 359.9);
        cfg.parkElevation = qBound(-10.0, rp.parkElevation, 180.0);
        cfg.trackSelectedQso = requested.rotatorTrackSelectedQso;
        cfg.trackOnlyWhenQsoActive = requested.rotatorTrackOnlyWhenQsoActive;
        cfg.targetToleranceDeg = qBound(0, rp.targetToleranceDeg, 45);
        cfg.azimuthMinDeg = rp.azimuthMinDeg;
        cfg.azimuthMaxDeg = rp.azimuthMaxDeg;
        cfg.elevationMinDeg = rp.elevationMinDeg;
        cfg.elevationMaxDeg = rp.elevationMaxDeg;
        cfg.azimuthMsPerDeg = rp.azimuthMsPerDeg;
        cfg.elevationMsPerDeg = rp.elevationMsPerDeg;
        cfg.startupDelayMs = rp.startupDelayMs;
        cfg.settleDelayMs = rp.settleDelayMs;
        cfg.txGuardMarginMs = rp.txGuardMarginMs;
        cfg.calibrationStampUtc = rp.calibrationStampUtc;
        if (requested.textMyCoordinatesEnabled &&
            std::isfinite(requested.textMyLatitudeDeg) &&
            std::isfinite(requested.textMyLongitudeDeg) &&
            requested.textMyLatitudeDeg >= -90.0 && requested.textMyLatitudeDeg <= 90.0 &&
            requested.textMyLongitudeDeg >= -180.0 && requested.textMyLongitudeDeg <= 180.0) {
            cfg.homeCoordinatesValid = true;
            cfg.homeLatitudeDeg = requested.textMyLatitudeDeg;
            cfg.homeLongitudeDeg = requested.textMyLongitudeDeg;
            cfg.homeAltitudeM = 0.0;
        }

        if (connectRequested) {
            if (cfg.hamlibModel <= 0 || cfg.path.trimmed().isEmpty()) {
                const QString message = uiText("rotator_connect_missing_endpoint", "Connection blocked: select rotator model and COM/rotctld endpoint first.");
                dialogPtr->setRotatorConnectionStatus(idx, false, message);
                appendLog(QStringLiteral("CatRotator: ") + message);
                return;
            }
            appendLog(QStringLiteral("CatRotator: connecting %1 from Settings.").arg(cfg.label));
            m_catRotatorController->configure(cfg);
            m_catRotatorController->setTrackingQsoTarget(cfg.trackSelectedQso);
            m_catRotatorController->connectRotator();
            dialogPtr->setRotatorConnectionStatus(idx,
                                                   m_catRotatorController->isConnected(),
                                                   m_catRotatorController->isConnected()
                                                       ? uiText("rotator_connected", "Connected")
                                                       : m_catRotatorController->statusText());
        } else {
            appendLog(QStringLiteral("CatRotator: disconnecting %1 from Settings.").arg(cfg.label));
            if (m_catRotatorController->isConnected()) {
                m_catRotatorController->disconnectRotator();
            }
            m_catRotatorController->configure(cfg);
            dialogPtr->setRotatorConnectionStatus(idx,
                                                   false,
                                                   uiText("rotator_disconnected", "Disconnected"));
        }
    });

    connect(&dialog, &AppSettingsDialog::rotatorCalibrationRequested,
            this, [this, dialogPtr, &settingsRotatorRuntimeTouched](int profileIndex, bool elevationAxis) {
        settingsRotatorRuntimeTouched = true;
        if (!dialogPtr) return;
        if (m_txRunning) {
            QMessageBox::warning(this,
                                 uiText("rotator_calibration", "Rotator calibration"),
                                 uiText("rotator_calibration_stop_tx", "Stop TX before starting rotator calibration."));
            return;
        }
        if (m_catRotatorController == nullptr) {
            setupCatRotatorModule();
        }
        if (m_catRotatorController == nullptr) return;

        // Configure the temporary calibration profile directly from the dialog.
        // Do not overwrite or save MainWindow::m_settings before OK: Cancel must
        // remain a true rollback and must not trigger a full runtime rebuild.
        AppSettings requested = dialogPtr->settings();
        const int idx = qBound(0, profileIndex, 2);
        requested.rotatorEnabled = true;
        requested.rotatorActiveProfile = idx;
        const AppSettings savedSettings = m_settings;
        m_settings = requested;
        const mm::CatRotatorController::Config cfg = catRotatorConfigFromSettings();
        m_settings = savedSettings;
        m_catRotatorController->configure(cfg);
        m_catRotatorController->setTrackingQsoTarget(cfg.trackSelectedQso);
        if (!m_catRotatorController->isConnected()) {
            appendLog(uiText("rotator_calibration_connect_first", "CatRotator calibration requested; connect the selected rotator first."));
        }
        if (elevationAxis) {
            m_catRotatorController->startElevationCalibration();
        } else {
            m_catRotatorController->startAzimuthCalibration();
        }
    });

    appendLog(QStringLiteral("Settings opened in %1 ms (construction %2 ms; heavy pages lazy-loaded).")
                  .arg(settingsOpenTimer.elapsed())
                  .arg(settingsConstructMs));

    dialog.setTransmitGuard([this] { return settingsApplyMustWait(); },
                            [this](bool on) { m_settingsTxToneActive = on; });
    const AppSettings openedSettings = m_settings;
    m_appSettingsDialogActive = true;
    const int settingsResult = dialog.exec();
    m_settingsTxToneActive = false;
    m_appSettingsDialogActive = false;
    if (settingsResult != QDialog::Accepted) {
        appendLog(QStringLiteral("Settings cancelled; no saved application setting was changed."));

        // Editing controls is side-effect free.  Restore only subsystems that
        // were explicitly exercised by Test/Connect buttons, and never run the
        // old fullApply path (which could reopen CAT/rotator backends and block
        // the Settings close for their 3-15 second I/O timeout).
        if (settingsCatRuntimeTouched) {
            if (settingsApplyMustWait()) {   // never reconfigure under a running transmission
                // An own PTT test is never left keyed meanwhile (m³ itself cannot key while the test is active).
                if (m_settingsTestPttOn) releaseSettingsTestPtt();
                m_deferredRigRestore = true;
                QTimer::singleShot(500, this, &MainWindow::applyDeferredSettingsWhenIdle);
            } else {
                restoreRigAfterSettingsTest();
            }
        }
        if (settingsRotatorRuntimeTouched) {
            appendLog(QStringLiteral("Settings cancel: temporary rotator test state retained until the next explicit Apply/Connect; saved configuration was not modified."));
        }
        return;
    }

    if (settingsApplyMustWait()) {
        m_deferredSettings = DeferredSettings{openedSettings, dialog.settings(), dialog.schedulerEntries(), dialog.selectedLogbookPath(), currentPath};
        m_deferredRigRestore = m_deferredRigRestore || settingsCatRuntimeTouched;
        if (settingsCatRuntimeTouched && m_settingsTestPttOn) releaseSettingsTestPtt();   // not keyed while waiting
        appendLog(uiText("settings_deferred_tx", "Settings: OK during a transmission; they are applied when it has ended."));
        QTimer::singleShot(500, this, &MainWindow::applyDeferredSettingsWhenIdle);
        return;
    }
    if (settingsCatRuntimeTouched) releaseSettingsTestPtt();   // before the new rig configuration is queued
    applyAcceptedSettings(dialog.settings(), dialog.schedulerEntries(), dialog.selectedLogbookPath(), currentPath);
    if (settingsCatRuntimeTouched) restoreRigAfterSettingsTest();
}

void MainWindow::applyAcceptedSettings(const AppSettings &accepted, const QList<ScheduledQsyEntry> &schedulerEntriesAccepted,
                                       const QString &selectedLogbookPath, const QString &oldLogbookPath)
{
    QElapsedTimer settingsApplyTimer;
    settingsApplyTimer.start();

    const AppSettings oldSettings = m_settings;
    m_settings = accepted;
    m_settings.enforceProfile();
    SessionDiagnostics::instance().setLevel(m_settings.runLogLevel);
    if (m_settings.runLogLevel != M3::LogLevel::Off && (!SessionDiagnostics::instance().enabled() || QDir(oldSettings.sessionDiagnosticsFolder.isEmpty()?SessionDiagnostics::defaultFolder():oldSettings.sessionDiagnosticsFolder).absolutePath()!=QDir(m_settings.sessionDiagnosticsFolder.isEmpty()?SessionDiagnostics::defaultFolder():m_settings.sessionDiagnosticsFolder).absolutePath())) {
        if (!SessionDiagnostics::instance().start(m_settings.sessionDiagnosticsFolder))
            appendLog(SessionDiagnostics::instance().error(), M3::LogLevel::Error);
    } else if (m_settings.runLogLevel == M3::LogLevel::Off) {
        SessionDiagnostics::instance().stop();
        statusBar()->showMessage(uiTextFromSource("text", QStringLiteral("Runlog off: no session diagnostics available.")), 15000);
    }
    HamlibController::initializeDiagnosticTrace();
    SessionDiagnostics::instance().settings(m_settings);
    SessionDiagnostics::instance().record("resources",{{"cpu",M3Cpu::summary()},{"policy",M3Runtime::SystemResourceManager::instance().startupSummary()}});
    if (m_qrzLookupPanel) m_qrzLookupPanel->setAccountCredentials(m_settings.qrzUsername, m_settings.qrzPassword);
    {
        const QString newPlan = BandSchedulerDialog::serializeEntries(schedulerEntriesAccepted);
        if (newPlan != m_settings.schedulerQsyPlanJson) {
            // A changed plan revokes the WSPR-beacon permission of the old one; the
            // active entry of the new plan gives it back only if it is marked.
            m_settings.schedulerQsyPlanJson = newPlan;
            schedulerWsprTxEnd(QStringLiteral("QSY plan edited"));
            schedulerRestoreActiveWsprTx(QStringLiteral("plan edited"));
        }
    }
    savePersistentSettings();
    if (oldSettings.hamlibCatEnabled != m_settings.hamlibCatEnabled) {
        // Switching CAT off/on: the entered frequency is not trusted across it.
        m_manualDialHz = 0.0;
        m_txBandOverride.clear();
    }
    if (oldSettings.txBands != m_settings.txBands || oldSettings.bandsConfigured != m_settings.bandsConfigured)
        m_txBandOverride.clear();
    rebuildQuickBandButtons();
    applyPreferredBandOrder();
    updateRigReadout();
    if (ui != nullptr && ui->cmbMode != nullptr) updateSideTabsForMode(ui->cmbMode->currentText());   // Rotator tab
    if (m_settings.ftWaterfallCqSeconds != oldSettings.ftWaterfallCqSeconds) {
        // A changed time applies to the calls already shown, as in JTDX.
        const int seconds = qBound(0, m_settings.ftWaterfallCqSeconds, 600);
        for (Ft8WaterfallCallout &callout : m_ft8WaterfallCallouts) {
            callout.durationMs = (callout.directReplyToMe ? qMax(45, seconds) : seconds) * 1000;
        }
        updateFt8WaterfallOverlays();
    }
    if (ui->cmbMode != nullptr) applyWaterfallRangeForMode(ui->cmbMode->currentText());   // per-mode speed

    const QString newLogbookPath = selectedLogbookPath.trimmed();
    const bool logbookPathChanged = !newLogbookPath.isEmpty() &&
        QFileInfo(newLogbookPath).absoluteFilePath() != QFileInfo(oldLogbookPath).absoluteFilePath();
    if (logbookPathChanged) {
        m_logbookStore->reload(newLogbookPath, [this, newLogbookPath, oldLogbookPath](int count, const QString &error) {
            if (count < 0) {
                m_settings.logbookFilePath = oldLogbookPath;
                savePersistentSettings();
                QMessageBox::warning(this, uiText("logbook", "Logbook"),
                    uiText("cannot_load_logbook", "Cannot load logbook:") + " " + error);
                return;
            }
            appendLog(uiText("logbook_file_changed", "Logbook file changed:") + " " + QDir::toNativeSeparators(newLogbookPath));
            if (!m_logbook.writeBlockReason().isEmpty()) {
                appendLog(localizedWriteBlock(m_logbook));
                QMessageBox::warning(this, uiText("logbook", "Logbook"), localizedWriteBlock(m_logbook));
            }
            queueLogbookIndexRebuild();
            refreshLogbookHighlights(true);
            refreshQsoMaps();
        });
    }

    const bool deviceSelectionChanged =
        oldSettings.audioInputName != m_settings.audioInputName ||
        oldSettings.audioOutputName != m_settings.audioOutputName ||
        oldSettings.pttPortName != m_settings.pttPortName;
    if (deviceSelectionChanged) {
        // Do not rescan audio/serial devices on every Settings close.  On
        // Windows, QAudioDeviceInfo/QSerialPortInfo enumeration can block the
        // GUI for seconds.  The device lists are refreshed from the explicit
        // Refresh control; on OK we only re-select the already-known entries.
        selectComboByBackendName(ui->cmbAudioInput, m_settings.audioInputName);
        selectComboByBackendName(ui->cmbAudioOutput, m_settings.audioOutputName);
        selectComboByBackendName(ui->cmbPttPort, m_settings.pttPortName);
    }

    loadFt8SettingsToUi();
    applyPersistentSettingsToRuntime(&oldSettings);
    refreshTextMacroButtons();
    refreshFt8StandardMessages();
    refreshMsk144StandardMessages();   // own callsign and locator
    refreshQ65StandardMessages();
    updateBandSchedulerTabForMode(ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString());
    m_bandSchedulerTriggeredKeys.clear();

    const bool logbookVisualChanged = logbookPathChanged ||
        oldSettings.logbookStrikeWorkedCalls != m_settings.logbookStrikeWorkedCalls ||
        oldSettings.ftHighlightMyCallForeground != m_settings.ftHighlightMyCallForeground ||
        oldSettings.ftHighlightCqForeground != m_settings.ftHighlightCqForeground ||
        oldSettings.ftHighlightStandardForeground != m_settings.ftHighlightStandardForeground ||
        oldSettings.ftHighlightNewDxccBackground != m_settings.ftHighlightNewDxccBackground ||
        oldSettings.ftHighlightNewDxccBandBackground != m_settings.ftHighlightNewDxccBandBackground ||
        oldSettings.ftHighlightNewGridBackground != m_settings.ftHighlightNewGridBackground ||
        oldSettings.ftHighlightNewGridBandBackground != m_settings.ftHighlightNewGridBandBackground ||
        oldSettings.ftHighlightNewCallBackground != m_settings.ftHighlightNewCallBackground ||
        oldSettings.ftHighlightNewCallBandBackground != m_settings.ftHighlightNewCallBandBackground ||
        oldSettings.ftHighlightNewDxcc != m_settings.ftHighlightNewDxcc ||
        oldSettings.ftHighlightNewGrid != m_settings.ftHighlightNewGrid ||
        oldSettings.ftHighlightNewCall != m_settings.ftHighlightNewCall ||
        oldSettings.ftHighlightTxBackground != m_settings.ftHighlightTxBackground ||
        oldSettings.ftHighlightTxForeground != m_settings.ftHighlightTxForeground ||
        oldSettings.ftHighlightNewCountryEnabled != m_settings.ftHighlightNewCountryEnabled ||
        oldSettings.ftWatchListIconEnabled != m_settings.ftWatchListIconEnabled ||
        oldSettings.ftBlacklistCalls != m_settings.ftBlacklistCalls ||
        oldSettings.ftWatchListCalls != m_settings.ftWatchListCalls;
    const bool qsoMapInputsChanged = logbookPathChanged ||
        oldSettings.textMyCallsign != m_settings.textMyCallsign ||
        oldSettings.textMyLocator != m_settings.textMyLocator ||
        oldSettings.textMyCoordinatesEnabled != m_settings.textMyCoordinatesEnabled ||
        !qFuzzyCompare(oldSettings.textMyLatitudeDeg + 1.0, m_settings.textMyLatitudeDeg + 1.0) ||
        !qFuzzyCompare(oldSettings.textMyLongitudeDeg + 1.0, m_settings.textMyLongitudeDeg + 1.0);
    if (logbookVisualChanged || qsoMapInputsChanged) {
        QTimer::singleShot(150, this, [this, logbookVisualChanged, qsoMapInputsChanged]() {
            if (logbookVisualChanged) {
                refreshLogbookHighlights();
            }
            if (qsoMapInputsChanged) {
                refreshQsoMaps();
            }
        });
    }

    const qint64 settingsApplyMs = settingsApplyTimer.elapsed();
    appendLog(QStringLiteral("Settings updated in %1 ms.").arg(settingsApplyMs));
    if (oldSettings.audioInputName != m_settings.audioInputName ||
        oldSettings.audioOutputName != m_settings.audioOutputName ||
        oldSettings.audioSampleRate != m_settings.audioSampleRate) {
        appendLog("Audio input: " + selectedAudioInputLabel());
        appendLog(QString("Audio sample rate: %1 Hz").arg(m_settings.audioSampleRate));
    }
    if (oldSettings.hamlibCatEnabled != m_settings.hamlibCatEnabled ||
        oldSettings.hamlibRigModel != m_settings.hamlibRigModel ||
        oldSettings.hamlibRigPath != m_settings.hamlibRigPath ||
        oldSettings.hamlibPttEnabled != m_settings.hamlibPttEnabled) {
        appendLog(QString("CAT/Rig updated: CAT %1, CAT PTT %2, model %3, path %4.")
                      .arg(m_settings.hamlibCatEnabled ? QStringLiteral("ON") : QStringLiteral("OFF"),
                           m_settings.hamlibPttEnabled ? QStringLiteral("ON") : QStringLiteral("OFF"))
                      .arg(m_settings.hamlibRigModel)
                      .arg(m_settings.hamlibRigPath.isEmpty() ? QStringLiteral("default") : m_settings.hamlibRigPath));
    }
}
