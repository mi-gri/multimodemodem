// Receiving of MainWindow: receiver state, mode change, RX start and stop, live decoder configuration, RX audio recording.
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

void MainWindow::setReceiverRunning(bool running)
{
    m_rxRunning = running;
    scheduleLiveRxConfig();
    updateWeakSignalLiveInputs();

    if (!m_rxRunning && !m_txRunning && m_rttyScopeWidget != nullptr) {
        m_rttyScopeWidget->setTrace(QVector<QPointF>(), 0.0, false);
    }

    const bool idle = !m_rxRunning && !m_txRunning && !m_offlineAnalysisActive;
    const bool configurable = !m_txRunning && !m_offlineAnalysisActive;

    ui->btnStartRx->setEnabled(!m_offlineAnalysisActive);   // during TX: RX ends the transmission (P-31)
    ui->btnStopRx->setEnabled(m_rxRunning);

    ui->cmbMode->setEnabled(idle);

    ui->btnTxTone->setEnabled(true);   // Stop (TX design 16.12.): always usable
    ui->btnTestPtt->setEnabled(idle);

    ui->cmbFaxLpm->setEnabled(configurable);
    ui->spinFaxBlackHz->setEnabled(configurable);
    ui->spinFaxWhiteHz->setEnabled(configurable);
    ui->chkFaxAutoStartPhasing->setEnabled(configurable);
    ui->chkFaxAutoToneTracking->setEnabled(configurable);
    ui->chkFaxInputBandpass->setEnabled(configurable);
    ui->chkFaxAutoSlant->setEnabled(false);
    ui->spinFaxSlantPpm->setEnabled(false);
    ui->cmbFaxLinePreset->setEnabled(configurable);
    ui->spinFaxImageLines->setEnabled(false);
    ui->chkFaxEndOfSignal->setEnabled(configurable);
    ui->spinFaxEndTimeoutSec->setEnabled(configurable);
    ui->chkFaxAutoSave->setEnabled(configurable);
    ui->editFaxOutputFolder->setEnabled(configurable);
    ui->btnFaxBrowseOutputFolder->setEnabled(configurable);
    ui->btnFaxAnalyzeWav->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    if (m_btnFaxForceRx != nullptr) m_btnFaxForceRx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    ui->actionOpenWeatherFaxWav->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    ui->cmbSstvMode->setEnabled(configurable);
    ui->chkSstvAutoSync->setEnabled(configurable);
    ui->spinSstvHorizontalShift->setEnabled(configurable);
    ui->spinSstvRedShift->setEnabled(configurable);
    ui->spinSstvBlueShift->setEnabled(configurable);
    if(m_btnSstvClearAdjust)m_btnSstvClearAdjust->setEnabled(configurable);
    ui->btnSstvAnalyzeWav->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    if (m_btnSstvForceRx != nullptr) m_btnSstvForceRx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    ui->btnSstvResetImage->setEnabled(configurable);
    ui->btnSstvSaveImage->setEnabled(configurable);
    ui->btnSstvZoomFit->setEnabled(true);
    ui->btnSstvZoom100->setEnabled(true);
    ui->btnSstvZoomOut->setEnabled(true);
    ui->btnSstvZoomIn->setEnabled(true);

    if (m_cmbRttyPreset != nullptr) {
        m_cmbRttyPreset->setEnabled(configurable);
        m_spinRttyBaud->setEnabled(configurable);
        m_spinRttyShiftHz->setEnabled(configurable);
        m_spinRttyMarkHz->setEnabled(configurable);
        m_chkRttyReverse->setEnabled(configurable);
        m_chkRttyAfc->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_spinRttyAfcRangeHz->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        if (m_chkRttyMultiDecode != nullptr) {
            const bool monitorConfigurable = !m_txRunning && !m_offlineAnalysisActive;
            const bool monitorEnabled = monitorConfigurable && m_chkRttyMultiDecode->isChecked();
            m_chkRttyMultiDecode->setEnabled(monitorConfigurable);
            if (m_spinRttyMaxDecoders != nullptr) m_spinRttyMaxDecoders->setEnabled(monitorEnabled);
        }
        m_txtRttyTx->setEnabled(!m_offlineAnalysisActive);
        m_txtRttyTx->setReadOnly(m_txRunning || m_offlineAnalysisActive);
        m_btnRttyLoadTxText->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_btnRttyClearTx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_btnRttyClearRx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    }

    if (m_spinBpsk31ToneHz != nullptr) {
        if (m_cmbBpsk31Variant != nullptr) {
            m_cmbBpsk31Variant->setEnabled(configurable);
        }
        m_spinBpsk31ToneHz->setEnabled(configurable);
        m_chkBpsk31Afc->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_spinBpsk31AfcRangeHz->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_chkBpsk31Invert->setEnabled(configurable);
        m_txtBpsk31Tx->setEnabled(!m_offlineAnalysisActive);
        m_txtBpsk31Tx->setReadOnly(m_txRunning || m_offlineAnalysisActive);
        m_btnBpsk31LoadTxText->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_btnBpsk31ClearTx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_btnBpsk31ClearRx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    }

    if (m_spinMfskCenterHz != nullptr) {
        if (m_cmbMfskVariant != nullptr) {
            m_cmbMfskVariant->setEnabled(configurable);
        }
        m_spinMfskCenterHz->setEnabled(configurable);
        m_chkMfskAfc->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_spinMfskAfcRangeHz->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_txtMfskTx->setEnabled(!m_offlineAnalysisActive);
        m_txtMfskTx->setReadOnly(m_txRunning || m_offlineAnalysisActive);
        m_btnMfskLoadTxText->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_btnMfskClearTx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_btnMfskClearRx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    }

    // The JTTY markers may be moved while receiving; the text field stays usable during TX (text is typed while sending).
    for (QSpinBox *box : {m_spinJttyToneHz, m_spinJttyTxToneHz}) if (box != nullptr) box->setEnabled(!m_txRunning && !m_offlineAnalysisActive);

    if (m_spinCwToneHz != nullptr) {
        m_spinCwToneHz->setEnabled(configurable);
        if (m_chkCwAutoWpmA != nullptr) m_chkCwAutoWpmA->setEnabled(configurable);
        if (m_chkCwAutoWpmB != nullptr) m_chkCwAutoWpmB->setEnabled(configurable);
        if (m_spinCwWpmA != nullptr) m_spinCwWpmA->setEnabled(configurable && !(m_chkCwAutoWpmA != nullptr && m_chkCwAutoWpmA->isChecked()));
        if (m_spinCwWpmB != nullptr) m_spinCwWpmB->setEnabled(configurable && !(m_chkCwAutoWpmB != nullptr && m_chkCwAutoWpmB->isChecked()));
        if (m_spinCwTxWpm != nullptr) m_spinCwTxWpm->setEnabled(configurable);
        updateCwDualRxStatusLabel();
        if (m_chkCwAutoBandwidth != nullptr) m_chkCwAutoBandwidth->setEnabled(configurable);
        m_spinCwBandwidthHz->setEnabled(configurable &&
            !(m_chkCwAutoBandwidth != nullptr && m_chkCwAutoBandwidth->isChecked()));
        m_chkCwAfc->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_spinCwAfcRangeHz->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        if (m_cmbCwDecodeEngine) m_cmbCwDecodeEngine->setEnabled(configurable);
        if (m_settings.cwDecodeEngine != QStringLiteral("native")) {
            for (QWidget* w : QList<QWidget*>{m_spinCwWpmA, m_spinCwWpmB, m_chkCwAutoWpmA,
                    m_chkCwAutoWpmB, m_chkCwAutoBandwidth, m_spinCwBandwidthHz, m_chkCwAfc, m_spinCwAfcRangeHz})
                if (w) w->setEnabled(false);
        }
        m_btnCwClearRx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        if (m_btnCwClearRxB != nullptr) m_btnCwClearRxB->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        if (m_txtCwTx != nullptr) {
            m_txtCwTx->setEnabled(!m_offlineAnalysisActive);
            m_txtCwTx->setReadOnly(m_txRunning || m_offlineAnalysisActive);
        }
        if (m_btnCwLoadTxText != nullptr) m_btnCwLoadTxText->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        if (m_btnCwClearTx != nullptr) m_btnCwClearTx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    }

    if (m_spinHellToneHz != nullptr) {
        if (m_cmbHellVariant != nullptr) {
            m_cmbHellVariant->setEnabled(configurable);
        }
        m_spinHellToneHz->setEnabled(configurable);
        m_spinHellColumnRate->setEnabled(configurable);
        m_spinHellBandwidthHz->setEnabled(configurable);
        if (m_sliderHellPaperScale != nullptr) {
            m_sliderHellPaperScale->setEnabled(!m_offlineAnalysisActive);
        }
        m_chkHellAfc->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_spinHellAfcRangeHz->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_txtHellTx->setEnabled(!m_offlineAnalysisActive);
        m_txtHellTx->setReadOnly(m_txRunning || m_offlineAnalysisActive);
        m_btnHellLoadTxText->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_btnHellClearTx->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        m_btnHellResetImage->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    }



    updateFt8ControlStates();

    ui->btnFaxResetImage->setEnabled(configurable);
    ui->btnFaxSaveImage->setEnabled(configurable);
    ui->btnFaxZoomFit->setEnabled(true);
    ui->btnFaxZoom100->setEnabled(true);
    ui->btnFaxZoomOut->setEnabled(true);
    ui->btnFaxZoomIn->setEnabled(true);

    if (m_txRunning) {
        ui->lblAppStatus->setText(uiText("status_tx_active", "TX active"));
        updateMainStateButton();
        updateTxControlState();
        return;
    }

    if (m_offlineAnalysisActive) {
        ui->lblAppStatus->setText(uiText("status_wav_analysis", "WAV analysis"));
        updateMainStateButton();
        updateTxControlState();
        return;
    }

    ui->lblAppStatus->setText(m_rxRunning
        ? uiText("status_rx_running", "RX running")
        : uiText("ready", "Ready"));
    updateMainStateButton();
    updateTxControlState();
}

void MainWindow::updateMainStateButton()
{
    if (ui->btnStartRx == nullptr) {
        return;
    }
    // U-033: RX on = green (light and dark themes; red stays reserved for transmitting), RX off = neutral.
    {
        const bool rxOn = (m_rxRunning || m_rxStartPending) && !m_offlineAnalysisActive;
        if (ui->btnStartRx->property("rxOn").toBool() != rxOn || ui->btnStartRx->styleSheet().isEmpty()) {
            ui->btnStartRx->setProperty("rxOn", rxOn);
            ui->btnStartRx->setStyleSheet(QStringLiteral(
                "QPushButton#btnStartRx[rxOn=\"true\"] { background-color: #2E7D32; color: #FFFFFF; font-weight: bold; border: 1px solid #1B5E20; }"
                "QPushButton#btnStartRx[rxOn=\"false\"] { font-weight: normal; }"));
            ui->btnStartRx->setToolTip(rxOn ? uiText("rx_on_tooltip", "RX is on: click to stop reception.")
                                            : uiText("rx_off_tooltip", "RX is off: click to start reception."));
        }
    }

    if (m_txRunning || m_txPreparationPending) {
        // P-31: the button stays RX while transmitting (TX is the red button beside it); a click ends the
        // transmission and returns to receive.
        ui->btnStartRx->setText(uiText("button.transport_rx", "▶ RX"));
        ui->btnStartRx->setEnabled(!m_offlineAnalysisActive);
        return;
    }

    if (m_offlineAnalysisActive) {
        ui->btnStartRx->setText(uiText("button.transport_wav", "… WAV"));
        ui->btnStartRx->setEnabled(false);
        return;
    }

    if (m_rxRunning || m_rxStartPending) {
        ui->btnStartRx->setText(uiText("button.transport_rx_stop", "■ RX"));
        ui->btnStartRx->setEnabled(true);
        return;
    }

    ui->btnStartRx->setText(uiText("button.transport_rx", "▶ RX"));
    ui->btnStartRx->setEnabled(true);
}

bool MainWindow::prepareForOfflineAnalysis(const QString &label)
{
    if (m_txRunning || (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning())) {
        QMessageBox::information(
            this,
            label,
            M3I18n::text(QStringLiteral("Stop TX before analyzing a WAV test file."))
            );
        return false;
    }

    if (m_audioEngine != nullptr && (m_rxStartPending || m_audioEngine->isRunning())) {
        appendLog(label + ": stopping live RX first.");
        stopAudioInputBlocking();
        handleAudioStopped();
    }

    m_rxRunning = false;
    m_offlineAnalysisActive = true;
    setReceiverRunning(false);
    return true;
}

void MainWindow::requestModeChange(const QString &modeName)
{
    if (ui->cmbMode == nullptr || modeName.isEmpty()) {
        return;
    }

    const QString currentMode = ui->cmbMode->currentText();
    if (RadioTelescopeMode::isMode(modeName) && !RadioTelescopeMode::isMode(currentMode) &&
        !radioTelescopeModeAvailable()) {
        QMessageBox notice(QMessageBox::Information,
                           uiText("radio_telescope_mode_title", "Radio Telescope"),
                           uiText("radio_telescope_mode_needs_rotator", "The Radio Telescope mode only works with a rotator: the antenna is moved across the sky and the received level is drawn as a sky map.\n\nEnable and configure a rotator under Settings > Rotator first."),
                           QMessageBox::Ok, this);
        QPushButton *bench = notice.addButton(
            uiText("radio_telescope_allow_no_rotator", "Bench test without rotator (no real sky map)"),
            QMessageBox::AcceptRole);
        bench->setToolTip(uiText("radio_telescope_allow_no_rotator_tip", "Disabled by default. Use only for audio/heatmap bench tests: the antenna will not move, so the map is not a real sky survey."));
        notice.setDefaultButton(QMessageBox::Ok);
        notice.exec();
        if (notice.clickedButton() == bench && m_chkRadioTelescopeAllowNoRotator != nullptr) {
            // Persisted by the check box's own toggled handler.
            m_chkRadioTelescopeAllowNoRotator->setChecked(true);
            appendLog(QStringLiteral("Radio Telescope: bench test without rotator enabled."));
        } else {
            appendLog(QStringLiteral("Mode change blocked: Radio Telescope needs an enabled rotator."), M3::LogLevel::Error);
            // The Mode menu already checked the refused action; move the check back.
            for (QAction *action : findChildren<QAction *>()) {
                if (action->actionGroup() != nullptr && action->isCheckable() &&
                    action->data().toString() == currentMode) {
                    action->setChecked(true);
                    break;
                }
            }
            return;
        }
    }
    const bool txActive = m_txPreparationPending || m_txRunning ||
                          (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning());
    const bool rxActive = m_rxStartPending || m_rxStopPending || m_rxRunning ||
                          (m_audioEngine != nullptr && m_audioEngine->isRunning());

    if (m_offlineAnalysisActive) {
        appendLog("Mode change blocked: WAV analysis is active.", M3::LogLevel::Error);
        QMessageBox::information(
            this,
            M3I18n::text(QStringLiteral("Change mode")),
            M3I18n::text(QStringLiteral("Wait for WAV analysis to finish before changing modem mode."))
            );
        return;
    }

    if (!txActive && !rxActive) {
        if (currentMode != modeName) {
            ui->cmbMode->setCurrentText(modeName);
            appendLog("Mode changed to " + shortModeLabel(modeName) + ".");
        }
        return;
    }

    if (currentMode == modeName && rxActive && !txActive) {
        return;
    }

    m_pendingModeName = modeName;
    m_pendingModeRestartRx = true;

    appendLog(QString("Changing mode to %1: stopping active audio first.")
                  .arg(shortModeLabel(modeName)));

    if (txActive) {
        m_returnToRxAfterTx = false;
        m_txFinishedNaturally = false;

        stopImageTx();
        if (m_pendingModeName.isEmpty()) return;
        m_returnToRxAfterTx = false;
        if (!m_txRunning && !m_ftTxWorkerRunning) {
            if (rxActive) requestAudioInputStop();
            else finishPendingModeChange();
        }
        return;
    }

    if (rxActive && m_audioEngine != nullptr) {
        requestAudioInputStop();
        return;
    }

    finishPendingModeChange();
}

void MainWindow::finishPendingModeChange()
{
    if (m_pendingModeName.isEmpty() || ui->cmbMode == nullptr) {
        return;
    }

    // RX and TX acknowledge independently. An early capture-stop reply must
    // not switch the decoder/UI while a TX worker is still releasing output.
    if (m_txRunning || m_ftTxWorkerRunning || m_txPreparationPending) return;
    if (m_rxStartPending || m_rxStopPending ||
        (m_audioEngine && m_audioEngine->isRunning())) {
        if (!m_rxStopPending) requestAudioInputStop();
        return;
    }
    const QString targetMode = m_pendingModeName;
    const bool restartRx = m_pendingModeRestartRx;

    m_pendingModeName.clear();
    m_pendingModeRestartRx = false;

    if (ui->cmbMode->currentText() != targetMode) {
        ui->cmbMode->setCurrentText(targetMode);
    }

    setReceiverRunning(false);
    updateWaterfallMarkers();
    updateTxPreview();

    appendLog("Mode changed to " + shortModeLabel(targetMode) + ".");

    if (!restartRx) {
        return;
    }

    QTimer::singleShot(250, this, [this]() {
        if (m_pendingModeName.isEmpty() &&
            !m_txRunning &&
            !m_offlineAnalysisActive &&
            (m_audioEngine == nullptr || !m_audioEngine->isRunning())) {
            appendLog("Restarting RX after mode change.");
            startRx();
        }
    });
}

void MainWindow::handleModeChanged(const QString &modeName)
{
    ++m_ftCqResumeGen;   // a pending automatic CQ resume never survives a mode change
    // TX design 16.12.: a real mode change ends the Auto stage (each mode has its own stages): back to Manual TX.
    // The same mode again (Settings apply, start-up restore) changes nothing.
    if (modeName != m_txStageLastMode) {
        if (!m_txStageLastMode.isEmpty() && m_ft8AutoModeEnabled) {
            m_txStageReason = uiText("tx_stage_reason_mode", "mode change");
            setAutoModeEnabledFromUi(false);
        }
        m_txStageLastMode = modeName;
        m_txStageOther = 0;
    }
    syncTxStageUi();
    if (!WsprMode::isMode(modeName) && m_chkWsprTx != nullptr && m_chkWsprTx->isChecked())
        wsprStopBeacon(QStringLiteral("mode changed"));
    restoreTxLevelForContext();
    m_rttySkimmerSpots.clear();
    if (m_waterfallWidget) m_waterfallWidget->clearSkimmer();
    if (m_rttyMultiDecoder) invokeRxDecoder(m_rttyMultiDecoder, &RttyMultiDecoder::reset);
    if (m_dspEngine != nullptr) QMetaObject::invokeMethod(m_dspEngine, "setNarrowBandDisplay",
        Qt::QueuedConnection, Q_ARG(bool, modeName == RttyDecoder::modeName() || modeName == CwDecoder::modeName()));
    // FT8/FT4: a fine waterfall like JTDX's, in which the tones of a signal
    // stand apart (FT8 6.25 Hz, FT4 20.8 Hz spacing). Other modes keep the
    // shorter FFT, whose shorter window does not smear CW/RTTY characters.
    if (m_dspEngine != nullptr) QMetaObject::invokeMethod(m_dspEngine, "setTargetBinHz",
        Qt::QueuedConnection, Q_ARG(double, waterfallTargetBinHz(modeName)));
    if (m_dspEngine != nullptr) QMetaObject::invokeMethod(m_dspEngine, "setTargetRowSeconds",
        Qt::QueuedConnection, Q_ARG(double, waterfallRowSecondsForMode(modeName)));
    // WSPR: only its band with some room (1200-1800 Hz), at full resolution.
    applyWaterfallRangeForMode(modeName);
    if (m_waterfallWidget != nullptr) m_waterfallWidget->setPeriodMs(Js8Mode::isMode(modeName) ? js8WaterfallPeriodMs() : waterfallPeriodMs(modeName));
    if(m_txPreparationPending)stopImageTx();
    if (m_nativeWeakSignalTxPending) {
        const bool sameFamily =
            (Msk144Mode::isMode(modeName) && Msk144Mode::isMode(m_nativeWeakSignalTxMode)) ||
            (Q65Mode::isFamilyMode(modeName) && Q65Mode::isFamilyMode(m_nativeWeakSignalTxMode)) ||
            (Js8Mode::isMode(modeName) && Js8Mode::isMode(m_nativeWeakSignalTxMode));
        if (!sameFamily) {
            cancelNativeWeakSignalPeriodTx(QStringLiteral("mode changed"));
        }
    }
    const auto setDecoderReady = [this](const QString &label) {
        if (ui != nullptr && ui->lblDecoderState != nullptr) {
            ui->lblDecoderState->setText(uiText("decoder_ready_short", "%1 ready").arg(label));
            ui->lblDecoderState->setToolTip(uiText("decoder_ready_tip", "%1 receive decoder is ready.").arg(label));
        }
    };
    const QString ftPerfModeName = modeName.trimmed().toUpper();
    if (Ft8Mode::isFamilyMode(modeName)) {
        if (m_rxRunning && m_ftCallerQueueMode != ftPerfModeName)
            discardFtSlotsAfterChange(QStringLiteral("mode_change"), 0);
        if (!m_ftCallerQueueMode.isEmpty() && m_ftCallerQueueMode != ftPerfModeName) {
            // U-017: FT8 <-> FT4 ends the QSO and every armed or deferred plan of the old mode as leaving FT does.
            // An FT8 retry armed before the switch was otherwise keyed in FT4 with the FT8 waveform (no audio) and
            // then repeated in FT4 although Auto had paused.
            if (m_ftSession.qsoActive || m_ftSession.cqRepeatActive || m_ft8PendingTxArmed || m_hasDeferredFt8TxPlan)
                stopFt8Sequencer(QStringLiteral("FT mode changed"));
            clearFt8CallerQueue(QStringLiteral("FT mode changed"));
            m_workQueue.removeSource(M3::QueueSource::AutoCq); m_workQueue.removeSource(M3::QueueSource::Manual); m_ft8AutoCqBusySlots.clear(); persistFtQueueKeeps(); refreshFtCqWorkListUi();
        }
        m_ftCallerQueueMode = ftPerfModeName;
        if (!m_ftQueueKeepsRestored) restoreFtQueueKeeps();   // started in another mode: the kept FT stations now
    } else {
        // A QSO or CQ sequence cannot continue in another mode. Without this
        // the session stayed "QSO active" after returning to FT8 and blocked
        // Auto QSO and CQ repeat (seen after FT8 -> WSPR during a call).
        if (m_ftSession.qsoActive || m_ftSession.cqRepeatActive || m_ft8PendingTxArmed || m_hasDeferredFt8TxPlan) {
            stopFt8Sequencer(QStringLiteral("left FT mode"));
        }
        if (m_workQueue.count(M3::QueueSource::Caller) > 0) {
            clearFt8CallerQueue(QStringLiteral("left FT mode"));
        }
        m_ftCallerQueueMode.clear();
        m_workQueue.removeSource(M3::QueueSource::AutoCq); m_workQueue.removeSource(M3::QueueSource::Manual); m_ft8AutoCqBusySlots.clear(); persistFtQueueKeeps(); refreshFtCqWorkListUi();
    }
    if (Ft8Mode::isFamilyMode(modeName) && m_ft8RecentLiveDecodeModeName != ftPerfModeName) {
        m_ft8RecentLiveDecodeMs.clear();
        m_ft8RecentLiveDecodeSlots.clear();
        m_ft8RecentLiveDecodeModeName = ftPerfModeName;
    }

    if (!RadioTelescopeMode::isMode(modeName) && m_radioTelescopeScanActive) {
        stopRadioTelescopeScan(false);
    }

    updateCentralDisplayForMode(modeName);
    populateQsoFormDefaults(activeQsoForm(), modeName);
    updateBandSchedulerTabForMode(modeName);
    updateDspTabForMode(modeName);
    updateRttyContestTabVisibility(modeName);

    updateFtUtcClockVisibility(modeName);

    if (modeName == WeatherFaxDecoder::modeName()) {
        ui->stkModeSettings->setCurrentWidget(ui->pageFaxSettings);
        setDecoderReady(QStringLiteral("WEFAX"));

        if (m_faxImageWidget != nullptr) {
            m_faxImageWidget->setLineStartOffset(m_spinFaxLineStart != nullptr ? m_spinFaxLineStart->value() : 0);
            m_faxImageWidget->setImage(m_rxDecoderWorker->image(m_weatherFaxDecoder));
        }
    } else if (modeName == SstvDecoder::modeName()) {
        ui->stkModeSettings->setCurrentWidget(ui->pageSstvSettings);
        applySstvSettings();
        setDecoderReady(QStringLiteral("SSTV"));

        if (m_faxImageWidget != nullptr) {
            m_faxImageWidget->setLineStartOffset(0);   // SSTV has its own horizontal position
            m_faxImageWidget->setImage(m_rxDecoderWorker->image(m_sstvDecoder));
        }
    } else if (modeName == RttyDecoder::modeName()) {
        if (m_pageRttySettings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageRttySettings);
        }
        applyRttySettings();
        setDecoderReady(QStringLiteral("RTTY"));
    } else if (modeName == Bpsk31Decoder::modeName()) {
        if (m_pageBpsk31Settings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageBpsk31Settings);
        }
        applyBpsk31Settings();
        setDecoderReady(QStringLiteral("PSK/QPSK"));
    } else if (modeName == MfskDecoder::modeName()) {
        if (m_pageMfskSettings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageMfskSettings);
        }
        applyMfskSettings();
        setDecoderReady(QStringLiteral("MFSK"));
    } else if (modeName == JttyDecoder::modeName()) {
        if (m_pageJttySettings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageJttySettings);
        }
        applyJttySettings();
        setDecoderReady(QStringLiteral("JTTY"));
    } else if (modeName == CwDecoder::modeName()) {
        if (m_pageCwSettings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageCwSettings);
        }
        applyCwSettings();
        setDecoderReady(QStringLiteral("CW"));
    } else if (modeName == HellschreiberDecoder::modeName()) {
        if (m_pageHellSettings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageHellSettings);
        }
        applyHellSettings();
        setDecoderReady(QStringLiteral("Hellschreiber"));

        if (m_lblHellRaster != nullptr) {
            const QImage image = m_rxDecoderWorker->image(m_hellDecoder);
            updateHellRasterDisplay(image);
        }
    } else if (WsprMode::isMode(modeName)) {
        if (m_pageWsprSettings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageWsprSettings);
        }
    } else if (RadioTelescopeMode::isMode(modeName)) {
        if (m_pageRadioTelescopeSettings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageRadioTelescopeSettings);
        }
        applyRadioTelescopeSettings();
        setDecoderReady(uiText("radio_telescope", "Radio Telescope"));
    } else if (Msk144Mode::isMode(modeName)) {
        if (m_pageMsk144Settings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageMsk144Settings);
        }
        applyMsk144Settings();
        setDecoderReady(QStringLiteral("MSK144"));
    } else if (Q65Mode::isFamilyMode(modeName)) {
        if (m_pageQ65Settings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageQ65Settings);
        }
        applyQ65Settings();
        setDecoderReady(Q65Mode::modeName(currentQ65Submode()));
    } else if (Js8Mode::isMode(modeName)) {
        // Heartbeat/CQ repeats restart their interval on entering JS8; an
        // interval that ran out in another mode is not caught up at once.
        js8ScheduleFullInterval();
        if (m_pageJs8Settings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageJs8Settings);
        }
        applyJs8Settings();
        // As FT8/FT4: switching to JS8 tunes the rig to the JS8 frequency of
        // the band it is on (the saved JS8 band without a CAT reading).
        if (m_cmbJs8Band != nullptr && m_lastRigFrequencyHz > 0.0) {
            const int idx = m_cmbJs8Band->findText(bandFromFrequencyHz(m_lastRigFrequencyHz));
            if (idx >= 0 && idx != m_cmbJs8Band->currentIndex()) {
                const QSignalBlocker block(m_cmbJs8Band);
                m_cmbJs8Band->setCurrentIndex(idx);
            }
        }
        if (m_settings.frequencyQsyOnModeChange && !m_suppressModeChangeQsy) js8QsyToSelectedBand(true);
        js8UpdateBandUi();
        setDecoderReady(QStringLiteral("JS8 ") + Js8Mode::submodeName(currentJs8Submode()));
    } else if (Ft8Mode::isFamilyMode(modeName)) {
        if (m_pageFt8Settings != nullptr) {
            ui->stkModeSettings->setCurrentWidget(m_pageFt8Settings);
        }
        applyFt8Settings();
        if (m_settings.frequencyQsyOnModeChange && !m_suppressModeChangeQsy) qsyRigToSelectedFtBand(true);
        const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
        if (profile.interoperableCoreAvailable) {
            setDecoderReady(profile.shortLabel);
        } else {
            ui->lblDecoderState->setText(uiText("decoder_unavailable_short", "%1 unavailable").arg(profile.shortLabel));
            ui->lblDecoderState->setToolTip(uiText("decoder_unavailable_tip", "%1 receive decoder is unavailable in this build.").arg(profile.shortLabel));
        }
        updateFt8SlotStatus();
    }

    qsyForModeChange(modeName);
    updateWeakSignalLiveInputs();
    syncRigSideband();
    updateSideTabsForMode(modeName);
    if (ui->sideTabWidget != nullptr && ui->sideTabWidget->tabBar()->count() > 0) {
        // Qt 5.15: hiding a tab (Parameter/Contest/Frequencies per mode) leaves
        // its old width as a gap until the bar lays out again; setTabText()
        // forces that layout without changing anything.
        QTabBar *bar = ui->sideTabWidget->tabBar();
        bar->setTabText(0, bar->tabText(0));
    }

    updateWaterfallMarkers();
    updateTxPreview();
}

void MainWindow::syncLiveRxConfig()
{
    m_rxConfigPending=false;
    if (!m_rxDecoderWorker || m_shutdownInProgress || !ui->cmbMode) return;
    RxDecoderWorker::Config config;
    config.mode=ui->cmbMode->currentText();
    const bool supported=config.mode==RttyDecoder::modeName() || config.mode==CwDecoder::modeName()
        || config.mode==WeatherFaxDecoder::modeName() || config.mode==SstvDecoder::modeName()
        || config.mode==Bpsk31Decoder::modeName() || config.mode==MfskDecoder::modeName()
        || config.mode==HellschreiberDecoder::modeName() || config.mode==Msk144Decoder::modeName()
        || RadioTelescopeMode::isMode(config.mode);
    config.enabled=supported && m_rxRunning && !m_txRunning && !m_offlineAnalysisActive;
    config.filter=decoderConditionerConfig();
    config.multi=m_settings.rttyMultiDecodeEnabled;
    if(config.mode==RttyDecoder::modeName()) {
        config.afc=m_chkRttyAfc && m_chkRttyAfc->isChecked();
        config.afcRange=m_spinRttyAfcRangeHz?m_spinRttyAfcRangeHz->value():20;
    } else if(config.mode==Bpsk31Decoder::modeName()) {
        config.afc=m_chkBpsk31Afc && m_chkBpsk31Afc->isChecked();
        config.afcRange=m_spinBpsk31AfcRangeHz?m_spinBpsk31AfcRangeHz->value():20;
    } else if(config.mode==HellschreiberDecoder::modeName()) {
        config.hellFsk105=m_cmbHellVariant && m_cmbHellVariant->currentData().toString()==QStringLiteral("FSK105");
        config.afc=m_chkHellAfc && m_chkHellAfc->isChecked();
        config.afcRange=m_spinHellAfcRangeHz?m_spinHellAfcRangeHz->value():20;
    }
    QMetaObject::invokeMethod(m_rxDecoderWorker,[worker=m_rxDecoderWorker,config](){worker->configure(config);},Qt::QueuedConnection);
}

void MainWindow::scheduleLiveRxConfig()
{
    if(m_rxConfigPending)return;
    m_rxConfigPending=true;
    QTimer::singleShot(0,this,&MainWindow::syncLiveRxConfig);
}

void MainWindow::toggleRxReady()
{
    if (m_shutdownInProgress || m_runtimeShutdownComplete) {
        return;
    }

    if (m_offlineAnalysisActive) {
        return;
    }

    // P-31: RX during a transmission (or its preparation) ends it and returns to receive; the stop path restarts RX.
    // An armed FT slot or a PTT already confirmed before the audio start counts as TX too: otherwise RX would only
    // stop/start the receiver and the plan would key the rig at the boundary anyway (security check 09.12.).
    if (m_txRunning || m_txPreparationPending || m_ftTxWorkerRunning ||
        m_ft8PendingTxArmed || m_pendingFt8PttPrearmed || m_pendingFt8PttKeyed ||
        (m_txAudioEngine != nullptr && m_txAudioEngine->isRunning())) {
        appendLog(uiText("transport_rx_stops_tx_log", "RX pressed during TX: stopping the transmission."));
        stopImageTx();
        return;
    }

    if (m_rxStartPending || m_rxRunning || (m_audioEngine != nullptr && m_audioEngine->isRunning())) {
        stopRx();
        return;
    }

    // FT4/FT8 (P-31): this is the only RX button; it prepares the FT decoder as the former FT RX button did.
    if (ui != nullptr && ui->cmbMode != nullptr && Ft8Mode::isFamilyMode(ui->cmbMode->currentText())) {
        startFt8RxShell();
        return;
    }
    startRx();
}

void MainWindow::startRx()
{
    if (m_shutdownInProgress || m_runtimeShutdownComplete) {
        return;
    }

    if (m_offlineAnalysisActive) {
        appendLog("RX start blocked: offline analysis is active.", M3::LogLevel::Error);
        return;
    }

    if (m_txRunning || m_txPreparationPending) {
        appendLog("RX start blocked: TX/PTT is active.", M3::LogLevel::Safety);
        return;
    }

    if (m_rxStartPending || (m_audioEngine->isRunning() && !m_rxStopPending)) {
        appendLog("RX is already running.");
        return;
    }

    const QString modeName = ui->cmbMode->currentText();
    // The mode restored at start-up may not have passed handleModeChanged().
    if (m_dspEngine != nullptr) QMetaObject::invokeMethod(m_dspEngine, "setTargetBinHz",
        Qt::QueuedConnection, Q_ARG(double, waterfallTargetBinHz(modeName)));
    if (m_dspEngine != nullptr) QMetaObject::invokeMethod(m_dspEngine, "setTargetRowSeconds",
        Qt::QueuedConnection, Q_ARG(double, waterfallRowSecondsForMode(modeName)));
    applyWaterfallRangeForMode(modeName);
    if (m_waterfallWidget != nullptr) m_waterfallWidget->setPeriodMs(Js8Mode::isMode(modeName) ? js8WaterfallPeriodMs() : waterfallPeriodMs(modeName));
    const bool cwRttyMode = modeName == CwDecoder::modeName() ||
                            modeName == RttyDecoder::modeName();
    const bool fastResumeCwRtty = m_fastResumeCwRttyRxPending &&
                                  cwRttyMode &&
                                  modeName == m_fastResumeCwRttyMode;
    if (m_fastResumeCwRttyRxPending && !fastResumeCwRtty) {
        // A mode change invalidates the retained CW/RTTY receiver state.
        m_fastResumeCwRttyRxPending = false;
        m_fastResumeCwRttyMode.clear();
    }

    if (m_ft8RxDecoder != nullptr) {
        const bool enableFtLive = Ft8Mode::isFamilyMode(modeName) &&
                                  Ft8Mode::profileForMode(modeName).interoperableCoreAvailable;
        const Qt::ConnectionType enableConnection =
            (m_ft8RxDecoder->thread() == QThread::currentThread())
                ? Qt::DirectConnection
                : Qt::QueuedConnection;
        QMetaObject::invokeMethod(m_ft8RxDecoder,
                                  "setLiveInputEnabled",
                                  enableConnection,
                                  Q_ARG(bool, enableFtLive));
    }

    if (RadioTelescopeMode::isMode(modeName)) {
        QString rotatorReason;
        if (!radioTelescopeRotatorReadyForScan(&rotatorReason)) {
            appendLog(QStringLiteral("Radio Telescope RX start blocked: ") + rotatorReason, M3::LogLevel::Error);
            if (m_lblRadioTelescopeStatus != nullptr) {
                m_lblRadioTelescopeStatus->setText(rotatorReason);
            }
            if (m_lblRadioTelescopeProgress != nullptr) {
                m_lblRadioTelescopeProgress->setText(uiText("radio_telescope_progress_blocked", "Scan blocked: rotator not ready."));
            }
            return;
        }
    }

    if (modeName == WeatherFaxDecoder::modeName()) {
        applyWeatherFaxSettings();
    } else if (modeName == SstvDecoder::modeName()) {
        applySstvSettings();
    } else if (modeName == RttyDecoder::modeName()) {
        if (!fastResumeCwRtty) applyRttySettings();
    } else if (modeName == Bpsk31Decoder::modeName()) {
        applyBpsk31Settings();
    } else if (modeName == MfskDecoder::modeName()) {
        applyMfskSettings();
    } else if (modeName == JttyDecoder::modeName()) {
        applyJttySettings();
    } else if (modeName == CwDecoder::modeName()) {
        if (!fastResumeCwRtty) applyCwSettings();
    } else if (modeName == HellschreiberDecoder::modeName()) {
        applyHellSettings();
    } else if (RadioTelescopeMode::isMode(modeName)) {
        applyRadioTelescopeSettings();
    } else if (Ft8Mode::isFamilyMode(modeName)) {
        applyFt8Settings();
    } else if (Msk144Mode::isMode(modeName)) {
        applyMsk144Settings();
    } else if (Q65Mode::isFamilyMode(modeName)) {
        applyQ65Settings();
    } else if (Js8Mode::isMode(modeName)) {
        applyJs8Settings();
    } else if (WsprMode::isMode(modeName)) {
        // No settings to apply: fixed WSPR-2 periods and 1400-1600 Hz.
    } else {
        appendLog(modeName + " is not implemented yet.");
        return;
    }

    const QString inputName = selectedAudioInputName();
    const QString inputLabel = selectedAudioInputLabel();

    if (inputName.isEmpty() || inputLabel.contains("No audio input", Qt::CaseInsensitive)) {
        appendLog("RX start failed: no valid audio input selected.", M3::LogLevel::Error);
        return;
    }

    if (!fastResumeCwRtty) {
        resetDspEngine();
        m_decoderConditioner.reset();

        // FT/MSK144/Q65/JS8 and the keyboard modes alternate RX and TX: keep the
        // waterfall history across the RX restart after each TX, as JTDX/WSJT-X do.
        // Any other mode, or a mode change, starts with an empty waterfall.
        if (m_waterfallWidget != nullptr && !keepWaterfallHistory(modeName)) {
            m_waterfallWidget->clear();
        }
        m_waterfallHistoryMode = modeName;

        if (m_faxImageWidget != nullptr) {
            m_faxImageWidget->clear();
        }
    }

    const bool preserveTextTerminal = m_preserveTextTerminalOnNextRx;
    m_preserveTextTerminalOnNextRx = false;

    if (modeName == WeatherFaxDecoder::modeName()) {
        invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::reset);
    } else if (modeName == SstvDecoder::modeName()) {
        invokeRxDecoder(m_sstvDecoder, &SstvDecoder::reset);
    } else if (modeName == RttyDecoder::modeName()) {
        m_lastRttyDecodedText.clear();
        if (fastResumeCwRtty) {
            invokeRxDecoder(m_rttyDecoder, &RttyDecoder::resumeAfterLocalTransmit);
            if (m_rttyMultiDecoder != nullptr) {
                invokeRxDecoder(m_rttyMultiDecoder, &RttyMultiDecoder::resumeAfterLocalTransmit);
            }
        } else {
            invokeRxDecoder(m_rttyDecoder, &RttyDecoder::reset);
        }
        if (!preserveTextTerminal && m_txtRttyRx != nullptr) {
            m_txtRttyRx->clear();
        }
    } else if (modeName == Bpsk31Decoder::modeName()) {
        m_lastBpsk31DecodedText.clear();
        invokeRxDecoder(m_bpsk31Decoder, &Bpsk31Decoder::reset);
        if (!preserveTextTerminal && m_txtBpsk31Rx != nullptr) {
            m_txtBpsk31Rx->clear();
        }
    } else if (modeName == MfskDecoder::modeName()) {
        invokeRxDecoder(m_mfskDecoder, &MfskDecoder::reset);
        m_mfskPendingRxLineBreak = false;
        if (!preserveTextTerminal && m_txtMfskRx != nullptr) {
            m_txtMfskRx->clear();
        }
    } else if (modeName == JttyDecoder::modeName()) {
        if (m_jttyDecoder != nullptr) QMetaObject::invokeMethod(m_jttyDecoder, &JttyDecoder::reset, Qt::QueuedConnection);
        if (!preserveTextTerminal) clearJttyRxText();
    } else if (modeName == CwDecoder::modeName()) {
        if (fastResumeCwRtty) {
            invokeRxDecoder(m_cwDecoder, &CwDecoder::resumeAfterLocalTransmit);
        } else {
            invokeRxDecoder(m_cwDecoder, &CwDecoder::reset);
            m_cwPrimaryLineOpen = false;
            m_cwSecondaryLineOpen = false;
        }
        if (!preserveTextTerminal && m_txtCwRx != nullptr) {
            m_txtCwRx->clear();
        }
        if (!preserveTextTerminal && m_txtCwRxB != nullptr) {
            m_txtCwRxB->clear();
        }
    } else if (modeName == HellschreiberDecoder::modeName()) {
        invokeRxDecoder(m_hellDecoder, &HellschreiberDecoder::reset);
    } else if (WsprMode::isMode(modeName)) {
        if (m_wsprDecoder != nullptr) QMetaObject::invokeMethod(m_wsprDecoder, "reset", Qt::QueuedConnection);
    } else if (RadioTelescopeMode::isMode(modeName)) {
        clearRadioTelescopeHeatmap();
    } else if (Msk144Mode::isMode(modeName)) {
        if (m_msk144Decoder != nullptr) {
            invokeRxDecoder(m_msk144Decoder, &Msk144Decoder::reset);
        }
        if (m_tableMsk144Rx != nullptr && !preserveTextTerminal) {
            m_tableMsk144Rx->setRowCount(0);
        }
        if (m_lblMsk144SequencerStatus != nullptr) {
            m_lblMsk144SequencerStatus->setText(uiText("msk144_seq_idle", "Sequencer: idle"));
        }
        m_msk144PingOverlays.clear();
    } else if (Q65Mode::isFamilyMode(modeName)) {
        if (m_q65Decoder != nullptr) {
            const Qt::ConnectionType resetConnection =
                (m_q65Decoder->thread() == QThread::currentThread())
                    ? Qt::DirectConnection
                    : Qt::QueuedConnection;
            QMetaObject::invokeMethod(m_q65Decoder, "reset", resetConnection);
        }
        if (m_tableQ65Rx != nullptr && !preserveTextTerminal) {
            m_tableQ65Rx->setRowCount(0);
        }
        if (m_lblQ65SequencerStatus != nullptr) {
            m_lblQ65SequencerStatus->setText(uiText("q65_seq_idle", "Sequencer: idle"));
        }
    } else if (Js8Mode::isMode(modeName)) {
        // Band activity and the conversation survive RX restarts (TX turns).
        if (m_js8Decoder != nullptr) invokeRxDecoder(m_js8Decoder, &Js8Decoder::reset);
    } else if (Ft8Mode::isFamilyMode(modeName)) {
        if (m_tableFt8Rx != nullptr && !preserveTextTerminal) {
            m_tableFt8Rx->setRowCount(0);
        }
    }

    ui->lblEstimatedFrequency->setText(uiText("frequency_idle", "Freq: -- Hz"));

    appendLog("Starting RX...");
    appendLog("Audio input: " + inputLabel);
    appendLog("Backend name: " + inputName);
    appendLog("Mode: " + modeName);
    if (modeName == WeatherFaxDecoder::modeName()) {
        appendLog(QString("MeteoFax settings: %1 LPM, black %2 Hz, white %3 Hz, APT start %4, auto tones %5, band-pass %6, stop/end detector %7, auto-save %8.")
                      .arg(ui->cmbFaxLpm->currentText())
                      .arg(ui->spinFaxBlackHz->value())
                      .arg(ui->spinFaxWhiteHz->value())
                      .arg(ui->chkFaxAutoStartPhasing->isChecked() ? "ON" : "OFF")
                      .arg(ui->chkFaxAutoToneTracking->isChecked() ? "ON" : "OFF")
                      .arg(ui->chkFaxInputBandpass->isChecked() ? "ON" : "OFF")
                      .arg(ui->chkFaxEndOfSignal->isChecked() ? "ON" : "OFF")
                      .arg(ui->chkFaxAutoSave->isChecked() ? "ON" : "OFF"));
    } else if (modeName == SstvDecoder::modeName()) {
        appendLog(QString("SSTV settings: %1, auto sync %2.")
                      .arg(ui->cmbSstvMode->currentText())
                      .arg(ui->chkSstvAutoSync->isChecked() ? "ON" : "OFF"));
    } else if (modeName == RttyDecoder::modeName()) {
        appendLog(QString("RTTY settings: %1 baud, mark %2 Hz, space %3 Hz, reverse %4, AFC %5 ±%6 Hz.")
                      .arg(m_spinRttyBaud != nullptr ? m_spinRttyBaud->value() : 45.45, 0, 'f', 2)
                      .arg(m_spinRttyMarkHz != nullptr ? m_spinRttyMarkHz->value() : 2125)
                      .arg((m_spinRttyMarkHz != nullptr ? m_spinRttyMarkHz->value() : 2125) +
                           (m_spinRttyShiftHz != nullptr ? m_spinRttyShiftHz->value() : 170))
                      .arg((m_chkRttyReverse != nullptr && m_chkRttyReverse->isChecked()) ? "ON" : "OFF")
                      .arg((m_chkRttyAfc != nullptr && m_chkRttyAfc->isChecked()) ? "ON" : "OFF")
                      .arg(m_spinRttyAfcRangeHz != nullptr ? m_spinRttyAfcRangeHz->value() : 20));
    } else if (modeName == Bpsk31Decoder::modeName()) {
        const QString variant = (m_cmbBpsk31Variant != nullptr) ? m_cmbBpsk31Variant->currentData().toString() : QString("BPSK31");
        appendLog(QString("%1 settings: tone %2 Hz, AFC %3 ±%4 Hz, invert %5.")
                      .arg(variant.isEmpty() ? QString("BPSK31") : variant)
                      .arg(m_spinBpsk31ToneHz != nullptr ? m_spinBpsk31ToneHz->value() : 1000)
                      .arg((m_chkBpsk31Afc != nullptr && m_chkBpsk31Afc->isChecked()) ? "ON" : "OFF")
                      .arg(m_spinBpsk31AfcRangeHz != nullptr ? m_spinBpsk31AfcRangeHz->value() : 20)
                      .arg((m_chkBpsk31Invert != nullptr && m_chkBpsk31Invert->isChecked()) ? "ON" : "OFF"));
    } else if (modeName == MfskDecoder::modeName()) {
        const QString variant = (m_cmbMfskVariant != nullptr) ? m_cmbMfskVariant->currentData().toString() : QString("MFSK16");
        appendLog(QString("%1 settings: center %2 Hz, AFC %3 ±%4 Hz.")
                      .arg(variant.isEmpty() ? QString("MFSK16") : variant)
                      .arg(m_spinMfskCenterHz != nullptr ? m_spinMfskCenterHz->value() : 1000)
                      .arg((m_chkMfskAfc != nullptr && m_chkMfskAfc->isChecked()) ? "ON" : "OFF")
                      .arg(m_spinMfskAfcRangeHz != nullptr ? m_spinMfskAfcRangeHz->value() : 50));
    } else if (modeName == JttyDecoder::modeName()) {
        appendLog(QStringLiteral("JTTY settings: RX %1 Hz, TX %2 Hz, all signals in the passband are decoded.").arg(m_spinJttyToneHz != nullptr ? m_spinJttyToneHz->value() : 1500)
                      .arg(m_spinJttyTxToneHz != nullptr ? m_spinJttyTxToneHz->value() : 1500));
    } else if (modeName == CwDecoder::modeName()) {
        appendLog(uiText("log_cw_settings_ab", "CW settings: RX A %1 Hz, %2 WPM/%3; RX B %4, %5 WPM/%6; TX %7 WPM.")
                      .arg(m_spinCwToneHz != nullptr ? m_spinCwToneHz->value() : 700)
                      .arg(m_spinCwWpmA != nullptr ? m_spinCwWpmA->value() : 20)
                      .arg((m_chkCwAutoWpmA != nullptr && m_chkCwAutoWpmA->isChecked()) ? "AUTO" : "MAN")
                      .arg(m_cwSecondaryEnabled ? QString::number(m_cwSecondaryToneHz) + QStringLiteral(" Hz") : QStringLiteral("off"))
                      .arg(m_spinCwWpmB != nullptr ? m_spinCwWpmB->value() : 20)
                      .arg((m_chkCwAutoWpmB != nullptr && m_chkCwAutoWpmB->isChecked()) ? "AUTO" : "MAN")
                      .arg(m_spinCwTxWpm != nullptr ? m_spinCwTxWpm->value() : 20));
    } else if (modeName == HellschreiberDecoder::modeName()) {
        const HellschreiberDecoder::Variant variant = (m_cmbHellVariant != nullptr)
                                                         ? HellschreiberDecoder::variantFromKey(m_cmbHellVariant->currentData().toString())
                                                         : HellschreiberDecoder::Variant::FeldHell;
        appendLog(QString("%1 settings: center %2 Hz, column rate %3 col/s, bandwidth %4 Hz, AFC %5 ±%6 Hz.")
                      .arg(HellschreiberDecoder::variantName(variant))
                      .arg(m_spinHellToneHz != nullptr ? m_spinHellToneHz->value() : 1000)
                      .arg(m_spinHellColumnRate != nullptr ? m_spinHellColumnRate->value() : 17.5, 0, 'f', 2)
                      .arg(m_spinHellBandwidthHz != nullptr ? m_spinHellBandwidthHz->value() : 245)
                      .arg((m_chkHellAfc != nullptr && m_chkHellAfc->isChecked()) ? "ON" : "OFF")
                      .arg(m_spinHellAfcRangeHz != nullptr ? m_spinHellAfcRangeHz->value() : 20));
    } else if (RadioTelescopeMode::isMode(modeName)) {
        appendLog(QStringLiteral("Radio Telescope settings: audio slice %1-%2 Hz, beam %3°, dwell %4 ms, settle %5 ms, interpolation %6.")
                      .arg(m_spinRadioTelescopeLowHz != nullptr ? m_spinRadioTelescopeLowHz->value() : RadioTelescopeMode::defaultLowFrequencyHz())
                      .arg(m_spinRadioTelescopeHighHz != nullptr ? m_spinRadioTelescopeHighHz->value() : RadioTelescopeMode::defaultHighFrequencyHz())
                      .arg(m_spinRadioTelescopeBeamWidthDeg != nullptr ? QString::number(m_spinRadioTelescopeBeamWidthDeg->value(), 'f', 1) : QStringLiteral("15.0"))
                      .arg(m_spinRadioTelescopeDwellMs != nullptr ? m_spinRadioTelescopeDwellMs->value() : RadioTelescopeMode::defaultDwellMs())
                      .arg(m_spinRadioTelescopeSettleMs != nullptr ? m_spinRadioTelescopeSettleMs->value() : 0)
                      .arg((m_chkRadioTelescopeInterpolate != nullptr && m_chkRadioTelescopeInterpolate->isChecked()) ? QStringLiteral("ON") : QStringLiteral("OFF")));
    } else if (Msk144Mode::isMode(modeName)) {
        const int period = (m_cmbMsk144Period != nullptr) ? m_cmbMsk144Period->currentData().toInt() : 15;
        const int rx = (m_spinMsk144RxFreq != nullptr) ? m_spinMsk144RxFreq->value() : 1500;
        const int fTol = (m_cmbMsk144FrequencyTolerance != nullptr) ? m_cmbMsk144FrequencyTolerance->currentData().toInt() : 200;
        const int depth = (m_cmbMsk144DecodeDepth != nullptr) ? m_cmbMsk144DecodeDepth->currentData().toInt() : 2;
        const QString depthName = depth <= 1 ? QStringLiteral("Fast") : (depth == 2 ? QStringLiteral("Normal") : QStringLiteral("Deep"));
        const int tx = (m_spinMsk144TxFreq != nullptr) ? m_spinMsk144TxFreq->value() : 1500;
        appendLog(QStringLiteral("MSK144 settings: RX %1 Hz, TX %2 Hz, F Tol ±%3 Hz, period %4 s, decode %5.")
                      .arg(rx).arg(tx).arg(fTol).arg(period).arg(depthName));
    } else if (Q65Mode::isFamilyMode(modeName)) {
        const int period = (m_cmbQ65Period != nullptr) ? m_cmbQ65Period->currentData().toInt() : 60;
        const int rx = (m_spinQ65RxFreq != nullptr) ? m_spinQ65RxFreq->value() : 1500;
        const int tx = (m_spinQ65TxFreq != nullptr) ? m_spinQ65TxFreq->value() : 1500;
        const int dfTol = (m_spinQ65DfTolerance != nullptr) ? m_spinQ65DfTolerance->value() : 100;
        const int depth = (m_cmbQ65DecodeDepth != nullptr) ? m_cmbQ65DecodeDepth->currentData().toInt() : 2;
        const QString depthName = depth <= 1 ? QStringLiteral("Fast") : (depth == 2 ? QStringLiteral("Normal") : QStringLiteral("Deep"));
        appendLog(QStringLiteral("%1 settings: RX %2 Hz, TX %3 Hz, DF ±%4 Hz, period %5 s, decode %6.")
                      .arg(Q65Mode::modeName(currentQ65Submode())).arg(rx).arg(tx).arg(dfTol).arg(period).arg(depthName));
    } else if (Ft8Mode::isFamilyMode(modeName)) {
        const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
        appendLog(QString("%1 settings: RX marker %2 Hz, TX marker %3 Hz, band %4, slot %5 s. %6")
                      .arg(profile.shortLabel)
                      .arg(m_spinFt8RxFreq != nullptr ? m_spinFt8RxFreq->value() : 1500)
                      .arg(m_spinFt8TxFreq != nullptr ? m_spinFt8TxFreq->value() : 1500)
                      .arg(m_cmbFt8Band != nullptr ? m_cmbFt8Band->currentText() : QString("20m"))
                      .arg(static_cast<double>(profile.slotMs) / 1000.0, 0, 'f', profile.slotMs % 1000 == 0 ? 0 : 2)
                      .arg(profile.interoperableCoreAvailable ? QStringLiteral("Live Costas/LDPC decoder active.") : profile.note));
    }

    syncLiveRxConfig();
    QMetaObject::invokeMethod(m_rxDecoderWorker,&RxDecoderWorker::beginCapture,Qt::QueuedConnection);
    m_rxContinuity.reset(); // Offline/UI continuity only.
    if (!requestAudioInputStart(inputName, m_settings.audioSampleRate)) {
        setReceiverRunning(false);
        if (fastResumeCwRtty) {
            m_fastResumeCwRttyRxPending = false;
            m_fastResumeCwRttyMode.clear();
        }
        appendLog("RX start failed.", M3::LogLevel::Error);
        return;
    }
    if (fastResumeCwRtty) {
        m_fastResumeCwRttyRxPending = false;
        m_fastResumeCwRttyMode.clear();
    }
}

void MainWindow::stopRx()
{
    if (m_ft8RxDecoder != nullptr) {
        const Qt::ConnectionType disableConnection =
            (m_ft8RxDecoder->thread() == QThread::currentThread())
                ? Qt::DirectConnection
                : Qt::QueuedConnection;
        QMetaObject::invokeMethod(m_ft8RxDecoder,
                                  "setLiveInputEnabled",
                                  disableConnection,
                                  Q_ARG(bool, false));
    }
    if (!m_rxStartPending && !m_audioEngine->isRunning()) {
        setReceiverRunning(false);
        appendLog("RX already stopped.");
        return;
    }

    requestAudioInputStop();
}

void MainWindow::startRxAudioRecording()
{
    if (m_rxAudioRecordingActive || !m_pendingRxRecordingPath.isEmpty()) {
        return;
    }

    QString directory = QStandardPaths::writableLocation(QStandardPaths::MusicLocation);
    if (directory.isEmpty()) {
        directory = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    }
    if (directory.isEmpty()) {
        directory = QDir::homePath();
    }

    QString mode = ui != nullptr && ui->cmbMode != nullptr
        ? ui->cmbMode->currentText() : QStringLiteral("RX");
    mode.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9_-]+")),
                 QStringLiteral("_"));
    const QString suggested = QDir(directory).filePath(
        QStringLiteral("MultiModeModem_RX_%1_%2.wav")
            .arg(QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd_HHmmss")),
                 mode));
    const QString fileName = QFileDialog::getSaveFileName(
        this,
        uiText("audio_recording_title", "RX audio recording"),
        suggested,
        uiText("audio_recording_filter", "WAV audio (*.wav)"));
    if (fileName.isEmpty()) {
        return;
    }

    m_pendingRxRecordingPath = fileName.endsWith(QStringLiteral(".wav"),
                                                  Qt::CaseInsensitive)
        ? fileName : fileName + QStringLiteral(".wav");
    updateRxAudioRecordingActions();

    if (m_audioEngine != nullptr && m_audioEngine->isRunning()) {
        beginPendingRxAudioRecording();
        return;
    }

    startRx();
    if (m_audioEngine == nullptr || !m_audioEngine->isRunning()) {
        m_pendingRxRecordingPath.clear();
        updateRxAudioRecordingActions();
    }
}

void MainWindow::beginPendingRxAudioRecording()
{
    if (m_pendingRxRecordingPath.isEmpty() || m_rxAudioRecorder == nullptr ||
        m_audioEngine == nullptr || !m_audioEngine->isRunning()) {
        return;
    }
    const QString path = m_pendingRxRecordingPath;
    const int rate = m_audioEngine->sampleRate() > 0
        ? m_audioEngine->sampleRate() : m_settings.audioSampleRate;
    QMetaObject::invokeMethod(m_rxAudioRecorder, "startRecording",
                              Qt::QueuedConnection,
                              Q_ARG(QString, path),
                              Q_ARG(int, rate));
}

void MainWindow::stopRxAudioRecording()
{
    const bool hadPendingOrActive = m_rxAudioRecordingActive ||
                                    !m_pendingRxRecordingPath.isEmpty();
    m_pendingRxRecordingPath.clear();
    if (m_rxAudioRecorder != nullptr && hadPendingOrActive) {
        // startRecording() and stopRecording() are queued to the same worker.
        // This also cancels a start request whose recordingStarted signal has
        // not yet reached the GUI, avoiding a latent recording after Stop.
        QMetaObject::invokeMethod(m_rxAudioRecorder, "stopRecording",
                                  Qt::QueuedConnection);
    }
    updateRxAudioRecordingActions();
}

void MainWindow::updateRxAudioRecordingActions()
{
    const bool pending = !m_pendingRxRecordingPath.isEmpty();
    if (m_actionStartRxRecording != nullptr) {
        m_actionStartRxRecording->setText(uiText(
            "action.start_rx_audio_recording", "Start RX audio recording..."));
        m_actionStartRxRecording->setStatusTip(uiText(
            "tip.start_rx_audio_recording",
            "Record the exact mono audio stream used by the waterfall and decoders."));
        m_actionStartRxRecording->setEnabled(!m_rxAudioRecordingActive && !pending);
    }
    if (m_actionStopRxRecording != nullptr) {
        m_actionStopRxRecording->setText(uiText(
            "action.stop_rx_audio_recording", "Stop RX audio recording"));
        m_actionStopRxRecording->setStatusTip(uiText(
            "tip.stop_rx_audio_recording", "Finalize the current RX WAV file."));
        m_actionStopRxRecording->setEnabled(m_rxAudioRecordingActive || pending);
    }
}
