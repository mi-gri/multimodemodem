// Image modes of MainWindow (weather fax, SSTV): settings, WAV analysis, images, archive and editor.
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
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QAudioDevice>
#include <QMediaDevices>
#else
#include <QAudio>
#include <QAudioDeviceInfo>
#endif
#include "widgets/LedVuMeterWidget.h"
#include "MainWindowDetail.h"   // after all includes: its helpers use them

using namespace m3mw;

void MainWindow::populateWeatherFaxLinePresets()
{
    const QSignalBlocker blockPreset(ui->cmbFaxLinePreset);

    ui->cmbFaxLinePreset->clear();

    for (const FaxLinePreset &preset : weatherFaxLinePresets()) {
        ui->cmbFaxLinePreset->addItem(preset.label, preset.key);
    }
}

void MainWindow::loadWeatherFaxSettingsToUi()
{
    const QSignalBlocker blockLpm(ui->cmbFaxLpm);
    const QSignalBlocker blockBlack(ui->spinFaxBlackHz);
    const QSignalBlocker blockWhite(ui->spinFaxWhiteHz);
    const QSignalBlocker blockAutoStart(ui->chkFaxAutoStartPhasing);
    const QSignalBlocker blockAutoTone(ui->chkFaxAutoToneTracking);
    const QSignalBlocker blockInputBandpass(ui->chkFaxInputBandpass);
    const QSignalBlocker blockAutoSlant(ui->chkFaxAutoSlant);
    const QSignalBlocker blockSlantPpm(ui->spinFaxSlantPpm);
    const QSignalBlocker blockLinePreset(ui->cmbFaxLinePreset);
    const QSignalBlocker blockImageLines(ui->spinFaxImageLines);
    const QSignalBlocker blockEndOfSignal(ui->chkFaxEndOfSignal);
    const QSignalBlocker blockEndTimeout(ui->spinFaxEndTimeoutSec);
    const QSignalBlocker blockAutoSave(ui->chkFaxAutoSave);
    const QSignalBlocker blockOutputFolder(ui->editFaxOutputFolder);

    const QString lpmText = QString::number(m_settings.weatherFaxLpm);
    const int lpmIndex = ui->cmbFaxLpm->findText(lpmText);

    if (lpmIndex >= 0) {
        ui->cmbFaxLpm->setCurrentIndex(lpmIndex);
    } else {
        ui->cmbFaxLpm->setCurrentIndex(ui->cmbFaxLpm->findText("120"));
        m_settings.weatherFaxLpm = 120;
    }

    ui->spinFaxBlackHz->setValue(m_settings.weatherFaxBlackHz);
    ui->spinFaxWhiteHz->setValue(m_settings.weatherFaxWhiteHz);
    ui->chkFaxAutoStartPhasing->setChecked(m_settings.weatherFaxAutoStartPhasing);
    ui->chkFaxAutoToneTracking->setChecked(m_settings.weatherFaxAutoToneTracking);
    ui->chkFaxInputBandpass->setChecked(m_settings.weatherFaxInputBandpass);
    m_settings.weatherFaxAutoSlantCorrection = false;
    m_settings.weatherFaxManualSlantPpm = 0.0;
    ui->chkFaxAutoSlant->setChecked(false);
    ui->spinFaxSlantPpm->setValue(0.0);

    const int presetIndex = ui->cmbFaxLinePreset->findData(m_settings.weatherFaxLinePreset);
    ui->cmbFaxLinePreset->setCurrentIndex(qMax(0, presetIndex));
    const FaxLinePreset selectedPreset = presetByKey(ui->cmbFaxLinePreset->currentData().toString());
    ui->cmbFaxLinePreset->setToolTip(selectedPreset.details);
    ui->cmbFaxLinePreset->setStatusTip(selectedPreset.details);
    ui->spinFaxImageLines->setValue(qBound(120, m_settings.weatherFaxImageLines, 8000));
    ui->chkFaxEndOfSignal->setChecked(m_settings.weatherFaxEndOfSignal);
    ui->spinFaxEndTimeoutSec->setValue(qBound(3, m_settings.weatherFaxEndOfSignalTimeoutSec, 180));
    ui->chkFaxAutoSave->setChecked(m_settings.weatherFaxAutoSave);

    if (m_settings.weatherFaxOutputFolder.trimmed().isEmpty()) {
        m_settings.weatherFaxOutputFolder = defaultWeatherFaxOutputFolder();
    }

    ui->editFaxOutputFolder->setText(m_settings.weatherFaxOutputFolder);
}

void MainWindow::loadSstvSettingsToUi()
{
    const QSignalBlocker blockMode(ui->cmbSstvMode);
    const QSignalBlocker blockSync(ui->chkSstvAutoSync);
    const QSignalBlocker blockShift(ui->spinSstvHorizontalShift);
    const QSignalBlocker blockRedShift(ui->spinSstvRedShift);
    const QSignalBlocker blockBlueShift(ui->spinSstvBlueShift);

    ui->cmbSstvMode->clear();

    for (const QString &modeName : SstvDecoder::availableModeNames()) {
        ui->cmbSstvMode->addItem(modeName);
    }

    int modeIndex = ui->cmbSstvMode->findText(m_settings.sstvMode);

    if (modeIndex < 0) {
        modeIndex = ui->cmbSstvMode->findText("Martin M1");
    }

    ui->cmbSstvMode->setCurrentIndex(qMax(0, modeIndex));
    ui->chkSstvAutoSync->setChecked(m_settings.sstvAutoSync);
    ui->spinSstvHorizontalShift->setValue(m_settings.sstvHorizontalShiftPixels);
    ui->spinSstvRedShift->setValue(m_settings.sstvRedShiftPixels);
    ui->spinSstvBlueShift->setValue(m_settings.sstvBlueShiftPixels);
}

void MainWindow::applyWeatherFaxSettings()
{
    if (m_weatherFaxDecoder == nullptr) {
        return;
    }

    const int lpm = ui->cmbFaxLpm->currentText().toInt();
    const int blackHz = ui->spinFaxBlackHz->value();
    const int whiteHz = ui->spinFaxWhiteHz->value();
    const bool autoStartPhasing = ui->chkFaxAutoStartPhasing->isChecked();
    const bool autoToneTracking = ui->chkFaxAutoToneTracking->isChecked();
    const bool inputBandpass = ui->chkFaxInputBandpass->isChecked();
    const bool autoSlant = false;
    const double manualSlantPpm = 0.0;
    const QString linePresetKey = ui->cmbFaxLinePreset->currentData().toString();
    const int imageLines = qBound(256, m_settings.weatherFaxImageLines, 12000);
    const bool endOfSignal = ui->chkFaxEndOfSignal->isChecked();
    const int endTimeoutSec = ui->spinFaxEndTimeoutSec->value();
    const bool autoSave = ui->chkFaxAutoSave->isChecked();
    const QString outputFolder = ui->editFaxOutputFolder->text().trimmed().isEmpty()
                                     ? defaultWeatherFaxOutputFolder()
                                     : ui->editFaxOutputFolder->text().trimmed();

    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setLpm, lpm);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoStartEnabled, autoStartPhasing);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoToneTrackingEnabled, autoToneTracking);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setInputBandpassEnabled, inputBandpass);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoSlantCorrectionEnabled, false);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setManualSlantPpm, 0.0);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setTargetImageLines, imageLines);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setEndOfSignalCompletionEnabled, endOfSignal);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setEndOfSignalTimeoutSec, endTimeoutSec);

    if (whiteHz <= blackHz + 50) {
        invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setToneRange, static_cast<double>(blackHz),
                                          static_cast<double>(whiteHz));
        return;
    }

    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setToneRange, static_cast<double>(blackHz),
                                      static_cast<double>(whiteHz));

    m_settings.weatherFaxLpm = lpm;
    m_settings.weatherFaxBlackHz = blackHz;
    m_settings.weatherFaxWhiteHz = whiteHz;
    m_settings.weatherFaxAutoStartPhasing = autoStartPhasing;
    m_settings.weatherFaxAutoToneTracking = autoToneTracking;
    m_settings.weatherFaxInputBandpass = inputBandpass;
    m_settings.weatherFaxAutoSlantCorrection = autoSlant;
    m_settings.weatherFaxManualSlantPpm = manualSlantPpm;
    m_settings.weatherFaxLinePreset = linePresetKey;
    m_settings.weatherFaxImageLines = imageLines;
    m_settings.weatherFaxAutoSave = autoSave;
    m_settings.weatherFaxOutputFolder = outputFolder;
    m_settings.weatherFaxEndOfSignal = endOfSignal;
    m_settings.weatherFaxEndOfSignalTimeoutSec = endTimeoutSec;

    updateLinePresetSelectionFromCurrentValues();
    m_settings.weatherFaxLinePreset = ui->cmbFaxLinePreset->currentData().toString();
    savePersistentSettings();
    updateCwDualRxStatusLabel();
    updateWaterfallMarkers();
    updateTxPreview();
}

void MainWindow::applySstvSettings()
{
    if (m_sstvDecoder == nullptr) {
        return;
    }

    const QString modeName = ui->cmbSstvMode->currentText().trimmed().isEmpty()
                                 ? QString("Martin M1")
                                 : ui->cmbSstvMode->currentText().trimmed();
    invokeRxDecoder(m_sstvDecoder,&SstvDecoder::setAutoVisEnabled,m_settings.sstvAutoVis);
    const int width=SstvDecoder::imageSizeForMode(modeName).width();
    {
        const QSignalBlocker h(ui->spinSstvHorizontalShift),r(ui->spinSstvRedShift),b(ui->spinSstvBlueShift);
        ui->spinSstvHorizontalShift->setRange(-width,width);
        ui->spinSstvRedShift->setRange(-qMax(8,width/3),qMax(8,width/3));
        ui->spinSstvBlueShift->setRange(-qMax(8,width/3),qMax(8,width/3));
    }
    const bool autoSync = ui->chkSstvAutoSync->isChecked();
    const int horizontalShiftPixels = ui->spinSstvHorizontalShift->value();
    const int redShiftPixels = ui->spinSstvRedShift->value();
    const int blueShiftPixels = ui->spinSstvBlueShift->value();

    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::setModeName, modeName);
    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::setAutoSyncEnabled, autoSync);
    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::setHorizontalShiftPixels, horizontalShiftPixels);
    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::setColorShiftPixels, redShiftPixels, blueShiftPixels);

    m_settings.sstvMode = modeName;
    m_settings.sstvAutoSync = autoSync;
    m_settings.sstvHorizontalShiftPixels = horizontalShiftPixels;
    m_settings.sstvRedShiftPixels = redShiftPixels;
    m_settings.sstvBlueShiftPixels = blueShiftPixels;

    savePersistentSettings();
    updateCwDualRxStatusLabel();
    updateWaterfallMarkers();
    updateTxPreview();
}

QString MainWindow::defaultWeatherFaxOutputFolder() const
{
    return QDir::home().filePath("WeatherFAX");
}

QString MainWindow::makeWeatherFaxAutoSaveFileName() const
{
    const QString folder = ui->editFaxOutputFolder->text().trimmed().isEmpty()
                               ? defaultWeatherFaxOutputFolder()
                               : ui->editFaxOutputFolder->text().trimmed();

    const QString baseName =
        "WeatherFAX_" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");

    QDir dir(folder);
    QString fileName = dir.filePath(baseName + ".png");

    int suffix = 1;
    while (QFile::exists(fileName)) {
        fileName = dir.filePath(QString("%1_%2.png").arg(baseName).arg(suffix));
        ++suffix;
    }

    return fileName;
}

bool MainWindow::saveWeatherFaxImageToFile(const QImage &image, const QString &fileName)
{
    if (image.isNull()) {
        appendLog("Save PNG failed: no MeteoFax image available.");
        return false;
    }

    QFileInfo fileInfo(fileName);
    QDir dir = fileInfo.dir();

    if (!dir.exists() && !dir.mkpath(".")) {
        appendLog("Save PNG failed: unable to create folder " + dir.absolutePath());
        return false;
    }

    if (!image.save(fileName, "PNG")) {
        appendLog("Save PNG failed: " + fileName);
        return false;
    }

    appendLog("MeteoFax image saved: " + fileName);
    return true;
}

void MainWindow::updateLinePresetSelectionFromCurrentValues()
{
    const QString currentKey = ui->cmbFaxLinePreset->currentData().toString();

    if (currentKey == "CUSTOM") {
        return;
    }

    const FaxLinePreset preset = presetByKey(currentKey);

    if (preset.key == "CUSTOM") {
        return;
    }

    const int currentLpm = ui->cmbFaxLpm->currentText().toInt();
    const int currentLines = ui->spinFaxImageLines->value();
    const int currentBlackHz = ui->spinFaxBlackHz->value();
    const int currentWhiteHz = ui->spinFaxWhiteHz->value();

    if (preset.lpm == currentLpm &&
        preset.lines == currentLines &&
        preset.blackHz == currentBlackHz &&
        preset.whiteHz == currentWhiteHz) {
        return;
    }

    const QSignalBlocker blockPreset(ui->cmbFaxLinePreset);
    ui->cmbFaxLinePreset->setCurrentIndex(ui->cmbFaxLinePreset->findData("CUSTOM"));
}

void MainWindow::openWeatherFaxWavFile()
{
    if (!prepareForOfflineAnalysis(uiText("wefax_wav_analysis", "WEFAX WAV analysis"))) {
        return;
    }

    const QString fileName = QFileDialog::getOpenFileName(
        this,
        uiText("wefax_open_wav", "Open WEFAX WAV test file"),
        QDir::homePath(),
        uiText("wav_audio_filter", "WAV audio (*.wav *.wave);;All files (*)")
        );

    if (fileName.isEmpty()) {
        m_offlineAnalysisActive = false;
        setReceiverRunning(false);
        return;
    }

    if (!analyzeWeatherFaxWavFile(fileName)) {
        QMessageBox::warning(
            this,
            uiText("wefax_wav_failed", "WEFAX WAV analysis failed"),
            uiText("wav_analysis_failed_detail", "Unable to analyze the selected WAV file. See the runtime log for details.")
            );
    }
}

bool MainWindow::analyzeWeatherFaxWavFile(const QString &fileName)
{
    QFile file(fileName);

    if (!file.open(QIODevice::ReadOnly)) {
        appendLog("WAV open failed: " + file.errorString());
        m_offlineAnalysisActive = false;
        setReceiverRunning(false);
        return false;
    }

    WavStreamFormat wav;
    QString errorMessage;

    if (!M3Audio::parseWavHeader(file, wav, errorMessage)) {
        appendLog("WAV parse failed: " + errorMessage);
        m_offlineAnalysisActive = false;
        setReceiverRunning(false);
        return false;
    }

    const bool restoreAutoStartAfterWav = ui->chkFaxAutoStartPhasing->isChecked();

    applyWeatherFaxSettings();

    /*
     * v45/v46 offline policy: a WAV test file is usually already cut at the
     * wanted image start.  Waiting for a guessed image/control pattern and
     * then clearing the decoder buffer starts reception mid-line, which causes
     * the visible wrap/fold reported in v43.  For WAV analysis we therefore
     * decode free-running from sample zero while preserving the live-RX APT
     * setting in the UI.
     */
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoStartEnabled, false);

    resetDspEngine();
    m_decoderConditioner.reset();

    if (m_waterfallWidget != nullptr) {
        m_waterfallWidget->clear();
    }
    m_waterfallHistoryMode.clear();   // WAV content: the next live RX starts empty

    if (m_faxImageWidget != nullptr) {
        m_faxImageWidget->clear();
    }

    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::reset);

    if (ui->progressAudioLevel != nullptr) ui->progressAudioLevel->setValue(0);
    if (m_ledVuMeter != nullptr) {
        m_ledVuMeter->setLevelPercent(0);
        m_ledVuMeter->setDbText(QStringLiteral("WAV"));
    }
    if (ui->lblAudioLevelDb != nullptr) ui->lblAudioLevelDb->setText(QStringLiteral("WAV"));
    if (m_lblVuMeterDb != nullptr) m_lblVuMeterDb->setText(QStringLiteral("WAV"));
    ui->lblEstimatedFrequency->setText(uiText("frequency_idle", "Freq: -- Hz"));
    ui->lblAppStatus->setText(M3I18n::text(QStringLiteral("WAV analysis")));

    appendLog("Analyzing WEFAX WAV: " + fileName);
    appendLog(QString("WAV format: %1 Hz, %2 channel(s), %3-bit, %4 byte(s).")
                  .arg(wav.sampleRate)
                  .arg(wav.channels)
                  .arg(wav.bitsPerSample)
                  .arg(wav.dataSize));
    appendLog("WEFAX WAV timing: manual/free-run from first sample, with early line-sync stripe lock; APT start is used only for live RX.");

    const int framesPerChunk = 4096;
    const qint64 preferredBytes =
        static_cast<qint64>(framesPerChunk) * static_cast<qint64>(wav.blockAlign);

    qint64 remainingBytes = wav.dataSize;
    qint64 firstSampleIndex = 0;
    int chunkCounter = 0;

    QProgressDialog progress(
        uiText("wefax_wav_progress", "Analyzing WEFAX WAV..."),
        QString(),
        0,
        100,
        this
        );
    progress.setWindowModality(Qt::ApplicationModal);
    progress.setCancelButton(nullptr);
    progress.setMinimumDuration(300);
    progress.setValue(0);

    while (remainingBytes > 0) {
        qint64 bytesToRead = qMin(remainingBytes, preferredBytes);
        bytesToRead -= bytesToRead % static_cast<qint64>(wav.blockAlign);

        if (bytesToRead <= 0) {
            break;
        }

        const QByteArray raw = file.read(bytesToRead);

        if (raw.isEmpty()) {
            appendLog("WAV analysis stopped: unexpected end of file.");
            invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoStartEnabled, restoreAutoStartAfterWav);
            ui->lblAppStatus->setText(uiText("ready", "Ready"));
            m_offlineAnalysisActive = false;
            setReceiverRunning(false);
            return false;
        }

        errorMessage.clear();
        const QVector<float> samples = M3Audio::convertWavBytesToMono(raw, wav, &errorMessage);

        if (!errorMessage.isEmpty()) {
            appendLog("WAV conversion failed: " + errorMessage);
            invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoStartEnabled, restoreAutoStartAfterWav);
            ui->lblAppStatus->setText(uiText("ready", "Ready"));
            m_offlineAnalysisActive = false;
            setReceiverRunning(false);
            return false;
        }

        if (!samples.isEmpty()) {
            AudioBlock block;
            block.samples = samples;
            block.sampleRate = static_cast<int>(wav.sampleRate);
            block.firstSampleIndex = firstSampleIndex;

            processDspAudioBlockForWav(block);
            const AudioBlock conditionedBlock = conditionAudioForActiveMode(block);
            invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::processAudioBlock, conditionedBlock);

            firstSampleIndex += samples.size();
        }

        remainingBytes -= raw.size();
        ++chunkCounter;

        if ((chunkCounter % 16) == 0 || remainingBytes == 0) {
            const int percent = static_cast<int>(
                qBound<qint64>(
                    qint64{0},
                    ((wav.dataSize - remainingBytes) * qint64{100}) / qMax<qint64>(qint64{1}, wav.dataSize),
                    qint64{100}
                    )
                );

            progress.setValue(percent);
            progress.repaint();
        }
    }

    progress.setValue(100);

    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::finishCurrentImage, "end of WAV file");
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoStartEnabled, restoreAutoStartAfterWav);

    if (m_faxImageWidget != nullptr) {
        m_faxImageWidget->setImage(m_rxDecoderWorker->image(m_weatherFaxDecoder));
    }

    m_offlineAnalysisActive = false;
    setReceiverRunning(false);

    appendLog(QString("WAV analysis completed: %1 sample(s) processed.")
                  .arg(firstSampleIndex));

    return true;
}

void MainWindow::openSstvWavFile()
{
    if (!prepareForOfflineAnalysis(uiText("sstv_wav_analysis", "SSTV WAV analysis"))) {
        return;
    }

    const QString fileName = QFileDialog::getOpenFileName(
        this,
        uiText("sstv_open_wav", "Open SSTV WAV test file"),
        QDir::homePath(),
        uiText("wav_audio_filter", "WAV audio (*.wav *.wave);;All files (*)")
        );

    if (fileName.isEmpty()) {
        m_offlineAnalysisActive = false;
        setReceiverRunning(false);
        return;
    }

    if (!analyzeSstvWavFile(fileName)) {
        QMessageBox::warning(
            this,
            uiText("sstv_wav_failed", "SSTV WAV analysis failed"),
            uiText("wav_analysis_failed_detail", "Unable to analyze the selected WAV file. See the runtime log for details.")
            );
    }
}

bool MainWindow::analyzeSstvWavFile(const QString &fileName)
{
    QFile file(fileName);

    if (!file.open(QIODevice::ReadOnly)) {
        appendLog("SSTV WAV open failed: " + file.errorString());
        m_offlineAnalysisActive = false;
        setReceiverRunning(false);
        return false;
    }

    WavStreamFormat wav;
    QString errorMessage;

    if (!M3Audio::parseWavHeader(file, wav, errorMessage)) {
        appendLog("SSTV WAV parse failed: " + errorMessage);
        m_offlineAnalysisActive = false;
        setReceiverRunning(false);
        return false;
    }

    applySstvSettings();

    resetDspEngine();
    m_decoderConditioner.reset();

    if (m_waterfallWidget != nullptr) {
        m_waterfallWidget->clear();
    }
    m_waterfallHistoryMode.clear();   // WAV content: the next live RX starts empty

    if (m_faxImageWidget != nullptr) {
        m_faxImageWidget->clear();
    }

    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::reset);

    if (ui->progressAudioLevel != nullptr) ui->progressAudioLevel->setValue(0);
    if (m_ledVuMeter != nullptr) {
        m_ledVuMeter->setLevelPercent(0);
        m_ledVuMeter->setDbText(QStringLiteral("WAV"));
    }
    if (ui->lblAudioLevelDb != nullptr) ui->lblAudioLevelDb->setText(QStringLiteral("WAV"));
    if (m_lblVuMeterDb != nullptr) m_lblVuMeterDb->setText(QStringLiteral("WAV"));
    ui->lblEstimatedFrequency->setText(uiText("frequency_idle", "Freq: -- Hz"));
    ui->lblAppStatus->setText(M3I18n::text(QStringLiteral("SSTV WAV analysis")));

    appendLog("Analyzing SSTV WAV: " + fileName);
    appendLog(QString("WAV format: %1 Hz, %2 channel(s), %3-bit, %4 byte(s).")
                  .arg(wav.sampleRate)
                  .arg(wav.channels)
                  .arg(wav.bitsPerSample)
                  .arg(wav.dataSize));

    const int framesPerChunk = 4096;
    const qint64 preferredBytes =
        static_cast<qint64>(framesPerChunk) * static_cast<qint64>(wav.blockAlign);

    qint64 remainingBytes = wav.dataSize;
    qint64 firstSampleIndex = 0;
    int chunkCounter = 0;

    QProgressDialog progress(
        uiText("sstv_wav_progress", "Analyzing SSTV WAV..."),
        QString(),
        0,
        100,
        this
        );
    progress.setWindowModality(Qt::ApplicationModal);
    progress.setCancelButtonText(uiTextFromSource("text","Cancel"));
    progress.setMinimumDuration(300);
    progress.setValue(0);

    while (remainingBytes > 0) {
        if(progress.wasCanceled()) {
            m_offlineAnalysisActive=false;setReceiverRunning(false);
            ui->lblAppStatus->setText(uiText("ready","Ready"));
            appendLog("SSTV WAV analysis cancelled.");return false;
        }
        qint64 bytesToRead = qMin(remainingBytes, preferredBytes);
        bytesToRead -= bytesToRead % static_cast<qint64>(wav.blockAlign);

        if (bytesToRead <= 0) {
            break;
        }

        const QByteArray raw = file.read(bytesToRead);

        if (raw.isEmpty()) {
            appendLog("SSTV WAV analysis stopped: unexpected end of file.");
            ui->lblAppStatus->setText(uiText("ready", "Ready"));
            m_offlineAnalysisActive = false;
            setReceiverRunning(false);
            return false;
        }

        errorMessage.clear();
        const QVector<float> samples = M3Audio::convertWavBytesToMono(raw, wav, &errorMessage);

        if (!errorMessage.isEmpty()) {
            appendLog("SSTV WAV conversion failed: " + errorMessage);
            ui->lblAppStatus->setText(uiText("ready", "Ready"));
            m_offlineAnalysisActive = false;
            setReceiverRunning(false);
            return false;
        }

        if (!samples.isEmpty()) {
            AudioBlock block;
            block.samples = samples;
            block.sampleRate = static_cast<int>(wav.sampleRate);
            block.firstSampleIndex = firstSampleIndex;

            processDspAudioBlockForWav(block);
            const AudioBlock conditionedBlock = conditionAudioForActiveMode(block);
            invokeRxDecoder(m_sstvDecoder, &SstvDecoder::processAudioBlock, conditionedBlock);

            firstSampleIndex += samples.size();
        }

        remainingBytes -= raw.size();
        ++chunkCounter;

        if ((chunkCounter % 16) == 0 || remainingBytes == 0) {
            const int percent = static_cast<int>(
                qBound<qint64>(
                    qint64{0},
                    ((wav.dataSize - remainingBytes) * qint64{100}) / qMax<qint64>(qint64{1}, wav.dataSize),
                    qint64{100}
                    )
                );

            progress.setValue(percent);
            progress.repaint();
        }
    }

    progress.setValue(100);

    if (m_faxImageWidget != nullptr) {
        m_faxImageWidget->setImage(m_rxDecoderWorker->image(m_sstvDecoder));
    }

    m_offlineAnalysisActive = false;
    setReceiverRunning(false);

    appendLog(QString("SSTV WAV analysis completed: %1 sample(s) processed.")
                  .arg(firstSampleIndex));

    return true;
}

void MainWindow::forceSstvManualRx()
{
    if (m_sstvDecoder == nullptr || m_txRunning || m_offlineAnalysisActive) {
        return;
    }

    if (ui->cmbMode != nullptr && ui->cmbMode->currentText() != SstvDecoder::modeName()) {
        requestModeChange(SstvDecoder::modeName());
    }

    if(m_chkSstvAutoVis)m_chkSstvAutoVis->setChecked(false);
    if (ui->chkSstvAutoSync != nullptr) {
        ui->chkSstvAutoSync->setChecked(false);
    }
    applySstvSettings();
    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::setAutoSyncEnabled, false);
    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::reset);
    if (m_faxImageWidget != nullptr) {
        m_faxImageWidget->setImage(m_rxDecoderWorker->image(m_sstvDecoder));
    }

    appendLog(uiText("log.forceSstvRx", "Forced SSTV manual RX: sync wait bypassed."));
    if (ui->lblAppStatus != nullptr) {
        ui->lblAppStatus->setText(uiText("status.forceSstvRx", "SSTV manual RX forced"));
    }

    if (!m_rxRunning && m_audioEngine != nullptr && !m_audioEngine->isRunning()) {
        startRx();
    }
}

void MainWindow::resetSstvImage()
{
    if (m_sstvDecoder == nullptr) {
        return;
    }

    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::reset);

    if (m_faxImageWidget != nullptr) {
        m_faxImageWidget->setImage(m_rxDecoderWorker->image(m_sstvDecoder));
    }

    appendLog("SSTV image reset.");
}

void MainWindow::saveSstvImage()
{
    if (m_sstvDecoder == nullptr) {
        return;
    }

    const QImage image = m_rxDecoderWorker->image(m_sstvDecoder);

    if (image.isNull()) {
        appendLog("Save PNG failed: no SSTV image available.");
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(
        this,
        M3I18n::text(QStringLiteral("Save SSTV image")),
        QDir::home().filePath("SSTV.png"),
        M3I18n::text(QStringLiteral("PNG image (*.png)"))
        );

    if (fileName.isEmpty()) {
        return;
    }

    if (!fileName.endsWith(".png", Qt::CaseInsensitive)) {
        fileName += ".png";
    }

    if (!image.save(fileName, "PNG")) {
        QMessageBox::warning(this,
                             M3I18n::text(QStringLiteral("Save PNG failed")),
                             M3I18n::text(QStringLiteral("Unable to save the SSTV image.")));
        return;
    }

    appendLog("SSTV image saved: " + fileName);
}

void MainWindow::forceWeatherFaxManualRx()
{
    if (m_weatherFaxDecoder == nullptr || m_txRunning || m_offlineAnalysisActive) {
        return;
    }

    if (ui->cmbMode != nullptr && ui->cmbMode->currentText() != WeatherFaxDecoder::modeName()) {
        requestModeChange(WeatherFaxDecoder::modeName());
    }

    if (ui->chkFaxAutoStartPhasing != nullptr) {
        ui->chkFaxAutoStartPhasing->setChecked(false);
    }
    applyWeatherFaxSettings();
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoStartEnabled, false);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::reset);
    if (m_faxImageWidget != nullptr) {
        m_faxImageWidget->clear();
    }

    appendLog(uiText("log.forceWefaxRx", "Forced WEFAX manual RX: APT start wait bypassed."));
    if (ui->lblAppStatus != nullptr) {
        ui->lblAppStatus->setText(uiText("status.forceWefaxRx", "WEFAX manual RX forced"));
    }

    if (!m_rxRunning && m_audioEngine != nullptr && !m_audioEngine->isRunning()) {
        startRx();
    }
}

void MainWindow::resetWeatherFaxImage()
{
    if (m_weatherFaxDecoder == nullptr) {
        return;
    }

    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::reset);

    if (m_faxImageWidget != nullptr) {
        m_faxImageWidget->setImage(m_rxDecoderWorker->image(m_weatherFaxDecoder));
    }

    appendLog("MeteoFax image reset.");
}

void MainWindow::saveWeatherFaxImage()
{
    if (m_weatherFaxDecoder == nullptr) {
        return;
    }

    const QImage image = FaxImageWidget::rotateLines(m_rxDecoderWorker->image(m_weatherFaxDecoder),
                                                     m_spinFaxLineStart != nullptr ? m_spinFaxLineStart->value() : 0);

    if (image.isNull()) {
        appendLog("Save PNG failed: no MeteoFax image available.");
        return;
    }

    const QString defaultName = makeWeatherFaxAutoSaveFileName();

    QString fileName = QFileDialog::getSaveFileName(
        this,
        M3I18n::text(QStringLiteral("Save MeteoFax image")),
        defaultName,
        M3I18n::text(QStringLiteral("PNG image (*.png)"))
        );

    if (fileName.isEmpty()) {
        return;
    }

    if (!fileName.endsWith(".png", Qt::CaseInsensitive)) {
        fileName += ".png";
    }

    if (!saveWeatherFaxImageToFile(image, fileName)) {
        QMessageBox::warning(this,
                             M3I18n::text(QStringLiteral("Save PNG failed")),
                             M3I18n::text(QStringLiteral("Unable to save the MeteoFax image.")));
    }
}

void MainWindow::openSstvImageEditor()
{
    if (m_txRunning) {
        QMessageBox::information(this,
                                 uiTextFromSource("text", "SSTV editor"),
                                 uiTextFromSource("text", "Stop TX before opening the SSTV editor."));
        return;
    }

    SstvImageEditorDialog dialog(this);
    dialog.setTxMode(ui->cmbSstvMode->currentText());
    applyUiLanguageToObjectTree(&dialog);
    const bool sstvMode = (ui->cmbMode != nullptr && ui->cmbMode->currentText() == SstvDecoder::modeName());
    if (!m_sstvTxBaseImage.isNull()) {
        dialog.setBackgroundImage(m_sstvTxBaseImage, m_txImageFileName);
    } else if (sstvMode && !m_txSourceImage.isNull()) {
        dialog.setBackgroundImage(m_txSourceImage, m_txImageFileName);
    }

    if (!m_sstvEditorProject.isEmpty()) dialog.restoreProject(m_sstvEditorProject);
    else dialog.setQsoFields(stationCallsign(),
        m_editSstvTxCall->text(),m_editSstvTxName->text(),m_editSstvTxQth->text(),m_editSstvTxReport->text());
    connect(&dialog, &SstvImageEditorDialog::imageReadyForTx,
            this, [this, &dialog](const QImage &image, const QString &suggestedFileName) {
                if (image.isNull()) {
                    return;
                }
                const QStringList fields=dialog.qsoFields();
                const QSignalBlocker b1(m_editSstvTxCall),b2(m_editSstvTxName),b3(m_editSstvTxQth),b4(m_editSstvTxReport);
                m_editSstvTxCall->setText(fields.value(1));m_editSstvTxName->setText(fields.value(2));
                m_editSstvTxQth->setText(fields.value(3));m_editSstvTxReport->setText(fields.value(4));
                m_sstvEditorProject=dialog.projectData();
                m_sstvTxBaseImage = image.convertToFormat(QImage::Format_RGB32);
                m_txImageOwnerMode = SstvDecoder::modeName();
                m_txImageFileName = QFileInfo(suggestedFileName).fileName();
                if (m_txImageFileName.trimmed().isEmpty()) {
                    m_txImageFileName = QStringLiteral("SSTV_QSO_card.png");
                }
                if (ui->cmbMode != nullptr) {
                    const int idx = ui->cmbMode->findText(SstvDecoder::modeName());
                    if (idx >= 0) {
                        ui->cmbMode->setCurrentIndex(idx);
                    }
                }
                updateSstvTxPreparedImage();
                appendLog("SSTV QSO image updated from editor.");
            });
    dialog.exec();
}

void MainWindow::updateSstvTxPreparedImage()
{
    if (m_lblSstvTxPreview == nullptr) {
        return;
    }

    const bool sstvMode = (ui->cmbMode != nullptr && ui->cmbMode->currentText() == SstvDecoder::modeName());
    const QString call = m_editSstvTxCall != nullptr ? m_editSstvTxCall->text().trimmed() : QString();
    const QString name = m_editSstvTxName != nullptr ? m_editSstvTxName->text().trimmed() : QString();
    const QString qth = m_editSstvTxQth != nullptr ? m_editSstvTxQth->text().trimmed() : QString();
    const QString info = m_editSstvTxReport != nullptr ? m_editSstvTxReport->text().trimmed() : QString();
    const bool hasQsoText = !call.isEmpty() || !name.isEmpty() || !qth.isEmpty() || !info.isEmpty();

    if (!sstvMode) {
        return;
    }

    QImage base = m_sstvTxBaseImage;
    if (base.isNull() && !m_txSourceImage.isNull()) {
        base = m_txSourceImage;
    }

    if (base.isNull() && !hasQsoText) {
        m_lblSstvTxPreview->setPixmap(QPixmap());
        m_lblSstvTxPreview->setText(uiText("preview.noSstv", "No SSTV TX image"));
        m_txSourceImage = QImage();
        m_txPreparedImage = QImage();
        updateTxControlState();
        return;
    }

    if (base.isNull()) {
        base = QImage(960, 744, QImage::Format_RGB32);
        base.fill(Qt::white);
    }

    if (base.format() != QImage::Format_RGB32) {
        base = base.convertToFormat(QImage::Format_RGB32);
    }

    if(!m_sstvEditorProject.isEmpty()) {
        SstvImageEditorDialog document(this);
        if(document.restoreProject(m_sstvEditorProject)) {
            document.setQsoFields(document.qsoFields().value(0),call,name,qth,info);
            base=document.composedImage();
            m_sstvEditorProject=document.projectData();m_sstvTxBaseImage=base;
        }
    }
    QImage composed = base.copy();
    // The editor owns composition. Quick fields are used only for an image
    // that has not been handed off from an editable project.
    if (m_sstvEditorProject.isEmpty() && hasQsoText) {
    QPainter painter(&composed);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    painter.setPen(QPen(Qt::black, qMax(4, composed.width() / 120)));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(14, 14, composed.width() - 28, composed.height() - 28);

    painter.setPen(QPen(Qt::black, qMax(2, composed.width() / 360)));
    painter.drawRect(38, 38, composed.width() - 76, composed.height() - 170);
    painter.drawRect(38, composed.height() - 136, composed.width() - 76, 72);

    QFont titleFont = font();
    titleFont.setBold(true);
    titleFont.setPointSize(qMax(20, composed.height() / 28));
    QFont infoFont = font();
    infoFont.setPointSize(qMax(16, composed.height() / 42));

    painter.setPen(Qt::black);
    if (!call.isEmpty()) {
        painter.setFont(titleFont);
        painter.drawText(QPoint(55, composed.height() - 92), QString("Call: %1").arg(call));
    }
    painter.setFont(infoFont);
    if (!name.isEmpty()) {
        painter.drawText(QPoint(55, composed.height() - 52), QString("Name: %1").arg(name));
    }
    if (!qth.isEmpty()) {
        painter.drawText(QPoint(composed.width() / 2, composed.height() - 92), QString("QTH: %1").arg(qth));
    }
    if (!info.isEmpty()) {
        painter.drawText(QPoint(composed.width() / 2, composed.height() - 52), QString("Info: %1").arg(info));
    }

    painter.end();

    }
    m_txSourceImage = composed;
    m_txImageOwnerMode = SstvDecoder::modeName();
    m_txPreparedImage = SstvTransmitter::prepareImage(m_txSourceImage,
                                                      ui->cmbSstvMode != nullptr ? ui->cmbSstvMode->currentText() : QString());
    const QPixmap px = QPixmap::fromImage(m_txPreparedImage.isNull() ? composed : m_txPreparedImage)
                           .scaled(m_lblSstvTxPreview->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    m_lblSstvTxPreview->setPixmap(px);
    m_lblSstvTxPreview->setText(QString());

    updateTxControlState();
}

void MainWindow::handleWeatherFaxStatus(const QString &status)
{
    if (ui->lblDecoderState == nullptr) {
        return;
    }
    ui->lblDecoderState->setText(status);
    ui->lblDecoderState->setToolTip(status);
}

void MainWindow::handleWeatherFaxToneRangeUpdated(double blackHz, double whiteHz)
{
    const int blackValue = qBound(
        ui->spinFaxBlackHz->minimum(),
        static_cast<int>(qRound(blackHz)),
        ui->spinFaxBlackHz->maximum()
        );
    const int whiteValue = qBound(
        ui->spinFaxWhiteHz->minimum(),
        static_cast<int>(qRound(whiteHz)),
        ui->spinFaxWhiteHz->maximum()
        );

    const QSignalBlocker blockBlack(ui->spinFaxBlackHz);
    const QSignalBlocker blockWhite(ui->spinFaxWhiteHz);

    ui->spinFaxBlackHz->setValue(blackValue);
    ui->spinFaxWhiteHz->setValue(whiteValue);

    m_settings.weatherFaxBlackHz = blackValue;
    m_settings.weatherFaxWhiteHz = whiteValue;

    updateWaterfallMarkers();
}

void MainWindow::handleWeatherFaxImageCompleted(const QImage &image, const QString &reason)
{
    SessionDiagnostics::instance().record("rx.image.completed",{{"mode","WEFAX"},{"width",image.width()},{"height",image.height()},{"reason",reason}});
    appendLog("MeteoFax image complete: " + reason);

    if (!ui->chkFaxAutoSave->isChecked()) {
        appendLog("Auto-save disabled; completed image kept on screen.");
        return;
    }

    applyWeatherFaxSettings();

    const QString fileName = makeWeatherFaxAutoSaveFileName();

    if (!saveWeatherFaxImageToFile(FaxImageWidget::rotateLines(image, m_spinFaxLineStart != nullptr ? m_spinFaxLineStart->value() : 0), fileName)) {
        QMessageBox::warning(this,
                             M3I18n::text(QStringLiteral("Auto-save PNG failed")),
                             M3I18n::text(QStringLiteral("Unable to auto-save the completed MeteoFax image.")));
        return;
    }

    appendLog("MeteoFax auto-save complete; decoder is waiting for the next start tone.");
}

void MainWindow::handleSstvImageCompleted(const QImage &image, const QString &reason)
{
    SessionDiagnostics::instance().record("rx.image.completed",{{"mode","SSTV"},{"width",image.width()},{"height",image.height()},{"reason",reason}});
    if(m_shutdownInProgress || m_runtimeShutdownComplete)return;
    Q_UNUSED(image)

    appendLog("SSTV image complete: " + reason);
}

void MainWindow::handleWeatherFaxLinePresetChanged(int index)
{
    if (index < 0) {
        return;
    }

    const QString key = ui->cmbFaxLinePreset->itemData(index).toString();
    const FaxLinePreset preset = presetByKey(key);

    if (preset.key == "CUSTOM") {
        applyWeatherFaxSettings();
        return;
    }

    const QSignalBlocker blockLpm(ui->cmbFaxLpm);
    const QSignalBlocker blockBlack(ui->spinFaxBlackHz);
    const QSignalBlocker blockWhite(ui->spinFaxWhiteHz);
    const QSignalBlocker blockLines(ui->spinFaxImageLines);

    const int lpmIndex = ui->cmbFaxLpm->findText(QString::number(preset.lpm));

    if (lpmIndex >= 0) {
        ui->cmbFaxLpm->setCurrentIndex(lpmIndex);
    }

    ui->spinFaxBlackHz->setValue(preset.blackHz);
    ui->spinFaxWhiteHz->setValue(preset.whiteHz);
    m_settings.weatherFaxImageLines = preset.lines;
    ui->spinFaxImageLines->setValue(preset.lines);
    ui->cmbFaxLinePreset->setToolTip(preset.details);
    ui->cmbFaxLinePreset->setStatusTip(preset.details);

    appendLog("MeteoFax station preset: " + preset.label + " - " + preset.details);

    applyWeatherFaxSettings();
}

void MainWindow::browseWeatherFaxOutputFolder()
{
    const QString currentFolder = ui->editFaxOutputFolder->text().trimmed().isEmpty()
                                      ? defaultWeatherFaxOutputFolder()
                                      : ui->editFaxOutputFolder->text().trimmed();

    const QString folder = QFileDialog::getExistingDirectory(
        this,
        M3I18n::text(QStringLiteral("Select MeteoFax output folder")),
        currentFolder
        );

    if (folder.isEmpty()) {
        return;
    }

    ui->editFaxOutputFolder->setText(folder);
    applyWeatherFaxSettings();
}

void MainWindow::handleFaxImageZoomChanged(int percent, bool fitMode)
{
    if (fitMode) {
        ui->lblFaxZoomStatus->setText(
            uiText("fax_zoom_fit_hint_v2", "Zoom: fit. Mouse wheel over the image zooms in; then drag to pan."));
        return;
    }

    ui->lblFaxZoomStatus->setText(
        uiText("fax_zoom_percent_hint_v2", "Zoom: %1%. Mouse wheel zooms; drag pans when the image is larger than the view (hand cursor).").arg(percent));
}

void MainWindow::browseSstvOutputFolder()
{
    const QString folder=QFileDialog::getExistingDirectory(this,
        uiText("sstv_choose_folder", "Choose received-image folder"),m_settings.sstvOutputFolder);
    if(folder.isEmpty())return;
    m_settings.sstvOutputFolder=QDir::cleanPath(folder);
    m_editSstvOutputFolder->setText(m_settings.sstvOutputFolder);
    m_editSstvOutputFolder->setToolTip(m_settings.sstvOutputFolder);
    m_sstvImageArchive->configure(m_settings.sstvAutoSave,m_settings.sstvOutputFolder);
    m_sstvArchiveStatus=0;m_sstvArchiveDetail.clear();refreshSstvArchiveStatus();
    savePersistentSettings();
}

void MainWindow::openSstvOutputFolder()
{
    const QString folder=m_settings.sstvOutputFolder;
    if(!QDir(folder).exists()) {
        m_sstvArchiveStatus=4;refreshSstvArchiveStatus();return;
    }
    if(!QDesktopServices::openUrl(QUrl::fromLocalFile(folder))) {
        m_sstvArchiveStatus=5;refreshSstvArchiveStatus();
    }
}

void MainWindow::refreshSstvArchiveStatus()
{
    if(!m_lblSstvArchiveStatus)return;
    QString text;
    switch(m_sstvArchiveStatus) {
    case 1:text=uiText("sstv_save_pending", "Saving received image...");break;
    case 2:text=uiText("sstv_saved", "Saved: %1").arg(QFileInfo(m_sstvArchiveDetail).fileName());break;
    case 3:text=uiText("sstv_save_failed", "Image not saved: %1").arg(m_sstvArchiveDetail);break;
    case 4:text=uiText("sstv_folder_pending", "The folder is created when the first image is saved.");break;
    case 5:text=uiText("sstv_folder_open_failed", "Unable to open the received-image folder.");break;
    default:text=m_settings.sstvAutoSave?uiText("sstv_save_ready", "Ready to save completed images."):uiText("sstv_save_off", "Automatic saving is off.");break;
    }
    m_lblSstvArchiveStatus->setText(text);
    m_lblSstvArchiveStatus->setToolTip(m_sstvArchiveDetail);
}
