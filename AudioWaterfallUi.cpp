// Audio and waterfall of MainWindow: audio devices and input, DSP per mode, waterfall range, markers and clicks, audio blocks to the decoders.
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

bool MainWindow::requestAudioInputStart(const QString &deviceName, int sampleRate)
{
    if (!m_audioEngine || !m_audioEngine->thread() || !m_audioEngine->thread()->isRunning()) return false;
    if (m_rxUiAudioDispatcher) m_rxUiAudioDispatcher->clear();
    if (m_dspAudioDispatcher) m_dspAudioDispatcher->clear();
    m_audioStopCompletion = {};
    m_rxStartPending = true;
    m_rxStopPending = false;
    m_audioInputRequest = m_audioEngine->requestStartInput(deviceName, sampleRate);
    updateMainStateButton();
    return true;
}

void MainWindow::requestAudioInputStop(std::function<void()> completion)
{
    m_rxStartPending = false;
    m_rxStopPending = true;
    m_audioStopCompletion = std::move(completion);
    if (!m_audioEngine) {
        m_rxStopPending = false;
        auto done = std::move(m_audioStopCompletion);
        m_audioStopCompletion = {};
        handleAudioStopped();
        if (done) done();
        return;
    }
    m_audioInputRequest = m_audioEngine->requestStopInput();
    if (m_rxUiAudioDispatcher) m_rxUiAudioDispatcher->clear();
    if (m_dspAudioDispatcher) m_dspAudioDispatcher->clear();
    updateMainStateButton();
}

void MainWindow::stopAudioInputBlocking()
{
    if (m_audioEngine == nullptr) {
        return;
    }
    m_audioEngine->invalidateInputRequests();
    m_audioInputRequest = m_audioEngine->latestInputRequest();
    m_rxStartPending = false;
    m_rxStopPending = false;
    m_audioStopCompletion = {};
    if (m_audioEngine->thread() == QThread::currentThread()) {
        m_audioEngine->stopInput();
    } else if (m_audioEngine->thread() != nullptr && m_audioEngine->thread()->isRunning()) {
        QMetaObject::invokeMethod(m_audioEngine,
                                  [engine = m_audioEngine]() { engine->stopInput(); },
                                  Qt::BlockingQueuedConnection);
    }
    if (m_rxUiAudioDispatcher != nullptr) {
        m_rxUiAudioDispatcher->clear();
    }
    if (m_dspAudioDispatcher != nullptr) {
        m_dspAudioDispatcher->clear();
    }
}

void MainWindow::updateDspTabForMode(const QString &modeName)
{
    if (m_tabDspSettings == nullptr || ui == nullptr || ui->sideTabWidget == nullptr) {
        return;
    }

    const QString key = dspModeKeyForModeName(modeName);
    const bool ftMode = Ft8Mode::isFamilyMode(modeName);
    const bool showTab = !ftMode && !key.isEmpty();
    const int tabIndex = ui->sideTabWidget->indexOf(m_tabDspSettings);
    if (tabIndex >= 0) {
        ui->sideTabWidget->tabBar()->setTabVisible(tabIndex, showTab);
        if (!showTab && ui->sideTabWidget->currentIndex() == tabIndex) {
            const int modeIndex = ui->tabModeSettings != nullptr
                ? ui->sideTabWidget->indexOf(ui->tabModeSettings)
                : -1;
            ui->sideTabWidget->setCurrentIndex(modeIndex >= 0 ? modeIndex : 0);
        }
    }
    if (!showTab) {
        return;
    }

    if (m_grpDspCore != nullptr) m_grpDspCore->setTitle(uiText("dsp_core_group", "Common RX conditioning"));
    if (m_grpDspRtty != nullptr) m_grpDspRtty->setTitle(uiText("dsp_rtty_group", "RTTY contest DSP"));
    if (m_grpDspBpsk != nullptr) m_grpDspBpsk->setTitle(uiText("dsp_psk_group", "PSK coherent tracking"));
    if (m_grpDspImage != nullptr) m_grpDspImage->setTitle(uiText("dsp_image_group", "Image-mode denoise"));
    if (m_chkDspSoftwareAgc != nullptr) m_chkDspSoftwareAgc->setText(uiText("dsp_software_agc", "Software AGC"));
    if (m_chkDspNoiseReduction != nullptr) m_chkDspNoiseReduction->setText(uiText("dsp_noise_reduction", "Noise reduction"));
    if (m_chkDspAdaptiveLineEnhancer != nullptr) m_chkDspAdaptiveLineEnhancer->setText(uiText("dsp_adaptive_line_enhancer", "Adaptive line enhancer (LMS)"));
    if (m_chkRttyMultiDecode != nullptr) m_chkRttyMultiDecode->setText(uiText("rtty_multi_decode", "Skimmer"));
    if (m_chkRttyWaterfallTextOverlay != nullptr) m_chkRttyWaterfallTextOverlay->setText(uiText("rtty_waterfall_text_overlay", "Show decoded text on waterfall"));
    if (m_chkDspBpskCoherentTracking != nullptr) m_chkDspBpskCoherentTracking->setText(uiText("dsp_bpsk_coherent_tracking", "Costas + timing tracking"));
    if (m_chkDspImageWaveletDenoise != nullptr) m_chkDspImageWaveletDenoise->setText(uiText("dsp_wavelet_denoise", "Wavelet-style soft denoise"));

    const bool rttyMode = key == QStringLiteral("RTTY");
    const bool bpskMode = key == QStringLiteral("BPSK31");
    const bool cwMode = key == QStringLiteral("CW");
    const bool imageMode = key == QStringLiteral("WEFAX") || key == QStringLiteral("SSTV");
    const bool aleAvailable = cwMode || rttyMode;

    if (m_lblDspMode != nullptr) {
        m_lblDspMode->setText(uiText("dsp_current_mode", "DSP options for: %1").arg(modeName));
    }
    if (m_grpDspRtty != nullptr) m_grpDspRtty->setVisible(rttyMode);
    if (m_grpDspBpsk != nullptr) m_grpDspBpsk->setVisible(bpskMode);
    if (m_grpDspImage != nullptr) m_grpDspImage->setVisible(imageMode);
    if (m_chkDspAdaptiveLineEnhancer != nullptr) m_chkDspAdaptiveLineEnhancer->setVisible(aleAvailable);

    const QSignalBlocker b0(m_chkDspSoftwareAgc);
    const QSignalBlocker b1(m_chkDspNoiseReduction);
    const QSignalBlocker b2(m_chkDspAdaptiveLineEnhancer);
    const QSignalBlocker b5(m_chkRttyMultiDecode);
    const QSignalBlocker b6a(m_chkRttyWaterfallTextOverlay);
    const QSignalBlocker b9(m_spinRttyMaxDecoders);
    const QSignalBlocker b10(m_chkDspBpskCoherentTracking);
    const QSignalBlocker b11(m_chkDspImageWaveletDenoise);

    if (m_chkDspSoftwareAgc != nullptr) m_chkDspSoftwareAgc->setChecked(dspAgcEnabledForModeKey(key));
    if (m_chkDspNoiseReduction != nullptr) m_chkDspNoiseReduction->setChecked(dspNoiseReductionEnabledForModeKey(key));
    if (m_chkDspAdaptiveLineEnhancer != nullptr) {
        m_chkDspAdaptiveLineEnhancer->setChecked(cwMode ? m_settings.cwAdaptiveLineEnhancerEnabled
                                                         : (rttyMode ? m_settings.rttyAdaptiveLineEnhancerEnabled : false));
    }
    if (m_chkRttyMultiDecode != nullptr) m_chkRttyMultiDecode->setChecked(m_settings.rttyMultiDecodeEnabled);
    if (m_chkRttyWaterfallTextOverlay != nullptr) m_chkRttyWaterfallTextOverlay->setChecked(m_settings.rttyWaterfallTextOverlayEnabled);
    if (m_spinRttyMaxDecoders != nullptr) m_spinRttyMaxDecoders->setValue(qBound(2, m_settings.rttyMaxParallelDecoders, 16));
    if (m_chkDspBpskCoherentTracking != nullptr) m_chkDspBpskCoherentTracking->setChecked(m_settings.bpsk31CoherentTrackingEnabled);
    if (m_chkDspImageWaveletDenoise != nullptr) {
        m_chkDspImageWaveletDenoise->setChecked(key == QStringLiteral("WEFAX") ? m_settings.weatherFaxWaveletDenoiseEnabled
                                                                               : m_settings.sstvWaveletDenoiseEnabled);
    }

    const bool multi = m_settings.rttyMultiDecodeEnabled;
    if (m_spinRttyMaxDecoders != nullptr) m_spinRttyMaxDecoders->setEnabled(multi);
}

QString MainWindow::dspModeKeyForModeName(const QString &modeName) const
{
    const QString mode = modeName.trimmed();
    if (mode == WeatherFaxDecoder::modeName()) return QStringLiteral("WEFAX");
    if (mode == SstvModeDefinition::modeName() || mode == SstvDecoder::modeName()) return QStringLiteral("SSTV");
    if (mode == RttyDecoder::modeName()) return QStringLiteral("RTTY");
    if (mode == Bpsk31Decoder::modeName()) return QStringLiteral("BPSK31");
    if (mode == MfskDecoder::modeName()) return QStringLiteral("MFSK");
    if (mode == CwDecoder::modeName()) return QStringLiteral("CW");
    if (mode == HellschreiberDecoder::modeName()) return QStringLiteral("HELL");
    return QString();
}

bool MainWindow::dspNoiseReductionEnabledForModeKey(const QString &modeKey) const
{
    const QString key = modeKey.trimmed().toUpper();
    if (key == QStringLiteral("WEFAX")) return m_settings.weatherFaxNoiseReductionEnabled;
    if (key == QStringLiteral("SSTV")) return m_settings.sstvNoiseReductionEnabled;
    if (key == QStringLiteral("RTTY")) return m_settings.rttyNoiseReductionEnabled;
    if (key == QStringLiteral("BPSK31")) return m_settings.bpsk31NoiseReductionEnabled;
    if (key == QStringLiteral("MFSK")) return m_settings.mfskNoiseReductionEnabled;
    if (key == QStringLiteral("CW")) return m_settings.cwNoiseReductionEnabled;
    if (key == QStringLiteral("HELL")) return m_settings.hellNoiseReductionEnabled;
    return false;
}

bool MainWindow::dspAgcEnabledForModeKey(const QString &modeKey) const
{
    const QString key = modeKey.trimmed().toUpper();
    if (key == QStringLiteral("WEFAX")) return m_settings.weatherFaxAgcEnabled;
    if (key == QStringLiteral("SSTV")) return m_settings.sstvAgcEnabled;
    if (key == QStringLiteral("RTTY")) return m_settings.rttyAgcEnabled;
    if (key == QStringLiteral("BPSK31")) return m_settings.bpsk31AgcEnabled;
    if (key == QStringLiteral("MFSK")) return m_settings.mfskAgcEnabled;
    if (key == QStringLiteral("CW")) return false;
    if (key == QStringLiteral("HELL")) return m_settings.hellAgcEnabled;
    return false;
}

void MainWindow::setDspNoiseReductionEnabledForModeKey(const QString &modeKey, bool enabled)
{
    const QString key = modeKey.trimmed().toUpper();
    if (key == QStringLiteral("WEFAX")) m_settings.weatherFaxNoiseReductionEnabled = enabled;
    else if (key == QStringLiteral("SSTV")) m_settings.sstvNoiseReductionEnabled = enabled;
    else if (key == QStringLiteral("RTTY")) m_settings.rttyNoiseReductionEnabled = enabled;
    else if (key == QStringLiteral("BPSK31")) m_settings.bpsk31NoiseReductionEnabled = enabled;
    else if (key == QStringLiteral("MFSK")) m_settings.mfskNoiseReductionEnabled = enabled;
    else if (key == QStringLiteral("CW")) m_settings.cwNoiseReductionEnabled = enabled;
    else if (key == QStringLiteral("HELL")) m_settings.hellNoiseReductionEnabled = enabled;

    for (QCheckBox *check : m_dspNoiseReductionChecks.value(key)) {
        if (check != nullptr && check->isChecked() != enabled) {
            const QSignalBlocker blocker(check);
            check->setChecked(enabled);
        }
    }
}

void MainWindow::setDspAgcEnabledForModeKey(const QString &modeKey, bool enabled)
{
    const QString key = modeKey.trimmed().toUpper();
    if (key == QStringLiteral("WEFAX")) m_settings.weatherFaxAgcEnabled = enabled;
    else if (key == QStringLiteral("SSTV")) m_settings.sstvAgcEnabled = enabled;
    else if (key == QStringLiteral("RTTY")) m_settings.rttyAgcEnabled = enabled;
    else if (key == QStringLiteral("BPSK31")) m_settings.bpsk31AgcEnabled = enabled;
    else if (key == QStringLiteral("MFSK")) m_settings.mfskAgcEnabled = enabled;
    else if (key == QStringLiteral("CW")) m_settings.cwAgcEnabled = false;
    else if (key == QStringLiteral("HELL")) m_settings.hellAgcEnabled = enabled;

    for (QCheckBox *check : m_dspAgcChecks.value(key)) {
        if (check != nullptr && check->isChecked() != enabled) {
            const QSignalBlocker blocker(check);
            check->setChecked(enabled);
        }
    }
}

void MainWindow::updateWaterfallSpeedControl()
{
    if (m_spinWaterfallSpeed == nullptr || ui == nullptr || ui->cmbMode == nullptr) return;
    const QString mode = ui->cmbMode->currentText();
    const QString key = waterfallModeKey(mode);
    // The footer row is narrow: the shortest common mode names.
    QString modeLabel = shortModeLabel(mode);
    if (mode == WeatherFaxDecoder::modeName()) modeLabel = QStringLiteral("WEFAX");
    else if (mode == CwDecoder::modeName()) modeLabel = QStringLiteral("CW");
    m_lblWaterfallSpeed->setText(uiText("waterfall_speed_label", "Waterfall %1:").arg(modeLabel));
    const QSignalBlocker block(m_spinWaterfallSpeed);
    m_spinWaterfallSpeed->setEnabled(!key.isEmpty());
    m_spinWaterfallSpeed->setValue(key.isEmpty() ? 0 : m_settings.waterfallRowMsFor(key));
    if (m_chkWaterfallShowTx != nullptr) {
        const QSignalBlocker blockTx(m_chkWaterfallShowTx);
        m_chkWaterfallShowTx->setEnabled(!key.isEmpty());
        m_chkWaterfallShowTx->setChecked(!key.isEmpty() && m_settings.waterfallShowTxFor(key));
    }
}

double MainWindow::waterfallRowSecondsForMode(const QString &modeName) const
{
    const QString key = waterfallModeKey(modeName);
    return key.isEmpty() ? 0.0 : m_settings.waterfallRowMsFor(key) / 1000.0;
}

void MainWindow::applyWaterfallRangeForMode(const QString &modeName)
{
    updateWaterfallSpeedControl();
    const bool wspr = WsprMode::isMode(modeName);
    const double minHz = wspr ? 1200.0 : 100.0;
    const double maxHz = wspr ? 1800.0 : double(m_settings.waterfallMaxHz);
    const bool longWindowMode = wspr || Ft8Mode::isFamilyMode(modeName) || Js8Mode::isMode(modeName) ||
                                Q65Mode::isFamilyMode(modeName);
    const int maxFft = modeName == CwDecoder::modeName() ? 8192 : (longWindowMode ? 65536 : 16384);
    if (m_waterfallWidget != nullptr) m_waterfallWidget->setFullFrequencyRange(minHz, maxHz);
    if (m_dspEngine == nullptr) return;
    QMetaObject::invokeMethod(m_dspEngine, "setDisplayRange", Qt::QueuedConnection, Q_ARG(double, minHz), Q_ARG(double, maxHz));
    QMetaObject::invokeMethod(m_dspEngine, "setMaxFftSize", Qt::QueuedConnection, Q_ARG(int, maxFft));
    // About four FFT windows per row (48 kHz), at least 2048 samples apart and
    // never more than the shortest FFT, so no audio is skipped; slow rows
    // then cost little even with the 65536-point FFT.
    const int hop = qBound(2048, qRound(waterfallRowSecondsForMode(modeName) * 48000.0 / 4.0), 8192);
    QMetaObject::invokeMethod(m_dspEngine, "setHopSamples", Qt::QueuedConnection, Q_ARG(int, hop));
    QMetaObject::invokeMethod(m_dspEngine, "setTargetRowSeconds", Qt::QueuedConnection,
                              Q_ARG(double, waterfallRowSecondsForMode(modeName)));
}

void MainWindow::updateWaterfallMarkers()
{
    if (m_waterfallWidget == nullptr) {
        return;
    }

    const QString mode = ui->cmbMode->currentText();
    const bool cwMode = (mode == CwDecoder::modeName());
    m_waterfallWidget->setChordClickEnabled(cwMode);
    if (!((cwMode && m_settings.cwSkimmerEnabled) ||
          (mode == RttyDecoder::modeName() && m_settings.rttyMultiDecodeEnabled))) m_waterfallWidget->clearSkimmer();

    if (mode != RttyDecoder::modeName()) {
        m_waterfallWidget->clearTextOverlayStream(QStringLiteral("rtty-live"));
    }

    // CW keeps operator markers explicit: RX A green, optional RX B blue, TX red.
    // The skimmer
    // runs underneath but its internal FFT channels are never drawn as markers.
    if (ui->frameWaterfall != nullptr) {
        ui->frameWaterfall->setMinimumHeight(cwMode ? 200 : 210);
        ui->frameWaterfall->setContentsMargins(0, 0, 0, 0);
    }
    if (ui->waterfallVerticalLayout != nullptr) {
        ui->waterfallVerticalLayout->setContentsMargins(0, 0, 0, 0);
        ui->waterfallVerticalLayout->setSpacing(0);
    }
    if (ui->frameSstvImage != nullptr) {
        ui->frameSstvImage->setMinimumHeight(cwMode ? 360 : 360);
    }
    if (m_txtCwRx != nullptr) {
        m_txtCwRx->setMinimumHeight(cwMode ? 150 : 190);
        m_txtCwRx->setMaximumHeight(QWIDGETSIZE_MAX);
    }
    if (m_txtCwRxB != nullptr) {
        m_txtCwRxB->setMinimumHeight(cwMode ? 150 : 190);
        m_txtCwRxB->setMaximumHeight(QWIDGETSIZE_MAX);
    }

    m_waterfallWidget->setScrollDirection(WaterfallWidget::ScrollDirection::Down);
    if (!Ft8Mode::isFamilyMode(mode) &&
        mode != RttyDecoder::modeName() &&
        mode != CwDecoder::modeName()) {
        m_waterfallWidget->setTextOverlays({});
    }

    if (mode == WeatherFaxDecoder::modeName()) {
        m_waterfallWidget->setMarkers(m_rxDecoderWorker->faxMarkers());
        return;
    }

    if (mode == SstvDecoder::modeName()) {
        m_waterfallWidget->setMarkers(SstvDecoder::frequencyMarkers());
        return;
    }

    if (mode == RttyDecoder::modeName()) {
        const double mark = (m_spinRttyMarkHz != nullptr) ? m_spinRttyMarkHz->value() : 2125.0;
        const double shift = (m_spinRttyShiftHz != nullptr) ? m_spinRttyShiftHz->value() : 170.0;
        const bool reverse = (m_chkRttyReverse != nullptr) ? m_chkRttyReverse->isChecked() : false;
        m_waterfallWidget->setMarkers(RttyDecoder::frequencyMarkers(mark, mark + shift, reverse));
        updateRttyWaterfallOverlays();
        return;
    }

    if (mode == Bpsk31Decoder::modeName()) {
        const double tone = (m_spinBpsk31ToneHz != nullptr) ? m_spinBpsk31ToneHz->value() : 1000.0;
        const QString variant = (m_cmbBpsk31Variant != nullptr)
                                    ? m_cmbBpsk31Variant->currentData().toString()
                                    : QStringLiteral("BPSK31");
        const double symbolRate = bpskSymbolRateForVariant(variant);
        m_waterfallWidget->setMarkers(Bpsk31Decoder::frequencyMarkers(tone, symbolRate, pskVariantIsQpsk(variant)));
        return;
    }

    if (mode == MfskDecoder::modeName()) {
        const double center = (m_spinMfskCenterHz != nullptr) ? m_spinMfskCenterHz->value() : 1000.0;
        const QString variantKey = (m_cmbMfskVariant != nullptr)
                                       ? m_cmbMfskVariant->currentData().toString()
                                       : QStringLiteral("MFSK16");
        m_waterfallWidget->setMarkers(MfskDecoder::frequencyMarkers(center, MfskDecoder::variantFromKey(variantKey)));
        return;
    }

    if (mode == JttyDecoder::modeName()) {
        // RX focus and TX, each over the four tones.
        FrequencyMarker rx;
        rx.frequencyHz = (m_spinJttyToneHz != nullptr) ? m_spinJttyToneHz->value() : 1500.0;
        rx.bandwidthHz = 4.0 * M3Jtty::kToneSpacingHz;
        rx.label = QStringLiteral("RX");
        rx.color = QColor(80, 255, 120);
        rx.width = 2;
        rx.dashed = false;
        FrequencyMarker tx = rx;
        tx.frequencyHz = (m_spinJttyTxToneHz != nullptr) ? m_spinJttyTxToneHz->value() : 1500.0;
        tx.label = QStringLiteral("TX");
        tx.color = QColor(255, 80, 80);
        tx.dashed = true;
        m_waterfallWidget->setMarkers({rx, tx});
        m_waterfallWidget->setTextOverlays({});
        return;
    }

    if (mode == CwDecoder::modeName()) {
        QVector<FrequencyMarker> markers;
        FrequencyMarker rxA;
        rxA.frequencyHz = (m_spinCwToneHz != nullptr) ? m_spinCwToneHz->value() : m_settings.cwToneHz;
        rxA.label = QStringLiteral("A");
        rxA.color = QColor(80, 255, 120);
        rxA.width = 2;
        rxA.dashed = false;
        markers.append(rxA);

        if (m_cwSecondaryEnabled) {
            FrequencyMarker rxB;
            rxB.frequencyHz = m_cwSecondaryToneHz;
            rxB.label = QStringLiteral("B");
            rxB.color = QColor(80, 170, 255);
            rxB.width = 2;
            rxB.dashed = false;
            markers.append(rxB);
        }

        FrequencyMarker tx;
        tx.frequencyHz = (m_spinCwTxToneHz != nullptr) ? m_spinCwTxToneHz->value() : m_settings.cwTxToneHz;
        tx.label = QStringLiteral("TX");
        tx.color = QColor(255, 80, 80);
        tx.width = 2;
        tx.dashed = true;
        markers.append(tx);

        m_waterfallWidget->setMarkers(markers);
        return;
    }

    if (mode == HellschreiberDecoder::modeName()) {
        const double tone = (m_spinHellToneHz != nullptr) ? m_spinHellToneHz->value() : 1000.0;
        const double bandwidth = (m_spinHellBandwidthHz != nullptr) ? m_spinHellBandwidthHz->value() : 245.0;
        const HellschreiberDecoder::Variant variant = (m_cmbHellVariant != nullptr)
                                                         ? HellschreiberDecoder::variantFromKey(m_cmbHellVariant->currentData().toString())
                                                         : HellschreiberDecoder::Variant::FeldHell;
        m_waterfallWidget->setMarkers(HellschreiberDecoder::frequencyMarkers(tone,
                                                                              bandwidth,
                                                                              variant,
                                                                              HellschreiberDecoder::fsk105ShiftHz()));
        return;
    }

    if (RadioTelescopeMode::isMode(mode)) {
        QVector<FrequencyMarker> markers;
        FrequencyMarker low;
        low.frequencyHz = (m_spinRadioTelescopeLowHz != nullptr) ? m_spinRadioTelescopeLowHz->value() : RadioTelescopeMode::defaultLowFrequencyHz();
        low.label = QStringLiteral("L");
        low.color = QColor(80, 255, 120);
        low.width = 2;
        markers.append(low);
        FrequencyMarker high;
        high.frequencyHz = (m_spinRadioTelescopeHighHz != nullptr) ? m_spinRadioTelescopeHighHz->value() : RadioTelescopeMode::defaultHighFrequencyHz();
        high.label = QStringLiteral("H");
        high.color = QColor(255, 170, 60);
        high.width = 2;
        markers.append(high);
        m_waterfallWidget->setMarkers(markers);
        return;
    }

    if (WsprMode::isMode(mode)) {
        // WSPR signals sit in 1400-1600 Hz (wsprd searches 1500 +-110 Hz).
        QVector<FrequencyMarker> markers;
        for (int hz : {1400, 1600}) {
            FrequencyMarker edge;
            edge.frequencyHz = hz;
            edge.label = QString::number(hz);
            edge.color = QColor(120, 200, 255);
            edge.width = 1;
            markers.append(edge);
        }
        m_waterfallWidget->setMarkers(markers);
        return;
    }

    if (Msk144Mode::isMode(mode)) {
        QVector<FrequencyMarker> markers;
        FrequencyMarker rx;
        rx.frequencyHz = (m_spinMsk144RxFreq != nullptr) ? m_spinMsk144RxFreq->value() : 1500.0;
        // MSK144: 2000 baud MSK, tones at f -/+ 500 Hz; the main lobe spans
        // about f -/+ 1000 Hz. Marked: the two tones' span around f.
        rx.bandwidthHz = 1000.0;
        rx.centred = true;
        rx.label = QStringLiteral("RX");
        rx.color = QColor(80, 255, 120);
        rx.width = 2;
        rx.dashed = false;
        markers.append(rx);
        FrequencyMarker tx;
        tx.frequencyHz = (m_spinMsk144TxFreq != nullptr) ? m_spinMsk144TxFreq->value() : 1500.0;
        tx.bandwidthHz = 1000.0;
        tx.centred = true;
        tx.label = QStringLiteral("TX");
        tx.color = QColor(255, 80, 80);
        tx.width = 2;
        tx.dashed = true;
        markers.append(tx);
        m_waterfallWidget->setMarkers(markers);
        m_waterfallWidget->setTextOverlays({});
        return;
    }

    if (Js8Mode::isMode(mode)) {
        updateJs8WaterfallMarkers();
        return;
    }

    if (Q65Mode::isFamilyMode(mode)) {
        // Q65: 65 tones from the base tone, spaced baud x submode multiplier.
        const int q65Period = (m_cmbQ65Period != nullptr) ? m_cmbQ65Period->currentData().toInt()
                                                          : Q65Mode::defaultPeriodSeconds();
        const double q65BandwidthHz = 65.0 * Q65Mode::baud(q65Period) *
                                      Q65Mode::mshvToneSpacingMultiplier(currentQ65Submode());
        QVector<FrequencyMarker> markers;
        FrequencyMarker rx;
        rx.bandwidthHz = q65BandwidthHz;
        rx.frequencyHz = (m_spinQ65RxFreq != nullptr) ? m_spinQ65RxFreq->value() : 1500.0;
        rx.label = QStringLiteral("RX");
        rx.color = QColor(80, 255, 120);
        rx.width = 2;
        rx.dashed = false;
        markers.append(rx);
        FrequencyMarker tx;
        tx.frequencyHz = (m_spinQ65TxFreq != nullptr) ? m_spinQ65TxFreq->value() : 1500.0;
        tx.bandwidthHz = q65BandwidthHz;
        tx.label = QStringLiteral("TX");
        tx.color = QColor(255, 80, 80);
        tx.width = 2;
        tx.dashed = true;
        markers.append(tx);
        m_waterfallWidget->setMarkers(markers);
        return;
    }

    if (Ft8Mode::isFamilyMode(mode)) {
        const int rxHz = (m_spinFt8RxFreq != nullptr) ? m_spinFt8RxFreq->value() : 1500;
        const int txHz = (m_spinFt8TxFreq != nullptr) ? m_spinFt8TxFreq->value() : 1500;
        m_waterfallWidget->setMarkers(Ft8Mode::frequencyMarkers(rxHz, txHz, mode));
        updateFt8WaterfallOverlays();
        return;
    }

    m_waterfallWidget->setMarkers({});
    m_waterfallWidget->setTextOverlays({});
}

void MainWindow::handleWaterfallFrequencyClicked(double frequencyHz, Qt::MouseButton button)
{
    if (m_txRunning || m_offlineAnalysisActive) {
        return;
    }

    // The waterfall reaches up to 5000 Hz (DATA passband); each mode's own
    // spin box range limits further (PSK31 stays below 3500 Hz).
    const int roundedHz = qBound(100, static_cast<int>(qRound(frequencyHz)), 4900);
    const QString mode = ui->cmbMode->currentText();

    if (Msk144Mode::isMode(mode) && m_spinMsk144RxFreq != nullptr) {
        const int hz = qBound(m_spinMsk144RxFreq->minimum(), roundedHz, m_spinMsk144RxFreq->maximum());
        m_spinMsk144RxFreq->setValue(hz);
        applyMsk144Settings();
        appendLog(QStringLiteral("MSK144 RX frequency from waterfall: %1 Hz.").arg(hz));
        return;
    }

    if (Js8Mode::isMode(mode) && m_spinJs8RxFreq != nullptr) {
        const bool tx = button == Qt::RightButton || (m_chkJs8TxFollowsRx != nullptr && m_chkJs8TxFollowsRx->isChecked());
        js8SetOffset(roundedHz, button != Qt::RightButton, tx);
        appendLog(QStringLiteral("JS8 offset from waterfall: %1 Hz.").arg(roundedHz));
        return;
    }

    if (Q65Mode::isFamilyMode(mode) && m_spinQ65RxFreq != nullptr) {
        const int hz = qBound(m_spinQ65RxFreq->minimum(), roundedHz, m_spinQ65RxFreq->maximum());
        m_spinQ65RxFreq->setValue(hz);
        applyQ65Settings();
        appendLog(QStringLiteral("Q65 RX frequency from waterfall: %1 Hz.").arg(hz));
        return;
    }

    if (RadioTelescopeMode::isMode(mode) && m_spinRadioTelescopeLowHz != nullptr && m_spinRadioTelescopeHighHz != nullptr) {
        if (button == Qt::RightButton) {
            m_spinRadioTelescopeHighHz->setValue(qBound(m_spinRadioTelescopeHighHz->minimum(), roundedHz, m_spinRadioTelescopeHighHz->maximum()));
        } else {
            m_spinRadioTelescopeLowHz->setValue(qBound(m_spinRadioTelescopeLowHz->minimum(), roundedHz, m_spinRadioTelescopeLowHz->maximum()));
        }
        applyRadioTelescopeSettings();
        appendLog(QStringLiteral("Radio Telescope audio slice from waterfall: %1-%2 Hz.").arg(m_spinRadioTelescopeLowHz->value()).arg(m_spinRadioTelescopeHighHz->value()));
        return;
    }

    if (mode == RttyDecoder::modeName() &&
        m_spinRttyMarkHz != nullptr &&
        m_spinRttyShiftHz != nullptr &&
        m_cmbRttyPreset != nullptr) {
        const int shiftHz = m_spinRttyShiftHz->value();
        const int currentMark = m_spinRttyMarkHz->value();
        const int currentSpace = currentMark + shiftHz;
        const bool clickedSpace = qAbs(roundedHz - currentSpace) < qAbs(roundedHz - currentMark);

        int newMark = clickedSpace ? (roundedHz - shiftHz) : roundedHz;
        newMark = qBound(m_spinRttyMarkHz->minimum(), newMark, m_spinRttyMarkHz->maximum());

        if (newMark + shiftHz > 4900) {
            newMark = 4900 - shiftHz;
        }

        const int customIndex = m_cmbRttyPreset->findData(QStringLiteral("CUSTOM"));
        {
            const QSignalBlocker blockPreset(m_cmbRttyPreset);
            const QSignalBlocker blockMark(m_spinRttyMarkHz);
            if (customIndex >= 0) {
                m_cmbRttyPreset->setCurrentIndex(customIndex);
            }
            m_spinRttyMarkHz->setValue(newMark);
        }

        applyRttySettings();
        appendLog(QString("RTTY tones from waterfall: Mark %1 Hz, Space %2 Hz.")
                      .arg(newMark)
                      .arg(newMark + shiftHz));
        if (newMark + shiftHz > 3000)
            appendLog(uiText("rtty_tones_above_tx_passband", "Note: tones above about 3000 Hz are received, but the rig's TX filter would cut them on transmit."));
        return;
    }

    if (mode == Bpsk31Decoder::modeName() && m_spinBpsk31ToneHz != nullptr) {
        const int newTone = qBound(m_spinBpsk31ToneHz->minimum(),
                                   roundedHz,
                                   m_spinBpsk31ToneHz->maximum());
        {
            const QSignalBlocker blockTone(m_spinBpsk31ToneHz);
            m_spinBpsk31ToneHz->setValue(newTone);
        }

        applyBpsk31Settings();
        appendLog(QString("PSK tone from waterfall: %1 Hz.").arg(newTone));
        return;
    }

    if (mode == MfskDecoder::modeName() && m_spinMfskCenterHz != nullptr) {
        const int newCenter = qBound(m_spinMfskCenterHz->minimum(),
                                     roundedHz,
                                     m_spinMfskCenterHz->maximum());
        {
            const QSignalBlocker blockCenter(m_spinMfskCenterHz);
            m_spinMfskCenterHz->setValue(newCenter);
        }

        applyMfskSettings();
        appendLog(QString("MFSK center from waterfall: %1 Hz.").arg(newCenter));
        return;
    }

    if (mode == JttyDecoder::modeName() && m_spinJttyToneHz != nullptr && m_spinJttyTxToneHz != nullptr) {
        const bool tx = button == Qt::RightButton;
        jttySetCenterHz(roundedHz, tx);
        appendLog(QStringLiteral("JTTY %1 frequency from waterfall: %2 Hz.")
                      .arg(tx ? QStringLiteral("TX") : QStringLiteral("RX"))
                      .arg((tx ? m_spinJttyTxToneHz : m_spinJttyToneHz)->value()));
        return;
    }

    if (mode == CwDecoder::modeName() && m_spinCwToneHz != nullptr) {
        const int newTone = qBound(m_spinCwToneHz->minimum(),
                                   roundedHz,
                                   m_spinCwToneHz->maximum());
        if (button == Qt::RightButton) {
            m_cwSecondaryEnabled = true;
            m_cwSecondaryToneHz = newTone;
            m_settings.cwSecondaryEnabled = true;
            m_settings.cwSecondaryToneHz = newTone;
            if (m_cwDecoder != nullptr) {
                invokeRxDecoder(m_cwDecoder, &CwDecoder::setSecondaryToneHz, static_cast<double>(newTone));
                invokeRxDecoder(m_cwDecoder, &CwDecoder::setSecondaryEnabled, true);
            }
            m_cwTrackedWpmB = 0.0;
            if (m_lblCwTrackedWpmB != nullptr) m_lblCwTrackedWpmB->setText(QStringLiteral("--"));
            updateCwDualRxStatusLabel();
            savePersistentSettings();
            updateWaterfallMarkers();
            appendLog(QString("CW RX B from waterfall: %1 Hz.").arg(newTone));
            return;
        }

        {
            const QSignalBlocker blockTone(m_spinCwToneHz);
            m_spinCwToneHz->setValue(newTone);
        }

        applyCwSettings();
        updateCwDualRxStatusLabel();
        appendLog(QString("CW RX A from waterfall: %1 Hz.").arg(newTone));
        return;
    }

    if (mode == HellschreiberDecoder::modeName() && m_spinHellToneHz != nullptr) {
        const int newTone = qBound(m_spinHellToneHz->minimum(),
                                   roundedHz,
                                   m_spinHellToneHz->maximum());
        {
            const QSignalBlocker blockTone(m_spinHellToneHz);
            m_spinHellToneHz->setValue(newTone);
        }

        applyHellSettings();
        appendLog(QString("Hellschreiber center tone from waterfall: %1 Hz.").arg(newTone));
        return;
    }



    if (Ft8Mode::isFamilyMode(mode) && m_spinFt8RxFreq != nullptr && m_spinFt8TxFreq != nullptr) {
        if (button == Qt::RightButton) {
            const int tx = qBound(m_spinFt8TxFreq->minimum(), roundedHz, m_spinFt8TxFreq->maximum());
            const QSignalBlocker blockTx(m_spinFt8TxFreq);
            m_spinFt8TxFreq->setValue(tx);
            m_settings.ft8TxFrequencyHz = tx;
            if (m_cmbFt8TxStrategy != nullptr) {
                const int idx = m_cmbFt8TxStrategy->findData(QStringLiteral("fixed"));
                if (idx >= 0) {
                    const QSignalBlocker blockStrategy(m_cmbFt8TxStrategy);
                    m_cmbFt8TxStrategy->setCurrentIndex(idx);
                }
            }
            if (m_chkFt8HoldTxFreq != nullptr) {
                const QSignalBlocker blockHold(m_chkFt8HoldTxFreq);
                m_chkFt8HoldTxFreq->setChecked(true);
            }
            m_settings.ft8TxFrequencyStrategy = QStringLiteral("fixed");
            m_settings.ft8HoldTxFrequency = true;
            appendLog(QString("%1 TX marker from waterfall: %2 Hz; strategy set to fixed/manual.")
                          .arg(Ft8Mode::profileForMode(mode).shortLabel)
                          .arg(m_spinFt8TxFreq->value()));
            updateWaterfallMarkers();
            savePersistentSettings();
        } else {
            applyFt8RuntimeFrequencySelection(roundedHz,
                                              QStringLiteral("manual RX focus marker from waterfall"),
                                              true);
            savePersistentSettings();
        }
        return;
    }
    if (mode == WeatherFaxDecoder::modeName()) {
        const int blackHz = ui->spinFaxBlackHz->value();
        const int whiteHz = ui->spinFaxWhiteHz->value();
        const int centerHz = (blackHz + whiteHz) / 2;
        const int halfSpan = qMax(50, qAbs(whiteHz - blackHz) / 2);

        const int dBlack = qAbs(roundedHz - blackHz);
        const int dWhite = qAbs(roundedHz - whiteHz);
        const int dCenter = qAbs(roundedHz - centerHz);

        int newBlack = blackHz;
        int newWhite = whiteHz;

        if (dCenter <= dBlack && dCenter <= dWhite) {
            newBlack = roundedHz - halfSpan;
            newWhite = roundedHz + halfSpan;
        } else if (dBlack <= dWhite) {
            newBlack = roundedHz;
        } else {
            newWhite = roundedHz;
        }

        newBlack = qBound(ui->spinFaxBlackHz->minimum(), newBlack, ui->spinFaxBlackHz->maximum());
        newWhite = qBound(ui->spinFaxWhiteHz->minimum(), newWhite, ui->spinFaxWhiteHz->maximum());

        if (qAbs(newWhite - newBlack) < 50) {
            if (newWhite >= newBlack) {
                newWhite = qMin(ui->spinFaxWhiteHz->maximum(), newBlack + 50);
            } else {
                newBlack = qMin(ui->spinFaxBlackHz->maximum(), newWhite + 50);
            }
        }

        {
            const QSignalBlocker blockBlack(ui->spinFaxBlackHz);
            const QSignalBlocker blockWhite(ui->spinFaxWhiteHz);
            ui->spinFaxBlackHz->setValue(newBlack);
            ui->spinFaxWhiteHz->setValue(newWhite);
        }

        applyWeatherFaxSettings();
        appendLog(QString("WEFAX tones from waterfall: black %1 Hz, white %2 Hz.")
                      .arg(newBlack)
                      .arg(newWhite));
    }
}

void MainWindow::handleRxAudioBlock(const AudioBlock &block)
{
    const QString modeName = (ui != nullptr && ui->cmbMode != nullptr)
        ? ui->cmbMode->currentText()
        : QString();

    if (Ft8Mode::isFamilyMode(modeName)) {
        // Routed directly AudioEngine -> Ft8RxDecoder in
        // setupProcessingConnections().  MainWindow never transports, gates
        // or duplicates live FT audio.
        return;
    }

    if (!m_rxRunning || m_txRunning || m_offlineAnalysisActive) {
        return;
    }

    if (RadioTelescopeMode::isMode(modeName)) return; // RX worker owns measurement audio.

    // Live decoders receive capture directly through RxDecoderWorker.
}

AudioBlock MainWindow::conditionAudioForWaterfall(const AudioBlock &block)
{
    DspConditioner::Config config;
    config.enabled = true;
    config.profile = DspConditioner::Profile::DisplayWide;
    config.humNotchEnabled = true;
    config.impulseBlankerEnabled = false;
    config.modeBandpassEnabled = true;
    config.noiseReductionEnabled = false;
    config.agcEnabled = false;
    config.blackHz = 65.0;
    config.whiteHz = 3400.0;

    m_waterfallConditioner.setConfig(config);
    return m_waterfallConditioner.processBlock(block);
}

DspConditioner::Config MainWindow::decoderConditionerConfig() const
{
    DspConditioner::Config config;
    const QString modeName = ui->cmbMode->currentText();

    config.enabled = true;
    config.humNotchEnabled = true;
    config.impulseBlankerEnabled = false;
    config.noiseReductionEnabled = false;
    config.agcEnabled = false;

    if (modeName == WeatherFaxDecoder::modeName()) {
        config.profile = DspConditioner::Profile::WeatherFax;
        config.modeBandpassEnabled = ui->chkFaxInputBandpass->isChecked();
        config.noiseReductionEnabled = m_settings.weatherFaxNoiseReductionEnabled;
        config.agcEnabled = m_settings.weatherFaxAgcEnabled;
        config.imageWaveletDenoiseEnabled = m_settings.weatherFaxWaveletDenoiseEnabled;
        config.blackHz = static_cast<double>(ui->spinFaxBlackHz->value());
        config.whiteHz = static_cast<double>(ui->spinFaxWhiteHz->value());
    } else if (modeName == SstvDecoder::modeName()) {
        config.profile = DspConditioner::Profile::Sstv;
        config.modeBandpassEnabled = true;
        config.noiseReductionEnabled = m_settings.sstvNoiseReductionEnabled;
        config.agcEnabled = m_settings.sstvAgcEnabled;
        config.imageWaveletDenoiseEnabled = m_settings.sstvWaveletDenoiseEnabled;
        config.blackHz = 1500.0;
        config.whiteHz = 2300.0;
    } else if (modeName == RttyDecoder::modeName()) {
        config.profile = DspConditioner::Profile::Rtty;
        config.modeBandpassEnabled = true;
        config.noiseReductionEnabled = m_settings.rttyNoiseReductionEnabled;
        config.agcEnabled = m_settings.rttyAgcEnabled;
        config.adaptiveLineEnhancerEnabled = m_settings.rttyAdaptiveLineEnhancerEnabled;
        const double mark = (m_spinRttyMarkHz != nullptr) ? m_spinRttyMarkHz->value() : 2125.0;
        const double shift = (m_spinRttyShiftHz != nullptr) ? m_spinRttyShiftHz->value() : 170.0;
        config.blackHz = mark;
        config.whiteHz = mark + shift;
    } else if (modeName == Bpsk31Decoder::modeName()) {
        config.profile = DspConditioner::Profile::Bpsk31;
        config.modeBandpassEnabled = true;
        config.noiseReductionEnabled = m_settings.bpsk31NoiseReductionEnabled;
        config.agcEnabled = m_settings.bpsk31AgcEnabled;
        config.bpskCoherentTrackingEnabled = m_settings.bpsk31CoherentTrackingEnabled;
        const double tone = (m_spinBpsk31ToneHz != nullptr) ? m_spinBpsk31ToneHz->value() : 1000.0;
        config.blackHz = tone;
        config.whiteHz = tone;
    } else if (modeName == MfskDecoder::modeName()) {
        config.profile = DspConditioner::Profile::Mfsk;
        config.modeBandpassEnabled = true;
        config.noiseReductionEnabled = m_settings.mfskNoiseReductionEnabled;
        config.agcEnabled = m_settings.mfskAgcEnabled;
        const double center = (m_spinMfskCenterHz != nullptr) ? m_spinMfskCenterHz->value() : 1000.0;
        const QString variantKey = (m_cmbMfskVariant != nullptr) ? m_cmbMfskVariant->currentData().toString() : QStringLiteral("MFSK16");
        const bool mfsk32 = (MfskDecoder::variantFromKey(variantKey) == MfskDecoder::Variant::Mfsk32);
        const double span = mfsk32 ? (31.25 * 34.0) : (15.625 * 18.0);
        config.blackHz = center - span * 0.5;
        config.whiteHz = center + span * 0.5;
    } else if (modeName == HellschreiberDecoder::modeName()) {
        config.profile = DspConditioner::Profile::Hell;
        config.modeBandpassEnabled = true;
        config.noiseReductionEnabled = m_settings.hellNoiseReductionEnabled;
        config.agcEnabled = m_settings.hellAgcEnabled;
        const double tone = (m_spinHellToneHz != nullptr) ? m_spinHellToneHz->value() : 1000.0;
        const bool fsk105 = (m_cmbHellVariant != nullptr && m_cmbHellVariant->currentData().toString() == "FSK105");
        const double halfShift = fsk105 ? (HellschreiberDecoder::fsk105ShiftHz() * 0.5) : 0.0;
        config.blackHz = tone - halfShift;
        config.whiteHz = tone + halfShift;
    } else if (Ft8Mode::isFamilyMode(modeName)) {
        config.profile = DspConditioner::Profile::FtWeakSignal;
        config.modeBandpassEnabled = true;
        config.noiseReductionEnabled = false;
        config.agcEnabled = false;
        config.blackHz = 100.0;
        config.whiteHz = 3000.0;
    } else if (modeName == CwDecoder::modeName()) {
        config.profile = DspConditioner::Profile::Cw;
        config.modeBandpassEnabled = true;
        config.noiseReductionEnabled = m_settings.cwNoiseReductionEnabled;
        config.agcEnabled = false;
        config.adaptiveLineEnhancerEnabled = m_settings.cwAdaptiveLineEnhancerEnabled;
        const double tone = (m_spinCwToneHz != nullptr) ? m_spinCwToneHz->value() : 700.0;
        config.blackHz = tone;
        config.whiteHz = tone;
    } else {
        config.profile = DspConditioner::Profile::General;
        config.modeBandpassEnabled = true;
    }

    return config;
}

AudioBlock MainWindow::conditionAudioForActiveMode(const AudioBlock &block)
{
    m_decoderConditioner.setConfig(decoderConditionerConfig());
    return m_decoderConditioner.processBlock(block);
}

bool MainWindow::keepWaterfallHistory(const QString &modeName) const
{
    const bool periodic = Ft8Mode::isFamilyMode(modeName) || Msk144Mode::isMode(modeName) ||
                          Q65Mode::isFamilyMode(modeName) || Js8Mode::isMode(modeName);
    const bool keyboard = modeName == JttyDecoder::modeName() || modeName == RttyDecoder::modeName() ||
                          modeName == Bpsk31Decoder::modeName() || modeName == MfskDecoder::modeName() ||
                          modeName == CwDecoder::modeName() || modeName == HellschreiberDecoder::modeName();
    return (periodic || keyboard) && !m_offlineAnalysisActive && modeName == m_waterfallHistoryMode;
}

void MainWindow::resetDspEngine()
{
    m_wavWaterfallDecimationCounter = 0;
    m_waterfallConditioner.reset();

    if (m_dspEngine == nullptr) {
        return;
    }

    if (m_dspEngine->thread() == QThread::currentThread()) {
        m_dspEngine->reset();
        return;
    }

    if (m_dspAudioDispatcher) m_dspAudioDispatcher->clear();
    QMetaObject::invokeMethod(
        m_dspEngine,
        "reset",
        Qt::QueuedConnection
        );
}

void MainWindow::processDspAudioBlockForWav(const AudioBlock &block)
{
    if (m_dspEngine == nullptr) {
        return;
    }

    /*
     * Offline WAV analysis may run tens or hundreds of times faster than real
     * time.  Feeding every block into the diagnostic waterfall makes the UI
     * queue thousands of FFT/rendering updates while the actual decoder is
     * already finished.  Keep only a light preview stream for the waterfall;
     * the modem decoder still receives every audio sample through its normal
     * path, so no decoded information is lost.
     */
    ++m_wavWaterfallDecimationCounter;

    if ((m_wavWaterfallDecimationCounter % 8) != 0) {
        return;
    }

    if (m_dspEngine->thread() == QThread::currentThread()) {
        m_dspEngine->processAudioBlock(block);
        return;
    }

    QMetaObject::invokeMethod(
        m_dspEngine,
        "processAudioBlock",
        Qt::QueuedConnection,
        Q_ARG(AudioBlock, block)
        );
}

void MainWindow::refreshDevices()
{
    populateAudioInputs();
    populateAudioOutputs();
    populateSerialPorts();

    selectComboByBackendName(ui->cmbAudioInput, m_settings.audioInputName);
    selectComboByBackendName(ui->cmbAudioOutput, m_settings.audioOutputName);
    selectComboByBackendName(ui->cmbPttPort, m_settings.pttPortName);

    appendLog("Device list refreshed.");
    M3StartupTrace::mark("device lists filled");
}

void MainWindow::refreshDevicesWhenProbed()
{
    refreshDevices();
}

void MainWindow::populateAudioInputs()
{
    ui->cmbAudioInput->clear();
    ui->cmbAudioInput->addItem("Default", "default");


    const QList<QAudioDevice> devices = QMediaDevices::audioInputs();

    for (const QAudioDevice &device : devices) {
        ui->cmbAudioInput->addItem(device.description(), QString::fromUtf8(device.id()));
    }


    if (ui->cmbAudioInput->count() == 0) {
        ui->cmbAudioInput->addItem("No audio input found", QString());
    }
}

void MainWindow::populateAudioOutputs()
{
    ui->cmbAudioOutput->clear();
    ui->cmbAudioOutput->addItem("Default", "default");


    const QList<QAudioDevice> devices = QMediaDevices::audioOutputs();

    for (const QAudioDevice &device : devices) {
        ui->cmbAudioOutput->addItem(device.description(), QString::fromUtf8(device.id()));
    }


    if (ui->cmbAudioOutput->count() == 0) {
        ui->cmbAudioOutput->addItem("No audio output found", QString());
    }
}

void MainWindow::populateSerialPorts()
{
    ui->cmbPttPort->clear();

    const QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();

    for (const QSerialPortInfo &port : ports) {
        QString label = port.portName();

        if (!port.description().isEmpty()) {
            label += " - " + port.description();
        }

        ui->cmbPttPort->addItem(label, port.portName());
    }
    for (const M3Serial::ByIdPort &port : M3Serial::byIdPorts()) {
        ui->cmbPttPort->addItem(port.label(), port.path);
    }

    if (ui->cmbPttPort->count() == 0) {
        ui->cmbPttPort->addItem("No serial port found", QString());
    }
}

QString MainWindow::selectedAudioInputName() const
{
    if (!m_settings.audioInputName.trimmed().isEmpty()) {
        return m_settings.audioInputName;
    }

    const QString backendName = ui->cmbAudioInput->currentData().toString();

    if (!backendName.isEmpty()) {
        return backendName;
    }

    return "default";
}

QString MainWindow::selectedAudioInputLabel() const
{
    const QString backendName = selectedAudioInputName();
    int index = ui->cmbAudioInput->findData(backendName);
    if (index < 0) index = ui->cmbAudioInput->findText(backendName);

    if (index >= 0) {
        return ui->cmbAudioInput->itemText(index);
    }

    if (backendName == "default") {
        return "Default";
    }

    return backendName;
}

QString MainWindow::selectedPttPort() const
{
    if (!m_settings.pttPortName.trimmed().isEmpty()) {
        return m_settings.pttPortName;
    }

    return ui->cmbPttPort->currentData().toString();
}

void MainWindow::handleAudioStarted()
{
    m_offlineAnalysisActive = false;
    setReceiverRunning(true);

    appendLog(QString("Audio capture started at %1 Hz.")
                  .arg(m_audioEngine->sampleRate()));
    beginPendingRxAudioRecording();
}

void MainWindow::handleAudioStopped()
{
    if (!m_offlineAnalysisActive) {
        setReceiverRunning(false);
    } else {
        m_rxRunning = false;
        updateMainStateButton();
    }

    if (ui->progressAudioLevel != nullptr) ui->progressAudioLevel->setValue(0);
    if (m_ledVuMeter != nullptr) {
        m_ledVuMeter->setLevelPercent(0);
        m_ledVuMeter->setDbText(QStringLiteral("-inf dB"));
    }
    if (ui->lblAudioLevelDb != nullptr) ui->lblAudioLevelDb->setText("-inf dB");
    if (m_lblVuMeterDb != nullptr) m_lblVuMeterDb->setText("-inf dB");
    ui->lblEstimatedFrequency->setText(uiText("frequency_idle", "Freq: -- Hz"));

    if (m_radioTelescopeScanActive) {
        stopRadioTelescopeScan(false);
    }

    if ((m_rxAudioRecordingActive || !m_pendingRxRecordingPath.isEmpty()) &&
        m_rxAudioRecorder != nullptr) {
        QMetaObject::invokeMethod(m_rxAudioRecorder, "stopRecording",
                                  Qt::QueuedConnection);
    }
    m_pendingRxRecordingPath.clear();
    updateRxAudioRecordingActions();

    appendLog("RX stopped.");

    if (!m_pendingModeName.isEmpty()) {
        finishPendingModeChange();
    }
}

void MainWindow::handleAudioError(const QString &message)
{
    setReceiverRunning(false);
    if ((m_rxAudioRecordingActive || !m_pendingRxRecordingPath.isEmpty()) &&
        m_rxAudioRecorder != nullptr) {
        QMetaObject::invokeMethod(m_rxAudioRecorder, "stopRecording",
                                  Qt::QueuedConnection);
    }
    m_pendingRxRecordingPath.clear();
    updateRxAudioRecordingActions();
    appendLog("Audio error: " + message);
}

void MainWindow::handleAudioLevel(int percent, double db, double rms)
{
    Q_UNUSED(rms)

    if (ui->progressAudioLevel != nullptr) {
        ui->progressAudioLevel->setValue(percent);
    }
    const QString dbText = db <= -119.0
                           ? QStringLiteral("-inf dB")
                           : QStringLiteral("%1 dB").arg(db, 0, 'f', 1);
    if (m_ledVuMeter != nullptr) {
        m_ledVuMeter->setLevelPercent(percent);
        m_ledVuMeter->setDbText(dbText);
    }

    if (ui->lblAudioLevelDb != nullptr) {
        ui->lblAudioLevelDb->setText(dbText);
    }
    if (m_lblVuMeterDb != nullptr) {
        m_lblVuMeterDb->setText(dbText);
    }
}

void MainWindow::handleWaterfallFrequencyChordClicked(double frequencyHz)
{
    if (m_txRunning || m_offlineAnalysisActive || ui == nullptr || ui->cmbMode == nullptr ||
        ui->cmbMode->currentText() != CwDecoder::modeName() || m_spinCwTxToneHz == nullptr) {
        return;
    }

    const int roundedHz = qBound(m_spinCwTxToneHz->minimum(),
                                 static_cast<int>(qRound(frequencyHz)),
                                 m_spinCwTxToneHz->maximum());
    m_spinCwTxToneHz->setValue(roundedHz);
    // valueChanged owns persistence, marker refresh and TX preview through the
    // same linear CW settings path used by direct editing.
    appendLog(uiText("log.cw_tx_from_waterfall", "CW TX tone from waterfall: %1 Hz.").arg(roundedHz));
}

void MainWindow::handleDominantFrequency(double frequencyHz, double levelDb)
{
    if (frequencyHz <= 0.0) {
        ui->lblEstimatedFrequency->setText(uiText("frequency_idle", "Freq: -- Hz"));
        return;
    }

    ui->lblEstimatedFrequency->setText(
        QString("Freq: %1 Hz / %2 dB")
            .arg(frequencyHz, 0, 'f', 0)
            .arg(levelDb, 0, 'f', 1)
        );
}

void MainWindow::selectComboByBackendName(QComboBox *combo, const QString &backendName)
{
    if (combo == nullptr || backendName.isEmpty()) {
        return;
    }

    int index = combo->findData(backendName);
    if (index < 0) {
        index = combo->findText(backendName);   // Qt 6 settings that stored the description
    }

    if (index >= 0) {
        combo->setCurrentIndex(index);
    }
}
