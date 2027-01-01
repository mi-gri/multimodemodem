// Transmission of MainWindow: PTT keying and release, FT split around TX, TX start/stop and its signals, TX level, Tune, PTT test.
// Split off mainwindow.cpp unchanged (refactoring of mainwindow.cpp, see tools/mainwindow_split.py).

#include <chrono>
#include <QScopedValueRollback>
#include "utils/ButtonFeedback.h"
#include "utils/SerialPortEndpoint.h"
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
#include "utils/PlainLabel.h"
#include "mainwindow.h"
#include "utils/QsoReport.h"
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

bool MainWindow::ensureStationIdentityForTx(const QString &modeLabel)
{
    QString reason;
    if (stationIdentityReady(&reason)) {
        return true;
    }

    appendLog(QStringLiteral("%1 blocked: %2").arg(modeLabel, reason), M3::LogLevel::Error);
    showTxBlockedWarning(modeLabel,
                         reason,
                         AppSettingsDialog::InitialPage::UserQthMacros,
                         uiText("open_user_qth_settings", "Open User/QTH settings"));
    return false;
}

void MainWindow::showTxBlockedWarning(const QString &modeLabel,
                                      const QString &reason,
                                      AppSettingsDialog::InitialPage settingsPage,
                                      const QString &openSettingsText)
{
    // One at a time: timers go on while the dialog is open and may try again.
    static bool open = false;
    if (open) return;
    const QScopedValueRollback<bool> opened(open, true);
    const QString cleanMode = modeLabel.trimmed().isEmpty() ? QStringLiteral("TX/PTT") : modeLabel.trimmed();
    const QString cleanReason = reason.trimmed().isEmpty()
        ? uiText("tx_blocked_unknown_reason", "MultiModeModem blocked TX/PTT for safety, but no detailed reason was returned.")
        : reason.trimmed();

    QMessageBox box(this);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle(uiText("tx_blocked_title", "TX/PTT blocked"));
    box.setText(uiText("tx_blocked_message", "%1 cannot transmit because a required safety/configuration check failed.").arg(cleanMode));
    box.setInformativeText(cleanReason + QStringLiteral("\n\n") +
                           uiText("tx_blocked_fix_hint",
                                  "Open Settings, correct the highlighted station/PTT/CAT configuration, then try TX again."));

    QPushButton *openButton = box.addButton(openSettingsText.trimmed().isEmpty()
                                                ? uiText("open_settings", "Open Settings")
                                                : openSettingsText.trimmed(),
                                            QMessageBox::ActionRole);
    box.addButton(uiText("cancel_tx", "Cancel TX"), QMessageBox::RejectRole);
    box.setDefaultButton(openButton);
    box.exec();

    if (box.clickedButton() == openButton) {
        showAppSettingsDialogPage(settingsPage);
    }
}

void MainWindow::keyPttForTx(std::function<void(bool)> completion, bool carriesSignal, qint64 latestKeyUtcMs,
                             const std::optional<M3TxBand::Span> &signal)
{
    // After the program was told to end nothing keys again (a dialog loop may still be unwinding); no completion.
    if (m_txBlockedForShutdown || m_shutdownInProgress || m_runtimeShutdownComplete) return;
    if (latestKeyUtcMs > 0 && QDateTime::currentMSecsSinceEpoch() >= latestKeyUtcMs) {
        completion(false);
        return;
    }
    if (m_directPttReleaseFailed) {
        if (!m_directPttBlockLogged) {
            m_directPttBlockLogged = true;
            appendLog(uiText("ptt_serial_release_blocked", "TX blocked: the serial PTT release on %1 was not confirmed. Reconnect the adapter and press Stop, or change the PTT settings.")
                          .arg(m_directPttPortName), M3::LogLevel::Error);
        }
        completion(false); return;
    }
    if (m_cwKeyReleaseFailed) { completion(false); return; }
    if(m_catCommand->faulted() || m_ftSplitRestoreFailed){completion(false);return;}
    if (m_settingsRigTestActive || m_settingsTxToneActive) {
        // Settings run a CAT/PTT test configuration or the sound card TX tone: no transmission until that is over.
        appendLog(uiText("tx_refused_settings_test", "TX/PTT refused: a CAT/PTT test or the TX calibration in Settings is active; close Settings first."), M3::LogLevel::Safety);
        completion(false); return;
    }
    if (!ensureStationIdentityForTx(QStringLiteral("TX/PTT"))) {
        completion(false); return;
    }
    // Last line of defence for every keyed path: a known frequency on a band
    // with TX permission (or one the operator confirmed).  Never asks here -
    // this runs on slot timing; the entry points ask beforehand.
    const double authorizedDial = txReferenceDialHz();
    if (!txBandPermittedAt(authorizedDial, false)) {
        appendLog(QStringLiteral("TX/PTT refused: ") + txBandRefusalReason(), M3::LogLevel::Safety);
        SessionDiagnostics::instance().record("tx.band.ptt_refused", {{"band", currentTxBand()}, {"frequency_hz", txReferenceDialHz()}});
        completion(false); return;
    }
    // P audit 14.12. (high): the configured TX mode must be confirmed on this CAT connection, and with Rig split the
    // band check uses the mode of the split TX VFO (read when the split was prepared), not the RX mode.
    QString txVfoMode;
    if (m_settings.hamlibCatEnabled && m_rigController != nullptr && !m_rigController->txModeForKeying(&txVfoMode)) {
        appendLog(uiText("tx_mode_not_confirmed", "TX/PTT refused: the radio mode for TX (USB or Data/Pkt) could not be set or confirmed over CAT."), M3::LogLevel::Safety);
        SessionDiagnostics::instance().record("tx.mode.ptt_refused", {{"frequency_hz", authorizedDial}});
        completion(false); return;
    }
    // P re-check 14.12. (high): with a split CAT shift the band check uses what is really sent: the prepared TX dial
    // (RX dial + shift) and the sound-card tone (marker - shift). The shift policy keeps the intended RF only in an
    // upper-sideband mode; in a lower-sideband mode (TX VFO or, with Fake It, the RX mode) the slot is refused.
    const int splitShift = m_ftSplitPreparedForTx ? m_ftSplitPreparedShiftHz : 0;
    if (carriesSignal && splitShift != 0) {
        const QString sentMode = !txVfoMode.isEmpty() ? txVfoMode : (m_settings.hamlibCatEnabled ? m_lastRigModeName : QString());
        const bool lower = sentMode.contains(QStringLiteral("LSB")) || sentMode == QStringLiteral("RTTY") ||
                           (sentMode.isEmpty() && wantsLowerSideband());
        if (lower) {
            appendLog(uiText("tx_split_shift_lsb_refused", "TX/PTT refused: split with a CAT shift needs an upper-sideband TX mode (USB or Data-U); the radio is in %1.")
                          .arg(sentMode.isEmpty() ? QStringLiteral("LSB") : sentMode), M3::LogLevel::Safety);
            SessionDiagnostics::instance().record("tx.split.lsb_refused", {{"mode", sentMode}, {"shift_hz", splitShift}});
            completion(false); return;
        }
    }
    QString edgeRefusal;
    if (carriesSignal && !txSignalInsideBandAt(authorizedDial + splitShift, &edgeRefusal, txVfoMode, -double(splitShift), authorizedDial, signal)) {
        appendLog(QStringLiteral("TX/PTT refused: ") + edgeRefusal, M3::LogLevel::Safety);
        completion(false); return;
    }
    if (txReferenceDialHz() != authorizedDial) {
        appendLog(uiText("tx_ptt_dial_changed", "TX/PTT refused: the dial frequency changed while the transmission was checked."), M3::LogLevel::Safety);
        completion(false);
        return;
    }

    const QString pttMethod = m_settings.pttMethod.trimmed().toLower();
    const QString pttPort = selectedPttPort().trimmed();
    const bool pttUsesCatPort = pttPort.isEmpty() ||
                                pttPort.compare(QStringLiteral("CAT"), Qt::CaseInsensitive) == 0 ||
                                M3Serial::samePort(pttPort, m_settings.hamlibSerialPath);
    const bool pttViaRigController = (pttMethod == QStringLiteral("cat_hamlib")) ||
                                     ((pttMethod == QStringLiteral("serial_rts") || pttMethod == QStringLiteral("serial_dtr")) &&
                                      m_settings.hamlibCatEnabled && pttUsesCatPort);
    // Serial lines or VOX with CAT on: after a transmission (FT split) the dial is only held over, not read back.
    // Read the rig first and key with the confirmed value (CAT PTT does the same inside its own request).
    if (!pttViaRigController && m_settings.hamlibCatEnabled && m_rigController != nullptr &&
        m_rigController->txDialNeedsReadback()) {
        auto *controller = m_rigController;
        m_catCommand->request(controller, [controller, authorizedDial] { return controller->confirmTxDialForKeying(authorizedDial); },
            [] { return true; },
            [this, completion, carriesSignal, latestKeyUtcMs, signal](bool ok) {
                if (!ok) {
                    appendLog(uiText("tx_ptt_dial_not_confirmed", "TX/PTT refused: the rig did not confirm the dial frequency right before keying (no answer, CAT busy or a different frequency)."), M3::LogLevel::Safety);
                    completion(false);
                    return;
                }
                keyPttForTx(completion, carriesSignal, latestKeyUtcMs, signal);
            });
        return;
    }
    if (pttViaRigController) {
        pauseQsoSignalPeakForTransmit();
        // P audit 14.12.: the release goes the same way as the keying, even if the port aliases resolve differently
        // by then (USB re-enumeration between ON and OFF). Held until the OFF is confirmed.
        m_pttKeyedViaRigController = true;
        const auto requestGeneration = m_txRequestGeneration;
        requestRigPtt(true,[this,completion,requestGeneration](bool ok){
            if(!ok){
                // A newer transmission plan (e.g. the reply that just arrived) cancels the PTT request that was
                // prepared for the old one: nothing failed, the new plan keys the rig itself.
                if(requestGeneration!=m_txRequestGeneration)
                    appendLog(uiText("tx_ptt_request_replaced_log","PTT request of the earlier transmission plan was cancelled because a newer plan replaced it (no PTT error)."), M3::LogLevel::Error);
                else
                    appendLog(QStringLiteral("CAT PTT ON failed, cancelled or timed out; audio TX blocked."), M3::LogLevel::Error);
            }
            completion(ok);
        }, authorizedDial, latestKeyUtcMs);
        return;
    }
    const bool keyed=[&]() -> bool {
    if (pttMethod == QStringLiteral("none")) {
        pauseQsoSignalPeakForTransmit();
        appendLog("TX PTT disabled by Audio/PTT settings; transmitting audio only.");
        return true;
    }

    const bool useDtr = (pttMethod == QStringLiteral("serial_dtr"));
    const QString portName = pttPort;

    if (portName.isEmpty()) {
        const QString reason = uiText("tx_ptt_serial_port_missing",
                                      "Serial PTT is selected, but no RTS/DTR serial port is configured. Select a serial PTT port in Settings, or set PTT method to None only if you intentionally want audio-only TX.");
        appendLog("TX PTT failed: " + reason, M3::LogLevel::Error);
        showTxBlockedWarning(QStringLiteral("TX/PTT"),
                             reason,
                             AppSettingsDialog::InitialPage::AudioPtt,
                             uiText("open_audio_ptt_settings", "Open Audio/PTT settings"));
        return false;
    }

    if (!releaseDirectPtt()) {
        appendLog(uiText("ptt_serial_release_failed", "Serial PTT release failed. Further TX is blocked. Press Stop to retry."), M3::LogLevel::Safety);
        return false;
    }

    m_pttSerial.setPortName(portName);
    m_pttSerial.setBaudRate(QSerialPort::Baud9600);
    m_pttSerial.setDataBits(QSerialPort::Data8);
    m_pttSerial.setParity(QSerialPort::NoParity);
    m_pttSerial.setStopBits(QSerialPort::OneStop);
    m_pttSerial.setFlowControl(QSerialPort::NoFlowControl);

    if (!m_pttSerial.open(QIODevice::ReadWrite)) {
        const QString reason = uiText("tx_ptt_serial_open_failed",
                                      "Serial PTT could not open %1: %2").arg(portName, m_pttSerial.errorString());
        appendLog("TX PTT failed: " + reason, M3::LogLevel::Error);
        showTxBlockedWarning(QStringLiteral("TX/PTT"),
                             reason,
                             AppSettingsDialog::InitialPage::AudioPtt,
                             uiText("open_audio_ptt_settings", "Open Audio/PTT settings"));
        return false;
    }

    if (latestKeyUtcMs > 0 && QDateTime::currentMSecsSinceEpoch() >= latestKeyUtcMs) {
        m_pttSerial.close();
        return false;
    }

    m_directPttUsesDtr = useDtr;
    m_directPttPortName = portName;
    pauseQsoSignalPeakForTransmit();
    const bool ok = useDtr ? m_pttSerial.setDataTerminalReady(true)
                           : m_pttSerial.setRequestToSend(true);
    if (!ok) {
        resumeQsoSignalPeakAfterTransmit();
        const QString reason = uiText("tx_ptt_serial_line_failed",
                                      "Serial PTT could not assert %1 on %2: %3")
            .arg(useDtr ? QStringLiteral("DTR") : QStringLiteral("RTS"), portName, m_pttSerial.errorString());
        appendLog("TX PTT failed: " + reason, M3::LogLevel::Error);
        if (!releaseDirectPtt()) {
            appendLog(uiText("ptt_serial_release_failed", "Serial PTT release failed. Further TX is blocked. Press Stop to retry."), M3::LogLevel::Safety);
            // P re-check 14.12.: the line state is unknown; the CAT worker treats it as external TX until a confirmed release.
            if (m_rigController != nullptr && m_settings.hamlibCatEnabled) {
                auto *controller = m_rigController;
                QMetaObject::invokeMethod(controller, [controller] { controller->setExternalTransmit(true); }, Qt::QueuedConnection);
            }
        }
        showTxBlockedWarning(QStringLiteral("TX/PTT"),
                             reason,
                             AppSettingsDialog::InitialPage::AudioPtt,
                             uiText("open_audio_ptt_settings", "Open Audio/PTT settings"));
        return false;
    }

    appendLog(QString("TX %1 ON on %2.").arg(useDtr ? QStringLiteral("DTR") : QStringLiteral("RTS"), portName));
    return true;
    }();
    // PTT outside CAT: still read power/SWR by CAT while transmitting.
    if (keyed && m_rigController != nullptr && m_settings.hamlibCatEnabled) {
        auto *controller = m_rigController;
        QMetaObject::invokeMethod(controller, [controller] { controller->setExternalTransmit(true); },
                                  Qt::QueuedConnection);
    }
    completion(keyed);
}

void MainWindow::unkeyPttAfterTx()
{
    if (m_cwSerialActive) return;
    if(m_shutdownInProgress || m_runtimeShutdownComplete)return;
    const QString pttMethod = m_settings.pttMethod.trimmed().toLower();
    const QString pttPort = selectedPttPort().trimmed();
    const bool pttUsesCatPort = pttPort.isEmpty() ||
                                pttPort.compare(QStringLiteral("CAT"), Qt::CaseInsensitive) == 0 ||
                                M3Serial::samePort(pttPort, m_settings.hamlibSerialPath);
    const bool pttViaRigController = (pttMethod == QStringLiteral("cat_hamlib")) ||
                                     ((pttMethod == QStringLiteral("serial_rts") || pttMethod == QStringLiteral("serial_dtr")) &&
                                      m_settings.hamlibCatEnabled && pttUsesCatPort);
    // R-U-P014: a release still pending from the last session belongs to the CAT worker; only its confirmation unblocks.
    const bool releaseViaRigController = pttViaRigController || m_pttKeyedViaRigController ||
        (m_settings.pttReleasePending && HamlibController::pttEnabledFromSettings(m_settings));

    const bool directReleased = releaseDirectPtt();
    if (!directReleased)
        appendLog(uiText("ptt_serial_release_failed", "Serial PTT release failed. Further TX is blocked. Press Stop to retry."), M3::LogLevel::Safety);
    // P re-check 14.12.: only a confirmed release ends the external TX for the CAT worker; otherwise it stays active
    // (unknown), so verifiedIdle() does not allow the held close or mode write.
    if (m_rigController != nullptr && directReleased) {
        auto *controller = m_rigController;
        QMetaObject::invokeMethod(controller, [controller] { controller->setExternalTransmit(false); },
                                  Qt::QueuedConnection);
    }
    if (m_catCommand->busy()) {
        m_catCommand->cancel(); // In-flight command must unkey/restore before its gate reopens.
        return;
    }
    auto released = [this, directReleased, releaseViaRigController](bool ok) {
        if (ok && releaseViaRigController) m_pttKeyedViaRigController = false;
        if (!ok) {
            m_ftSplitRestoreFailed = true;
            appendLog(QStringLiteral("CAT PTT OFF not confirmed; further TX is blocked."), M3::LogLevel::Safety);
            return;
        }
        if (directReleased) {
            m_ftSplitRestoreFailed = false;
            restoreFtSplitAfterTx();
            resumeQsoSignalPeakAfterTransmit();
        }
    };
    if(releaseViaRigController)requestRigPtt(false,released);
    else released(true);

}

void MainWindow::requestRigPtt(bool enabled, std::function<void(bool)> completion, double authorizedDial,
                               qint64 latestKeyUtcMs)
{
    if(m_shutdownInProgress || m_runtimeShutdownComplete || (enabled && m_txBlockedForShutdown)){completion(false);return;}
    auto *controller=m_rigController;
    const bool verifyCatDial = enabled && m_settings.hamlibCatEnabled;
    m_catCommand->request(controller, [controller, enabled, verifyCatDial, authorizedDial, latestKeyUtcMs] {
        if (verifyCatDial && !controller->confirmTxDialForKeying(authorizedDial)) return false;
        // The CAT worker may run this late (busy CAT, stalled GUI): a slot whose
        // audio deadline has passed is lost, so the rig is not keyed for it.
        if (enabled && latestKeyUtcMs > 0 && QDateTime::currentMSecsSinceEpoch() >= latestKeyUtcMs) {
            SessionDiagnostics::instance().record("tx.ptt.deadline", {{"latest_key_utc_ms", QString::number(latestKeyUtcMs)}});
            return false;
        }
        return controller->setPtt(enabled);
    },
        [controller](){const bool off=controller->setPtt(false); return off && controller->endFtSplitTx();},std::move(completion),3000,!enabled);
}

// IC8TEM: MSK144 and Q65 use the Split Operation of FT4/FT8 too (WSJT-X/JTDX:
// TX audio kept between 1500 and 2000 Hz, CAT shifted in 500 Hz steps). The
// split is prepared before PTT and restored by unkeyPttAfterTx(); when the PTT
// does not key, the dial is restored at once.
void MainWindow::keyPttForTxWithSplit(bool split, int logicalTxHz, std::function<void(bool)> completion,
                                      const std::optional<M3TxBand::Span> &signal)
{
    if(!split){keyPttForTx(std::move(completion),true,0,signal);return;}
    prepareFtSplitForTx([this,completion,signal](bool ok){
        if(!ok){
            appendLog(QStringLiteral("TX aborted: CAT split preparation failed or timed out."), M3::LogLevel::Error);
            completion(false);
            return;
        }
        keyPttForTx([this,completion](bool keyed){
            if(!keyed)restoreFtSplitAfterTx();
            completion(keyed);
        },true,0,signal);
    },logicalTxHz);
}

void MainWindow::prepareFtSplitForTx(std::function<void(bool)> completion, int logicalTxHz)
{
    if(m_ftSplitRestoreFailed){completion(false);return;}
    const QString operation=ftSplitOperationKey();
    if(operation==QStringLiteral("none")){completion(true);return;}
    int shift=0;
    if(logicalTxHz<0)logicalTxHz=m_spinFt8TxFreq?m_spinFt8TxFreq->value():m_settings.ft8TxFrequencyHz;
    ftEffectiveTxAudioFrequency(logicalTxHz,&shift);
    // A preparation is reused only for the same dial shift: an early one (shift 0) must not carry a plan whose
    // TX marker needs another shift (P audit 12.12.: audio 500 Hz off the intended RF).
    if(m_ftSplitPreparedForTx && m_ftSplitPreparedShiftHz==shift){completion(true);return;}
    if(!m_settings.hamlibCatEnabled || !m_rigController){completion(false);return;}
    const bool reprepare=m_ftSplitPreparedForTx;
    auto *controller=m_rigController;
    const auto requestGeneration=m_txRequestGeneration;
    m_catCommand->request(controller,[controller,operation,shift,reprepare](){
            if(reprepare && !controller->endFtSplitTx()) return false;
            return controller->beginFtSplitTx(operation,shift);},
        [controller](){const bool off=controller->setPtt(false); return off && controller->endFtSplitTx();},
        [this,completion,requestGeneration,shift](bool ok){
            m_ftSplitPreparedForTx=ok;
            m_ftSplitPreparedShiftHz=ok?shift:0;
            if(!ok){
                // A newer transmission plan (e.g. the reply that just arrived) cancels the preparation made for the old
                // one: nothing failed, the new plan prepares the split itself.
                if(requestGeneration!=m_txRequestGeneration)
                    appendLog(uiText("tx_split_request_replaced_log","CAT split preparation of the earlier transmission plan was cancelled because a newer plan replaced it (no error)."), M3::LogLevel::Error);
                else
                    appendLog(QStringLiteral("FT TX aborted: asynchronous CAT split preparation failed or timed out."), M3::LogLevel::Error);
            }
            completion(ok);
        });
}

void MainWindow::restoreFtSplitAfterTx()
{
    if(!m_ftSplitPreparedForTx)return;
    auto *controller=m_rigController;
    m_catCommand->request(controller,[controller](){return controller->endFtSplitTx();},
        [controller](){const bool off=controller->setPtt(false); return off && controller->endFtSplitTx();},[this](bool ok){
            m_ftSplitPreparedForTx=!ok;m_ftSplitRestoreFailed=!ok;
            appendLog(ok?QStringLiteral("FT Split: RX CAT state restored."):
                QStringLiteral("FT Split ERROR: CAT could not fully restore the pre-TX RX/split state; further FT TX is blocked until the CAT state is restored or the rig is reconnected."), M3::LogLevel::Error);
        },3000,true);
}

QString MainWindow::ftSplitOperationKey() const
{
    QString key = m_settings.hamlibSplitOperation.trimmed().toLower();
    if (key != QStringLiteral("rig") && key != QStringLiteral("fake_it")) {
        key = QStringLiteral("none");
    }
    return key;
}

int MainWindow::ftEffectiveTxAudioFrequency(int logicalFrequencyHz, int *rfShiftHz) const
{
    int shift = 0;
    int audioHz = qBound(100, logicalFrequencyHz, 3000);
    if (ftSplitOperationKey() != QStringLiteral("none")) {
        // WSJT-X/JTDX split policy: preserve the logical RF offset selected on
        // the waterfall while keeping the sound-card TX tone in 1500..2000 Hz.
        // CAT moves the dial in exact 500 Hz increments in the opposite sense.
        while (audioHz < 1500) {
            audioHz += 500;
            shift -= 500;
        }
        while (audioHz > 2000) {
            audioHz -= 500;
            shift += 500;
        }
    }
    if (rfShiftHz != nullptr) *rfShiftHz = shift;
    return audioHz;
}

std::unique_ptr<TxModulator> MainWindow::buildCurrentTxModulator(const QString &textSnapshot)
{
    const QString modeName = ui->cmbMode->currentText();
    const int txSampleRate = (m_settings.audioSampleRate == 44100 ||
                              m_settings.audioSampleRate == 48000 ||
                              m_settings.audioSampleRate == 96000)
                                 ? m_settings.audioSampleRate
                                 : 48000;

    const bool textMode = modeName == RttyDecoder::modeName() ||
                          modeName == Bpsk31Decoder::modeName() ||
                          modeName == MfskDecoder::modeName() ||
                          modeName == JttyDecoder::modeName() ||
                          modeName == CwDecoder::modeName() ||
                          modeName == HellschreiberDecoder::modeName() ||
                          Ft8Mode::isFamilyMode(modeName) ||
                          Msk144Mode::isMode(modeName) ||
                          Q65Mode::isFamilyMode(modeName) ||
                          Js8Mode::isMode(modeName);

    if (!textMode && (m_txSourceImage.isNull() || m_txImageOwnerMode != modeName)) {
        return nullptr;
    }

    if (modeName == WeatherFaxDecoder::modeName()) {
        return std::unique_ptr<TxModulator>(new WeatherFaxTransmitter(
            m_txSourceImage,
            txSampleRate,
            ui->cmbFaxLpm->currentText().toInt(),
            static_cast<double>(ui->spinFaxBlackHz->value()),
            static_cast<double>(ui->spinFaxWhiteHz->value()),
            800
            ));
    }

    if (modeName == SstvDecoder::modeName()) {
        return std::unique_ptr<TxModulator>(new SstvTransmitter(
            m_txSourceImage,
            ui->cmbSstvMode->currentText(),
            txSampleRate
            ));
    }

    if (modeName == RttyDecoder::modeName()) {
        const QString text = !textSnapshot.isNull() ? textSnapshot : !m_rttyTxOverrideText.isNull()
                                 ? m_rttyTxOverrideText
                                 : ((m_txtRttyTx != nullptr) ? m_txtRttyTx->toPlainText() : QString());
        return std::unique_ptr<TxModulator>(new RttyTransmitter(
            text,
            txSampleRate,
            m_spinRttyBaud != nullptr ? m_spinRttyBaud->value() : 45.45,
            m_spinRttyMarkHz != nullptr ? static_cast<double>(m_spinRttyMarkHz->value()) : 2125.0,
            (m_spinRttyMarkHz != nullptr ? static_cast<double>(m_spinRttyMarkHz->value()) : 2125.0) +
                (m_spinRttyShiftHz != nullptr ? static_cast<double>(m_spinRttyShiftHz->value()) : 170.0),
            m_chkRttyReverse != nullptr && m_chkRttyReverse->isChecked()
            ));
    }

    if (modeName == Bpsk31Decoder::modeName()) {
        const QString text = !textSnapshot.isNull() ? textSnapshot : (m_txtBpsk31Tx != nullptr)
                                 ? m_txtBpsk31Tx->toPlainText()
                                 : QString();
        const QString variant = (m_cmbBpsk31Variant != nullptr) ? m_cmbBpsk31Variant->currentData().toString() : QString("BPSK31");
        const double symbolRate = bpskSymbolRateForVariant(variant);
        return std::unique_ptr<TxModulator>(new Bpsk31Transmitter(
            text,
            txSampleRate,
            m_spinBpsk31ToneHz != nullptr ? static_cast<double>(m_spinBpsk31ToneHz->value()) : 1000.0,
            symbolRate,
            m_chkBpsk31Invert != nullptr && m_chkBpsk31Invert->isChecked(),
            pskVariantIsQpsk(variant)
            ));
    }

    if (modeName == MfskDecoder::modeName()) {
        const QString text = !textSnapshot.isNull() ? textSnapshot : (m_txtMfskTx != nullptr)
                                 ? m_txtMfskTx->toPlainText()
                                 : QString();
        const QString variantKey = (m_cmbMfskVariant != nullptr) ? m_cmbMfskVariant->currentData().toString() : QString("MFSK16");
        return std::unique_ptr<TxModulator>(new MfskTransmitter(
            text,
            txSampleRate,
            m_spinMfskCenterHz != nullptr ? static_cast<double>(m_spinMfskCenterHz->value()) : 1000.0,
            MfskDecoder::variantFromKey(variantKey)
            ));
    }

    if (modeName == JttyDecoder::modeName()) {
        auto jtty = std::make_unique<JttyTransmitter>(m_jttyTxFrames, m_jttyTxOpen, txSampleRate,
                                                      m_spinJttyTxToneHz != nullptr ? double(m_spinJttyTxToneHz->value()) : 1500.0);
        if (!jtty->generationSucceeded()) {
            appendLog(jtty->errorString(), M3::LogLevel::Error);
            return nullptr;
        }
        m_jttyTxQueue = jtty->queue();
        return jtty;
    }

    if (modeName == CwDecoder::modeName()) {
        const QString text = !textSnapshot.isNull() ? textSnapshot : (m_txtCwTx != nullptr)
                                 ? m_txtCwTx->toPlainText()
                                 : QString();
        return std::unique_ptr<TxModulator>(new CwTransmitter(
            text,
            txSampleRate,
            m_spinCwTxToneHz != nullptr ? static_cast<double>(m_spinCwTxToneHz->value()) : static_cast<double>(m_settings.cwTxToneHz),
            m_spinCwTxWpm != nullptr ? static_cast<double>(m_spinCwTxWpm->value()) : 20.0
            ));
    }

    if (modeName == HellschreiberDecoder::modeName()) {
        const QString text = !textSnapshot.isNull() ? textSnapshot : (m_txtHellTx != nullptr)
                                 ? m_txtHellTx->toPlainText()
                                 : QString();
        const HellschreiberDecoder::Variant variant = (m_cmbHellVariant != nullptr)
                                                         ? HellschreiberDecoder::variantFromKey(m_cmbHellVariant->currentData().toString())
                                                         : HellschreiberDecoder::Variant::FeldHell;
        return std::unique_ptr<TxModulator>(new HellschreiberTransmitter(
            text,
            txSampleRate,
            m_spinHellToneHz != nullptr ? static_cast<double>(m_spinHellToneHz->value()) : 1000.0,
            m_spinHellColumnRate != nullptr ? m_spinHellColumnRate->value() : 17.5,
            variant,
            HellschreiberDecoder::fsk105ShiftHz(),
            hellPaperScale()
            ));
    }

    if (Msk144Mode::isMode(modeName) || Q65Mode::isFamilyMode(modeName) || Js8Mode::isMode(modeName) ||
        WsprMode::isMode(modeName))
        return std::move(m_nativeWeakSignalPreparedModulator);

    if (Ft8Mode::isFamilyMode(modeName)) {
        const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
        const int logicalTxHz = (m_spinFt8TxFreq != nullptr) ? m_spinFt8TxFreq->value() : 1500;
        const double txHz = static_cast<double>(ftEffectiveTxAudioFrequency(logicalTxHz));
        if (m_pendingFt8TxPlan.tune) {
            // Tune length from the settings, rounded up to whole slots (the FT TX path is slot based).
            const double slotSeconds = static_cast<double>(profile.slotMs) / 1000.0;
            const double tuneSeconds = qMax(slotSeconds, std::ceil(qBound(5, m_settings.tuneSeconds, 120) / slotSeconds) * slotSeconds);
            Ft8Transmitter *tone = new Ft8Transmitter(profile.modeName, 48000, txHz, tuneSeconds, true);
            if (!tone->generationSucceeded()) {
                delete tone;
                return nullptr;
            }
            return std::unique_ptr<TxModulator>(tone);
        }

        if (!profile.interoperableCoreAvailable) {
            return nullptr;
        }

        auto modulator = std::move(m_pendingFt8PreparedModulator);
        if (!modulator) return nullptr;
        auto *ft = static_cast<Ft8Transmitter *>(modulator.get());
        ft->setPlaybackWindow(m_pendingFt8TxPlan.slotBoundaryUtcMs + m_pendingFt8TxPlan.audioTargetDelayMs,
            m_pendingFt8TxPlan.slotBoundaryUtcMs + profile.slotMs - kFtSlotEndGuardMs,
            m_pendingFt8TxPlan.latePartial || m_pendingFt8TxPlan.operatorRequested,
            m_pendingFt8TxPlan.latePartial || m_pendingFt8TxPlan.operatorRequested);
        return modulator;
    }

    return nullptr;
}

void MainWindow::updateTxPreview()
{
    if (m_lblTxMode == nullptr || m_lblTxImageName == nullptr) {
        return;
    }

    const QString modeName = ui->cmbMode->currentText();

    if (modeName == WeatherFaxDecoder::modeName()) {
        m_lblTxMode->setText(QString("WEFAX TX: %1 LPM, %2/%3 Hz")
                                 .arg(ui->cmbFaxLpm->currentText())
                                 .arg(ui->spinFaxBlackHz->value())
                                 .arg(ui->spinFaxWhiteHz->value()));

        if (!m_txSourceImage.isNull() && m_txImageOwnerMode == modeName) {
            m_txPreparedImage = WeatherFaxTransmitter::prepareImage(m_txSourceImage, 800);
        } else {
            m_txPreparedImage = QImage();
        }
    } else if (modeName == SstvDecoder::modeName()) {
        m_lblTxMode->setText(
            uiText("sstv_tx_mode", "SSTV TX: %1").arg(ui->cmbSstvMode->currentText()));

        if (!m_txSourceImage.isNull() && m_txImageOwnerMode == modeName) {
            m_txPreparedImage = SstvTransmitter::prepareImage(m_txSourceImage,
                                                              ui->cmbSstvMode->currentText());
            if (m_lblSstvTxPreview != nullptr) {
                m_lblSstvTxPreview->setPixmap(QPixmap::fromImage(m_txPreparedImage).scaled(
                                                    m_lblSstvTxPreview->size(),
                                                    Qt::KeepAspectRatio,
                                                    Qt::SmoothTransformation));
                m_lblSstvTxPreview->setText(QString());
            }
        }
    } else if (modeName == RttyDecoder::modeName()) {
        const int mark = m_spinRttyMarkHz != nullptr ? m_spinRttyMarkHz->value() : 2125;
        const int shift = m_spinRttyShiftHz != nullptr ? m_spinRttyShiftHz->value() : 170;
        const double baud = m_spinRttyBaud != nullptr ? m_spinRttyBaud->value() : 45.45;
        m_lblTxMode->setText(QString("RTTY TX: %1 baud, %2/%3 Hz")
                                 .arg(baud, 0, 'f', 2)
                                 .arg(mark)
                                 .arg(mark + shift));
        m_txPreparedImage = QImage();
    } else if (modeName == Bpsk31Decoder::modeName()) {
        const int tone = m_spinBpsk31ToneHz != nullptr ? m_spinBpsk31ToneHz->value() : 1000;
        const QString variant = (m_cmbBpsk31Variant != nullptr) ? m_cmbBpsk31Variant->currentData().toString() : QString("BPSK31");
        m_lblTxMode->setText(QString("%1 TX: %2 Hz").arg(variant.isEmpty() ? QString("BPSK31") : variant).arg(tone));
        m_txPreparedImage = QImage();
    } else if (modeName == MfskDecoder::modeName()) {
        const int center = m_spinMfskCenterHz != nullptr ? m_spinMfskCenterHz->value() : 1000;
        const QString variant = (m_cmbMfskVariant != nullptr) ? m_cmbMfskVariant->currentData().toString() : QString("MFSK16");
        m_lblTxMode->setText(M3I18n::text(QStringLiteral("%1 TX: center %2 Hz")).arg(variant.isEmpty() ? QString("MFSK16") : variant).arg(center));
        const QString text = (m_txtMfskTx != nullptr) ? m_txtMfskTx->toPlainText() : QString();
        m_txPreparedImage = MfskTransmitter::previewTextImage(text, MfskDecoder::variantFromKey(variant));
    } else if (modeName == HellschreiberDecoder::modeName()) {
        const int tone = m_spinHellToneHz != nullptr ? m_spinHellToneHz->value() : 1000;
        const double columnRate = m_spinHellColumnRate != nullptr ? m_spinHellColumnRate->value() : 17.5;
        const HellschreiberDecoder::Variant variant = (m_cmbHellVariant != nullptr)
                                                         ? HellschreiberDecoder::variantFromKey(m_cmbHellVariant->currentData().toString())
                                                         : HellschreiberDecoder::Variant::FeldHell;
        m_lblTxMode->setText(M3I18n::text(QStringLiteral("%1 TX: %2 Hz, %3 col/s"))
                                 .arg(HellschreiberDecoder::variantName(variant))
                                 .arg(tone)
                                 .arg(columnRate, 0, 'f', 2));
        /* Hell TX no longer opens a separate preview page.  The actual local TX
         * echo is appended in red to the same paper when TX starts.
         */
        m_txPreparedImage = QImage();
    } else if (modeName == JttyDecoder::modeName()) {
        m_lblTxMode->setText(M3I18n::text(QStringLiteral("JTTY TX: %1 Hz")).arg(m_spinJttyTxToneHz != nullptr ? m_spinJttyTxToneHz->value() : 1500));
        m_txPreparedImage = QImage();
    } else if (modeName == CwDecoder::modeName()) {
        const int tone = m_spinCwToneHz != nullptr ? m_spinCwToneHz->value() : 700;
        const int wpm = m_spinCwTxWpm != nullptr ? m_spinCwTxWpm->value() : 20;
        m_lblTxMode->setText(QString("CW TX: %1 Hz, %2 WPM").arg(tone).arg(wpm));
        const QString text = (m_txtCwTx != nullptr) ? m_txtCwTx->toPlainText() : QString();
        m_txPreparedImage = CwTransmitter::previewTextImage(text);
    } else if (Msk144Mode::isMode(modeName)) {
        const int period = (m_cmbMsk144Period != nullptr) ? m_cmbMsk144Period->currentData().toInt() : 15;
        const int rx = (m_spinMsk144RxFreq != nullptr) ? m_spinMsk144RxFreq->value() : 1500;
        const int tx = (m_spinMsk144TxFreq != nullptr) ? m_spinMsk144TxFreq->value() : 1500;
        m_lblTxMode->setText(
            M3I18n::text(QStringLiteral("MSK144: RX %1 Hz, TX %2 Hz, %3 s"))
                .arg(rx).arg(tx).arg(period) + weakSignalSplitLabel(tx));
        m_txPreparedImage = QImage();
    } else if (Q65Mode::isFamilyMode(modeName)) {
        const int period = (m_cmbQ65Period != nullptr) ? m_cmbQ65Period->currentData().toInt() : 60;
        const int rx = (m_spinQ65RxFreq != nullptr) ? m_spinQ65RxFreq->value() : 1500;
        const int tx = (m_spinQ65TxFreq != nullptr) ? m_spinQ65TxFreq->value() : 1500;
        m_lblTxMode->setText(
            M3I18n::text(QStringLiteral("%1: RX %2 Hz, TX %3 Hz, %4 s"))
                .arg(Q65Mode::modeName(currentQ65Submode())).arg(rx).arg(tx).arg(period) + weakSignalSplitLabel(tx));
        m_txPreparedImage = QImage();
    } else if (Js8Mode::isMode(modeName)) {
        const Js8Mode::Submode submode = currentJs8Submode();
        m_lblTxMode->setText(
            M3I18n::text(QStringLiteral("%1: RX %2 Hz, TX %3 Hz, %4 s"))
                .arg(QStringLiteral("JS8 ") + Js8Mode::submodeName(submode))
                .arg(m_spinJs8RxFreq != nullptr ? m_spinJs8RxFreq->value() : 1500)
                .arg(m_spinJs8TxFreq != nullptr ? m_spinJs8TxFreq->value() : 1500)
                .arg(Js8Mode::parameters(submode).periodSeconds));
        m_txPreparedImage = QImage();
    } else if (Ft8Mode::isFamilyMode(modeName)) {
        const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
        const int rx = m_spinFt8RxFreq != nullptr ? m_spinFt8RxFreq->value() : 1500;
        const int tx = m_spinFt8TxFreq != nullptr ? m_spinFt8TxFreq->value() : 1500;
        int rfShiftHz = 0;
        const int actualAudioHz = ftEffectiveTxAudioFrequency(tx, &rfShiftHz);
        const QString split = ftSplitOperationKey();
        if (split == QStringLiteral("none")) {
            m_lblTxMode->setText(QString("%1: RX %2 Hz, TX %3 Hz, %4")
                                     .arg(profile.shortLabel)
                                     .arg(rx)
                                     .arg(tx)
                                     .arg(profile.interoperableCoreAvailable ? M3I18n::text(QStringLiteral("MSHV TX/RX core")) : M3I18n::text(QStringLiteral("core unavailable"))));
        } else {
            const QString splitName = split == QStringLiteral("rig") ? QStringLiteral("Rig") : QStringLiteral("Fake It");
            m_lblTxMode->setText(QString("%1: RX %2 Hz, TX %3 Hz -> AF %4 Hz, Split %5 (%6 Hz CAT)")
                                     .arg(profile.shortLabel)
                                     .arg(rx)
                                     .arg(tx)
                                     .arg(actualAudioHz)
                                     .arg(splitName)
                                     .arg(rfShiftHz));
        }
        m_txPreparedImage = QImage();
    } else {
        m_lblTxMode->setText(M3I18n::text(QStringLiteral("TX mode unavailable")));
        m_txPreparedImage = QImage();
    }

    if (modeName == RttyDecoder::modeName()) {
        const int chars = (m_txtRttyTx != nullptr) ? m_txtRttyTx->toPlainText().size() : 0;
        m_lblTxImageName->setText(M3I18n::text(QStringLiteral("%1 text: %2 char(s)")).arg(QStringLiteral("RTTY")).arg(chars));
    } else if (modeName == Bpsk31Decoder::modeName()) {
        const int chars = (m_txtBpsk31Tx != nullptr) ? m_txtBpsk31Tx->toPlainText().size() : 0;
        m_lblTxImageName->setText(M3I18n::text(QStringLiteral("%1 text: %2 char(s)")).arg(QStringLiteral("PSK")).arg(chars));
    } else if (modeName == MfskDecoder::modeName()) {
        const int chars = (m_txtMfskTx != nullptr) ? m_txtMfskTx->toPlainText().size() : 0;
        const QString variant = (m_cmbMfskVariant != nullptr) ? m_cmbMfskVariant->currentData().toString() : QString("MFSK16");
        m_lblTxImageName->setText(M3I18n::text(QStringLiteral("%1 text: %2 char(s)")).arg(variant.isEmpty() ? QString("MFSK16") : variant).arg(chars));
    } else if (modeName == HellschreiberDecoder::modeName()) {
        const int chars = (m_txtHellTx != nullptr) ? m_txtHellTx->toPlainText().size() : 0;
        const HellschreiberDecoder::Variant variant = (m_cmbHellVariant != nullptr)
                                                         ? HellschreiberDecoder::variantFromKey(m_cmbHellVariant->currentData().toString())
                                                         : HellschreiberDecoder::Variant::FeldHell;
        m_lblTxImageName->setText(M3I18n::text(QStringLiteral("%1 text: %2 char(s)"))
                                      .arg(HellschreiberDecoder::variantName(variant))
                                      .arg(chars));
    } else if (modeName == JttyDecoder::modeName()) {
        m_lblTxImageName->setText(M3I18n::text(QStringLiteral("JTTY text: %1 char(s)")).arg(m_txtJttyTx != nullptr ? m_txtJttyTx->toPlainText().size() : 0));
    } else if (modeName == CwDecoder::modeName()) {
        const int chars = (m_txtCwTx != nullptr) ? m_txtCwTx->toPlainText().size() : 0;
        m_lblTxImageName->setText(M3I18n::text(QStringLiteral("%1 text: %2 char(s)")).arg(QStringLiteral("CW")).arg(chars));
    } else if (Msk144Mode::isMode(modeName)) {
        QString msg;
        const int row = (m_tableMsk144TxMessages != nullptr) ? qMax(0, m_tableMsk144TxMessages->currentRow()) : 0;
        if (m_tableMsk144TxMessages != nullptr && row < m_tableMsk144TxMessages->rowCount() && m_tableMsk144TxMessages->item(row, 1) != nullptr) {
            msg = m_tableMsk144TxMessages->item(row, 1)->text();
        }
        m_lblTxImageName->setText(msg.trimmed().isEmpty() ? M3I18n::text(QStringLiteral("%1: no TX message selected")).arg(QStringLiteral("MSK144"))
                                                          : M3I18n::text(QStringLiteral("%1 selected: %2")).arg(QStringLiteral("MSK144"), msg.left(48)));
    } else if (Q65Mode::isFamilyMode(modeName)) {
        QString msg;
        const int row = (m_tableQ65TxMessages != nullptr) ? qMax(0, m_tableQ65TxMessages->currentRow()) : 0;
        if (m_tableQ65TxMessages != nullptr && row < m_tableQ65TxMessages->rowCount() && m_tableQ65TxMessages->item(row, 1) != nullptr) {
            msg = m_tableQ65TxMessages->item(row, 1)->text();
        }
        m_lblTxImageName->setText(msg.trimmed().isEmpty() ? M3I18n::text(QStringLiteral("%1: no TX message selected")).arg(QStringLiteral("Q65"))
                                                          : M3I18n::text(QStringLiteral("%1 selected: %2")).arg(Q65Mode::modeName(currentQ65Submode()), msg.left(48)));
    } else if (Js8Mode::isMode(modeName)) {
        m_lblTxImageName->setText(m_js8PendingText.isEmpty() ? M3I18n::text(QStringLiteral("JS8: no message queued"))
                                                              : QStringLiteral("JS8: %1").arg(m_js8PendingText.left(48)));
    } else if (Ft8Mode::isFamilyMode(modeName)) {
        const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
        const QString msg = selectedFt8TxMessage();
        m_lblTxImageName->setText(msg.isEmpty() ? M3I18n::text(QStringLiteral("%1: no TX message selected")).arg(profile.shortLabel)
                                                 : M3I18n::text(QStringLiteral("%1 selected: %2")).arg(profile.shortLabel, msg.left(48)));
    } else if (m_txSourceImage.isNull() || m_txImageOwnerMode != modeName) {
        m_lblTxImageName->setText(M3I18n::text(QStringLiteral("No TX image loaded")));
        if (!m_rxRunning && !m_txRunning && m_faxImageWidget != nullptr) {
            m_faxImageWidget->clearTransmitProgress();
        }
    } else {
        QFileInfo info(m_txImageFileName);
        m_lblTxImageName->setText(QString("%1 → %2x%3")
                                      .arg(info.fileName())
                                      .arg(m_txPreparedImage.width())
                                      .arg(m_txPreparedImage.height()));

        if (!m_rxRunning && !m_txRunning && m_faxImageWidget != nullptr) {
            m_faxImageWidget->clearTransmitProgress();
            m_faxImageWidget->setImage(m_txPreparedImage);
        }
    }

    updateTxControlState();
}

void MainWindow::updateTxControlState()
{
    updateQuickBandButtons();   // no QSY buttons while transmitting
    updateTuneButton();
    if (m_btnLoadTxImage == nullptr ||
        m_btnStartImageTx == nullptr ||
        m_btnStopImageTx == nullptr ||
        m_progressTx == nullptr) {
        return;
    }

    const bool txBusy=m_txRunning || m_txPreparationPending || m_cwKeyReleaseFailed;
    const QString modeName = ui->cmbMode->currentText();
    const bool rttyMode = modeName == RttyDecoder::modeName();
    const bool bpskMode = modeName == Bpsk31Decoder::modeName();
    const bool mfskMode = modeName == MfskDecoder::modeName();
    const bool hellMode = modeName == HellschreiberDecoder::modeName();
    const bool cwMode = modeName == CwDecoder::modeName();
    const bool sstvMode = modeName == SstvDecoder::modeName();
    const bool ft8Mode = Ft8Mode::isFamilyMode(modeName);
    const bool radioTelescopeMode = RadioTelescopeMode::isMode(modeName);
    const bool msk144Mode = Msk144Mode::isMode(modeName);
    const bool q65Mode = Q65Mode::isFamilyMode(modeName);
    const bool js8Mode = Js8Mode::isMode(modeName);
    const bool jttyMode = modeName == JttyDecoder::modeName();
    const bool textMode = rttyMode || bpskMode || mfskMode || jttyMode || cwMode || hellMode || msk144Mode || q65Mode || js8Mode;
    const bool rxOnlyTextMode = ft8Mode || radioTelescopeMode || WsprMode::isMode(modeName);
    const bool hasImage = !m_txSourceImage.isNull() && m_txImageOwnerMode == modeName;
    const bool hasRttyText = rttyMode && m_txtRttyTx != nullptr && !m_txtRttyTx->toPlainText().trimmed().isEmpty();
    const bool hasBpskText = bpskMode && m_txtBpsk31Tx != nullptr && !m_txtBpsk31Tx->toPlainText().trimmed().isEmpty();
    const bool hasMfskText = mfskMode && m_txtMfskTx != nullptr && !m_txtMfskTx->toPlainText().trimmed().isEmpty();
    const bool hasCwText = cwMode && m_txtCwTx != nullptr && !m_txtCwTx->toPlainText().trimmed().isEmpty();
    const bool hasHellText = hellMode && m_txtHellTx != nullptr && !m_txtHellTx->toPlainText().trimmed().isEmpty();
    const bool hasMskMessage = msk144Mode && m_tableMsk144TxMessages != nullptr && m_tableMsk144TxMessages->rowCount() > 0;
    const bool hasQ65Message = q65Mode && m_tableQ65TxMessages != nullptr && m_tableQ65TxMessages->rowCount() > 0;
    const bool hasJs8Message = js8Mode && !m_js8PendingFrames.isEmpty();
    const bool hasSource = textMode ? (jttyMode || hasRttyText || hasBpskText || hasMfskText || hasCwText || hasHellText || hasMskMessage || hasQ65Message || hasJs8Message) : hasImage;
    const bool canStartTx = textMode
                                ? (hasSource && !txBusy && !m_nativeWeakSignalTxPending && !m_offlineAnalysisActive)
                                : (hasSource && !txBusy && !m_offlineAnalysisActive);   // U-035: RX no longer blocks

    if (m_grpTxImage != nullptr) {
        // Keep the image-TX panel visually compact; the surrounding Mode tab
        // already identifies the current modem, so no extra group title is needed.
        m_grpTxImage->setTitle(QString());
        m_grpTxImage->setVisible(!textMode && !rxOnlyTextMode);
    }

    m_btnLoadTxImage->setVisible(!textMode && !rxOnlyTextMode);
    m_btnLoadTxImage->setEnabled(!txBusy && !textMode && !rxOnlyTextMode);
    if (m_btnSstvEditor != nullptr) {
        m_btnSstvEditor->setVisible(sstvMode);
        m_btnSstvEditor->setEnabled(sstvMode && !txBusy);
    }
    if (m_lblSstvTxPreview != nullptr) {
        m_lblSstvTxPreview->setVisible(sstvMode && hasImage);
    }
    if (m_editSstvTxCall != nullptr) {
        m_editSstvTxCall->setVisible(sstvMode);
        m_editSstvTxName->setVisible(sstvMode);
        m_editSstvTxQth->setVisible(sstvMode);
        m_editSstvTxReport->setVisible(sstvMode);
        if (m_lblSstvTxCall != nullptr) m_lblSstvTxCall->setVisible(sstvMode);
        if (m_lblSstvTxName != nullptr) m_lblSstvTxName->setVisible(sstvMode);
        if (m_lblSstvTxQth != nullptr) m_lblSstvTxQth->setVisible(sstvMode);
        if (m_lblSstvTxInfo != nullptr) m_lblSstvTxInfo->setVisible(sstvMode);
    }
    js8SyncSendButton();
    m_btnStartImageTx->setVisible(!textMode && !rxOnlyTextMode);
    m_btnStartImageTx->setText(sstvMode ? uiText("button.sendSstv", "Send SSTV") : uiText("button.startImageTx", "Start image TX"));
    m_btnStartImageTx->setEnabled(!textMode && !rxOnlyTextMode && canStartTx);
    {   // U-035: a disabled send button says why (the help text otherwise)
        QString why;
        if (m_offlineAnalysisActive) why = uiText("image_tx_blocked_wav", "Not available: WAV analysis is running.");
        else if (txBusy) why = uiText("image_tx_blocked_busy", "Not available: a transmission is running or being prepared; Stop ends it.");
        else if (!hasImage) why = uiText("image_tx_blocked_noimage", "Not available: load an image first (SSTV: or use the editor).");
        const QString tip = why.isEmpty()
            ? uiText("image_tx_help", "Transmits the loaded image with the active mode settings. A running RX pauses for the transmission and starts again afterwards; Stop ends it.")
            : why;
        if (m_btnStartImageTx->toolTip() != tip) { m_btnStartImageTx->setToolTip(tip); m_btnStartImageTx->setStatusTip(tip); }
    }
    m_btnStopImageTx->setVisible(false);   // B 18.12.: the transport "■ Stop" is the only Stop, also for images
    if (ui->btnTxTone != nullptr) {
        // TX design 16.12.: "Stop" for every mode, always usable (also with an armed slot, an unconfirmed PTT/CW KEY
        // or a PTT test); it never starts anything.
        ui->btnTxTone->setText(uiText("button.transport_stop", "■ Stop"));
        ui->btnTxTone->setEnabled(true);
    }

    const bool nativeWeakSignalConfigurable =
        !txBusy && !m_nativeWeakSignalTxPending && !m_offlineAnalysisActive;
    for (QWidget *control : {
             static_cast<QWidget *>(m_cmbMsk144Period),
             static_cast<QWidget *>(m_spinMsk144RxFreq),
             static_cast<QWidget *>(m_spinMsk144TxFreq),
             static_cast<QWidget *>(m_cmbMsk144FrequencyTolerance),
             static_cast<QWidget *>(m_chkMsk144ShortMessages),
             static_cast<QWidget *>(m_chkMsk144Swl),
             static_cast<QWidget *>(m_chkMsk144Contest),
             static_cast<QWidget *>(m_chkMsk144TxFirst),
             static_cast<QWidget *>(m_editMsk144DxCall),
             static_cast<QWidget *>(m_editMsk144DxGrid),
             static_cast<QWidget *>(m_cmbQ65Submode),
             static_cast<QWidget *>(m_cmbQ65Period),
             static_cast<QWidget *>(m_cmbQ65DecodeDepth),
             static_cast<QWidget *>(m_spinQ65RxFreq),
             static_cast<QWidget *>(m_spinQ65TxFreq),
             static_cast<QWidget *>(m_spinQ65DfTolerance),
             static_cast<QWidget *>(m_chkQ65AverageDecode),
             static_cast<QWidget *>(m_chkQ65AutoClearAvg),
             static_cast<QWidget *>(m_chkQ65SingleDecode),
             static_cast<QWidget *>(m_chkQ65ApDecode),
             static_cast<QWidget *>(m_chkQ65MaxDrift),
             static_cast<QWidget *>(m_chkQ65EmeDelay),
             static_cast<QWidget *>(m_chkQ65TxFirst),
             static_cast<QWidget *>(m_editQ65DxCall),
             static_cast<QWidget *>(m_editQ65DxGrid),
             static_cast<QWidget *>(m_tableMsk144TxMessages),
             static_cast<QWidget *>(m_btnMsk144Tx),
             static_cast<QWidget *>(m_btnMsk144GenerateStd),
             static_cast<QWidget *>(m_btnQ65Tx),
             static_cast<QWidget *>(m_btnQ65GenerateStd),
             static_cast<QWidget *>(m_tableQ65TxMessages)}) {
        if (control != nullptr) control->setEnabled(nativeWeakSignalConfigurable);
    }

    if (m_btnRttySend != nullptr) {
        m_btnRttySend->setText(txBusy && rttyMode ? QString::fromUtf8("■") : QString::fromUtf8("➤"));
        m_btnRttySend->setToolTip(M3I18n::text(txBusy && rttyMode ? QStringLiteral("Stop the current RTTY transmission.") : QStringLiteral("Transmit the text typed in the input box.")));
        m_btnRttySend->setEnabled(rttyMode && (txBusy || (hasRttyText && !m_offlineAnalysisActive)));
    }

    if (m_btnBpsk31Send != nullptr) {
        m_btnBpsk31Send->setText(txBusy && bpskMode ? QString::fromUtf8("■") : QString::fromUtf8("➤"));
        m_btnBpsk31Send->setToolTip(M3I18n::text(txBusy && bpskMode ? QStringLiteral("Stop the current PSK transmission.") : QStringLiteral("Transmit the text typed in the input box.")));
        m_btnBpsk31Send->setEnabled(bpskMode && (txBusy || (hasBpskText && !m_offlineAnalysisActive)));
    }

    if (m_btnMfskSend != nullptr) {
        m_btnMfskSend->setText(txBusy && mfskMode ? QString::fromUtf8("■") : QString::fromUtf8("➤"));
        m_btnMfskSend->setToolTip(M3I18n::text(txBusy && mfskMode ? QStringLiteral("Stop the current MFSK transmission.") : QStringLiteral("Transmit the MFSK text typed in the input box.")));
        m_btnMfskSend->setEnabled(mfskMode && (txBusy || (hasMfskText && !m_offlineAnalysisActive)));
    }

    updateJttyTxControls(txBusy);

    if (m_btnCwTxSettings) m_btnCwTxSettings->setEnabled(!txBusy && !m_cwKeyReleaseFailed && !m_offlineAnalysisActive);
    if (m_btnCwSend != nullptr) {
        m_btnCwSend->setText(txBusy && cwMode ? QString::fromUtf8("■") : QString::fromUtf8("➤"));
        m_btnCwSend->setToolTip(M3I18n::text(txBusy && cwMode ? QStringLiteral("Stop the current CW transmission.") : QStringLiteral("Transmit the CW text typed in the input box.")));
        m_btnCwSend->setEnabled(cwMode && (txBusy || (hasCwText && !m_offlineAnalysisActive)));
    }

    if (m_btnHellSend != nullptr) {
        m_btnHellSend->setText(txBusy && hellMode ? QString::fromUtf8("■") : QString::fromUtf8("➤"));
        m_btnHellSend->setToolTip(M3I18n::text(txBusy && hellMode ? QStringLiteral("Stop the current Hellschreiber transmission.") : QStringLiteral("Transmit the Hellschreiber text typed in the input box.")));
        m_btnHellSend->setEnabled(hellMode && (txBusy || (hasHellText && !m_offlineAnalysisActive)));
    }

    for (QPushButton *button : m_rttyMacroButtons) {
        if (button != nullptr) {
            button->setEnabled(rttyMode && !txBusy && !m_offlineAnalysisActive);
        }
    }

    for (QPushButton *button : m_bpsk31MacroButtons) {
        if (button != nullptr) {
            button->setEnabled(bpskMode && !txBusy && !m_offlineAnalysisActive);
        }
    }

    for (QPushButton *button : m_mfskMacroButtons) {
        if (button != nullptr) {
            button->setEnabled(mfskMode && !txBusy && !m_offlineAnalysisActive);
        }
    }

    for (QPushButton *button : m_cwMacroButtons) {
        if (button != nullptr) {
            button->setEnabled(cwMode && !txBusy && !m_offlineAnalysisActive);
        }
    }

    for (QPushButton *button : m_hellMacroButtons) {
        if (button != nullptr) {
            button->setEnabled(hellMode && !txBusy && !m_offlineAnalysisActive);
        }
    }

    if (!txBusy && m_progressTx->value() == 100) {
        updateFt8TxBannerUi();
        return;
    }

    if (!txBusy && !hasSource) {
        m_progressTx->setValue(0);
    }
    updateFt8TxBannerUi();
}

QString MainWindow::selectedAudioOutputName() const
{
    if (!m_settings.audioOutputName.trimmed().isEmpty()) {
        return m_settings.audioOutputName;
    }

    const QString backendName = ui->cmbAudioOutput->currentData().toString();

    if (!backendName.isEmpty()) {
        return backendName;
    }

    return "default";
}

QString MainWindow::selectedAudioOutputLabel() const
{
    const QString backendName = selectedAudioOutputName();
    int index = ui->cmbAudioOutput->findData(backendName);
    if (index < 0) index = ui->cmbAudioOutput->findText(backendName);

    if (index >= 0) {
        return ui->cmbAudioOutput->itemText(index);
    }

    if (backendName == "default") {
        return "Default";
    }

    return backendName;
}

void MainWindow::loadTxImage()
{
    if (m_txRunning) {
        appendLog("Load TX image blocked: TX is active.", M3::LogLevel::Error);
        return;
    }

    const QString fileName = QFileDialog::getOpenFileName(
        this,
        M3I18n::text(QStringLiteral("Load image for TX")),
        QDir::homePath(),
        M3I18n::text(QStringLiteral("Images (*.png *.jpg *.jpeg *.bmp);;All files (*)"))
        );

    if (fileName.isEmpty()) {
        return;
    }

    QImageReader reader(fileName);
    reader.setAutoTransform(true);

    const QImage image = reader.read();

    if (image.isNull()) {
        QMessageBox::warning(this,
                             M3I18n::text(QStringLiteral("Load TX image failed")),
                             M3I18n::text(QStringLiteral("Unable to load the selected image file.")));
        appendLog("TX image load failed: " + reader.errorString(), M3::LogLevel::Error);
        return;
    }

    m_txSourceImage = image.convertToFormat(QImage::Format_RGB32);
    m_txImageOwnerMode = (ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QString();
    if (ui->cmbMode != nullptr && ui->cmbMode->currentText() == SstvDecoder::modeName()) {
        m_sstvEditorProject.clear();
        m_sstvTxBaseImage = m_txSourceImage;
    }
    m_txImageFileName = fileName;
    m_progressTx->setValue(0);

    if (ui->cmbMode != nullptr && ui->cmbMode->currentText() == SstvDecoder::modeName()) {
        updateSstvTxPreparedImage();
    } else {
        updateTxPreview();
    }
    appendLog("TX image loaded: " + fileName);
}

void MainWindow::startImageTx()
{
    if (m_cwKeyReleaseFailed) { appendLog("TX blocked: CW KEY release was not confirmed. Press Stop to retry release.", M3::LogLevel::Safety); return; }
    if (m_directPttReleaseFailed) {
        appendLog(uiText("ptt_serial_release_failed", "Serial PTT release failed. Further TX is blocked. Press Stop to retry."), M3::LogLevel::Safety);
        return;
    }
    if (m_txPreparationPending) return;
    if (m_catCommand->busy()) {
        appendLog("TX blocked: CAT/PTT recovery is still in progress. Retry after it completes.", M3::LogLevel::Safety);
        return;
    }
    if (m_ftSplitRestoreFailed || m_catCommand->faulted()) {
        appendLog("TX blocked: CAT/PTT release was not confirmed. Press Stop to retry recovery.", M3::LogLevel::Safety);
        return;
    }
    if (m_shutdownInProgress || m_runtimeShutdownComplete) {
        return;
    }

    if (m_txRunning) {
        appendLog("TX already running.");
        return;
    }

    if (m_offlineAnalysisActive) {
        appendLog("TX blocked: WAV analysis is active.", M3::LogLevel::Error);
        return;
    }

    const QString activeModeName = ui->cmbMode->currentText();
    if (!ensureStationIdentityForTx(activeModeName.trimmed().isEmpty() ? QStringLiteral("TX") : activeModeName)) {
        return;
    }
    if (!confirmTxBand(activeModeName)) {
        return;
    }

    const bool rttyMode = activeModeName == RttyDecoder::modeName();
    const bool bpskMode = activeModeName == Bpsk31Decoder::modeName();
    const bool mfskMode = activeModeName == MfskDecoder::modeName();
    const bool jttyMode = activeModeName == JttyDecoder::modeName();
    const bool hellMode = activeModeName == HellschreiberDecoder::modeName();
    const bool cwMode = activeModeName == CwDecoder::modeName();
    const bool ft8Mode = Ft8Mode::isFamilyMode(activeModeName);
    const bool msk144Mode = Msk144Mode::isMode(activeModeName);
    const bool q65Mode = Q65Mode::isFamilyMode(activeModeName);
    const bool js8Mode = Js8Mode::isMode(activeModeName);
    const bool wsprMode = WsprMode::isMode(activeModeName);
    // Tune (any mode): a carrier, handled like text TX (pause RX, resume).
    const bool tuneTx = std::exchange(m_tuneTxRequested, false);
    const bool textMode = tuneTx || rttyMode || bpskMode || mfskMode || jttyMode || cwMode || hellMode || ft8Mode || msk144Mode || q65Mode || js8Mode || wsprMode;

    const bool liveRxRunning = m_rxStartPending || m_rxRunning ||
                               (m_audioEngine != nullptr && m_audioEngine->isRunning());


    if (rttyMode) {
        resetRttyTxScopeState();
    }

    if (!tuneTx) {   // mode content checks do not apply to a tune carrier
        if (!textMode && m_txSourceImage.isNull()) {
            QMessageBox::information(this,
                                     M3I18n::text(QStringLiteral("Image TX")),
                                     M3I18n::text(QStringLiteral("Load an image before starting TX.")));
            return;
        }

        if (rttyMode && (m_rttyTxOverrideText.isNull() ? (m_txtRttyTx == nullptr || m_txtRttyTx->toPlainText().trimmed().isEmpty()) : m_rttyTxOverrideText.trimmed().isEmpty())) {
            QMessageBox::information(this,
                                     QStringLiteral("RTTY TX"),
                                     M3I18n::text(QStringLiteral("Enter or load text before starting RTTY TX.")));
            return;
        }

        if (bpskMode && (m_txtBpsk31Tx == nullptr || m_txtBpsk31Tx->toPlainText().trimmed().isEmpty())) {
            QMessageBox::information(this,
                                     QStringLiteral("PSK TX"),
                                     M3I18n::text(QStringLiteral("Enter or load text before starting PSK TX.")));
            return;
        }

        if (mfskMode && (m_txtMfskTx == nullptr || m_txtMfskTx->toPlainText().trimmed().isEmpty())) {
            QMessageBox::information(this,
                                     QStringLiteral("MFSK TX"),
                                     M3I18n::text(QStringLiteral("Enter or load text before starting MFSK TX.")));
            return;
        }

        if (jttyMode && !m_jttyTxActive) return;   // only through startJttyTx(), which prepares the text

        if (cwMode && (m_txtCwTx == nullptr || m_txtCwTx->toPlainText().trimmed().isEmpty())) {
            QMessageBox::information(this,
                                     QStringLiteral("CW TX"),
                                     M3I18n::text(QStringLiteral("Enter or load text before starting CW TX.")));
            return;
        }

        if (cwMode && m_settings.cwTxMethod == "serial_key") {
            startCwSerialTransmission(m_txtCwTx->toPlainText());
            return;
        }

        if (hellMode && (m_txtHellTx == nullptr || m_txtHellTx->toPlainText().trimmed().isEmpty())) {
            QMessageBox::information(this,
                                     QStringLiteral("Hellschreiber TX"),
                                     M3I18n::text(QStringLiteral("Enter or load text before starting Hellschreiber TX.")));
            return;
        }

        if (ft8Mode && !m_pendingFt8TxPlan.tune && m_pendingFt8TxPlan.message.trimmed().isEmpty()) {
            const Ft8Mode::Profile profile = Ft8Mode::profileForMode(activeModeName);
            QMessageBox::information(this,
                                     profile.shortLabel + QStringLiteral(" TX"),
                                     uiText("ft8_select_message_before_tx", "Select or generate an FT8 message before starting TX."));
            return;
        }

        if (msk144Mode) {
            if (m_tableMsk144TxMessages == nullptr || m_tableMsk144TxMessages->rowCount() == 0) {
                QMessageBox::information(this, QStringLiteral("MSK144 TX"),
                                         M3I18n::text(QStringLiteral("Generate or select an MSK144 message before starting TX.")));
                return;
            }
        }
        if (q65Mode) {
            if (m_tableQ65TxMessages == nullptr || m_tableQ65TxMessages->rowCount() == 0) {
                QMessageBox::information(this, QStringLiteral("Q65 TX"),
                                         M3I18n::text(QStringLiteral("Generate or select a Q65 message before starting TX.")));
                return;
            }
        }

        if (js8Mode && m_js8PendingFrames.isEmpty()) {
            QMessageBox::information(this, QStringLiteral("JS8 TX"),
                                     M3I18n::text(QStringLiteral("Type a message and press Send.")));
            return;
        }

        // WSPR transmits only as a planned beacon period (wsprArmPeriod).
        if (wsprMode && !m_nativeWeakSignalTxBoundaryStart) return;
        if ((msk144Mode || q65Mode || js8Mode) && !m_nativeWeakSignalTxBoundaryStart) {
            scheduleNativeWeakSignalPeriodTx();
            return;
        }
    }

    m_currentTxIsTextMode = textMode;
    // U-035 (B 19.12.): image TX pauses a running RX itself and starts it again afterwards, like the other modes.
    m_returnToRxAfterTx = textMode || liveRxRunning;
    m_txFinishedNaturally = false;

    const bool fastResumeCwRttyTx = liveRxRunning && (rttyMode || cwMode);
    if (fastResumeCwRttyTx) {
        m_fastResumeCwRttyRxPending = true;
        m_fastResumeCwRttyMode = activeModeName;
    }

    QPlainTextEdit *textEditor = rttyMode ? m_txtRttyTx : bpskMode ? m_txtBpsk31Tx :
        mfskMode ? m_txtMfskTx : cwMode ? m_txtCwTx : hellMode ? m_txtHellTx : nullptr;
    const QString textSnapshot = tuneTx ? QString() : rttyMode && !m_rttyTxOverrideText.isNull() ? m_rttyTxOverrideText :
        textEditor ? textEditor->toPlainText() : QString();
    const auto captureStopGeneration = m_txRequestGeneration;
    const bool nativeBoundaryStart = !tuneTx && (msk144Mode || q65Mode || js8Mode || wsprMode) && m_nativeWeakSignalTxBoundaryStart;
    const qint64 nativeBoundaryUtcMs = m_nativeWeakSignalTxBoundaryUtcMs;
    const auto nativeWaveform = std::make_shared<std::unique_ptr<TxModulator>>();
    if (nativeBoundaryStart) *nativeWaveform = std::move(m_nativeWeakSignalPreparedModulator);
    auto continueTransmit = [=] {
        if (captureStopGeneration != m_txRequestGeneration || m_shutdownInProgress ||
            activeModeName != ui->cmbMode->currentText()) return;
        m_txPreparationPending = false;
        if (nativeBoundaryStart && nativeBoundaryUtcMs > 0 &&
            QDateTime::currentMSecsSinceEpoch() > nativeBoundaryUtcMs + 100) {
            const bool resume = m_returnToRxAfterTx;
            m_returnToRxAfterTx = false;
            m_currentTxIsTextMode = false;
            m_nativeWeakSignalPreparedModulator = std::move(*nativeWaveform);
            scheduleNativeWeakSignalPeriodTx();
            if (resume) startRx();
            return;
        }

    if (activeModeName == WeatherFaxDecoder::modeName()) {
        applyWeatherFaxSettings();
    } else if (activeModeName == SstvDecoder::modeName()) {
        applySstvSettings();
    } else if (activeModeName == RttyDecoder::modeName()) {
        if (!fastResumeCwRttyTx) applyRttySettings();
    } else if (activeModeName == Bpsk31Decoder::modeName()) {
        applyBpsk31Settings();
    } else if (activeModeName == MfskDecoder::modeName()) {
        applyMfskSettings();
    } else if (jttyMode) {
        applyJttySettings();
    } else if (activeModeName == CwDecoder::modeName()) {
        if (!fastResumeCwRttyTx) applyCwSettings();
    } else if (activeModeName == HellschreiberDecoder::modeName()) {
        applyHellSettings();
    } else if (Ft8Mode::isFamilyMode(activeModeName)) {
        applyFt8Settings();
    } else if (msk144Mode) {
        applyMsk144Settings();
        if (!tuneTx) setPlainLabel(m_lblMsk144PeriodStatus, QStringLiteral("MSK144 TX: ") + m_tableMsk144TxMessages->property("armedTxText").toString());
    } else if (q65Mode) {
        applyQ65Settings();
        if (!tuneTx) setPlainLabel(m_lblQ65Status, Q65Mode::modeName(currentQ65Submode()) + QStringLiteral(" TX: ") + m_tableQ65TxMessages->property("armedTxText").toString());
    } else if (js8Mode) {
        applyJs8Settings();
    }

    std::unique_ptr<TxModulator> modulator;
    if (nativeBoundaryStart) {
        modulator = std::move(*nativeWaveform);
        if (!modulator) {
            appendLog(M3I18n::text(
                QStringLiteral("Unable to create a transmitter for the active mode.")));
        }
    } else if (tuneTx) {
        const int rate = (m_settings.audioSampleRate == 44100 || m_settings.audioSampleRate == 96000) ? m_settings.audioSampleRate : 48000;
        modulator = std::make_unique<TuneModulator>(tuneToneHz(), rate, double(qBound(5, m_settings.tuneSeconds, 120)));
    } else {
        modulator = buildCurrentTxModulator(textSnapshot);
    }

    if (!modulator) {
        QMessageBox::warning(this,
                             QStringLiteral("TX"),
                             M3I18n::text(QStringLiteral("Unable to create a transmitter for the active mode.")));
        const bool restartRx = m_returnToRxAfterTx;
        m_returnToRxAfterTx = false;
        m_currentTxIsTextMode = false;
        if (restartRx) {
            QTimer::singleShot(m_fastResumeCwRttyRxPending ? 0 : 250, this, [this]() { startRx(); });
        }
        return;
    }

    m_txPreparedImage = modulator->previewImage();

    /* Hellschreiber uses one continuous paper tape.  Do not replace the RX
     * paper with a separate TX preview; successful local TX is appended in red
     * on the same paper after the TX audio path starts.
     */
    if (hellMode) {
        m_txPreparedImage = QImage();
    }

    if (!textMode && m_faxImageWidget != nullptr) {
        m_faxImageWidget->setImage(m_txPreparedImage);
        m_faxImageWidget->setTransmitProgress(0.0);
    }

    if (!fastResumeCwRttyTx) {
        resetDspEngine();
        if (m_waterfallWidget != nullptr && !keepWaterfallHistory(activeModeName)) {
            m_waterfallWidget->clear();
        }
    }

    updateWaterfallMarkers();

    const auto prepared=std::make_shared<std::unique_ptr<TxModulator>>(std::move(modulator));
    const auto generation=m_txRequestGeneration;
    const QString preparedMode=ui->cmbMode->currentText();
    m_txPreparationPending=true;
    updateTxControlState();
    // IC8TEM: Split Operation for MSK144 and Q65, as for FT4/FT8.
    const int weakSignalTxHz = msk144Mode ? (m_spinMsk144TxFreq ? m_spinMsk144TxFreq->value() : 1500)
                                          : (m_spinQ65TxFreq ? m_spinQ65TxFreq->value() : 1500);
    // The band edge check before PTT judges the waveform that is really sent.
    std::optional<M3TxBand::Span> signalRange;
    if (M3TxBand::Span range; *prepared && (*prepared)->occupiedAudioRange(&range.lowHz, &range.highHz)) signalRange = range;
    keyPttForTxWithSplit(msk144Mode || q65Mode, weakSignalTxHz, [=](bool pttKeyed) mutable {
        if (generation != m_txRequestGeneration || m_shutdownInProgress ||
            preparedMode != ui->cmbMode->currentText()) return;
        m_txPreparationPending=false;
        updateTxControlState();
        auto modulator=std::move(*prepared);
    if (!pttKeyed) {
        appendLog("TX aborted: PTT/safety gate did not allow transmission; no audio TX will be generated.", M3::LogLevel::Safety);
        const bool restartRx = m_returnToRxAfterTx;
        m_returnToRxAfterTx = false;
        m_currentTxIsTextMode = false;
        if (restartRx) {
            QTimer::singleShot(m_fastResumeCwRttyRxPending ? 0 : 250, this, [this]() { startRx(); });
        }
        return;
    }

    const QString description = modulator->description();
    const QString outputName = selectedAudioOutputName();
    const QString outputLabel = selectedAudioOutputLabel();

    appendLog("Starting TX: " + description);
    appendLog("Audio output: " + outputLabel);

    m_offlineAnalysisActive = false;
    m_txRunning = true;
    setReceiverRunning(false);
    m_progressTx->setValue(0);

    applyTxLevel();
    if (ft8Mode && m_ftTxWorker != nullptr) {
        m_ftTxWorkerRunning = true;
        m_ftTxActiveRequest=m_ftTxWorker->newRequest();
        appendLog("FT timing: handing prepared waveform to dedicated FT TX worker thread.", M3::LogLevel::Detail);
        const auto owned = std::make_shared<std::unique_ptr<TxModulator>>(std::move(modulator));
        auto *worker = m_ftTxWorker;
        const auto request = m_ftTxActiveRequest;
        QMetaObject::invokeMethod(worker, [worker, outputName, owned, request] {
            worker->startScheduledOutput(outputName, owned->release(), 0, request);
        }, Qt::QueuedConnection);
        return;
    }

    m_pendingTextTxText = textSnapshot;
    m_pendingTextTxMode = activeModeName;
    if (!m_txAudioEngine->startOutput(outputName, std::move(modulator))) {
        m_pendingTextTxText.clear();
        m_pendingTextTxMode.clear();
        unkeyPttAfterTx();
        const bool restartRx = m_returnToRxAfterTx;
        m_txRunning = false;
        m_returnToRxAfterTx = false;
        m_currentTxIsTextMode = false;
        setReceiverRunning(false);
        const QString reason = uiText("tx_audio_start_failed",
                                      "TX audio output could not be started. Check Settings -> Audio/PTT, the selected TX audio device and operating-system audio permissions.");
        appendLog("TX start failed: " + reason, M3::LogLevel::Error);
        showTxBlockedWarning(QStringLiteral("TX"),
                             reason,
                             AppSettingsDialog::InitialPage::AudioPtt,
                             uiText("open_audio_ptt_settings", "Open Audio/PTT settings"));
        if (restartRx) {
            QTimer::singleShot(m_fastResumeCwRttyRxPending ? 0 : 250, this, [this]() { startRx(); });
        }
    } else if (msk144Mode || q65Mode) {
        // A report on air is the one for the log ("Q65-60A TX: K1XYZ DO3BOX -05, 60 s").
        const QString sentText = description.section(QStringLiteral(": "), 1);
        if (const QsoFormWidgets *form = msk144Mode ? m_msk144QsoForm : m_q65QsoForm;
            form != nullptr && M3QsoReport::parties(sentText.section(QLatin1Char(','), 0, 0)).to == form->callsign->text().trimmed().toUpper())
            M3QsoReport::keep(form->rstSent, M3QsoReport::inText(sentText.section(QLatin1Char(','), 0, 0)));
    }
    }, signalRange);
    };
    if (liveRxRunning && m_audioEngine != nullptr) {
        m_preserveTextTerminalOnNextRx = true;
        m_txPreparationPending = true;
        updateTxControlState();
        appendLog(textMode ? QStringLiteral("Pausing RX for text TX.") : QStringLiteral("Pausing RX for image TX."));
        requestAudioInputStop(std::move(continueTransmit));
    } else {
        continueTransmit();
    }

}

qint64 MainWindow::pendingFt8AudioStartDeadlineUtcMs() const
{
    if (m_pendingFt8TxPlan.tune || m_pendingFt8TxPlan.slotBoundaryUtcMs <= 0) return 0;
    const auto profile = Ft8Mode::profileForMode(ui->cmbMode->currentText());
    const int latest = (m_pendingFt8TxPlan.latePartial || m_pendingFt8TxPlan.operatorRequested)
        ? latestFtManualPartialStartMs(profile)
        : M3FtTiming::latestFullFrameStartMs(profile.slotMs, profile.signalMs);
    return m_pendingFt8TxPlan.slotBoundaryUtcMs + latest;
}

void MainWindow::deferPendingFtTx(const QString &reason)
{
    traceFtAutomation("tx.defer",reason,{{"start_failures",m_ft8TxStartFailureCount+1}});
    const QString message=m_pendingFt8TxPlan.message, tag=m_pendingFt8TxPlan.tag;
    m_ft8LastAttemptedSlotBoundaryUtcMs=qMax(m_ft8LastAttemptedSlotBoundaryUtcMs,
                                            m_pendingFt8TxPlan.slotBoundaryUtcMs);
    const quint64 generation=++m_txRequestGeneration;
    m_catCommand->cancel();
    if (m_ftTxWorker) m_ftTxWorker->cancelPendingStart();
    m_ftTxActiveRequest = 0; // Late signals from the failed worker cannot erase the replacement arm.
    if(m_ftSlotScheduler)QMetaObject::invokeMethod(m_ftSlotScheduler,"cancelTransmission",Qt::QueuedConnection);
    unkeyPttAfterTx();
    m_txPreparationPending=false;
    m_currentTxIsTextMode=false;
    m_returnToRxAfterTx=false;
    m_ft8PendingTxArmed=false;
    m_ft8PendingTxToken.clear();
    m_ft8AudioStartRequested=false;
    m_pendingFt8PttPrearmed=false;
    m_pendingFt8PttKeyed=false;
    m_pendingFt8PreparedModulator.reset();
    appendLog(QStringLiteral("FT slot deferred: %1; no audio started.").arg(reason));
    updateTxControlState();updateFt8TxBannerUi();
    if (++m_ft8TxStartFailureCount >= 3) {
        appendLog(QStringLiteral("FT TX: three consecutive CAT/audio start failures; automatic transmission stopped, RX remains available."));
        stopFt8Shell();
        return;
    }
    QTimer::singleShot(0,this,[this,generation,message,tag](){
        if (generation==m_txRequestGeneration && !m_ft8OperatorStopLatched &&
            !m_shutdownInProgress && !message.isEmpty())
            scheduleFt8SequencerMessage(message,tag);
    });
}

void MainWindow::prearmFtPreparedSlotTransmit()
{
    if (m_shutdownInProgress || m_ft8OperatorStopLatched) return;
    if (m_txRunning || m_ftTxWorkerRunning) {
        appendLog("FT TX pre-arm skipped: TX already running.");
        return;
    }
    if (!m_pendingFt8TxPlan.tune && m_pendingFt8TxPlan.slotBoundaryUtcMs > 0 &&
        QDateTime::currentMSecsSinceEpoch() > pendingFt8AudioStartDeadlineUtcMs()) {
        deferPendingFtTx(QStringLiteral("CAT gate became available after the slot deadline"));
        return;
    }

    if (m_offlineAnalysisActive) {
        appendLog("FT TX pre-arm blocked: WAV analysis is active.", M3::LogLevel::Error);
        return;
    }

    const QString activeModeName = (ui != nullptr && ui->cmbMode != nullptr)
        ? ui->cmbMode->currentText()
        : QStringLiteral("FT8");
    if (!Ft8Mode::isFamilyMode(activeModeName)) {
        appendLog("FT TX pre-arm cancelled: active mode is no longer FT4/FT8.");
        return;
    }

    const Ft8Mode::Profile profile = Ft8Mode::profileForMode(activeModeName);
    if (!m_pendingFt8TxPlan.tune && !profile.interoperableCoreAvailable) {
        appendLog("FT TX pre-arm cancelled: interoperable TX core unavailable for " + profile.shortLabel + ".");
        return;
    }
    if (!m_pendingFt8TxPlan.tune && m_pendingFt8TxPlan.message.trimmed().isEmpty()) {
        appendLog("FT TX pre-arm cancelled: no pending FT message.");
        return;
    }

    m_currentTxIsTextMode = true;
    m_returnToRxAfterTx = true;
    m_txFinishedNaturally = false;
    m_preserveTextTerminalOnNextRx = true;

    // Keep RX audio alive until the exact TX boundary.  Stopping it here, at
    // pre-arm time, cut the last part of the RX slot and prevented the WSJT-X
    // gated live decode from launching when a TX was armed.

    if(m_pendingFt8PttKeyed){m_pendingFt8PttPrearmed=true;return;}
    if (m_txPreparationPending) return;
    if (m_catCommand->busy()) {
        // A previous OFF/rollback may still own CAT. In particular Tune has no
        // scheduler event to retry it once the gate becomes available.
        const auto generation = m_txRequestGeneration;
        const QString token = m_ft8PendingTxToken;
        QTimer::singleShot(50, this, [this, generation, token]() {
            if (generation == m_txRequestGeneration && token == m_ft8PendingTxToken &&
                !m_ft8OperatorStopLatched && !m_shutdownInProgress &&
                (m_pendingFt8TxPlan.tune || m_ft8PendingTxArmed)) prearmFtPreparedSlotTransmit();
        });
        return;
    }
    m_txPreparationPending=true;
    const QString token=m_ft8PendingTxToken;
    const auto generation=m_txRequestGeneration;
    const auto complete=[this,token,generation](bool ok){
        if (generation != m_txRequestGeneration || token != m_ft8PendingTxToken ||
            m_shutdownInProgress) return; // cancelled CAT job owns its rollback
        m_txPreparationPending=false;
        if (!ok) {
            if (m_pendingFt8TxPlan.tune) {
                unkeyPttAfterTx();
                m_pendingFt8TxPlan.tune=false;
                m_pendingFt8TxPlan.message.clear();
            } else {
                deferPendingFtTx(QStringLiteral("CAT/PTT acknowledgement failed"));
            }
        } else {
            m_pendingFt8PttKeyed=true;
            if (!m_pendingFt8TxPlan.tune) m_ftLastOwnTxMs = QDateTime::currentMSecsSinceEpoch();
            traceFtAutomation("tx.ptt","keyed");
            m_pendingFt8PttPrearmed=true;
            if (m_pendingFt8TxPlan.tune || m_ft8AudioStartRequested) {
                QTimer::singleShot(0,this,[this,token,generation](){
                    if (token==m_ft8PendingTxToken && generation==m_txRequestGeneration &&
                        !m_txRunning && !m_ftTxWorkerRunning)
                        startFtPreparedSlotTransmit();
                });
            }
        }
        updateTxControlState();updateFt8TxBannerUi();
    };
    prepareFtSplitForTx([this,complete,token,generation](bool ok){
        if(!ok || token!=m_ft8PendingTxToken || generation!=m_txRequestGeneration){complete(false);return;}
        // Key only while the slot can still be sent: PTT needs about 200 ms over
        // CAT before the audio has to start (dev 10: the split result reached a
        // stalled GUI 1.2-1.7 s late and the rig was keyed after the slot was lost).
        constexpr qint64 kPttKeyMarginMs = 150;
        const qint64 deadline = m_pendingFt8TxPlan.tune ? 0 : pendingFt8AudioStartDeadlineUtcMs();
        const qint64 latestKeyUtcMs = deadline > 0 ? deadline - kPttKeyMarginMs : 0;
        if (latestKeyUtcMs > 0 && QDateTime::currentMSecsSinceEpoch() >= latestKeyUtcMs) {
            appendLog(uiText("ft_ptt_too_late_log", "FT TX: CAT preparation finished too close to the audio deadline; PTT stays off for this slot."), M3::LogLevel::Safety);
            complete(false);
            return;
        }
        keyPttForTx(complete, true, latestKeyUtcMs);
    }, m_pendingFt8TxPlan.tune ? -1 : m_ft8ArmedLogicalTxHz);   // the shift of the marker the waveform was built for

}

void MainWindow::startFtPreparedSlotTransmit()
{
    if (m_shutdownInProgress || m_runtimeShutdownComplete) {
        return;
    }

    if (m_txRunning || m_ftTxWorkerRunning) {
        appendLog("FT TX already running.");
        return;
    }

    // Only an armed slot (or Tune) may start: a cancelled plan must not key the rig from a late scheduler event.
    if (!m_pendingFt8TxPlan.tune && !m_ft8PendingTxArmed) {
        appendLog("FT TX cancelled: no armed FT slot.", M3::LogLevel::Detail);
        return;
    }

    if (m_offlineAnalysisActive) {
        appendLog("FT TX blocked: WAV analysis is active.", M3::LogLevel::Error);
        return;
    }

    const QString activeModeName = (ui != nullptr && ui->cmbMode != nullptr)
        ? ui->cmbMode->currentText()
        : QStringLiteral("FT8");
    if (!Ft8Mode::isFamilyMode(activeModeName)) {
        appendLog("FT TX cancelled: active mode is no longer FT4/FT8.");
        return;
    }

    const Ft8Mode::Profile profile = Ft8Mode::profileForMode(activeModeName);
    if (!m_pendingFt8TxPlan.tune && !profile.interoperableCoreAvailable) {
        appendLog("FT TX cancelled: interoperable TX core unavailable for " + profile.shortLabel + ".");
        return;
    }
    if (!m_pendingFt8TxPlan.tune && m_pendingFt8TxPlan.message.trimmed().isEmpty()) {
        appendLog("FT TX cancelled: no pending FT message.");
        return;
    }

    // Automatic frames retain every sample. Explicit operator requests may
    // seek to their UTC symbol position, bounded by the selected period end.
    // The audio backend enforces the applicable window on its first PCM pull.
    if (!m_pendingFt8TxPlan.tune && m_pendingFt8TxPlan.slotBoundaryUtcMs > 0) {
        const qint64 targetMs = pendingFt8AudioStartDeadlineUtcMs();
        const qint64 nowMs = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
        const qint64 lateMs = nowMs - targetMs;
        if (lateMs > 0) {
            deferPendingFtTx(QStringLiteral("audio target expired by %1 ms").arg(lateMs));
            return;
        }
    }

    if (!m_pendingFt8TxPlan.tune && !m_pendingFt8PreparedModulator) {
        m_ft8AudioStartRequested = true;
        const auto token = m_ft8PendingTxToken;
        const auto generation = m_txRequestGeneration;
        const qint64 deadline = pendingFt8AudioStartDeadlineUtcMs();
        QTimer::singleShot(static_cast<int>(qBound<qint64>(qint64{1}, deadline - QDateTime::currentMSecsSinceEpoch() + qint64{1}, qint64{60000})),
                          this, [this, token, generation] {
            if (generation == m_txRequestGeneration && token == m_ft8PendingTxToken &&
                m_ft8PendingTxArmed && !m_pendingFt8PreparedModulator)
                deferPendingFtTx(QStringLiteral("waveform preparation missed audio deadline"));
        });
        return;
    }

    if (!m_pendingFt8PttPrearmed) {
        appendLog("FT timing: audio-start event arrived before PTT pre-arm; pre-arming immediately.", M3::LogLevel::Detail);
        prearmFtPreparedSlotTransmit();
    }
    if(!m_pendingFt8PttPrearmed || !m_pendingFt8PttKeyed) {
        if(m_pendingFt8TxPlan.tune)return;
        // Audio due is not CAT's deadline: an acknowledgement can still arrive
        // while the remaining leading silence is available. Keep the same plan.
        m_ft8AudioStartRequested=true;
        const QString token=m_ft8PendingTxToken;
        const auto generation=m_txRequestGeneration;
        const qint64 deadline=pendingFt8AudioStartDeadlineUtcMs();
        const int waitMs=static_cast<int>(qMax<qint64>(qint64{1}, deadline-QDateTime::currentMSecsSinceEpoch()+qint64{1}));
        QTimer::singleShot(waitMs,this,[this,token,generation](){
            if (generation==m_txRequestGeneration && token==m_ft8PendingTxToken &&
                m_ft8AudioStartRequested && !m_txRunning)
                deferPendingFtTx(QStringLiteral("CAT/PTT not ready by audio deadline"));
        });
        return;
    }
    m_ft8AudioStartRequested=false;
    m_ft8PendingTxArmed=false;
    if (!m_pendingFt8TxPlan.tune)
        m_ft8LastAttemptedSlotBoundaryUtcMs=m_pendingFt8TxPlan.slotBoundaryUtcMs;

    const bool liveRxRunning = m_rxStartPending || m_rxRunning ||
                               (m_audioEngine != nullptr && m_audioEngine->isRunning());
    if (liveRxRunning) {
        if (m_audioEngine != nullptr) {
            appendLog("FT timing: RX audio stop requested at UTC boundary for FT TX.", M3::LogLevel::Detail);
            requestAudioInputStop();
        }
        if (m_ft8RxDecoder != nullptr) {
            // Never wait for an in-flight boundary/deep decode on the GUI/TX
            // thread. Audio capture is already stopped, so this queued marker
            // follows all previously queued RX blocks, closes the old RX slot
            // in order and disables live input before any later block can run.
            QMetaObject::invokeMethod(m_ft8RxDecoder,
                                      "setLiveInputEnabled",
                                      Qt::QueuedConnection,
                                      Q_ARG(bool, false));
            QMetaObject::invokeMethod(m_ft8RxDecoder,
                                      "noteTransmitStarting",
                                      Qt::QueuedConnection,
                                      Q_ARG(qint64, m_pendingFt8TxPlan.slotBoundaryUtcMs));
        }
    }

    std::unique_ptr<TxModulator> modulator = buildCurrentTxModulator();
    if (!modulator) {
        const qint64 targetMs = pendingFt8AudioStartDeadlineUtcMs();
        const qint64 lateMs = (m_pendingFt8TxPlan.slotBoundaryUtcMs > 0)
            ? (QDateTime::currentDateTimeUtc().toMSecsSinceEpoch() - targetMs)
            : 0;
        const bool missedDeadline = !m_pendingFt8TxPlan.tune && lateMs > 0;
        const QString deferredMessage = m_pendingFt8TxPlan.message;
        const QString deferredTag = m_pendingFt8TxPlan.tag;
        appendLog(missedDeadline
                      ? uiText("ft_tx_missed_deadline_retry",
                               "FT TX cancelled: prepared waveform missed its audio deadline by %1 ms; message will be retried in the next selected slot.").arg(lateMs)
                      : QStringLiteral("FT TX cancelled: unable to create prepared modulator."));
        if (m_pendingFt8PttKeyed || m_pendingFt8PttPrearmed) {
            unkeyPttAfterTx();
        }
        const bool restartRx = m_returnToRxAfterTx || liveRxRunning;
        m_returnToRxAfterTx = false;
        m_currentTxIsTextMode = false;
        m_ft8PendingTxArmed = false;
        m_ft8PendingTxToken.clear();
        m_pendingFt8PttPrearmed = false;
        m_pendingFt8PttKeyed = false;
        if (restartRx) {
            QTimer::singleShot(0, this, [this]() { startRx(); });
        }
        if (missedDeadline && !deferredMessage.trimmed().isEmpty()) {
            const auto generation = m_txRequestGeneration;
            QTimer::singleShot(0, this, [this, generation, deferredMessage, deferredTag]() {
                if (generation == m_txRequestGeneration)
                    scheduleFt8SequencerMessage(deferredMessage, deferredTag);
            });
        }
        return;
    }

    m_txPreparedImage = modulator->previewImage();

    const QString outputName = selectedAudioOutputName();
    const QString outputLabel = selectedAudioOutputLabel();
    appendLog(QString("FT timing: UTC-scheduled %1 audio start; boundary=%2, PTT lead=%3 ms, target=%4 ms.")
                  .arg(profile.shortLabel)
                  .arg(m_pendingFt8TxPlan.slotBoundaryUtcMs)
                  .arg(m_pendingFt8TxPlan.pttLeadMs)
                  .arg(m_pendingFt8TxPlan.audioTargetDelayMs), M3::LogLevel::Detail);
    appendLog("Audio output: " + outputLabel);

    m_offlineAnalysisActive = false;
    m_txRunning = true;
    setReceiverRunning(false);
    updateFt8TxBannerUi();
    if (m_progressTx != nullptr) {
        m_progressTx->setValue(0);
    }

    if (!m_ftTxWorker) {
        handleTxError(QStringLiteral("Dedicated FT TX worker is unavailable."));
        return;
    }
    applyTxLevel();
    m_ftTxWorkerRunning = true;
    m_ftTxActiveRequest=m_ftTxWorker->newRequest();
    const qint64 deadline = pendingFt8AudioStartDeadlineUtcMs();
    const auto owned = std::make_shared<std::unique_ptr<TxModulator>>(std::move(modulator));
    auto *worker = m_ftTxWorker;
    const auto request = m_ftTxActiveRequest;
    if (!QMetaObject::invokeMethod(worker, [worker, outputName, owned, deadline, request] {
        worker->startScheduledOutput(outputName, owned->release(), deadline, request);
    }, Qt::QueuedConnection)) {
        handleTxError(QStringLiteral("Cannot enqueue prepared FT transmission."));
        return;
    }
    updateTxControlState();

}

void MainWindow::stopImageTx()
{
    m_pendingRttyQuickReply.clear();
    m_pendingTextTxText.clear();
    m_pendingTextTxMode.clear();
    if (m_txWaveformPreparer) m_txWaveformPreparer->cancel();
    if(m_ftTxWorker)m_ftTxWorker->cancelPendingStart();
    ++m_txRequestGeneration;m_catCommand->cancel();
    if (m_cwKeyReleaseFailed && !m_cwSerialActive && m_cwSerialTx) {
        m_cwSerialActive = true; m_cwSerialFinishing = false;
        m_cwSerialGeneration = m_txRequestGeneration;
        m_txRunning = true; m_returnToRxAfterTx = true; m_currentTxIsTextMode = false;
        updateTxControlState();
        if (!m_cwSerialTx->releaseLines()) finishCwSerialTransmission(false,QStringLiteral("CW KEY release worker is busy."));
        return;
    }

    if (m_cwSerialActive) {
        m_txFinishedNaturally = false;
        if (m_cwSerialTx) m_cwSerialTx->requestStop();
        // The worker completion releases KEY/PTT and restores CAT before RX.
        return;
    }

    if(!m_txRunning && (m_ft8PendingTxArmed || m_pendingFt8PttPrearmed || m_pendingFt8PttKeyed)){
        if(m_ftSlotScheduler)QMetaObject::invokeMethod(m_ftSlotScheduler,"cancelTransmission",Qt::QueuedConnection);
        m_ft8PendingTxArmed=false;m_ft8PendingTxToken.clear();
        m_pendingFt8PttPrearmed=false;m_pendingFt8PttKeyed=false;
        m_pendingFt8PreparedModulator.reset();
        // Drop the plan as STOP does: an audio-start event already queued must find nothing to send.
        m_pendingFt8TxPlan=FtTxPlan();m_ft8AudioStartRequested=false;
        unkeyPttAfterTx();
        updateFt8TxBannerUi();
    }
    if(m_txPreparationPending){
        m_txPreparationPending=false;unkeyPttAfterTx();
        const bool restart=m_returnToRxAfterTx;
        m_returnToRxAfterTx=false;m_currentTxIsTextMode=false;
        m_ft8PendingTxArmed=false;m_pendingFt8PttPrearmed=false;m_pendingFt8PttKeyed=false;
        updateTxControlState();
        if(restart && !m_shutdownInProgress && m_pendingModeName.isEmpty())
            QTimer::singleShot(0, this, [this, generation = m_txRequestGeneration] {
                if (generation == m_txRequestGeneration && !m_txRunning && !m_txPreparationPending &&
                    m_pendingModeName.isEmpty()) startRx();
            });
    }
    if (m_nativeWeakSignalTxPending) {
        cancelNativeWeakSignalPeriodTx(QStringLiteral("operator STOP"));
        return;
    }
    if (!m_txRunning &&
        !m_ftTxWorkerRunning &&
        (m_txAudioEngine == nullptr || !m_txAudioEngine->isRunning())) {
        if (m_directPttReleaseFailed || m_ftSplitRestoreFailed || m_catCommand->faulted() || m_ftSplitPreparedForTx)
            unkeyPttAfterTx();
        appendLog("TX already stopped.");
        return;
    }

    m_returnToRxAfterTx = m_currentTxIsTextMode || m_returnToRxAfterTx;   // image TX: RX again if it ran before
    m_txFinishedNaturally = false;

    if (m_ftTxWorkerRunning && m_ftTxWorker != nullptr) {
        QMetaObject::invokeMethod(m_ftTxWorker, "stopOutput", Qt::QueuedConnection);
        return;
    }

    if (m_txAudioEngine != nullptr) {
        m_txAudioEngine->stopOutput();
    }
}

void MainWindow::handleTxStarted()
{
    // Called when the output confirmed playback (TxAudioEngine::started, also via the FT worker).
    m_txAudioConfirmed = true;
    updateTxActiveIndicator();
    // Local TX rows describe audio actually handed to the output backend.
    const QString text = std::exchange(m_pendingTextTxText, QString());
    const QString mode = std::exchange(m_pendingTextTxMode, QString());
    if (!text.isEmpty() && mode == ui->cmbMode->currentText()) {
        QPlainTextEdit *editor = nullptr;
        if (mode == RttyDecoder::modeName()) {
            appendTextTerminal(m_txtRttyRx, "TX> ", text); editor = m_txtRttyTx;
        } else if (mode == Bpsk31Decoder::modeName()) {
            appendTextTerminal(m_txtBpsk31Rx, "TX> ", text); editor = m_txtBpsk31Tx;
        } else if (mode == MfskDecoder::modeName()) {
            appendTextTerminal(m_txtMfskRx, "TX> ", text); editor = m_txtMfskTx;
        } else if (mode == CwDecoder::modeName()) {
            editor = m_txtCwTx;
        } else if (mode == HellschreiberDecoder::modeName()) {
            editor = m_txtHellTx;
            SessionDiagnostics::instance().record("tx.text",{{"mode",mode},{"text",text}});
            appendLog(mode + " TX> " + text.left(96));
            if (m_hellDecoder) {
                // Painted column by column as the audio is sent (handleTxProgress),
                // so the paper shows what has actually gone out, also on abort.
                const auto variant = m_cmbHellVariant ? HellschreiberDecoder::variantFromKey(m_cmbHellVariant->currentData().toString()) : HellschreiberDecoder::Variant::FeldHell;
                m_hellTxRaster = HellschreiberTransmitter::transmitRasterImage(text, variant);
                m_hellTxColumnsPainted = 0;
            }
        }
        if (editor && editor->toPlainText() == text) beginTextTxHighlight(editor);
    }

    const bool ftTx = (ui != nullptr && ui->cmbMode != nullptr && Ft8Mode::isFamilyMode(ui->cmbMode->currentText()));
    const int txSampleRate = (ftTx && m_ftTxWorkerRunning) ? 48000 : (m_txAudioEngine != nullptr ? m_txAudioEngine->sampleRate() : 48000);
    appendLog(QString("TX audio started at %1 Hz%2.")
                  .arg(txSampleRate)
                  .arg(ftTx ? QStringLiteral(" (FT dedicated worker, slot-aligned low-latency path)") : QString()));
    if (ftTx && !m_ft8OperatorStopLatched) {
        m_ftSession.lastTxPlan = m_pendingFt8TxPlan;
        if (!m_pendingFt8TxPlan.tune) m_ftSession.lastTxDialHz = txReferenceDialHz();   // the log of a late final needs it
        traceFtAutomation("tx.audio","started",{{"audio_started_utc_ms",QDateTime::currentMSecsSinceEpoch()}});
        updateFt8TxBannerUi();
        if (!m_ftSession.lastTxPlan.tune)
            appendFt8LocalTxRow(m_ftSession.lastTxPlan.message,
                               m_ftSession.lastTxPlan.audioFrequencyHz, m_ftSession.lastTxPlan.tag);
        appendLog(QString("FT timing: audio engine started; target delay=%1 ms, PTT lead=%2 ms.")
                      .arg(m_pendingFt8TxPlan.audioTargetDelayMs)
                      .arg(m_pendingFt8TxPlan.pttLeadMs), M3::LogLevel::Detail);
    }
    setReceiverRunning(false);
    updateTxControlState();
}

void MainWindow::handleTxStopped()
{
    m_txAudioConfirmed = false;
    updateTxActiveIndicator();
    setTxLevelTune(false);
    m_tuneTxRunning = false;
    QTimer::singleShot(0, this, [this] { updateTuneButton(); });
    m_hellTxRaster = QImage();   // stopped: the paper keeps only what was sent
    m_hellTxColumnsPainted = 0;
    m_pendingTextTxText.clear();
    m_pendingTextTxMode.clear();
    m_ftTxWorkerRunning = false;
    unkeyPttAfterTx();

    const bool ftModeAtStop = Ft8Mode::isFamilyMode(ui->cmbMode->currentText());
    const qint64 completedFtTxSlotBoundaryMs = ftModeAtStop ? m_pendingFt8TxPlan.slotBoundaryUtcMs : 0;
    const bool restartRx = m_returnToRxAfterTx;
    const bool naturalFinish = m_txFinishedNaturally;
    if (ftModeAtStop) traceFtAutomation("tx.audio",naturalFinish ? "finished" : "stopped");
    if (m_js8TxEnd == Js8TxEnd::OnAir && m_js8TxProgressTimer.isActive()) {
        m_js8TxEnd = naturalFinish ? Js8TxEnd::Complete : Js8TxEnd::Stopped;   // the audio path says how it ended
        m_js8LastTxEndUtcMs = QDateTime::currentMSecsSinceEpoch();   // the real end (Stop: now, not the planned slots)
        m_js8LastTxTo = m_js8PendingTo;
        if (naturalFinish && m_js8PendingDeliverId > 0) {   // P-62 no. 10: only now the stored message is delivered
            m_js8Inbox.setType(m_js8PendingDeliverId, Js8StoredMessage::Type::Delivered);
            js8UpdateInboxButton();
            appendLog(QStringLiteral("JS8 stored message %1 sent to %2.").arg(m_js8PendingDeliverId).arg(m_js8PendingTo));
            if (m_js8PreparedDeliverId == m_js8PendingDeliverId) m_js8PreparedDeliverId = -1;
        }
        m_js8PendingDeliverId = -1;
        // A report on air is the one for the log.
        if (naturalFinish && m_js8QsoForm != nullptr && !m_js8PendingTo.isEmpty() && m_js8PendingText.contains(QStringLiteral(" SNR ")) &&
            m_js8QsoForm->callsign->text().trimmed().toUpper() == m_js8PendingTo)
            M3QsoReport::keep(m_js8QsoForm->rstSent, M3QsoReport::inText(m_js8PendingText.section(QStringLiteral(" SNR "), 1)));
        // The message is out: its text leaves the editor (unless the operator typed something else meanwhile).
        if (naturalFinish && m_editJs8Tx != nullptr && !m_js8EditorSentText.isEmpty() && m_editJs8Tx->text() == m_js8EditorSentText)
            m_editJs8Tx->clear();   // Stop keeps it
        m_js8TxEndElapsedMs = m_js8TxClock.isValid() ? m_js8TxClockOffsetMs + m_js8TxClock.elapsed() : QDateTime::currentMSecsSinceEpoch() - m_js8TxStartUtcMs;
        updateJs8TxProgress();
    }
    m_js8Live.reset();
    m_js8EditorSentText.clear();
    if (ftModeAtStop && naturalFinish) m_ft8TxStartFailureCount = 0;
    const bool textTx = m_currentTxIsTextMode;
    const bool fastResumeCwRtty = restartRx && textTx &&
        m_fastResumeCwRttyRxPending &&
        ui->cmbMode->currentText() == m_fastResumeCwRttyMode &&
        (ui->cmbMode->currentText() == CwDecoder::modeName() ||
         ui->cmbMode->currentText() == RttyDecoder::modeName());
    const bool completedFt8Tx = (ftModeAtStop &&
                                  naturalFinish && textTx &&
                                  !m_ftSession.lastTxPlan.tune &&
                                  !m_ftSession.lastTxPlan.message.trimmed().isEmpty());

    if (naturalFinish && textTx) {
        updateTextTxHighlight(1.0);
    }

    endTextTxHighlight();

    m_txRunning = false;
    m_returnToRxAfterTx = false;
    m_txFinishedNaturally = false;
    m_currentTxIsTextMode = false;

    if (!m_pendingRttyQuickReply.isEmpty() && ui != nullptr && ui->cmbMode != nullptr &&
        ui->cmbMode->currentText() == RttyDecoder::modeName()) {
        QTimer::singleShot(0, this, &MainWindow::sendRttyQuickReply);
    }

    if (naturalFinish) {
        appendLog("TX completed.");
    } else {
        appendLog("TX stopped.");
    }

    if (!fastResumeCwRtty) {
        resetDspEngine();
    }

    if (m_faxImageWidget != nullptr) {
        m_faxImageWidget->clearTransmitProgress();
    }

    if (Ft8Mode::isFamilyMode(ui->cmbMode->currentText())) {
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

    if (ftModeAtStop && m_ft8RxDecoder != nullptr) {
        QMetaObject::invokeMethod(m_ft8RxDecoder,
                                  "noteTransmitEnded",
                                  Qt::QueuedConnection,
                                  Q_ARG(qint64, completedFtTxSlotBoundaryMs));
    }

    setReceiverRunning(false);
    updateTxPreview();
    updateTxControlState();

    if (Ft8Mode::isFamilyMode(ui->cmbMode->currentText()) && m_hasDeferredFt8TxPlan) {
        const QString deferredMessage = m_deferredFt8TxPlan.message.trimmed().toUpper();
        const QString deferredTag = m_deferredFt8TxPlan.tag.trimmed().isEmpty() ? QStringLiteral("SEQ") : m_deferredFt8TxPlan.tag.trimmed().toUpper();
        const Ft8SequencerState deferredState = m_ftSession.deferredState;
        const bool operatorRequested = m_deferredFt8TxPlan.operatorRequested;
        m_hasDeferredFt8TxPlan = false;
        m_deferredFt8TxPlan.message.clear();
        m_deferredFt8TxPlan.tag.clear();
        m_deferredFt8TxPlan = FtTxPlan();
        m_ftSession.deferredState = Ft8SequencerState::Idle;
        if (!deferredMessage.isEmpty()) {
            m_ftSession.state = deferredState;
            appendLog("FT sequencer: arming deferred message after TX stop: " + deferredMessage);
            scheduleFt8SequencerMessage(deferredMessage, deferredTag, operatorRequested);
        }
    } else if (completedFt8Tx) {
        handleFt8TxCompleted();
    }

    if (!m_pendingModeName.isEmpty()) {
        finishPendingModeChange();
        return;
    }

    if (restartRx) {
        if (textTx) {
            m_preserveTextTerminalOnNextRx = true;
            appendLog("Returning to RX after text TX.");
        } else {
            appendLog("Restarting RX after image TX.");
        }

        const bool ftLowLatencyReturn = Ft8Mode::isFamilyMode(ui->cmbMode->currentText());
        const int rxRestartDelayMs = (ftLowLatencyReturn || fastResumeCwRtty) ? 0 : 250;
        if (ftLowLatencyReturn) {
            appendLog("FT timing: TX complete, PTT off requested, immediate RX restart requested.", M3::LogLevel::Detail);
        }
        QTimer::singleShot(rxRestartDelayMs, this, [this]() {
            if (!m_txRunning && !m_offlineAnalysisActive) {
                startRx();
            }
        });
    }
}

void MainWindow::handleTxFinished()
{
    m_txFinishedNaturally = true;
    handleTxProgress(1.0);
}

void MainWindow::handleTxError(const QString &message)
{
    m_txAudioConfirmed = false;
    updateTxActiveIndicator();
    setTxLevelTune(false);
    m_tuneTxRunning = false;
    QTimer::singleShot(0, this, [this] { updateTuneButton(); });
    m_hellTxRaster = QImage();
    m_hellTxColumnsPainted = 0;
    const FtTxPlan failedFtPlan = m_pendingFt8TxPlan;
    m_pendingTextTxText.clear();
    m_pendingTextTxMode.clear();
    m_pendingRttyQuickReply.clear();
    m_ftTxWorkerRunning = false;
    m_txFinishedNaturally = false;
    const bool ftModeAtError = Ft8Mode::isFamilyMode(ui->cmbMode->currentText());
    const qint64 erroredFtTxSlotBoundaryMs = ftModeAtError ? m_pendingFt8TxPlan.slotBoundaryUtcMs : 0;
    if (ftModeAtError) traceFtAutomation("tx.audio","error",{{"error",message}});
    if (m_js8TxEnd == Js8TxEnd::OnAir && m_js8TxProgressTimer.isActive()) {
        m_js8TxEnd = Js8TxEnd::Failed;
        m_js8TxEndElapsedMs = m_js8TxClock.isValid() ? m_js8TxClockOffsetMs + m_js8TxClock.elapsed() : QDateTime::currentMSecsSinceEpoch() - m_js8TxStartUtcMs;
        updateJs8TxProgress();
    }
    appendLog("TX audio error: " + message, M3::LogLevel::Error);
    unkeyPttAfterTx();
    const bool restartRx = m_returnToRxAfterTx;
    const bool fastResumeCwRtty = restartRx && m_currentTxIsTextMode &&
        m_fastResumeCwRttyRxPending &&
        ui->cmbMode->currentText() == m_fastResumeCwRttyMode &&
        (ui->cmbMode->currentText() == CwDecoder::modeName() ||
         ui->cmbMode->currentText() == RttyDecoder::modeName());
    endTextTxHighlight();
    m_txRunning = false;
    m_returnToRxAfterTx = false;
    m_currentTxIsTextMode = false;
    if (Ft8Mode::isFamilyMode(ui->cmbMode->currentText())) {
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
    if (ftModeAtError && m_ft8RxDecoder != nullptr) {
        QMetaObject::invokeMethod(m_ft8RxDecoder,
                                  "noteTransmitEnded",
                                  Qt::QueuedConnection,
                                  Q_ARG(qint64, erroredFtTxSlotBoundaryMs));
    }
    if (!fastResumeCwRtty) {
        resetDspEngine();
    }
    if (m_faxImageWidget != nullptr) {
        m_faxImageWidget->clearTransmitProgress();
    }
    setReceiverRunning(false);
    updateTxPreview();
    updateTxControlState();

    if (!m_pendingModeName.isEmpty()) {
        finishPendingModeChange();
        return;
    }

    if (restartRx) {
        const bool ftLowLatencyReturn = Ft8Mode::isFamilyMode(ui->cmbMode->currentText());
        QTimer::singleShot((ftLowLatencyReturn || fastResumeCwRtty) ? 0 : 250,
                           this, [this]() { startRx(); });
    }

    if (ftModeAtError && !failedFtPlan.tune && !failedFtPlan.message.isEmpty() &&
        failedFtPlan.slotBoundaryUtcMs > 0 && !m_ft8OperatorStopLatched &&
        !m_shutdownInProgress && !m_runtimeShutdownComplete) {
        // No completed frame means no unanswered-QSO attempt was consumed.
        // Preserve a newer decoded reply that arrived while audio was opening.
        FtTxPlan retryPlan = failedFtPlan;
        const bool operatorReplacement = m_hasDeferredFt8TxPlan && m_deferredFt8TxPlan.operatorRequested;
        if (m_hasDeferredFt8TxPlan) {
            retryPlan = m_deferredFt8TxPlan;
            retryPlan.slotBoundaryUtcMs = failedFtPlan.slotBoundaryUtcMs;
            m_ftSession.state = m_ftSession.deferredState;
            m_hasDeferredFt8TxPlan = false;
            m_deferredFt8TxPlan = FtTxPlan();
            m_ftSession.deferredState = Ft8SequencerState::Idle;
        }
        m_pendingFt8TxPlan = retryPlan;
        if (operatorReplacement) {
            if (m_ftTxWorker) m_ftTxWorker->cancelPendingStart();
            m_ftTxActiveRequest=0;
            scheduleFt8SequencerMessage(retryPlan.message,retryPlan.tag,true);
        } else deferPendingFtTx(QStringLiteral("audio backend failed: %1").arg(message));
    }
}

void MainWindow::handleTxProgress(double progress)
{
    const int percent = qBound(0, static_cast<int>(qRound(progress * 100.0)), 100);

    if (m_progressTx != nullptr) {
        m_progressTx->setValue(percent);
    }

    if (m_currentTxIsTextMode && m_activeTextTxEditor != m_txtCwTx) {
        updateTextTxHighlight(progress);
    }
    if (progress >= 1.0) paintHellTxColumns(std::numeric_limits<int>::max());   // finished: all sent

    if (!m_currentTxIsTextMode && m_faxImageWidget != nullptr) {
        m_faxImageWidget->setTransmitProgress(progress);
    }
}

void MainWindow::resetRttyTxScopeState()
{
    // RTTY tuning scope is an RX-only instrument.  On TX start, just clear the
    // RX trace so a stale crossed ellipse is not mistaken for a live decode.
    if (m_rttyScopeWidget != nullptr) {
        m_rttyScopeWidget->setTrace(QVector<QPointF>(), 0.0, false);
    }
}

void MainWindow::testPtt()
{
    if (m_pttTestTimer.isActive()) {
        m_pttTestTimer.stop();
        finishPttTest();
        return;
    }

    if (m_rxRunning) {
        const QString reason = uiText("ptt_test_rx_running", "PTT test is blocked while RX is running. Stop RX first, then try the PTT test again.");
        appendLog(QStringLiteral("PTT test blocked: ") + reason, M3::LogLevel::Error);
        showTxBlockedWarning(QStringLiteral("PTT TEST"),
                             reason,
                             AppSettingsDialog::InitialPage::AudioPtt,
                             uiText("open_audio_ptt_settings", "Open Audio/PTT settings"));
        return;
    }

    if (m_txPreparationPending || m_txRunning ||
        m_ftTxWorkerRunning ||
        (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning())) {
        const QString reason = uiText("ptt_test_tx_running", "PTT test is blocked because TX/PTT is already active.");
        appendLog(QStringLiteral("PTT test blocked: ") + reason, M3::LogLevel::Error);
        showTxBlockedWarning(QStringLiteral("PTT TEST"),
                             reason,
                             AppSettingsDialog::InitialPage::AudioPtt,
                             uiText("open_audio_ptt_settings", "Open Audio/PTT settings"));
        return;
    }

    if (!confirmTxBand(QStringLiteral("PTT TEST"))) return;

    if(m_txPreparationPending || m_catCommand->busy())return;
    m_txPreparationPending=true;
    const auto generation=m_txRequestGeneration;
    keyPttForTx([this,generation](bool ok){
        m_txPreparationPending=false;
        if(!ok || generation!=m_txRequestGeneration){unkeyPttAfterTx();return;}
        m_offlineAnalysisActive=false;m_txRunning=true;setReceiverRunning(false);
        appendLog(uiText("ptt_test_on_one_second", "PTT test ON for 1 second."));
        m_pttTestTimer.start(1000);
    }, false);
}

void MainWindow::finishPttTest()
{
    unkeyPttAfterTx();
    m_txRunning=false;setReceiverRunning(m_rxRunning);
}

// TX design 16.12.2026 step 2 (P U-P015 point 3): the former TX button is "Stop" for every mode and never starts a
// transmission. It ends whatever is on air or armed and withdraws what would start later: Auto goes to Manual TX, FT
// plans, native slots (JS8/Q65/MSK144/WSPR), the WSPR beacon, the JS8 queue, a running PTT test and the CW KEY release
// retry. A late result of a preparation cannot undo it (the request generation moves on). RX stays as it is.
void MainWindow::txToneTest()
{
    stopAllTransmissions();
}

void MainWindow::stopAllTransmissions()
{
    ++m_txRequestGeneration;
    ++m_ftCqResumeGen;
    m_schedulerArmedByOperator = false;   // QSY plan beacons need the operator again
    SessionDiagnostics::instance().record("tx.stop_all", {{"stage", currentTxStage()}, {"tx_running", m_txRunning},
                                                         {"native_pending", m_nativeWeakSignalTxPending}});
    if (m_pttTestTimer.isActive()) {
        m_pttTestTimer.stop();
        finishPttTest();
    }
    // Auto -> Manual TX for every mode (FT does it again in its STOP below; that changes nothing).
    if (currentTxStage() > 0) pauseAutoStage(QStringLiteral("STOP"));
    if (m_chkWsprTx != nullptr && m_chkWsprTx->isChecked()) wsprStopBeacon(QStringLiteral("operator Stop"));
    if (!m_js8TxQueue.isEmpty()) {
        m_js8TxQueue.clear();
        js8ScheduleRepeats();
    }
    if (m_nativeWeakSignalTxPending) {
        cancelNativeWeakSignalPeriodTx(QStringLiteral("operator Stop"));
        m_js8PendingFrames.clear();
        m_js8PendingTxHz = 0;
        m_js8PendingAutoClass = 0;
        m_js8PendingNeedsAutoReply = false;
    }
    const bool ftMode = ui != nullptr && ui->cmbMode != nullptr && Ft8Mode::isFamilyMode(ui->cmbMode->currentText());
    const bool ftPending = m_ft8PendingTxArmed || m_hasDeferredFt8TxPlan || m_pendingFt8PttPrearmed || m_pendingFt8PttKeyed ||
                           m_ftTxWorkerRunning || m_ftSession.cqRepeatActive;
    if (ftMode || ftPending) stopFt8Shell();
    // R-U-P016 4: an unconfirmed PTT release (serial or CAT) or a split left prepared is retried by Stop in every mode,
    // also when nothing is transmitting.
    const bool releasePending = m_directPttReleaseFailed || m_ftSplitRestoreFailed || m_catCommand->faulted() ||
                                m_ftSplitPreparedForTx;
    if (m_cwKeyReleaseFailed || m_cwSerialActive || m_txPreparationPending || m_txRunning || releasePending ||
        (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning())) {
        stopImageTx();
    }
    syncTxStageUi();
    updateTxControlState();
}

QString MainWindow::txLevelKey() const
{
    const QString band = bandFromFrequencyHz(m_lastRigFrequencyHz);
    if (band.isEmpty() || ui == nullptr || ui->cmbMode == nullptr) {
        return QString();
    }
    // The key is a settings key: nothing but letters, digits and '-' in the mode part.
    QString mode = ui->cmbMode->currentText();
    mode.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9]+")), QStringLiteral("-"));
    return band + QLatin1Char('_') + mode;
}

void MainWindow::restoreTxLevelForContext()
{
    if (m_spinTxLevel == nullptr) {
        return;
    }
    // Without a remembered level for this band/mode (or band, for Tune) the control
    // keeps the last TX level, as JTDX does.
    int units = m_settings.txLevelUnits;
    const QString key = txLevelKey();
    if (m_txLevelTune) {
        const QString band = key.section(QLatin1Char('_'), 0, 0);
        if (!band.isEmpty() && m_settings.tuneLevelByBand.contains(band)) {
            units = m_settings.tuneLevelByBand.value(band);
        }
    } else if (!key.isEmpty() && m_settings.txLevelByBandMode.contains(key)) {
        units = m_settings.txLevelByBandMode.value(key);
    }
    {
        const QSignalBlocker block(m_spinTxLevel);
        m_spinTxLevel->setValue(TxLevel::dbFromUnits(units));
    }
    applyTxLevel();
}

void MainWindow::applyTxLevel()
{
    if (m_spinTxLevel == nullptr) {
        return;
    }
    const double gain = TxLevel::gainFromUnits(TxLevel::unitsFromDb(m_spinTxLevel->value()));
    if (m_txAudioEngine != nullptr) {
        m_txAudioEngine->setOutputGain(gain);
    }
    if (m_ftTxWorker != nullptr) {
        // Queued ahead of any start request, so the FT engine never starts with an older level.
        auto *worker = m_ftTxWorker;
        QMetaObject::invokeMethod(worker, [worker, gain] { worker->setOutputGain(gain); }, Qt::QueuedConnection);
    }
}

void MainWindow::handleTxLevelChanged(double db)
{
    const int units = TxLevel::unitsFromDb(db);
    const QString key = txLevelKey();
    if (m_txLevelTune) {
        const QString band = key.section(QLatin1Char('_'), 0, 0);
        if (!band.isEmpty()) {
            m_settings.tuneLevelByBand.insert(band, units);
        }
    } else {
        m_settings.txLevelUnits = units;
        if (!key.isEmpty()) {
            m_settings.txLevelByBandMode.insert(key, units);
        }
    }
    applyTxLevel();
    m_txLevelSaveTimer.start();
}

void MainWindow::setTxLevelTune(bool tune)
{
    if (m_txLevelTune == tune) {
        return;
    }
    m_txLevelTune = tune;
    if (m_spinTxLevel != nullptr) {
        m_spinTxLevel->setPrefix(tune ? uiText("tune_level_prefix", "Tune") + QLatin1Char(' ') : QString());
    }
    restoreTxLevelForContext();
}

double MainWindow::tuneToneHz() const
{
    // The mode's own TX audio frequency, so ATU/ALC see the same passband.
    const QString mode = ui->cmbMode->currentText();
    double hz = 1500.0;
    if (mode == RttyDecoder::modeName() && m_spinRttyMarkHz && m_spinRttyShiftHz)
        hz = m_spinRttyMarkHz->value() + m_spinRttyShiftHz->value() / 2.0;
    else if (mode == CwDecoder::modeName() && m_spinCwTxToneHz) hz = m_spinCwTxToneHz->value();
    else if (mode == Bpsk31Decoder::modeName() && m_spinBpsk31ToneHz) hz = m_spinBpsk31ToneHz->value();
    else if (mode == MfskDecoder::modeName() && m_spinMfskCenterHz) hz = m_spinMfskCenterHz->value();
    else if (mode == JttyDecoder::modeName()) hz = jttyCenterHz(true);
    else if (mode == HellschreiberDecoder::modeName() && m_spinHellToneHz) hz = m_spinHellToneHz->value();
    else if (Msk144Mode::isMode(mode) && m_spinMsk144TxFreq) hz = m_spinMsk144TxFreq->value();
    else if (Q65Mode::isFamilyMode(mode) && m_spinQ65TxFreq) hz = m_spinQ65TxFreq->value();
    else if (Js8Mode::isMode(mode) && m_spinJs8TxFreq) hz = m_spinJs8TxFreq->value();
    else if (WsprMode::isMode(mode) && m_spinWsprTxHz) hz = m_spinWsprTxHz->value();
    return qBound(300.0, hz, 2700.0);   // inside a 3 kHz TX filter
}

bool MainWindow::tuneActive() const
{
    if (Ft8Mode::isFamilyMode(ui->cmbMode->currentText()))
        return m_pendingFt8TxPlan.tune || (m_ftSession.lastTxPlan.tune && (m_txRunning || m_ftTxWorkerRunning));
    return m_tuneTxRunning && (m_txRunning || m_txPreparationPending);
}

void MainWindow::toggleTune()
{
    const QString mode = ui->cmbMode->currentText();
    if (Ft8Mode::isFamilyMode(mode)) {   // FT keeps its own tune (split handling)
        tuneFt8Shell();
        updateTuneButton();
        return;
    }
    if (m_tuneTxRunning && (m_txRunning || m_txPreparationPending)) {
        appendLog(uiText("tune_stop_log", "Tune stopped."));
        stopImageTx();
        return;
    }
    if (m_txRunning || m_txPreparationPending) {
        appendLog(uiText("tune_blocked_log", "Tune blocked: another transmission is running."), M3::LogLevel::Error);
        updateTuneButton();
        return;
    }
    if (mode == CwDecoder::modeName() && m_settings.cwTxMethod == QStringLiteral("serial_key")) {
        appendLog(uiText("tune_cw_serial_log", "Tune is not available with CW keying over the serial port; use the rig's own tune or switch the CW TX method to audio."));
        updateTuneButton();
        return;
    }
    if (m_wsprTxTimer.isActive() && m_chkWsprTx && m_chkWsprTx->isChecked())
        wsprStopBeacon(QStringLiteral("tune"));
    appendLog(uiText("tune_start_log", "Tune: carrier %1 Hz (max. %2 s; Tune again stops it).").arg(qRound(tuneToneHz())).arg(m_settings.tuneSeconds));
    m_tuneTxRequested = true;
    m_tuneTxRunning = true;
    setTxLevelTune(true);
    startImageTx();
    if (!m_txRunning && !m_txPreparationPending) {   // refused before keying
        m_tuneTxRequested = false;
        m_tuneTxRunning = false;
        setTxLevelTune(false);
    }
    updateTuneButton();
}

void MainWindow::updateTuneButton()
{
    if (m_btnTune == nullptr) return;
    const bool active = tuneActive();
    const QSignalBlocker block(m_btnTune);
    m_btnTune->setChecked(active);
    m_btnTune->setEnabled(active || (!m_txRunning && !m_txPreparationPending && !m_offlineAnalysisActive));
    M3Ui::setSemanticRole(m_btnTune, active ? QStringLiteral("negative") : QString());
}

// P-31: the transport TX button starts the FT transmission in FT4/FT8. Enabled exactly when the former FT TX button was:
// no transmission running or being prepared, no message armed yet, no WAV analysis.
bool MainWindow::ftTransportTxEnabled() const
{
    return !m_txRunning && !m_txPreparationPending && !m_ftTxWorkerRunning && !m_ft8PendingTxArmed &&
           !m_offlineAnalysisActive;
}

// The transport TX button is red while the station really transmits (see setupCustomWidgets).
void MainWindow::updateTxActiveIndicator()
{
    if (ui == nullptr || ui->btnTxTone == nullptr) return;
    // Only confirmed states: the rig's CAT PTT readback, or TX audio whose playback the output confirmed.
    // m_txRunning / m_ftTxWorkerRunning are set while the output is still being prepared (VOX would show red
    // before any audio), so they do not count.
    // A confirmation only counts while a transmission is still running, so a stop path that skips handleTxStopped()
    // (e.g. the FT STOP watchdog) cannot leave the button red.
    const bool txActive = m_txRunning || m_ftTxWorkerRunning || (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning());
    if (m_txAudioConfirmed && !txActive) m_txAudioConfirmed = false;
    const bool transmitting = m_lastRigPttOn || m_txAudioConfirmed;
    // TX design 16.12.: the frequency display turns red while the station transmits (the transport button is Stop).
    if (m_lcdRigReadoutFrequency != nullptr && m_lcdRigReadoutFrequency->property("transmitting").toBool() != transmitting) {
        static QPalette normal;
        static bool haveNormal = false;
        if (!haveNormal) { normal = m_lcdRigReadoutFrequency->palette(); haveNormal = true; }
        if (transmitting) {
            QPalette red = normal;
            const QColor tx(0xE5, 0x39, 0x35);
            for (QPalette::ColorRole role : {QPalette::WindowText, QPalette::Light, QPalette::Dark, QPalette::Text})
                red.setColor(role, tx);
            m_lcdRigReadoutFrequency->setPalette(red);
        } else {
            m_lcdRigReadoutFrequency->setPalette(normal);
        }
        m_lcdRigReadoutFrequency->setProperty("transmitting", transmitting);
        m_lcdRigReadoutFrequency->update();
    }
}
