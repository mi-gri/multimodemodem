// Radio telescope of MainWindow: page, settings, heat map, rotator scan and band power measurement.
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

void MainWindow::setupRadioTelescopePage()
{
    if (ui == nullptr || ui->stkModeSettings == nullptr) {
        return;
    }

    m_pageRadioTelescopeSettings = new QWidget(ui->stkModeSettings);
    QVBoxLayout *outer = new QVBoxLayout(m_pageRadioTelescopeSettings);
    outer->setContentsMargins(6, 6, 6, 6);
    outer->setSpacing(6);
    installModeFrequencyGroup(QString());

    QGroupBox *cfgGroup = new QGroupBox(uiText("radio_telescope_settings", "Radio telescope scan settings"), m_pageRadioTelescopeSettings);
    cfgGroup->setProperty("modeSetup", true);   // -> Parameters tab (organizeSidePanel)
    QGridLayout *grid = new QGridLayout(cfgGroup);
    grid->setContentsMargins(8, 8, 8, 8);
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(7);
    grid->setColumnStretch(0, 1);

    auto prepareSpinBoxForTyping = [](QAbstractSpinBox *spin) {
        if (spin == nullptr) {
            return;
        }
        spin->setKeyboardTracking(true);
        spin->setAccelerated(true);
        spin->setCorrectionMode(QAbstractSpinBox::CorrectToNearestValue);
        spin->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        spin->setReadOnly(false);
        spin->setAlignment(Qt::AlignRight);
        spin->setFocusPolicy(Qt::StrongFocus);
        spin->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        spin->setMinimumWidth(138);
    };

    m_cmbRadioTelescopeRotatorMode = new QComboBox(cfgGroup);
    m_cmbRadioTelescopeRotatorMode->addItem(uiText("radio_telescope_rotator_altaz", "Alt-Az sky disk"), QStringLiteral("altaz"));
    m_cmbRadioTelescopeRotatorMode->addItem(uiText("radio_telescope_rotator_az_only", "Azimuth ring"), QStringLiteral("az"));
    m_cmbRadioTelescopeRotatorMode->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_cmbRadioTelescopeRotatorMode->setMinimumWidth(168);

    m_spinRadioTelescopeBeamWidthDeg = new QDoubleSpinBox(cfgGroup);
    m_spinRadioTelescopeBeamWidthDeg->setRange(2.0, 120.0);
    m_spinRadioTelescopeBeamWidthDeg->setDecimals(1);
    m_spinRadioTelescopeBeamWidthDeg->setSuffix(QStringLiteral(" °"));
    prepareSpinBoxForTyping(m_spinRadioTelescopeBeamWidthDeg);

    m_spinRadioTelescopeLowHz = new QSpinBox(cfgGroup);
    m_spinRadioTelescopeLowHz->setRange(0, 3500);
    m_spinRadioTelescopeLowHz->setSingleStep(50);
    m_spinRadioTelescopeLowHz->setSuffix(QStringLiteral(" Hz"));
    prepareSpinBoxForTyping(m_spinRadioTelescopeLowHz);
    m_spinRadioTelescopeHighHz = new QSpinBox(cfgGroup);
    m_spinRadioTelescopeHighHz->setRange(0, 3500);
    m_spinRadioTelescopeHighHz->setSingleStep(50);
    m_spinRadioTelescopeHighHz->setSuffix(QStringLiteral(" Hz"));
    prepareSpinBoxForTyping(m_spinRadioTelescopeHighHz);

    m_spinRadioTelescopeDwellMs = new QSpinBox(cfgGroup);
    m_spinRadioTelescopeDwellMs->setRange(500, 120000);
    m_spinRadioTelescopeDwellMs->setSingleStep(500);
    m_spinRadioTelescopeDwellMs->setSuffix(QStringLiteral(" ms"));
    prepareSpinBoxForTyping(m_spinRadioTelescopeDwellMs);

    m_spinRadioTelescopeSettleMs = new QSpinBox(cfgGroup);
    m_spinRadioTelescopeSettleMs->setRange(0, 30000);
    m_spinRadioTelescopeSettleMs->setSingleStep(250);
    m_spinRadioTelescopeSettleMs->setSuffix(QStringLiteral(" ms"));
    prepareSpinBoxForTyping(m_spinRadioTelescopeSettleMs);

    m_chkRadioTelescopeInterpolate = new QCheckBox(uiText("radio_telescope_interpolate", "Interpolate adjacent tiles"), cfgGroup);
    m_chkRadioTelescopeAutoPointPeak = new QCheckBox(uiText("radio_telescope_auto_point_peak", "Run rotator auto-peak after scan"), cfgGroup);
    m_chkRadioTelescopeAllowNoRotator = new QCheckBox(uiText("radio_telescope_allow_no_rotator", "Bench test without rotator (no real sky map)"), cfgGroup);
    m_chkRadioTelescopeAllowNoRotator->setToolTip(uiText("radio_telescope_allow_no_rotator_tip", "Disabled by default. Use only for audio/heatmap bench tests: the antenna will not move, so the map is not a real sky survey."));
    m_lblRadioTelescopeSummary = new QLabel(cfgGroup);
    m_lblRadioTelescopeSummary->setWordWrap(true);
    m_lblRadioTelescopeStatus = new QLabel(uiText("radio_telescope_status_idle", "Heatmap idle"), cfgGroup);
    m_lblRadioTelescopeStatus->setWordWrap(true);
    m_lblRadioTelescopeProgress = new QLabel(uiText("radio_telescope_progress_idle", "Scan stopped"), cfgGroup);
    m_lblRadioTelescopeProgress->setWordWrap(true);

    int cfgRow = 0;
    auto addWideControl = [&](const QString &labelText, QWidget *widget) {
        QLabel *label = new QLabel(labelText, cfgGroup);
        label->setWordWrap(true);
        grid->addWidget(label, cfgRow++, 0);
        grid->addWidget(widget, cfgRow++, 0);
    };
    addWideControl(uiText("radio_telescope_scan_geometry", "Scan geometry"), m_cmbRadioTelescopeRotatorMode);
    addWideControl(uiText("radio_telescope_beamwidth", "Antenna beam width"), m_spinRadioTelescopeBeamWidthDeg);
    addWideControl(uiText("radio_telescope_dwell", "Dwell / tile"), m_spinRadioTelescopeDwellMs);
    addWideControl(uiText("radio_telescope_settle", "Settle after move"), m_spinRadioTelescopeSettleMs);
    addWideControl(uiText("radio_telescope_low_freq", "Audio lower bound"), m_spinRadioTelescopeLowHz);
    addWideControl(uiText("radio_telescope_high_freq", "Audio upper bound"), m_spinRadioTelescopeHighHz);
    grid->addWidget(m_chkRadioTelescopeInterpolate, cfgRow++, 0);
    grid->addWidget(m_chkRadioTelescopeAutoPointPeak, cfgRow++, 0);
    grid->addWidget(m_chkRadioTelescopeAllowNoRotator, cfgRow++, 0);
    grid->addWidget(m_lblRadioTelescopeSummary, cfgRow++, 0);
    grid->addWidget(m_lblRadioTelescopeStatus, cfgRow++, 0);
    grid->addWidget(m_lblRadioTelescopeProgress, cfgRow++, 0);

    QGridLayout *btns = new QGridLayout();
    btns->setContentsMargins(0, 0, 0, 0);
    btns->setHorizontalSpacing(6);
    btns->setVerticalSpacing(6);
    m_btnRadioTelescopeStartScan = new QPushButton(uiText("radio_telescope_start_scan", "Start scan"), cfgGroup);
    m_btnRadioTelescopeStopScan = new QPushButton(uiText("radio_telescope_stop_scan", "Stop scan"), cfgGroup);
    m_btnRadioTelescopeClearMap = new QPushButton(uiText("radio_telescope_reset_map", "Reset map"), cfgGroup);
    m_btnRadioTelescopeClearMap->setToolTip(uiText("radio_telescope_reset_map_tip", "Clear measured tiles and redraw the empty scan grid."));
    m_btnRadioTelescopeExportCsv = new QPushButton(uiText("radio_telescope_export_csv", "Export CSV"), cfgGroup);
    m_btnRadioTelescopePointMax = new QPushButton(uiText("radio_telescope_point_max", "Auto peak"), cfgGroup);
    m_btnRadioTelescopePointMax->setToolTip(uiText("radio_telescope_point_max_tip", "Use the selected rotator auto-peak algorithm and the measured heatmap to refine or point the strongest direction."));
    QList<QPushButton *> rtButtons { m_btnRadioTelescopeStartScan, m_btnRadioTelescopeStopScan, m_btnRadioTelescopeClearMap, m_btnRadioTelescopeExportCsv, m_btnRadioTelescopePointMax };
    for (QPushButton *button : rtButtons) {
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        button->setMinimumWidth(88);
    }
    btns->addWidget(m_btnRadioTelescopeStartScan, 0, 0, 1, 2);
    btns->addWidget(m_btnRadioTelescopeStopScan, 1, 0, 1, 2);
    btns->addWidget(m_btnRadioTelescopeClearMap, 2, 0);
    btns->addWidget(m_btnRadioTelescopeExportCsv, 2, 1);
    btns->addWidget(m_btnRadioTelescopePointMax, 3, 0, 1, 2);
    btns->setColumnStretch(0, 1);
    btns->setColumnStretch(1, 1);

    QGroupBox *dataGroup = new QGroupBox(uiText("radio_telescope_measurements", "Measured tiles"), m_pageRadioTelescopeSettings);
    QVBoxLayout *dataLayout = new QVBoxLayout(dataGroup);
    dataLayout->setContentsMargins(8, 8, 8, 8);
    dataLayout->setSpacing(4);
    m_tableRadioTelescopeSamples = new QTableWidget(0, 4, dataGroup);
    m_tableRadioTelescopeSamples->setHorizontalHeaderLabels(QStringList() << "Az" << "El" << "Noise" << "UTC");
    m_tableRadioTelescopeSamples->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableRadioTelescopeSamples->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableRadioTelescopeSamples->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableRadioTelescopeSamples->verticalHeader()->setVisible(false);
    m_tableRadioTelescopeSamples->horizontalHeader()->setStretchLastSection(true);
    m_tableRadioTelescopeSamples->setColumnWidth(0, 44);
    m_tableRadioTelescopeSamples->setColumnWidth(1, 44);
    m_tableRadioTelescopeSamples->setColumnWidth(2, 82);
    m_tableRadioTelescopeSamples->setMinimumHeight(180);
    applyDecodeTableVisualSettings(m_tableRadioTelescopeSamples);
    dataLayout->addWidget(m_tableRadioTelescopeSamples, 1);

    outer->addWidget(cfgGroup);
    outer->addLayout(btns);
    outer->addWidget(dataGroup, 1);

    ui->stkModeSettings->addWidget(m_pageRadioTelescopeSettings);

    loadRadioTelescopeSettings();

    {
        QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
        const QString savedGeometry = settings.value(QStringLiteral("RadioTelescope/geometry"), QStringLiteral("auto")).toString().trimmed().toLower();
        if (savedGeometry.isEmpty() || savedGeometry == QStringLiteral("auto")) {
            const int configuredProfile = qBound(0, m_settings.rotatorActiveProfile, 2);
            const bool useElevation = m_settings.rotatorProfiles[configuredProfile].useElevation;
            m_cmbRadioTelescopeRotatorMode->setCurrentIndex(useElevation ? 0 : 1);
        }
    }

    connect(&m_radioTelescopeScanTimer, &QTimer::timeout, this, &MainWindow::advanceRadioTelescopeScan, Qt::UniqueConnection);
    m_radioTelescopeScanTimer.setInterval(180);

    auto persistAndApply = [this]() {
        saveRadioTelescopeSettings();
        applyRadioTelescopeSettings();
    };

    connect(m_btnRadioTelescopeStartScan, &QPushButton::clicked, this, [this]() {
        QString reason;
        if (!radioTelescopeRotatorReadyForScan(&reason)) {
            appendLog(QStringLiteral("Radio Telescope scan blocked: ") + reason);
            if (m_lblRadioTelescopeStatus != nullptr) {
                m_lblRadioTelescopeStatus->setText(reason);
            }
            return;
        }
        if (!m_rxRunning && ui != nullptr && ui->cmbMode != nullptr && RadioTelescopeMode::isMode(ui->cmbMode->currentText())) {
            startRx();
            QTimer::singleShot(700, this, [this]() { startRadioTelescopeScan(); });
            return;
        }
        startRadioTelescopeScan();
    });
    connect(m_btnRadioTelescopeStopScan, &QPushButton::clicked, this, [this]() { stopRadioTelescopeScan(false); });
    connect(m_btnRadioTelescopeClearMap, &QPushButton::clicked, this, &MainWindow::clearRadioTelescopeHeatmap);
    connect(m_btnRadioTelescopeExportCsv, &QPushButton::clicked, this, &MainWindow::exportRadioTelescopeCsv);
    connect(m_btnRadioTelescopePointMax, &QPushButton::clicked, this, &MainWindow::pointRadioTelescopeMaxNoise);
    connect(m_cmbRadioTelescopeRotatorMode, qOverload<int>(&QComboBox::currentIndexChanged), this, [persistAndApply](int) { persistAndApply(); });
    connect(m_spinRadioTelescopeBeamWidthDeg, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [persistAndApply](double) { persistAndApply(); });
    connect(m_spinRadioTelescopeLowHz, qOverload<int>(&QSpinBox::valueChanged), this, [persistAndApply](int) { persistAndApply(); });
    connect(m_spinRadioTelescopeHighHz, qOverload<int>(&QSpinBox::valueChanged), this, [persistAndApply](int) { persistAndApply(); });
    connect(m_spinRadioTelescopeDwellMs, qOverload<int>(&QSpinBox::valueChanged), this, [persistAndApply](int) { persistAndApply(); });
    connect(m_spinRadioTelescopeSettleMs, qOverload<int>(&QSpinBox::valueChanged), this, [persistAndApply](int) { persistAndApply(); });
    connect(m_chkRadioTelescopeInterpolate, &QCheckBox::toggled, this, [persistAndApply](bool) { persistAndApply(); });
    connect(m_chkRadioTelescopeAutoPointPeak, &QCheckBox::toggled, this, [persistAndApply](bool) { persistAndApply(); });
    connect(m_chkRadioTelescopeAllowNoRotator, &QCheckBox::toggled, this, [persistAndApply](bool) { persistAndApply(); });

    applyRadioTelescopeSettings();
}

void MainWindow::loadRadioTelescopeSettings()
{
    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    const int activeProfile = qBound(0, m_settings.rotatorActiveProfile, 2);
    const double profileBeam = qBound(2.0, m_settings.rotatorProfiles[activeProfile].antennaBeamWidthDeg, 120.0);
    const double beam = qBound(2.0, settings.value(QStringLiteral("RadioTelescope/beamWidthDeg"), profileBeam).toDouble(), 120.0);
    const int low = qBound(0, settings.value(QStringLiteral("RadioTelescope/lowHz"), RadioTelescopeMode::defaultLowFrequencyHz()).toInt(), 3500);
    int high = qBound(0, settings.value(QStringLiteral("RadioTelescope/highHz"), RadioTelescopeMode::defaultHighFrequencyHz()).toInt(), 3500);
    if (low == 1000 && high == 1100) {
        high = RadioTelescopeMode::defaultHighFrequencyHz();
    }
    const int profileSettle = qBound(0, m_settings.rotatorProfiles[activeProfile].settleDelayMs, 30000);
    const int defaultSettle = qBound(0, qMax(1500, profileSettle), 30000);
    const bool timingDefaultsV2 = settings.value(QStringLiteral("RadioTelescope/timingDefaultsV2"), false).toBool();
    int dwell = qBound(500, settings.value(QStringLiteral("RadioTelescope/dwellMs"), RadioTelescopeMode::defaultDwellMs()).toInt(), 120000);
    int settle = qBound(0, settings.value(QStringLiteral("RadioTelescope/settleMs"), defaultSettle).toInt(), 30000);
    if (!timingDefaultsV2) {
        if (dwell < 3000) {
            dwell = RadioTelescopeMode::defaultDwellMs();
        }
        if (settle < 1200) {
            settle = defaultSettle;
        }
        settings.setValue(QStringLiteral("RadioTelescope/timingDefaultsV2"), true);
        settings.setValue(QStringLiteral("RadioTelescope/dwellMs"), dwell);
        settings.setValue(QStringLiteral("RadioTelescope/settleMs"), settle);
    }
    const bool interp = settings.value(QStringLiteral("RadioTelescope/interpolate"), true).toBool();
    const bool autoPoint = settings.value(QStringLiteral("RadioTelescope/autoPointPeak"), true).toBool();
    const bool allowNoRotator = settings.value(QStringLiteral("RadioTelescope/allowNoRotator"), false).toBool();
    const QString geometry = settings.value(QStringLiteral("RadioTelescope/geometry"), QStringLiteral("auto")).toString().trimmed().toLower();

    if (m_spinRadioTelescopeBeamWidthDeg != nullptr) m_spinRadioTelescopeBeamWidthDeg->setValue(beam);
    if (m_spinRadioTelescopeLowHz != nullptr) m_spinRadioTelescopeLowHz->setValue(low);
    if (m_spinRadioTelescopeHighHz != nullptr) m_spinRadioTelescopeHighHz->setValue(qMax(low + 1, high));
    if (m_spinRadioTelescopeDwellMs != nullptr) m_spinRadioTelescopeDwellMs->setValue(dwell);
    if (m_spinRadioTelescopeSettleMs != nullptr) m_spinRadioTelescopeSettleMs->setValue(settle);
    if (m_chkRadioTelescopeInterpolate != nullptr) m_chkRadioTelescopeInterpolate->setChecked(interp);
    if (m_chkRadioTelescopeAutoPointPeak != nullptr) m_chkRadioTelescopeAutoPointPeak->setChecked(autoPoint);
    if (m_chkRadioTelescopeAllowNoRotator != nullptr) m_chkRadioTelescopeAllowNoRotator->setChecked(allowNoRotator);
    if (m_cmbRadioTelescopeRotatorMode != nullptr && geometry != QStringLiteral("auto")) {
        const int idx = m_cmbRadioTelescopeRotatorMode->findData(geometry);
        if (idx >= 0) m_cmbRadioTelescopeRotatorMode->setCurrentIndex(idx);
    }
}

void MainWindow::saveRadioTelescopeSettings()
{
    if (m_spinRadioTelescopeBeamWidthDeg == nullptr || m_spinRadioTelescopeLowHz == nullptr || m_spinRadioTelescopeHighHz == nullptr ||
        m_spinRadioTelescopeDwellMs == nullptr || m_spinRadioTelescopeSettleMs == nullptr ||
        m_chkRadioTelescopeInterpolate == nullptr || m_chkRadioTelescopeAutoPointPeak == nullptr || m_chkRadioTelescopeAllowNoRotator == nullptr ||
        m_cmbRadioTelescopeRotatorMode == nullptr) {
        return;
    }

    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QStringLiteral("RadioTelescope/beamWidthDeg"), m_spinRadioTelescopeBeamWidthDeg->value());
    settings.setValue(QStringLiteral("RadioTelescope/lowHz"), m_spinRadioTelescopeLowHz->value());
    settings.setValue(QStringLiteral("RadioTelescope/highHz"), m_spinRadioTelescopeHighHz->value());
    settings.setValue(QStringLiteral("RadioTelescope/dwellMs"), m_spinRadioTelescopeDwellMs->value());
    settings.setValue(QStringLiteral("RadioTelescope/settleMs"), m_spinRadioTelescopeSettleMs->value());
    settings.setValue(QStringLiteral("RadioTelescope/timingDefaultsV2"), true);
    settings.setValue(QStringLiteral("RadioTelescope/interpolate"), m_chkRadioTelescopeInterpolate->isChecked());
    settings.setValue(QStringLiteral("RadioTelescope/autoPointPeak"), m_chkRadioTelescopeAutoPointPeak->isChecked());
    settings.setValue(QStringLiteral("RadioTelescope/allowNoRotator"), m_chkRadioTelescopeAllowNoRotator->isChecked());
    settings.setValue(QStringLiteral("RadioTelescope/geometry"), m_cmbRadioTelescopeRotatorMode->currentData().toString());

    const int activeProfile = qBound(0, m_settings.rotatorActiveProfile, 2);
    m_settings.rotatorProfiles[activeProfile].antennaBeamWidthDeg = m_spinRadioTelescopeBeamWidthDeg->value();
    QSettings profileSettings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    profileSettings.setValue(QStringLiteral("Rotator/Profile%1/antennaBeamWidthDeg").arg(activeProfile + 1), m_spinRadioTelescopeBeamWidthDeg->value());
}

void MainWindow::syncRadioTelescopeBeamFromActiveRotator()
{
    if (m_spinRadioTelescopeBeamWidthDeg == nullptr) {
        return;
    }
    const int activeProfile = qBound(0, m_settings.rotatorActiveProfile, 2);
    const double beam = qBound(2.0, m_settings.rotatorProfiles[activeProfile].antennaBeamWidthDeg, 120.0);
    if (qAbs(m_spinRadioTelescopeBeamWidthDeg->value() - beam) > 0.05) {
        const QSignalBlocker block(m_spinRadioTelescopeBeamWidthDeg);
        m_spinRadioTelescopeBeamWidthDeg->setValue(beam);
    }
    applyRadioTelescopeSettings();
}

void MainWindow::exportRadioTelescopeCsv()
{
    if (m_radioTelescopeTiles.isEmpty()) {
        appendLog(QStringLiteral("Radio Telescope CSV export skipped: no measured tiles."));
        return;
    }

    const QString defaultName = QStringLiteral("radio_telescope_%1.csv")
        .arg(QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd_HHmmss")));
    const QString filePath = QFileDialog::getSaveFileName(this,
                                                          uiText("radio_telescope_export_csv_title", "Export radio telescope CSV"),
                                                          QDir(QCoreApplication::applicationDirPath()).filePath(defaultName),
                                                          QStringLiteral("CSV files (*.csv);;All files (*)"));
    if (filePath.trimmed().isEmpty()) {
        return;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        appendLog(QStringLiteral("Radio Telescope CSV export failed: %1").arg(file.errorString()));
        return;
    }

    QTextStream out(&file);
    out << "azimuth_deg,elevation_deg,beam_width_deg,noise_dbfs,measured\n";
    for (const RadioTelescopeTileRecord &tile : std::as_const(m_radioTelescopeTiles)) {
        out << QString::number(tile.azimuthDeg, 'f', 3) << ','
            << QString::number(tile.elevationDeg, 'f', 3) << ','
            << QString::number(tile.beamWidthDeg, 'f', 3) << ','
            << (tile.measured ? QString::number(tile.noiseDb, 'f', 3) : QString()) << ','
            << (tile.measured ? QStringLiteral("1") : QStringLiteral("0")) << '\n';
    }

    appendLog(QStringLiteral("Radio Telescope CSV exported: %1").arg(filePath));
}

bool MainWindow::radioTelescopeTileMeasuredNear(double azimuthDeg, double elevationDeg, double toleranceDeg) const
{
    auto azError = [](double a, double b) {
        while (a < 0.0) a += 360.0;
        while (a >= 360.0) a -= 360.0;
        while (b < 0.0) b += 360.0;
        while (b >= 360.0) b -= 360.0;
        double d = qAbs(a - b);
        return d > 180.0 ? 360.0 - d : d;
    };

    for (const RadioTelescopeTileRecord &tile : m_radioTelescopeTiles) {
        if (!tile.measured) continue;
        if (azError(tile.azimuthDeg, azimuthDeg) <= toleranceDeg && qAbs(tile.elevationDeg - elevationDeg) <= toleranceDeg) {
            return true;
        }
    }
    return false;
}

bool MainWindow::continueRadioTelescopePeakRefinement()
{
    if (m_radioTelescopeTiles.isEmpty() || m_catRotatorController == nullptr ||
        !m_catRotatorController->config().enabled || !m_catRotatorController->isConnected()) {
        return false;
    }

    const int profileIndex = qBound(0, m_catRotatorController->config().profileIndex, 2);
    const AppSettings::RotatorProfileSettings &profile = m_settings.rotatorProfiles[profileIndex];
    const bool useElevation = (m_cmbRadioTelescopeRotatorMode == nullptr ||
                               m_cmbRadioTelescopeRotatorMode->currentData().toString() != QStringLiteral("az")) &&
                              profile.useElevation;
    const auto axisMode = useElevation ? mm::RotatorPeakSearch::AxisMode::AzimuthElevation
                                       : mm::RotatorPeakSearch::AxisMode::AzimuthOnly;
    const QString algorithm = mm::RotatorPeakSearch::normalizeAlgorithmId(profile.peakSearchAlgorithm, axisMode);

    auto normalizeBand = [](QString band) {
        return band.trimmed().toLower().remove(QChar(' '));
    };

    QString currentBand;
    if (m_lastRigFrequencyHz > 0.0) currentBand = bandFromFrequencyHz(m_lastRigFrequencyHz);
    if (currentBand.trimmed().isEmpty()) currentBand = m_settings.ft8Band;
    const QString wantedBand = normalizeBand(currentBand);

    AppSettings::RotatorBandSettings spanRow;
    bool foundRow = false;
    for (const AppSettings::RotatorBandSettings &row : profile.bandSettings) {
        if (!wantedBand.isEmpty() && normalizeBand(row.band) == wantedBand) {
            spanRow = row;
            foundRow = true;
            break;
        }
    }
    if (!foundRow) {
        for (const AppSettings::RotatorBandSettings &row : profile.bandSettings) {
            if (row.autoPeakEnabled) {
                spanRow = row;
                foundRow = true;
                break;
            }
        }
    }

    const double beam = m_spinRadioTelescopeBeamWidthDeg != nullptr
                            ? qBound(2.0, m_spinRadioTelescopeBeamWidthDeg->value(), 120.0)
                            : qBound(2.0, profile.antennaBeamWidthDeg, 120.0);
    const double spanAz = foundRow ? qBound(beam * 0.25, spanRow.azimuthSearchSpanDeg, 180.0)
                                   : qBound(beam, beam * 2.0, 180.0);
    const double spanEl = useElevation
                              ? (foundRow ? qBound(beam * 0.25, spanRow.elevationSearchSpanDeg, 180.0)
                                          : qBound(beam, beam * 1.5, 180.0))
                              : 0.0;

    int bestIndex = -1;
    double bestNoise = -1.0e9;
    for (int i = 0; i < m_radioTelescopeTiles.size(); ++i) {
        const RadioTelescopeTileRecord &tile = m_radioTelescopeTiles.at(i);
        if (!tile.measured) continue;
        if (bestIndex < 0 || tile.noiseDb > bestNoise) {
            bestIndex = i;
            bestNoise = tile.noiseDb;
        }
    }
    if (bestIndex < 0) return false;

    const RadioTelescopeTileRecord &bestTile = m_radioTelescopeTiles.at(bestIndex);
    if (!m_radioTelescopePeakSearchSession.initialized || !m_radioTelescopePeakRefineActive) {
        mm::RotatorPeakSearch::SearchLimits limits;
        limits.centerAzimuthDeg = bestTile.azimuthDeg;
        limits.centerElevationDeg = useElevation ? bestTile.elevationDeg : 0.0;
        limits.azimuthSpanDeg = spanAz;
        limits.elevationSpanDeg = spanEl;
        limits.axisMode = axisMode;
        // Telescope scans can usually resolve somewhat finer than a large
        // mechanical QSO antenna, but never chase sub-tenth-degree noise.
        limits.toleranceDeg = qBound(0.20, beam * 0.025, 1.0);
        mm::RotatorPeakSearch::reset(&m_radioTelescopePeakSearchSession, algorithm, limits);
    }

    mm::RotatorPeakSearch::Recommendation rec;
    // Existing heatmap tiles are legitimate measurements. Feed them straight
    // into the stateful optimiser when they coincide with a requested probe so
    // the refinement never moves the rotator to a point already measured.
    for (int guard = 0; guard < 32; ++guard) {
        rec = mm::RotatorPeakSearch::advance(&m_radioTelescopePeakSearchSession, nullptr);
        if (!rec.valid || rec.finished) break;

        const RadioTelescopeTileRecord *measured = nullptr;
        for (const RadioTelescopeTileRecord &tile : std::as_const(m_radioTelescopeTiles)) {
            if (!tile.measured) continue;
            double da = qAbs(tile.azimuthDeg - rec.nextAzimuthDeg);
            da = qMin(da, 360.0 - da);
            if (da <= 0.35 && qAbs(tile.elevationDeg - rec.nextElevationDeg) <= 0.35) {
                measured = &tile;
                break;
            }
        }
        if (measured == nullptr) break;

        mm::RotatorPeakSearch::Sample sample;
        sample.azimuthDeg = measured->azimuthDeg;
        sample.elevationDeg = measured->elevationDeg;
        sample.metricDb = measured->noiseDb;
        rec = mm::RotatorPeakSearch::advance(&m_radioTelescopePeakSearchSession, &sample);
        if (!rec.valid || rec.finished) break;
    }

    if (!rec.valid) {
        appendLog(QStringLiteral("Radio Telescope auto-peak: optimiser rejected a measurement for %1.").arg(algorithm));
        m_radioTelescopePeakSearchSession = mm::RotatorPeakSearch::Session();
        return false;
    }

    if (rec.finished || m_radioTelescopePeakRefineStepsRemaining <= 0) {
        m_radioTelescopeTargetAzimuthDeg = rec.bestAzimuthDeg;
        m_radioTelescopeTargetElevationDeg = useElevation ? rec.bestElevationDeg : 0.0;
        m_catRotatorController->setAzEl(m_radioTelescopeTargetAzimuthDeg,
                                        m_radioTelescopeTargetElevationDeg,
                                        QStringLiteral("radio telescope auto-peak best hold"));
        appendLog(QStringLiteral("Radio Telescope auto-peak complete (%1): best az %2°, el %3°, noise %4 dBFS after %5 evaluation(s). %6")
                      .arg(algorithm,
                           QString::number(rec.bestAzimuthDeg, 'f', 1),
                           QString::number(useElevation ? rec.bestElevationDeg : 0.0, 'f', 1),
                           QString::number(rec.bestMetricDb, 'f', 1),
                           QString::number(rec.evaluations),
                           rec.status));
        if (m_lblRadioTelescopeStatus != nullptr) {
            m_lblRadioTelescopeStatus->setText(M3I18n::text(QStringLiteral("Auto-peak complete: az %1° el %2° (%3 dBFS)"))
                                                   .arg(QString::number(rec.bestAzimuthDeg, 'f', 1),
                                                        QString::number(useElevation ? rec.bestElevationDeg : 0.0, 'f', 1),
                                                        QString::number(rec.bestMetricDb, 'f', 1)));
        }
        m_radioTelescopePeakRefineActive = false;
        m_radioTelescopePeakSearchSession = mm::RotatorPeakSearch::Session();
        // Auto-point means hold the measured peak; do not immediately undo it
        // with the normal post-scan return-to-start movement.
        m_radioTelescopeReturnPositionValid = false;
        updateRadioTelescopeHeatmapWidget();
        if (m_radioTelescopeHeatmapWidget != nullptr) {
            m_radioTelescopeHeatmapWidget->setCurrentTarget(m_radioTelescopeTargetAzimuthDeg,
                                                            m_radioTelescopeTargetElevationDeg,
                                                            true);
        }
        return false;
    }

    RadioTelescopeTileRecord refineTile;
    refineTile.azimuthDeg = rec.nextAzimuthDeg;
    refineTile.elevationDeg = useElevation ? rec.nextElevationDeg : 0.0;
    refineTile.beamWidthDeg = qMax(2.0, beam * 0.5);
    m_radioTelescopeTiles.append(refineTile);
    m_radioTelescopeCurrentTileIndex = m_radioTelescopeTiles.size() - 1;
    m_radioTelescopeScanPhase = RadioTelescopeScanPhase::Idle;
    m_radioTelescopeScanActive = true;
    m_radioTelescopePeakRefineActive = true;
    --m_radioTelescopePeakRefineStepsRemaining;
    m_radioTelescopeScanTimer.start();
    appendLog(QStringLiteral("Radio Telescope auto-peak %1: probing az %2°, el %3° (%4 step(s) left). %5")
                  .arg(algorithm,
                       QString::number(refineTile.azimuthDeg, 'f', 1),
                       QString::number(refineTile.elevationDeg, 'f', 1),
                       QString::number(m_radioTelescopePeakRefineStepsRemaining),
                       rec.status));
    if (m_lblRadioTelescopeStatus != nullptr) {
        m_lblRadioTelescopeStatus->setText(M3I18n::text(QStringLiteral("Auto-peak probe: az %1° el %2°"))
                                               .arg(QString::number(refineTile.azimuthDeg, 'f', 1),
                                                    QString::number(refineTile.elevationDeg, 'f', 1)));
    }
    updateRadioTelescopeHeatmapWidget();
    return true;
}

void MainWindow::pointRadioTelescopeMaxNoise()
{
    if (m_catRotatorController == nullptr || !m_catRotatorController->config().enabled || !m_catRotatorController->isConnected()) {
        appendLog(QStringLiteral("Radio Telescope auto-peak skipped: rotator is not connected."));
        return;
    }

    // Use the real rotator-profile algorithm from Settings -> Rotator -> Peak search algorithm.
    // If RX is already stopped, do not schedule extra probe samples: just point the best measured direction.
    const bool canSampleRefine = (m_audioEngine != nullptr && m_audioEngine->isRunning());
    m_radioTelescopePeakRefineStepsRemaining = canSampleRefine ? 8 : 0;
    if (continueRadioTelescopePeakRefinement()) {
        return;
    }

    int bestIndex = -1;
    double bestNoise = -1.0e9;
    for (int i = 0; i < m_radioTelescopeTiles.size(); ++i) {
        const RadioTelescopeTileRecord &tile = m_radioTelescopeTiles[i];
        if (!tile.measured) continue;
        if (bestIndex < 0 || tile.noiseDb > bestNoise) {
            bestIndex = i;
            bestNoise = tile.noiseDb;
        }
    }

    if (bestIndex < 0) {
        appendLog(QStringLiteral("Radio Telescope peak point skipped: no measured tile."));
        return;
    }

    const RadioTelescopeTileRecord &tile = m_radioTelescopeTiles[bestIndex];
    m_radioTelescopeTargetAzimuthDeg = tile.azimuthDeg;
    m_radioTelescopeTargetElevationDeg = tile.elevationDeg;
    m_catRotatorController->setAzEl(tile.azimuthDeg, tile.elevationDeg, QStringLiteral("radio telescope strongest tile fallback"));
    if (m_lblRadioTelescopeStatus != nullptr) {
        m_lblRadioTelescopeStatus->setText(M3I18n::text(QStringLiteral("Pointing strongest tile: az %1° el %2° (%3 dBFS)"))
                                               .arg(QString::number(tile.azimuthDeg, 'f', 1),
                                                    QString::number(tile.elevationDeg, 'f', 1),
                                                    QString::number(tile.noiseDb, 'f', 1)));
    }
    updateRadioTelescopeHeatmapWidget();
    if (m_radioTelescopeHeatmapWidget != nullptr) {
        m_radioTelescopeHeatmapWidget->setCurrentTarget(tile.azimuthDeg, tile.elevationDeg, true);
    }
    appendLog(QStringLiteral("Radio Telescope fallback point: strongest measured tile az %1°, el %2°, noise %3 dBFS.")
                  .arg(QString::number(tile.azimuthDeg, 'f', 1),
                       QString::number(tile.elevationDeg, 'f', 1),
                       QString::number(tile.noiseDb, 'f', 1)));
}

void MainWindow::applyRadioTelescopeSettings()
{
    if (m_spinRadioTelescopeLowHz == nullptr || m_spinRadioTelescopeHighHz == nullptr) {
        return;
    }

    if (m_spinRadioTelescopeLowHz->value() >= m_spinRadioTelescopeHighHz->value()) {
        const QSignalBlocker blockHigh(m_spinRadioTelescopeHighHz);
        m_spinRadioTelescopeHighHz->setValue(qMin(3500, m_spinRadioTelescopeLowHz->value() + 1));
    }

    QString reason;
    const bool ready = radioTelescopeRotatorReadyForScan(&reason);
    if (m_lblRadioTelescopeStatus != nullptr && !m_radioTelescopeScanActive) {
        m_lblRadioTelescopeStatus->setText(ready
            ? uiText("radio_telescope_status_ready", "Rotator ready. Start scan when RX is active.")
            : reason);
    }

    updateWaterfallMarkers();
    updateRadioTelescopeHeatmapWidget();
}

void MainWindow::clearRadioTelescopeHeatmap()
{
    if (m_radioTelescopeScanActive || m_radioTelescopeScanTimer.isActive()) {
        stopRadioTelescopeScan(false);
    }
    m_radioTelescopeTiles.clear();
    m_radioTelescopePeakRefineActive = false;
    m_radioTelescopePeakRefineStepsRemaining = 0;
    m_radioTelescopePeakSearchSession = mm::RotatorPeakSearch::Session();
    m_radioTelescopeCurrentTileIndex = -1;
    m_radioTelescopeAccumulatedPower = 0.0;
    m_radioTelescopeAccumulatedBlocks = 0;
    if (m_tableRadioTelescopeSamples != nullptr) {
        m_tableRadioTelescopeSamples->setRowCount(0);
    }
    if (m_lblRadioTelescopeStatus != nullptr) {
        m_lblRadioTelescopeStatus->setText(uiText("radio_telescope_status_idle", "Heatmap idle"));
    }
    if (m_lblRadioTelescopeProgress != nullptr) {
        m_lblRadioTelescopeProgress->setText(uiText("radio_telescope_progress_idle", "Scan stopped"));
    }
    updateRadioTelescopeHeatmapWidget();
}

void MainWindow::updateRadioTelescopeHeatmapWidget()
{
    if (m_radioTelescopeHeatmapWidget == nullptr) {
        return;
    }

    const bool useElevation = m_cmbRadioTelescopeRotatorMode == nullptr || m_cmbRadioTelescopeRotatorMode->currentData().toString() != QStringLiteral("az");
    const double beam = (m_spinRadioTelescopeBeamWidthDeg != nullptr) ? m_spinRadioTelescopeBeamWidthDeg->value() : RadioTelescopeMode::defaultBeamWidthDeg();

    QVector<RadioTelescopeHeatmapWidget::TileSample> tiles;
    tiles.reserve(m_radioTelescopeTiles.isEmpty() ? 128 : m_radioTelescopeTiles.size());
    for (const RadioTelescopeTileRecord &t : std::as_const(m_radioTelescopeTiles)) {
        RadioTelescopeHeatmapWidget::TileSample s;
        s.azimuthDeg = t.azimuthDeg;
        s.elevationDeg = t.elevationDeg;
        s.beamWidthDeg = t.beamWidthDeg;
        s.noiseDb = t.noiseDb;
        s.skyX = t.skyX;
        s.skyY = t.skyY;
        s.hasSkyPosition = t.hasSkyPosition;
        s.valid = t.measured;
        tiles.append(s);
    }

    if (tiles.isEmpty()) {
        auto appendAltAzHoneycombPreview = [&]() {
            const double hexRadius = qBound(0.015, beam / (90.0 * qSqrt(3.0)), 0.45);
            const double dx = qSqrt(3.0) * hexRadius;
            const double dy = 1.5 * hexRadius;
            int row = 0;
            for (double y = -1.0; y <= 1.0 + 1e-9; y += dy, ++row) {
                const double offset = (row % 2 == 0) ? 0.0 : dx * 0.5;
                for (double x = -1.0 - dx; x <= 1.0 + dx; x += dx) {
                    const double cx = x + offset;
                    const double cy = y;
                    const double rr = qSqrt(cx * cx + cy * cy);
                    if (rr > 1.0 + 1.0e-6) {
                        continue;
                    }
                    const double az = std::fmod(qRadiansToDegrees(std::atan2(cx, -cy)) + 360.0, 360.0);
                    const double el = qBound(0.0, 90.0 * (1.0 - rr), 90.0);
                    RadioTelescopeHeatmapWidget::TileSample sample;
                    sample.azimuthDeg = az;
                    sample.elevationDeg = el;
                    sample.beamWidthDeg = beam;
                    sample.skyX = cx;
                    sample.skyY = cy;
                    sample.hasSkyPosition = true;
                    sample.valid = false;
                    tiles.append(sample);
                }
            }
        };

        auto appendAzRingPreview = [&]() {
            const int count = qMax(1, static_cast<int>(std::ceil(360.0 / qMax(2.0, beam))));
            const double step = 360.0 / static_cast<double>(count);
            constexpr double ringNorm = 0.79;
            for (int i = 0; i < count; ++i) {
                const double az = std::fmod((static_cast<double>(i) + 0.5) * step, 360.0);
                RadioTelescopeHeatmapWidget::TileSample sample;
                sample.azimuthDeg = az;
                sample.elevationDeg = 0.0;
                sample.beamWidthDeg = step;
                const double rad = qDegreesToRadians(az);
                sample.skyX = ringNorm * qSin(rad);
                sample.skyY = -ringNorm * qCos(rad);
                sample.hasSkyPosition = true;
                sample.valid = false;
                tiles.append(sample);
            }
        };

        if (useElevation) {
            appendAltAzHoneycombPreview();
        } else {
            appendAzRingPreview();
        }
    }

    const bool interp = m_chkRadioTelescopeInterpolate != nullptr && m_chkRadioTelescopeInterpolate->isChecked();
    const bool noRotatorBench = m_chkRadioTelescopeAllowNoRotator != nullptr && m_chkRadioTelescopeAllowNoRotator->isChecked();
    const QString summary = QStringLiteral("Slice %1-%2 Hz · BW %3 Hz\nBeam %4° · Dwell %5 ms · Settle %6 ms\n%7%8")
                                .arg(m_spinRadioTelescopeLowHz != nullptr ? m_spinRadioTelescopeLowHz->value() : RadioTelescopeMode::defaultLowFrequencyHz())
                                .arg(m_spinRadioTelescopeHighHz != nullptr ? m_spinRadioTelescopeHighHz->value() : RadioTelescopeMode::defaultHighFrequencyHz())
                                .arg((m_spinRadioTelescopeLowHz != nullptr && m_spinRadioTelescopeHighHz != nullptr)
                                    ? qAbs(m_spinRadioTelescopeHighHz->value() - m_spinRadioTelescopeLowHz->value())
                                    : qAbs(RadioTelescopeMode::defaultHighFrequencyHz() - RadioTelescopeMode::defaultLowFrequencyHz()))
                                .arg(m_spinRadioTelescopeBeamWidthDeg != nullptr ? QString::number(m_spinRadioTelescopeBeamWidthDeg->value(), 'f', 1) : QStringLiteral("15.0"))
                                .arg(m_spinRadioTelescopeDwellMs != nullptr ? m_spinRadioTelescopeDwellMs->value() : RadioTelescopeMode::defaultDwellMs())
                                .arg(m_spinRadioTelescopeSettleMs != nullptr ? m_spinRadioTelescopeSettleMs->value() : 0)
                                .arg(m_radioTelescopeScanActive ? uiText("radio_telescope_overlay_scanning", "Scanning active") : uiText("radio_telescope_overlay_idle", "Waiting"))
                                .arg(noRotatorBench ? QStringLiteral("\nDRY-RUN: rotator disabled") : QString());

    if (m_lblRadioTelescopeSummary != nullptr) {
        m_lblRadioTelescopeSummary->setText(summary);
    }

    m_radioTelescopeHeatmapWidget->setScanActive(m_radioTelescopeScanActive);
    m_radioTelescopeHeatmapWidget->setTiles(tiles, useElevation, interp);
    m_radioTelescopeHeatmapWidget->setCurrentTarget(m_radioTelescopeTargetAzimuthDeg, m_radioTelescopeTargetElevationDeg, m_radioTelescopeScanActive);
    m_radioTelescopeHeatmapWidget->setOverlayText(QString());
}

// The radio telescope mode needs a rotator: without one the antenna never
// moves and the heatmap is no sky map.  Selecting the mode is refused unless
// a rotator is enabled in the profile or the bench test was chosen before.
bool MainWindow::radioTelescopeModeAvailable() const
{
    if (m_chkRadioTelescopeAllowNoRotator != nullptr && m_chkRadioTelescopeAllowNoRotator->isChecked()) {
        return true;
    }
    return m_catRotatorController != nullptr && m_catRotatorController->config().enabled;
}

bool MainWindow::radioTelescopeRotatorReadyForScan(QString *reason) const
{
    const bool benchNoRotator = m_chkRadioTelescopeAllowNoRotator != nullptr && m_chkRadioTelescopeAllowNoRotator->isChecked();
    if (benchNoRotator) {
        if (reason != nullptr) {
            *reason = uiText("radio_telescope_bench_warning", "Bench test mode: no rotator required; heatmap is not a real sky map.");
        }
        return true;
    }

    if (m_catRotatorController == nullptr) {
        if (reason != nullptr) {
            *reason = uiText("radio_telescope_no_rotator_controller", "No rotator controller is available. Connect/configure a rotator or explicitly enable bench test without rotator.");
        }
        return false;
    }

    const mm::CatRotatorController::Config cfg = m_catRotatorController->config();
    if (!cfg.enabled) {
        if (reason != nullptr) {
            *reason = uiText("radio_telescope_rotator_disabled", "Rotator is disabled for the current band/profile. Enable the rotator before starting a sky scan.");
        }
        return false;
    }

    if (!m_catRotatorController->isConnected()) {
        if (reason != nullptr) {
            *reason = uiText("radio_telescope_rotator_disconnected", "Rotator is not connected. Connect the selected rotator before starting a sky scan.");
        }
        return false;
    }

    const bool requestedAltAz = m_cmbRadioTelescopeRotatorMode == nullptr ||
                                m_cmbRadioTelescopeRotatorMode->currentData().toString() != QStringLiteral("az");
    if (requestedAltAz && !cfg.useElevation) {
        if (reason != nullptr) {
            *reason = uiText("radio_telescope_altaz_requires_el", "Alt-Az sky disk requires an elevation-capable rotator. Choose Azimuth ring or enable elevation in the rotator profile.");
        }
        return false;
    }

    if (reason != nullptr) {
        *reason = uiText("radio_telescope_rotator_ready", "Rotator ready for Radio Telescope scan.");
    }
    return true;
}

bool MainWindow::radioTelescopeTileWithinRotatorLimits(double azimuthDeg, double elevationDeg, bool useElevation) const
{
    const bool benchNoRotator = m_chkRadioTelescopeAllowNoRotator != nullptr &&
                                m_chkRadioTelescopeAllowNoRotator->isChecked();
    if (benchNoRotator || m_catRotatorController == nullptr) {
        return true;
    }

    const mm::CatRotatorController::Config cfg = m_catRotatorController->config();
    const double azSpan = cfg.azimuthMaxDeg - cfg.azimuthMinDeg;
    if (azSpan < 359.0) {
        if (azimuthDeg < cfg.azimuthMinDeg - 0.05 || azimuthDeg > cfg.azimuthMaxDeg + 0.05) {
            return false;
        }
    }

    if (useElevation) {
        if (elevationDeg < cfg.elevationMinDeg - 0.05 || elevationDeg > cfg.elevationMaxDeg + 0.05) {
            return false;
        }
    }

    return true;
}

void MainWindow::startRadioTelescopeScan()
{
    if (m_radioTelescopeScanActive) {
        return;
    }
    if (ui == nullptr || ui->cmbMode == nullptr || !RadioTelescopeMode::isMode(ui->cmbMode->currentText())) {
        return;
    }
    if (!m_rxRunning && (m_audioEngine == nullptr || !m_audioEngine->isRunning())) {
        appendLog(QStringLiteral("Radio Telescope scan start deferred: RX is not running yet."));
        return;
    }

    QString rotatorReason;
    if (!radioTelescopeRotatorReadyForScan(&rotatorReason)) {
        appendLog(QStringLiteral("Radio Telescope scan blocked: ") + rotatorReason);
        if (m_lblRadioTelescopeStatus != nullptr) {
            m_lblRadioTelescopeStatus->setText(rotatorReason);
        }
        return;
    }

    clearRadioTelescopeHeatmap();

    const bool benchNoRotator = m_chkRadioTelescopeAllowNoRotator != nullptr &&
                                m_chkRadioTelescopeAllowNoRotator->isChecked();
    const bool rotatorOnline = !benchNoRotator &&
                               m_catRotatorController != nullptr &&
                               m_catRotatorController->config().enabled &&
                               m_catRotatorController->isConnected();
    if (rotatorOnline) {
        m_radioTelescopeReturnAzimuthDeg = m_catRotatorController->currentAzimuth();
        m_radioTelescopeReturnElevationDeg = m_catRotatorController->currentElevation();
        m_radioTelescopeReturnPositionValid = true;
        appendLog(QStringLiteral("Radio Telescope scan: saved pre-scan rotator position az %1°, el %2°.")
                      .arg(QString::number(m_radioTelescopeReturnAzimuthDeg, 'f', 1),
                           QString::number(m_radioTelescopeReturnElevationDeg, 'f', 1)));
    } else {
        m_radioTelescopeReturnPositionValid = false;
    }

    const double beam = (m_spinRadioTelescopeBeamWidthDeg != nullptr)
                            ? m_spinRadioTelescopeBeamWidthDeg->value()
                            : RadioTelescopeMode::defaultBeamWidthDeg();
    const bool useElevation = m_cmbRadioTelescopeRotatorMode == nullptr ||
                              m_cmbRadioTelescopeRotatorMode->currentData().toString() != QStringLiteral("az");

    int skippedByLimits = 0;

    auto rotatePlanNearPark = [&]() {
        if (!rotatorOnline || m_radioTelescopeTiles.isEmpty() || m_catRotatorController == nullptr) {
            return;
        }
        const mm::CatRotatorController::Config cfg = m_catRotatorController->config();
        const double parkAz = cfg.parkAzimuth;
        const double parkEl = useElevation ? cfg.parkElevation : 0.0;
        auto azError = [](double a, double b) {
            while (a < 0.0) a += 360.0;
            while (a >= 360.0) a -= 360.0;
            while (b < 0.0) b += 360.0;
            while (b >= 360.0) b -= 360.0;
            double d = qAbs(a - b);
            return d > 180.0 ? 360.0 - d : d;
        };
        int nearest = 0;
        double best = azError(m_radioTelescopeTiles[0].azimuthDeg, parkAz) +
                      (useElevation ? qAbs(m_radioTelescopeTiles[0].elevationDeg - parkEl) : 0.0);
        for (int i = 1; i < m_radioTelescopeTiles.size(); ++i) {
            const double score = azError(m_radioTelescopeTiles[i].azimuthDeg, parkAz) +
                                 (useElevation ? qAbs(m_radioTelescopeTiles[i].elevationDeg - parkEl) : 0.0);
            if (score < best) {
                best = score;
                nearest = i;
            }
        }
        if (nearest > 0) {
            std::rotate(m_radioTelescopeTiles.begin(), m_radioTelescopeTiles.begin() + nearest, m_radioTelescopeTiles.end());
        }
    };

    if (useElevation) {
        // Build the real scan plan from a true pointy-top honeycomb in projected
        // sky coordinates.  Every hexagon center is converted back to Az/El and
        // commanded to the rotator; the renderer receives the same skyX/skyY
        // center.  This avoids the previous mismatch "angular step first, hex
        // near point second" that could skip or visually misplace cells.
        const double hexRadius = qBound(0.015, beam / (90.0 * qSqrt(3.0)), 0.45);
        const double dx = qSqrt(3.0) * hexRadius;
        const double dy = 1.5 * hexRadius;
        int row = 0;
        for (double y = -1.0; y <= 1.0 + 1e-9; y += dy, ++row) {
            QVector<RadioTelescopeTileRecord> rowTiles;
            const double offset = (row % 2 == 0) ? 0.0 : dx * 0.5;
            for (double x = -1.0 - dx; x <= 1.0 + dx; x += dx) {
                const double cx = x + offset;
                const double cy = y;
                const double rr = qSqrt(cx * cx + cy * cy);
                if (rr > 1.0 + 1.0e-6) {
                    continue;
                }

                RadioTelescopeTileRecord tile;
                tile.skyX = cx;
                tile.skyY = cy;
                tile.hasSkyPosition = true;
                tile.azimuthDeg = std::fmod(qRadiansToDegrees(std::atan2(cx, -cy)) + 360.0, 360.0);
                tile.elevationDeg = qBound(0.0, 90.0 * (1.0 - rr), 90.0);
                tile.beamWidthDeg = beam;
                if (radioTelescopeTileWithinRotatorLimits(tile.azimuthDeg, tile.elevationDeg, useElevation)) {
                    rowTiles.append(tile);
                } else {
                    ++skippedByLimits;
                }
            }
            if (row % 2 == 1) {
                std::reverse(rowTiles.begin(), rowTiles.end());
            }
            for (const RadioTelescopeTileRecord &tile : std::as_const(rowTiles)) {
                m_radioTelescopeTiles.append(tile);
            }
        }
        rotatePlanNearPark();
    } else {
        QVector<RadioTelescopeTileRecord> ringTiles;
        const int count = qMax(1, static_cast<int>(std::ceil(360.0 / qMax(2.0, beam))));
        const double step = 360.0 / static_cast<double>(count);
        constexpr double ringNorm = 0.79;
        for (int i = 0; i < count; ++i) {
            RadioTelescopeTileRecord tile;
            tile.azimuthDeg = std::fmod((static_cast<double>(i) + 0.5) * step, 360.0);
            tile.elevationDeg = 0.0;
            tile.beamWidthDeg = step;
            const double rad = qDegreesToRadians(tile.azimuthDeg);
            tile.skyX = ringNorm * qSin(rad);
            tile.skyY = -ringNorm * qCos(rad);
            tile.hasSkyPosition = true;
            if (radioTelescopeTileWithinRotatorLimits(tile.azimuthDeg, tile.elevationDeg, useElevation)) {
                ringTiles.append(tile);
            } else {
                ++skippedByLimits;
            }
        }

        for (const RadioTelescopeTileRecord &tile : std::as_const(ringTiles)) {
            m_radioTelescopeTiles.append(tile);
        }
        rotatePlanNearPark();
    }

    if (m_radioTelescopeTiles.isEmpty()) {
        const QString msg = uiText("radio_telescope_no_tiles_in_limits", "Radio Telescope scan blocked: no tile is inside the configured rotator limits/endpoints.");
        appendLog(msg);
        if (m_lblRadioTelescopeStatus != nullptr) {
            m_lblRadioTelescopeStatus->setText(msg);
        }
        return;
    }

    m_radioTelescopeScanActive = true;
    m_radioTelescopePeakRefineActive = false;
    m_radioTelescopePeakRefineStepsRemaining = 0;
    m_radioTelescopePeakSearchSession = mm::RotatorPeakSearch::Session();
    m_radioTelescopeCurrentTileIndex = -1;
    m_radioTelescopeScanPhase = RadioTelescopeScanPhase::Idle;
    m_radioTelescopeTargetAzimuthDeg = 0.0;
    m_radioTelescopeTargetElevationDeg = 0.0;
    if (m_lblRadioTelescopeProgress != nullptr) {
        m_lblRadioTelescopeProgress->setText(
            M3I18n::text(QStringLiteral("0/%1 tiles")).arg(m_radioTelescopeTiles.size()));
    }

    if (rotatorOnline) {
        const mm::CatRotatorController::Config cfg = m_catRotatorController->config();
        m_radioTelescopeTargetAzimuthDeg = cfg.parkAzimuth;
        m_radioTelescopeTargetElevationDeg = useElevation ? cfg.parkElevation : 0.0;
        m_radioTelescopeScanPhase = RadioTelescopeScanPhase::MovingToPark;
        const int etaMs = qMax(1000, m_catRotatorController->estimatePointingTimeMs(m_radioTelescopeTargetAzimuthDeg,
                                                                                     m_radioTelescopeTargetElevationDeg));
        const int settleMs = (m_spinRadioTelescopeSettleMs != nullptr) ? m_spinRadioTelescopeSettleMs->value() : cfg.settleDelayMs;
        m_radioTelescopePhaseDeadlineMs = QDateTime::currentMSecsSinceEpoch() + etaMs + settleMs;
        m_catRotatorController->setAzEl(m_radioTelescopeTargetAzimuthDeg,
                                        m_radioTelescopeTargetElevationDeg,
                                        QStringLiteral("radio telescope park before scan"));
        if (m_lblRadioTelescopeStatus != nullptr) {
            m_lblRadioTelescopeStatus->setText(M3I18n::text(QStringLiteral("Moving to park/start position az %1° el %2° before scan"))
                                                   .arg(QString::number(m_radioTelescopeTargetAzimuthDeg, 'f', 1),
                                                        QString::number(m_radioTelescopeTargetElevationDeg, 'f', 1)));
        }
        appendLog(QStringLiteral("Radio Telescope scan: moving to park/start position az %1°, el %2° before first tile.")
                      .arg(QString::number(m_radioTelescopeTargetAzimuthDeg, 'f', 1),
                           QString::number(m_radioTelescopeTargetElevationDeg, 'f', 1)));
    }

    updateRadioTelescopeHeatmapWidget();
    advanceRadioTelescopeScan();
    m_radioTelescopeScanTimer.start();
    appendLog(QStringLiteral("Radio Telescope scan started: %1 tiles%2.")
                  .arg(m_radioTelescopeTiles.size())
                  .arg(skippedByLimits > 0 ? QStringLiteral(", %1 skipped by rotator endpoints/limits").arg(skippedByLimits) : QString()));
}

void MainWindow::stopRadioTelescopeScan(bool automatic)
{
    if (!m_radioTelescopeScanActive && !m_radioTelescopeScanTimer.isActive()) {
        return;
    }
    m_radioTelescopeScanTimer.stop();
    if (m_catRotatorController != nullptr && m_catRotatorController->isConnected()) {
        m_catRotatorController->stop();
    }
    m_radioTelescopeScanActive = false;
    m_radioTelescopeScanPhase = RadioTelescopeScanPhase::Idle;
    m_radioTelescopeCurrentTileIndex = -1;
    if (m_lblRadioTelescopeStatus != nullptr) {
        m_lblRadioTelescopeStatus->setText(automatic
            ? uiText("radio_telescope_status_done", "Scan complete: automatic stop.")
            : uiText("radio_telescope_status_stopped", "Scan stopped."));
    }
    if (m_lblRadioTelescopeProgress != nullptr && automatic) {
        m_lblRadioTelescopeProgress->setText(
            M3I18n::text(QStringLiteral("%1/%1 tiles")).arg(m_radioTelescopeTiles.size()));
    }
    updateRadioTelescopeHeatmapWidget();

    if (automatic && m_chkRadioTelescopeAutoPointPeak != nullptr && m_chkRadioTelescopeAutoPointPeak->isChecked()) {
        if (!m_radioTelescopePeakRefineActive) {
            m_radioTelescopePeakRefineStepsRemaining = 8;
        }
        if (continueRadioTelescopePeakRefinement()) {
            return;
        }
    }

    if (automatic && m_radioTelescopeReturnPositionValid &&
        m_catRotatorController != nullptr && m_catRotatorController->isConnected()) {
        m_catRotatorController->setAzEl(m_radioTelescopeReturnAzimuthDeg,
                                        m_radioTelescopeReturnElevationDeg,
                                        QStringLiteral("radio telescope return to pre-scan position"));
        appendLog(QStringLiteral("Radio Telescope scan: returning rotator to pre-scan position az %1°, el %2°.")
                      .arg(QString::number(m_radioTelescopeReturnAzimuthDeg, 'f', 1),
                           QString::number(m_radioTelescopeReturnElevationDeg, 'f', 1)));
        if (m_lblRadioTelescopeStatus != nullptr) {
            m_lblRadioTelescopeStatus->setText(M3I18n::text(QStringLiteral("Returning to pre-scan position az %1° el %2°"))
                                                   .arg(QString::number(m_radioTelescopeReturnAzimuthDeg, 'f', 1),
                                                        QString::number(m_radioTelescopeReturnElevationDeg, 'f', 1)));
        }
        m_radioTelescopeReturnPositionValid = false;
    } else if (!automatic) {
        // Manual stop must not surprise the operator by moving the antenna.
        m_radioTelescopeReturnPositionValid = false;
    }

    appendLog(automatic ? QStringLiteral("Radio Telescope scan completed.") : QStringLiteral("Radio Telescope scan stopped by operator."));

    if (automatic && ui != nullptr && ui->cmbMode != nullptr && RadioTelescopeMode::isMode(ui->cmbMode->currentText()) &&
        m_audioEngine != nullptr && m_audioEngine->isRunning()) {
        appendLog(QStringLiteral("Radio Telescope scan complete: stopping RX audio capture."));
        stopRx();
    }
}

void MainWindow::advanceRadioTelescopeScan()
{
    if (!m_radioTelescopeScanActive || m_radioTelescopeTiles.isEmpty()) {
        return;
    }

    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    const int dwellMs = (m_spinRadioTelescopeDwellMs != nullptr) ? m_spinRadioTelescopeDwellMs->value() : RadioTelescopeMode::defaultDwellMs();
    const int settleMs = (m_spinRadioTelescopeSettleMs != nullptr) ? m_spinRadioTelescopeSettleMs->value() : 0;
    const bool useElevation = m_cmbRadioTelescopeRotatorMode == nullptr || m_cmbRadioTelescopeRotatorMode->currentData().toString() != QStringLiteral("az");

    if (m_radioTelescopeScanPhase == RadioTelescopeScanPhase::MovingToPark) {
        if (m_catRotatorController == nullptr || !m_catRotatorController->isConnected()) {
            QString reason;
            radioTelescopeRotatorReadyForScan(&reason);
            appendLog(QStringLiteral("Radio Telescope scan aborted before first tile: ") + reason);
            if (m_lblRadioTelescopeStatus != nullptr) {
                m_lblRadioTelescopeStatus->setText(reason);
            }
            stopRadioTelescopeScan(false);
            return;
        }

        const bool ready = m_catRotatorController->isReadyForTarget(m_radioTelescopeTargetAzimuthDeg,
                                                                    m_radioTelescopeTargetElevationDeg) ||
                           nowMs >= m_radioTelescopePhaseDeadlineMs;
        if (!ready) {
            return;
        }

        m_radioTelescopeScanPhase = RadioTelescopeScanPhase::Idle;
        m_radioTelescopeCurrentTileIndex = 0;
        if (m_lblRadioTelescopeStatus != nullptr) {
            m_lblRadioTelescopeStatus->setText(uiText("radio_telescope_park_ready", "Park/start position reached; starting sky scan."));
        }
        appendLog(QStringLiteral("Radio Telescope scan: park/start position reached; scanning first tile."));
    }

    if (m_radioTelescopeScanPhase == RadioTelescopeScanPhase::Settling) {
        if (nowMs < m_radioTelescopePhaseDeadlineMs) {
            return;
        }
        m_radioTelescopeScanPhase = RadioTelescopeScanPhase::Sampling;
        m_radioTelescopePhaseDeadlineMs = nowMs + dwellMs;
        if(m_rxDecoderWorker && m_spinRadioTelescopeLowHz && m_spinRadioTelescopeHighHz)
            m_rxDecoderWorker->radioPowerWindow().begin(nowMs*1000000LL,
                m_radioTelescopePhaseDeadlineMs*1000000LL,
                qMin(m_spinRadioTelescopeLowHz->value(),m_spinRadioTelescopeHighHz->value()),
                qMax(m_spinRadioTelescopeLowHz->value(),m_spinRadioTelescopeHighHz->value()));
        m_radioTelescopeAccumulatedPower = 0.0;
        m_radioTelescopeAccumulatedBlocks = 0;
        if (m_lblRadioTelescopeStatus != nullptr) {
            m_lblRadioTelescopeStatus->setText(M3I18n::text(QStringLiteral("Sampling tile az %1° el %2°"))
                                                   .arg(QString::number(m_radioTelescopeTargetAzimuthDeg, 'f', 0))
                                                   .arg(QString::number(m_radioTelescopeTargetElevationDeg, 'f', 0)));
        }
        return;
    }

    if (m_radioTelescopeScanPhase == RadioTelescopeScanPhase::Sampling) {
        if (nowMs < m_radioTelescopePhaseDeadlineMs) {
            return;
        }
        const auto measurement=m_rxDecoderWorker->radioPowerWindow().snapshot();
        // Let the independent worker finish the captured window before moving
        // the antenna. GUI delays do not extend or shorten that audio window.
        if(!measurement.ready && nowMs<m_radioTelescopePhaseDeadlineMs+2000)return;
        if (m_radioTelescopeCurrentTileIndex >= 0 && m_radioTelescopeCurrentTileIndex < m_radioTelescopeTiles.size()) {
            RadioTelescopeTileRecord &tile = m_radioTelescopeTiles[m_radioTelescopeCurrentTileIndex];
            tile.measured=measurement.ready && !measurement.gap && measurement.blocks>0;
            const double avgPower=measurement.blocks?measurement.sum/measurement.blocks:1.0e-12;
            tile.noiseDb = 10.0 * std::log10(qMax(avgPower, 1.0e-12));
            if(!tile.measured)appendLog(QStringLiteral("Radio Telescope: tile not measured because its audio window is missing or discontinuous."));
            if (tile.measured && m_tableRadioTelescopeSamples != nullptr) {
                const int row = m_tableRadioTelescopeSamples->rowCount();
                m_tableRadioTelescopeSamples->insertRow(row);
                m_tableRadioTelescopeSamples->setItem(row, 0, new QTableWidgetItem(QString::number(tile.azimuthDeg, 'f', 0)));
                m_tableRadioTelescopeSamples->setItem(row, 1, new QTableWidgetItem(QString::number(tile.elevationDeg, 'f', 0)));
                m_tableRadioTelescopeSamples->setItem(row, 2, new QTableWidgetItem(QString::number(tile.noiseDb, 'f', 1) + QStringLiteral(" dBFS")));
                m_tableRadioTelescopeSamples->setItem(row, 3, new QTableWidgetItem(QDateTime::currentDateTimeUtc().toString(QStringLiteral("HH:mm:ss"))));
                m_tableRadioTelescopeSamples->scrollToBottom();
            }
        }
        updateRadioTelescopeHeatmapWidget();
        ++m_radioTelescopeCurrentTileIndex;
        if (m_lblRadioTelescopeProgress != nullptr) {
            m_lblRadioTelescopeProgress->setText(M3I18n::text(QStringLiteral("%1/%2 tiles"))
                                                     .arg(qMax(0, m_radioTelescopeCurrentTileIndex))
                                                     .arg(m_radioTelescopeTiles.size()));
        }
        m_radioTelescopeScanPhase = RadioTelescopeScanPhase::Idle;
    }

    if (m_radioTelescopeCurrentTileIndex < 0) {
        m_radioTelescopeCurrentTileIndex = 0;
    }

    if (m_radioTelescopeCurrentTileIndex >= m_radioTelescopeTiles.size()) {
        stopRadioTelescopeScan(true);
        return;
    }

    RadioTelescopeTileRecord &tile = m_radioTelescopeTiles[m_radioTelescopeCurrentTileIndex];
    if (m_radioTelescopeScanPhase == RadioTelescopeScanPhase::Idle) {
        m_radioTelescopeTargetAzimuthDeg = tile.azimuthDeg;
        m_radioTelescopeTargetElevationDeg = useElevation ? tile.elevationDeg : 0.0;

        const bool benchNoRotator = m_chkRadioTelescopeAllowNoRotator != nullptr && m_chkRadioTelescopeAllowNoRotator->isChecked();
        if (m_catRotatorController != nullptr && m_catRotatorController->config().enabled && m_catRotatorController->isConnected()) {
            m_catRotatorController->setAzEl(m_radioTelescopeTargetAzimuthDeg, m_radioTelescopeTargetElevationDeg, QStringLiteral("radio telescope tile scan"));
            const int etaMs = qMax(1000, m_catRotatorController->estimatePointingTimeMs(m_radioTelescopeTargetAzimuthDeg,
                                                                                         m_radioTelescopeTargetElevationDeg));
            m_radioTelescopePhaseDeadlineMs = nowMs + etaMs + settleMs;
            m_radioTelescopeScanPhase = RadioTelescopeScanPhase::WaitingForRotator;
            if (m_lblRadioTelescopeStatus != nullptr) {
                m_lblRadioTelescopeStatus->setText(M3I18n::text(QStringLiteral("Moving rotator to az %1° el %2°"))
                                                       .arg(QString::number(m_radioTelescopeTargetAzimuthDeg, 'f', 0))
                                                       .arg(QString::number(m_radioTelescopeTargetElevationDeg, 'f', 0)));
            }
        } else if (benchNoRotator) {
            m_radioTelescopeScanPhase = RadioTelescopeScanPhase::Settling;
            m_radioTelescopePhaseDeadlineMs = nowMs + settleMs;
            if (m_lblRadioTelescopeStatus != nullptr) {
                m_lblRadioTelescopeStatus->setText(M3I18n::text(QStringLiteral("Bench test: settling before sample at az %1° el %2°"))
                                                       .arg(QString::number(m_radioTelescopeTargetAzimuthDeg, 'f', 0))
                                                       .arg(QString::number(m_radioTelescopeTargetElevationDeg, 'f', 0)));
            }
        } else {
            QString reason;
            radioTelescopeRotatorReadyForScan(&reason);
            appendLog(QStringLiteral("Radio Telescope scan aborted: ") + reason);
            if (m_lblRadioTelescopeStatus != nullptr) {
                m_lblRadioTelescopeStatus->setText(reason);
            }
            stopRadioTelescopeScan(false);
            return;
        }
        updateRadioTelescopeHeatmapWidget();
        return;
    }

    if (m_radioTelescopeScanPhase == RadioTelescopeScanPhase::WaitingForRotator) {
        if (m_catRotatorController == nullptr || !m_catRotatorController->config().enabled || !m_catRotatorController->isConnected()) {
            QString reason;
            radioTelescopeRotatorReadyForScan(&reason);
            appendLog(QStringLiteral("Radio Telescope scan aborted: ") + reason);
            if (m_lblRadioTelescopeStatus != nullptr) {
                m_lblRadioTelescopeStatus->setText(reason);
            }
            stopRadioTelescopeScan(false);
            return;
        }

        const bool ready = m_catRotatorController->isReadyForTarget(m_radioTelescopeTargetAzimuthDeg, m_radioTelescopeTargetElevationDeg) ||
                           nowMs >= m_radioTelescopePhaseDeadlineMs;
        if (ready) {
            m_radioTelescopeScanPhase = RadioTelescopeScanPhase::Settling;
            m_radioTelescopePhaseDeadlineMs = nowMs + settleMs;
            if (m_lblRadioTelescopeStatus != nullptr) {
                m_lblRadioTelescopeStatus->setText(M3I18n::text(QStringLiteral("Rotator ready, settling %1 ms before sample"))
                                                       .arg(settleMs));
            }
        }
    }
}

void MainWindow::handleRadioTelescopeRotatorPosition(double azimuthDeg, double elevationDeg)
{
    m_radioTelescopeCurrentAzimuthDeg = azimuthDeg;
    m_radioTelescopeCurrentElevationDeg = elevationDeg;
    if (m_radioTelescopeHeatmapWidget != nullptr && !m_radioTelescopeScanActive) {
        m_radioTelescopeHeatmapWidget->setCurrentTarget(azimuthDeg, elevationDeg, false);
    }
}

double MainWindow::measureRadioTelescopeBandPower(const AudioBlock &block) const
{
    if (block.samples.isEmpty() || m_spinRadioTelescopeLowHz == nullptr || m_spinRadioTelescopeHighHz == nullptr) {
        return 0.0;
    }

    const int lowHz = qMin(m_spinRadioTelescopeLowHz->value(), m_spinRadioTelescopeHighHz->value());
    const int highHz = qMax(m_spinRadioTelescopeLowHz->value(), m_spinRadioTelescopeHighHz->value());
    return M3Audio::radioTelescopeWelchBandPower(block.samples, qMax(1, block.sampleRate), lowHz, highHz);
}
