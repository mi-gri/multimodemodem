// Settings of MainWindow applied to the running program and saved: persistent settings, appearance, decode table look.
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

#include "MainWindowDetail.h"   // after all includes: its helpers use them
using namespace m3mw;

void MainWindow::applyPersistentSettingsToRuntime(const AppSettings *previousSettings)
{
    const bool fullApply = (previousSettings == nullptr);
    if (fullApply || previousSettings->ctyWeeklyUpdate != m_settings.ctyWeeklyUpdate)
        QTimer::singleShot(0, this, [this]() { scheduleWeeklyCtyCheck(); });
    const bool appearanceChanged = fullApply || uiAppearanceSettingsChanged(*previousSettings, m_settings);
    const bool decodeVisualChanged = fullApply || decodeTableSettingsChanged(*previousSettings, m_settings);
    const bool catChanged = fullApply || catSettingsKey(*previousSettings) != catSettingsKey(m_settings);
    const bool rotatorChanged = fullApply || rotatorSettingsKey(*previousSettings) != rotatorSettingsKey(m_settings);

    // Auto mode switched off in Settings: stop a running Auto QSO the normal
    // way (the toggle handler ends the automation), then hide the control.
    if (m_ft8AutoModeEnabled != m_settings.ftAutoModeEnabled) {
        m_ft8AutoModeEnabled = m_settings.ftAutoModeEnabled;
        if (m_ft8AutoModeEnabled) { m_autoStagePaused = false; m_ft8OperatorStopLatched = false; }
        restartAutoIdle();
        configureAutoPlanner();
        applyAutoPhase();
        updateFt8AutoModeVisibility();
        syncAutoModeUi();
        appendLog(m_ft8AutoModeEnabled ? QStringLiteral("Auto mode enabled in Settings (notice confirmed).")
                                       : QStringLiteral("Auto mode disabled in Settings; Auto QSO is off."));
        if (!m_ft8AutoModeEnabled) endAutomaticFtActivity();
    }

    if (fullApply || previousSettings->frequencyListJson != m_settings.frequencyListJson ||
        previousSettings->frequencyListModes != m_settings.frequencyListModes ||
        previousSettings->frequencyRegion != m_settings.frequencyRegion) {
        bool listOk = true;
        const QVector<M3StandardFrequencies::Entry> frequencies =
            M3StandardFrequencies::fromSettings(m_settings.frequencyListJson, m_settings.frequencyListModes, &listOk);
        if (!listOk) appendLog(QStringLiteral("Frequency list in the settings is unreadable; the default list is used."));
        M3StandardFrequencies::setCurrent(frequencies, m_settings.frequencyRegion);
        js8RefreshBandList();
        refreshModeBandLists();
        updateFtBandFrequencyUi();
    }
    if (appearanceChanged) {
        applyUiAppearanceSettings();
    }
    if (decodeVisualChanged || appearanceChanged) {
        applyDecodeTableVisualSettings();
    }

    if (m_audioEngine != nullptr) {
        m_audioEngine->setClockCorrectionPpm(m_settings.audioRxClockPpm);
    }

    if (m_ntpClient != nullptr) {
        m_ntpClient->setEnabled(false);
    }

    if (catChanged) {
        invokeRigConfigureFromSettings();
    }
    updateRigControlStatusUi();
    if (rotatorChanged) {
        applyCatRotatorSettings();
    } else {
        updateCatRotatorQsoTarget(QStringLiteral("settings unchanged"));
    }

    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setLpm, m_settings.weatherFaxLpm);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setToneRange, 
        static_cast<double>(m_settings.weatherFaxBlackHz),
        static_cast<double>(m_settings.weatherFaxWhiteHz)
        );
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoStartEnabled, m_settings.weatherFaxAutoStartPhasing);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoToneTrackingEnabled, m_settings.weatherFaxAutoToneTracking);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setInputBandpassEnabled, m_settings.weatherFaxInputBandpass);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setAutoSlantCorrectionEnabled, false);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setManualSlantPpm, 0.0);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setTargetImageLines, m_settings.weatherFaxImageLines);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setEndOfSignalCompletionEnabled, m_settings.weatherFaxEndOfSignal);
    invokeRxDecoder(m_weatherFaxDecoder, &WeatherFaxDecoder::setEndOfSignalTimeoutSec, m_settings.weatherFaxEndOfSignalTimeoutSec);

    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::setModeName, m_settings.sstvMode);
    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::setAutoSyncEnabled, m_settings.sstvAutoSync);
    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::setHorizontalShiftPixels, m_settings.sstvHorizontalShiftPixels);
    invokeRxDecoder(m_sstvDecoder, &SstvDecoder::setColorShiftPixels, m_settings.sstvRedShiftPixels,
                                       m_settings.sstvBlueShiftPixels);

    invokeRxDecoder(m_rttyDecoder, &RttyDecoder::setBaudRate, m_settings.rttyBaudRate);
    invokeRxDecoder(m_rttyDecoder, &RttyDecoder::setTones, static_cast<double>(m_settings.rttyMarkHz),
                            static_cast<double>(m_settings.rttyMarkHz + m_settings.rttyShiftHz));
    invokeRxDecoder(m_rttyDecoder, &RttyDecoder::setReverse, m_settings.rttyReverse);
    invokeRxDecoder(m_rttyDecoder, &RttyDecoder::setNarrowFilterEnabled, m_settings.rttyNarrowFilterEnabled);

    invokeRxDecoder(m_bpsk31Decoder, &Bpsk31Decoder::setSymbolRate, bpskSymbolRateForVariant(m_settings.bpsk31Variant));
    invokeRxDecoder(m_bpsk31Decoder, &Bpsk31Decoder::setQpskMode, pskVariantIsQpsk(m_settings.bpsk31Variant));
    invokeRxDecoder(m_bpsk31Decoder, &Bpsk31Decoder::setToneHz, static_cast<double>(m_settings.bpsk31ToneHz));
    invokeRxDecoder(m_bpsk31Decoder, &Bpsk31Decoder::setAfcEnabled, m_settings.bpsk31AfcEnabled);
    invokeRxDecoder(m_bpsk31Decoder, &Bpsk31Decoder::setAfcRangeHz, static_cast<double>(m_settings.bpsk31AfcRangeHz));
    invokeRxDecoder(m_bpsk31Decoder, &Bpsk31Decoder::setInvertBits, m_settings.bpsk31InvertBits);

    if (m_mfskDecoder != nullptr) {
        invokeRxDecoder(m_mfskDecoder, &MfskDecoder::setVariant, MfskDecoder::variantFromKey(m_settings.mfskVariant));
        invokeRxDecoder(m_mfskDecoder, &MfskDecoder::setCenterHz, static_cast<double>(m_settings.mfskCenterHz));
        invokeRxDecoder(m_mfskDecoder, &MfskDecoder::setAfcEnabled, m_settings.mfskAfcEnabled);
        invokeRxDecoder(m_mfskDecoder, &MfskDecoder::setAfcRangeHz, static_cast<double>(m_settings.mfskAfcRangeHz));
    }

    m_cwSecondaryEnabled = m_settings.cwSecondaryEnabled;
    m_cwSecondaryToneHz = qBound(250, m_settings.cwSecondaryToneHz, 4900);
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setDecodeEngine, m_settings.cwDecodeEngine);
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setBandSkimmerEnabled, m_settings.cwSkimmerEnabled);
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setToneHz, static_cast<double>(m_settings.cwToneHz));
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setSecondaryToneHz, static_cast<double>(m_cwSecondaryToneHz));
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setSecondaryEnabled, m_cwSecondaryEnabled);
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setReceiverAutoWpm, 0, m_settings.cwAutoWpmA);
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setReceiverWpm, 0, static_cast<double>(m_settings.cwWpmA));
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setReceiverAutoWpm, 1, m_settings.cwAutoWpmB);
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setReceiverWpm, 1, static_cast<double>(m_settings.cwWpmB));
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setBandwidthHz, static_cast<double>(m_settings.cwBandwidthHz));
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setAutoBandwidth, m_settings.cwAutoBandwidth);
    invokeRxDecoder(m_hellDecoder, &HellschreiberDecoder::setVariant, HellschreiberDecoder::variantFromKey(m_settings.hellVariant));
    invokeRxDecoder(m_hellDecoder, &HellschreiberDecoder::setToneHz, static_cast<double>(m_settings.hellToneHz));
    invokeRxDecoder(m_hellDecoder, &HellschreiberDecoder::setColumnRate, m_settings.hellColumnRate);
    invokeRxDecoder(m_hellDecoder, &HellschreiberDecoder::setBandwidthHz, static_cast<double>(m_settings.hellBandwidthHz));
    invokeRxDecoder(m_hellDecoder, &HellschreiberDecoder::setVerticalScale, m_settings.hellPaperScale);
    applyHellPaperWidth();
    invokeRxDecoder(m_hellDecoder, &HellschreiberDecoder::setFskShiftHz, HellschreiberDecoder::fsk105ShiftHz());

    if (m_ft8RxDecoder != nullptr) {
        const QString activeModeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setModeName", Qt::QueuedConnection, Q_ARG(QString, activeModeName));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setDecodeEngine", Qt::QueuedConnection, Q_ARG(QString, QStringLiteral("mshv")));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setDeepDecodeEnabled", Qt::QueuedConnection, Q_ARG(bool, m_settings.ft8DeepDecode));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setDspPlusDecodeEnabled", Qt::QueuedConnection, Q_ARG(bool, m_settings.ft8DspPlusDecode));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setGpuSyncEnabled", Qt::QueuedConnection, Q_ARG(bool, m_settings.ftGpuSyncEnabled));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setGpuDecodeEnabled", Qt::QueuedConnection, Q_ARG(bool, m_settings.ftGpuDecodeEnabled));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setDriftRxOptions", Qt::QueuedConnection, Q_ARG(bool, m_settings.ftDriftRxEnabled), Q_ARG(double, m_settings.ftDriftMaxHzPerSec));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setLateDecodeEnabled", Qt::QueuedConnection, Q_ARG(bool, m_settings.ftLateDecodeEnabled));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setRxMarkerHz", Qt::QueuedConnection, Q_ARG(int, m_settings.ft8RxFrequencyHz));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setMyCall", Qt::QueuedConnection, Q_ARG(QString, stationCallsign()));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setDxCall", Qt::QueuedConnection, Q_ARG(QString, m_settings.ft8DxCallsign));
    }

    if (m_waterfallWidget != nullptr) {
        m_waterfallWidget->setColorScalePercent(m_settings.waterfallColorScalePercent);
        m_waterfallWidget->setPaletteName(m_settings.waterfallPalette);
    }
    if (ui != nullptr && ui->cmbMode != nullptr) applyWaterfallRangeForMode(ui->cmbMode->currentText());
    updateWsprTxAvailability();   // callsign, locator or Auto mode may have changed
    if (m_rigCatConnected && previousSettings != nullptr &&
        previousSettings->waterfallMaxHz != m_settings.waterfallMaxHz)
        applyRigPassbandForWaterfall();   // on connect it is applied by the CAT status handler
    if (m_cmbWaterfallPalette != nullptr) {
        const int paletteIndex = m_cmbWaterfallPalette->findData(m_settings.waterfallPalette);
        m_cmbWaterfallPalette->setCurrentIndex(paletteIndex >= 0 ? paletteIndex : 0);
    }

    const bool deviceSelectionChanged = fullApply ||
        previousSettings->audioInputName != m_settings.audioInputName ||
        previousSettings->audioOutputName != m_settings.audioOutputName ||
        previousSettings->pttPortName != m_settings.pttPortName;
    if (deviceSelectionChanged) {
        selectComboByBackendName(ui->cmbAudioInput, m_settings.audioInputName);
        selectComboByBackendName(ui->cmbAudioOutput, m_settings.audioOutputName);
        selectComboByBackendName(ui->cmbPttPort, m_settings.pttPortName);
    }
}

void MainWindow::savePersistentSettings()
{
    if (!m_settings.save()) {
        appendLog("Settings save failed: " + AppSettings::settingsFilePath());
    }
    SessionDiagnostics::instance().settings(m_settings);
}

void MainWindow::applyUiAppearanceSettings()
{
    QApplication *app = qobject_cast<QApplication *>(QCoreApplication::instance());
    if (app == nullptr) {
        return;
    }

    const QString theme = M3Ui::normalizedThemeKey(m_settings.uiTheme);
    const bool m3ColorTheme = M3Ui::isM3ColorTheme(theme);

    auto recommendedFont = [&]() -> QFont {
        if (theme == QStringLiteral("hacker_green")) {
            QFont f = QFontDatabase::systemFont(QFontDatabase::FixedFont);
            if (f.pointSize() <= 0) f.setPointSize(10);
            return f;
        }
        QFont f = QFontDatabase::systemFont(QFontDatabase::GeneralFont);
        if (theme == QStringLiteral("avionica")) {
            f.setPointSize(9);
        } else if (m3ColorTheme) {
            f.setPixelSize(12);
        } else if (f.pointSize() <= 0) {
            f.setPointSize(theme == QStringLiteral("high_contrast") ? 12 : 10);
        }
        if (theme == QStringLiteral("high_contrast") && f.pointSize() < 12) f.setPointSize(12);
        return f;
    };

    QFont font = recommendedFont();
    if (!m_settings.uiUseThemeFont) {
        const QString family = m_settings.uiFontFamily.trimmed();
        if (!family.isEmpty()) {
            font.setFamily(family);
        }
        font.setPointSize(qBound(8, m_settings.uiFontPointSize, 24));
    }
    // Applying the theme or the font re-polishes every widget (about a second
    // with the full window); do it only when it changes.  Widgets created
    // since then still get the cockpit roles from polishCockpitWidgetTree().
    const bool fontChanged = app->font() != font;
    if (fontChanged) app->setFont(font);
    if (!M3Ui::isUiThemeApplied(theme) ||
        (fontChanged && m3ColorTheme)) {
        M3Ui::applyUiTheme(*app, theme);
    }
    M3Ui::polishCockpitWidgetTree(this);
    for (QPlainTextEdit *terminal : {m_txtRttyRx, m_txtBpsk31Rx, m_txtMfskRx,
                                     m_txtCwRx, m_txtCwRxB}) {
        if (terminal != nullptr && !terminal->toPlainText().isEmpty()) {
            highlightCallsignsInTerminal(terminal);
        }
    }
}

void MainWindow::applyDecodeTableVisualSettings(QTableWidget *table)
{
    if (table == nullptr) {
        return;
    }

    const int fontPt = qBound(8, m_settings.decodeTableFontPointSize, 18);
    const int rowPx = qBound(16, m_settings.decodeTableRowHeightPx, 48);

    QFont f = QApplication::font(table);
    const QString decodeFamily = m_settings.decodeTableFontFamily.trimmed();
    if (!decodeFamily.isEmpty()) {
        f.setFamily(decodeFamily);
    }
    f.setPointSize(fontPt);
    table->setFont(f);
    if (table->horizontalHeader() != nullptr) {
        QFont headerFont = f;
        if (table == m_tableFt8TxMessages) headerFont.setPointSize(qMax(7, fontPt - 2));
        table->horizontalHeader()->setFont(headerFont);
        if (table == m_tableFt8QsoHistory) {
            QFont txFont = f;
            txFont.setBold(true);
            const int tagWidth = QFontMetrics(txFont).horizontalAdvance(QStringLiteral("RETRY")) + 12;
            table->setColumnWidth(2, qMax(table->columnWidth(2),
                                         qMax(tagWidth, table->horizontalHeader()->sectionSizeHint(2))));
        }
    }
    if (table->verticalHeader() != nullptr) {
        table->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
        table->verticalHeader()->setDefaultSectionSize(rowPx);
        table->verticalHeader()->setMinimumSectionSize(qMin(rowPx, 16));
    }
    for (int r = 0; r < table->rowCount(); ++r) {
        table->setRowHeight(r, rowPx);
        if (table == m_tableFt8Rx || table == m_tableFt8QsoHistory) {
            const auto *message = table->item(r, table == m_tableFt8Rx ? 4 : 5);
            if (message != nullptr && message->data(kFtOtherBandRole).isValid())
                styleOldFtBandRow(table, r);
            if (auto *first = table->item(r, 0); first != nullptr && first->data(kFtSlotSeparatorRole).toBool())
                first->setForeground(QBrush(M3Ui::themeColor(M3Ui::ThemeColorRole::MutedText)));
        }
        for (int c = 0; c < table->columnCount(); ++c) {
            QTableWidgetItem *item = table->item(r, c);
            if (item == nullptr || !item->data(Qt::FontRole).isValid()) continue;
            QFont cellFont = item->font();
            cellFont.setFamily(f.family()); cellFont.setPointSize(fontPt);
            item->setFont(cellFont); // Preserve CQ bold / worked strikeout.
        }
    }
    if (table == m_tableFt8TxMessages) fitFt8TxTableHeight();
}

void MainWindow::applyDecodeTableVisualSettings()
{
    applyDecodeTableVisualSettings(m_tableFt8Rx);
    applyDecodeTableVisualSettings(m_tableFt8QsoHistory);
    applyDecodeTableVisualSettings(m_tableMsk144Rx);
    applyDecodeTableVisualSettings(m_tableQ65Rx);
    // Keep the standard-message tables readable but compact as well; they are
    // decode/QSO workflow tables, not free-form editors.
    applyDecodeTableVisualSettings(m_tableFt8TxMessages);
    applyDecodeTableVisualSettings(m_tableMsk144TxMessages);
    applyDecodeTableVisualSettings(m_tableQ65TxMessages);
}
