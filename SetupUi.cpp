// Construction of the MainWindow user interface: side panel, widgets, signal connections, help tooltips, mode menu and pages.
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

// Right-hand panel, the same for every mode (1000 px window without
// scrolling): fixed header (Frequency area with CAT readout, RX/TX/level
// bar), the tabs Operating (controls used during a QSO), Parameters (mode
// settings set once; widgets tagged "modeSetup" by the page builders), QRZ,
// Rotor, and a fixed footer (FT slot clock, band scheduler, runtime log).
void MainWindow::organizeSidePanel()
{
    if (ui == nullptr || ui->sideTabWidget == nullptr || ui->stkModeSettings == nullptr) return;
    QWidget *side = ui->sideTabWidget->parentWidget();
    auto *sideLayout = side != nullptr ? qobject_cast<QVBoxLayout *>(side->layout()) : nullptr;
    if (sideLayout == nullptr) return;

    // Header: RX/TX/level right below the Frequency area.
    if (m_sideTransportBar != nullptr) {
        ui->modeTabLayout->removeWidget(m_sideTransportBar);
        m_sideTransportBar->setParent(side);
        const int at = m_grpFrequencyHeader != nullptr ? sideLayout->indexOf(m_grpFrequencyHeader) + 1 : 0;
        sideLayout->insertWidget(at, m_sideTransportBar, 0);
    }

    // Footer below the tabs.
    auto *footer = new QWidget(side);
    footer->setObjectName(QStringLiteral("sideFooter"));
    auto *footerLayout = new QVBoxLayout(footer);
    footerLayout->setContentsMargins(0, 2, 0, 0);
    footerLayout->setSpacing(3);
    for (QWidget *w : {static_cast<QWidget *>(m_grpFt8UtcClock), m_tabBandScheduler}) {
        if (w == nullptr) continue;
        const bool visible = !w->isHidden();
        ui->modeTabLayout->removeWidget(w);
        w->setParent(footer);
        footerLayout->addWidget(w);
        w->setVisible(visible);
    }
    // Waterfall speed of the current mode, always at hand at the very bottom.
    {
        auto *row = new QWidget(footer);
        row->setObjectName(QStringLiteral("waterfallSpeedRow"));
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(4, 0, 0, 0);
        m_lblWaterfallSpeed = new QLabel(row);
        m_lblWaterfallSpeed->setWordWrap(true);
        m_spinWaterfallSpeed = new QSpinBox(row);
        m_spinWaterfallSpeed->setObjectName(QStringLiteral("spinWaterfallSpeed"));
        m_spinWaterfallSpeed->setRange(0, 2000);
        m_spinWaterfallSpeed->setSingleStep(25);
        m_spinWaterfallSpeed->setSuffix(QLatin1Char(' ') + uiText("waterfall_speed_suffix", "ms/row"));
        m_spinWaterfallSpeed->setSpecialValueText(uiText("waterfall_speed_fastest", "fastest"));
        m_spinWaterfallSpeed->setToolTip(uiText("waterfall_speed_tip", "Waterfall speed of this mode: each row averages the spectrum over this time. Less scrolls faster, more keeps a longer history and calms the noise. Fastest: one row per FFT step (about 43 ms). Stored per mode."));
        m_lblWaterfallSpeed->setToolTip(m_spinWaterfallSpeed->toolTip());
        rowLayout->addWidget(m_lblWaterfallSpeed);
        rowLayout->addWidget(m_spinWaterfallSpeed, 1);
        m_chkWaterfallShowTx = new QCheckBox(uiText("waterfall_show_tx", "TX"), row);
        m_chkWaterfallShowTx->setObjectName(QStringLiteral("chkWaterfallShowTx"));
        m_chkWaterfallShowTx->setToolTip(uiText("waterfall_show_tx_tip", "Show your own TX signal in the waterfall while transmitting, like a strong received signal (top 18 dB only, not overdriven). Stored per mode; off by default in FT8/FT4."));
        rowLayout->addWidget(m_chkWaterfallShowTx);
        connect(m_chkWaterfallShowTx, &QCheckBox::toggled, this, [this](bool on) {
            if (ui == nullptr || ui->cmbMode == nullptr) return;
            const QString key = waterfallModeKey(ui->cmbMode->currentText());
            if (key.isEmpty()) return;
            m_settings.waterfallShowTx.insert(key, on);
            QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
            settings.setValue(QStringLiteral("Waterfall/showTx_") + key, on);
        });
        footerLayout->addWidget(row);
        connect(m_spinWaterfallSpeed, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int ms) {
            if (ui == nullptr || ui->cmbMode == nullptr) return;
            const QString key = waterfallModeKey(ui->cmbMode->currentText());
            if (key.isEmpty()) return;
            m_settings.waterfallRowMs.insert(key, ms);
            QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
            settings.setValue(QStringLiteral("Waterfall/rowMs_") + key, ms);
            if (key == QLatin1String("FT8")) {
                m_settings.ftWaterfallRowMs = qBound(50, ms, 1000);
                settings.setValue(QStringLiteral("FT8/waterfallRowMs"), m_settings.ftWaterfallRowMs);
            }
            applyWaterfallRangeForMode(ui->cmbMode->currentText());
        });
        updateWaterfallSpeedControl();
    }
    sideLayout->addWidget(footer, 0);

    // Parameters tab with its own stack, one page per mode page.
    m_tabModeSetup = new QWidget(ui->sideTabWidget);
    m_tabModeSetup->setObjectName(QStringLiteral("tabModeSetup"));
    auto *setupLayout = new QVBoxLayout(m_tabModeSetup);
    setupLayout->setContentsMargins(6, 6, 6, 6);
    auto *setupScroll = new QScrollArea(m_tabModeSetup);
    setupScroll->setObjectName(QStringLiteral("modeSetupScroll"));
    setupScroll->setFrameShape(QFrame::NoFrame);
    setupScroll->setWidgetResizable(true);
    m_stkModeSetup = new CurrentPageStack(setupScroll);
    setupScroll->setWidget(m_stkModeSetup);
    setupLayout->addWidget(setupScroll, 1);
    const int operatingIndex = ui->sideTabWidget->indexOf(ui->tabModeSettings);
    ui->sideTabWidget->insertTab(operatingIndex + 1, m_tabModeSetup, uiText("tab_parameters", "Parameters"));

    for (int i = 0; i < ui->stkModeSettings->count(); ++i) {
        QWidget *page = ui->stkModeSettings->widget(i);
        auto *setupPage = new QWidget(m_stkModeSetup);
        auto *pageLayout = new QVBoxLayout(setupPage);
        pageLayout->setContentsMargins(0, 0, 0, 0);
        pageLayout->setSpacing(8);
        // Direct children in their layout order.
        QList<QWidget *> tagged;
        if (page->layout() != nullptr) {
            for (int item = 0; item < page->layout()->count(); ++item) {
                QWidget *w = page->layout()->itemAt(item)->widget();
                if (w != nullptr && w->property("modeSetup").toBool()) tagged << w;
            }
        }
        for (QWidget *w : tagged) {
            const bool visible = !w->isHidden();
            page->layout()->removeWidget(w);
            w->setParent(setupPage);
            pageLayout->addWidget(w);
            w->setVisible(visible);
        }
        pageLayout->addStretch(1);
        m_stkModeSetup->addWidget(setupPage);
        m_modeSetupPages.insert(page, tagged.isEmpty() ? nullptr : setupPage);
    }
    auto follow = [this]() {
        QWidget *setupPage = m_modeSetupPages.value(ui->stkModeSettings->currentWidget(), nullptr);
        if (setupPage != nullptr) m_stkModeSetup->setCurrentWidget(setupPage);
        const int index = ui->sideTabWidget->indexOf(m_tabModeSetup);
        if (index >= 0) {
            ui->sideTabWidget->tabBar()->setTabVisible(index, setupPage != nullptr);
            if (setupPage == nullptr && ui->sideTabWidget->currentIndex() == index)
                ui->sideTabWidget->setCurrentWidget(ui->tabModeSettings);
        }
    };
    connect(ui->stkModeSettings, &QStackedWidget::currentChanged, this, follow);
    follow();
    // The Frequency area (and QRZ tab) follow the mode only on a change;
    // set them for the mode active at start as well.
    if (ui->cmbMode != nullptr) updateSideTabsForMode(ui->cmbMode->currentText());

    const int modeTab = ui->sideTabWidget->indexOf(ui->tabModeSettings);
    if (modeTab >= 0) ui->sideTabWidget->setTabText(modeTab, uiText("tab_operating", "Operating"));
}

void MainWindow::setupUiState()
{
    setWindowTitle(M3Identity::windowTitle());

    if (ui->menubar != nullptr) {
        // Keep menus as in-process Qt widgets. Native/global menu behaviour can
        // break popup stacking in the frameless fullscreen cockpit window on
        // some desktop environments.
        ui->menubar->setNativeMenuBar(false);
    }

    ui->cmbMode->clear();
    // Mode names are operational identifiers used by the modem routing logic.
    // Do not run them through the generic combo-item translator: labels such as
    // SSTV/RTTY/FT8 must stay canonical and must never be replaced by unrelated
    // strings harvested from filenames such as "_sstv".
    ui->cmbMode->setProperty("i18nSkipComboItems", true);
    ui->cmbMode->addItem(WeatherFaxDecoder::modeName());
    ui->cmbMode->addItem(SstvModeDefinition::modeName());
    ui->cmbMode->addItem(RttyDecoder::modeName());
    ui->cmbMode->addItem(Bpsk31Decoder::modeName());
    ui->cmbMode->addItem(MfskDecoder::modeName());
    ui->cmbMode->addItem(CwDecoder::modeName());
    ui->cmbMode->addItem(HellschreiberDecoder::modeName());
    ui->cmbMode->addItem(RadioTelescopeMode::modeName());
    ui->cmbMode->addItem(Msk144Mode::modeName());
    ui->cmbMode->addItem(Q65Mode::familyName());
    ui->cmbMode->addItem(Js8Mode::familyName());
    ui->cmbMode->addItem(WsprMode::modeName());
    for (const QString &ftModeName : Ft8Mode::allModeNames()) {
        ui->cmbMode->addItem(ftModeName);
    }

    if (ui->grpOperation != nullptr) {
        ui->grpOperation->setVisible(false);
        ui->grpOperation->setMinimumHeight(0);
        ui->grpOperation->setMaximumHeight(0);
        ui->grpOperation->setTitle(QString());
    }

    if (ui->lblMode != nullptr) {
        ui->lblMode->setVisible(false);
    }

    if (ui->cmbMode != nullptr) {
        ui->cmbMode->setVisible(false);
    }

    if (ui->lblRxControls != nullptr) {
        ui->lblRxControls->setVisible(false);
    }

    if (ui->lblTxControls != nullptr) {
        ui->lblTxControls->setVisible(false);
    }

    if (ui->btnStopRx != nullptr) {
        ui->btnStopRx->setVisible(false);
    }

    if (ui->btnTxTone != nullptr) {
        ui->btnTxTone->setVisible(false);
    }

    if (ui->btnTestPtt != nullptr) {
        ui->btnTestPtt->setVisible(false);
    }

    if (ui->lblConfigHint != nullptr) {
        ui->lblConfigHint->setVisible(false);
    }

    if (ui->lblAppStatusCaption != nullptr) {
        ui->lblAppStatusCaption->setVisible(false);
    }

    if (ui->lblAppStatus != nullptr) {
        ui->lblAppStatus->setVisible(false);
    }

    if (ui->btnStartRx != nullptr) {
        ui->btnStartRx->setMinimumWidth(0);
        ui->btnStartRx->setMinimumHeight(34);
        ui->btnStartRx->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    if (ui->grpWaterfall != nullptr) {
        ui->grpWaterfall->setMinimumHeight(170);
        ui->grpWaterfall->setMaximumHeight(QWIDGETSIZE_MAX);
        ui->grpWaterfall->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }
    if (ui->grpWaterfall != nullptr) {
        ui->grpWaterfall->setProperty("cockpitUntitled", true);
        ui->grpWaterfall->setContentsMargins(0, 0, 0, 0);
    }
    if (ui->frameWaterfall != nullptr) {
        ui->frameWaterfall->setMinimumHeight(150);
        ui->frameWaterfall->setMaximumHeight(QWIDGETSIZE_MAX);
        ui->frameWaterfall->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        ui->frameWaterfall->setContentsMargins(0, 0, 0, 0);
        ui->frameWaterfall->setFrameShape(QFrame::NoFrame);
    }
    if (ui->waterfallVerticalLayout != nullptr) {
        ui->waterfallVerticalLayout->setContentsMargins(0, 0, 0, 0);
        ui->waterfallVerticalLayout->setSpacing(0);
    }
    if (ui->mainLeftVerticalLayout != nullptr) {
        ui->mainLeftVerticalLayout->setStretch(0, 4);
        ui->mainLeftVerticalLayout->setStretch(1, 1);
        ui->mainLeftVerticalLayout->setSpacing(3);
    }

    ui->progressAudioLevel->setRange(0, 100);
    ui->progressAudioLevel->setValue(0);

    ui->lblAudioLevelDb->setText("-inf dB");
    ui->lblEstimatedFrequency->setText(M3I18n::text(QStringLiteral("Freq: -- Hz")));
    ui->lblDecoderState->setText(M3I18n::text(QStringLiteral("Decoder: idle")));
    ui->lblAppStatus->setText(M3I18n::text(QStringLiteral("Idle")));

    setupBandSchedulerTab();

    populateWeatherFaxLinePresets();
    loadWeatherFaxSettingsToUi();
    loadSstvSettingsToUi();

    // Mode-specific DSP checkboxes live in the dedicated right-side DSP tab.

    if (ui->stkModeSettings != nullptr) {
        ui->stkModeSettings->setCurrentWidget(ui->pageFaxSettings);
    }

    setReceiverRunning(false);
    appendLog(QStringLiteral("CPU acceleration: %1").arg(M3Cpu::summary()));
    appendLog(M3Runtime::SystemResourceManager::instance().startupSummary());
}

void MainWindow::setupCustomWidgets()
{
    // User-controlled vertical space: skimmer text capacity follows plot height.
    auto *scopeSplitter = new QSplitter(Qt::Vertical, ui->mainLeftArea);
    scopeSplitter->setObjectName(QStringLiteral("monitorScopeSplitter"));
    scopeSplitter->setChildrenCollapsible(false);
    scopeSplitter->setHandleWidth(9);
    ui->mainLeftVerticalLayout->removeWidget(ui->grpImage);
    ui->mainLeftVerticalLayout->removeWidget(ui->grpWaterfall);
    scopeSplitter->addWidget(ui->grpImage);
    scopeSplitter->addWidget(ui->grpWaterfall);
    ui->mainLeftVerticalLayout->addWidget(scopeSplitter);
    ui->frameSstvImage->setMinimumHeight(120);
    scopeSplitter->setStretchFactor(0, 4);
    scopeSplitter->setStretchFactor(1, 1);
    scopeSplitter->setSizes({600, 220});
    scopeSplitter->handle(1)->setToolTip(uiText("scope_resize", "Drag up to enlarge the waterfall and show more skimmer characters."));
    QSettings scopeSettings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    const QByteArray scopeState = scopeSettings.value("UI/monitorScopeSplitter").toByteArray();
    if (!scopeState.isEmpty()) scopeSplitter->restoreState(scopeState);
    connect(scopeSplitter, &QSplitter::splitterMoved, this, [scopeSplitter] {
        QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
        settings.setValue("UI/monitorScopeSplitter", scopeSplitter->saveState());
    });

    QHBoxLayout *waterfallLayout = new QHBoxLayout(ui->frameWaterfall);
    waterfallLayout->setContentsMargins(0, 0, 0, 0);
    waterfallLayout->setSpacing(0);

    if (ui->progressAudioLevel != nullptr) {
        // Replaced by a compact LED-style VU meter beside the waterfall.
        ui->progressAudioLevel->setVisible(false);
        ui->progressAudioLevel->setMaximumWidth(0);
    }

    m_lblVuMeterDb = new QLabel(QStringLiteral("-inf dB"), ui->frameWaterfall);
    m_lblVuMeterDb->setVisible(false);
    m_lblVuMeterDb->setMaximumSize(0, 0);

    m_ledVuMeter = new LedVuMeterWidget(ui->frameWaterfall);
    m_ledVuMeter->setToolTip(uiText("audio_vu_meter_tooltip", "Input audio level. Green is safe, yellow is strong, red is near clipping."));
    waterfallLayout->addWidget(m_ledVuMeter, 0);

    m_waterfallWidget = new WaterfallWidget(ui->frameWaterfall);
    waterfallLayout->addWidget(m_waterfallWidget, 1);

    QVBoxLayout *displayLayout = new QVBoxLayout(ui->frameSstvImage);
    displayLayout->setContentsMargins(0, 0, 0, 0);
    displayLayout->setSpacing(0);

    m_mainDisplayStack = new QStackedWidget(ui->frameSstvImage);
    m_mainDisplayStack->setAutoFillBackground(false);
    m_mainDisplayStack->setStyleSheet(QString());
    displayLayout->addWidget(m_mainDisplayStack);

    m_imageDisplayPage = new QWidget(m_mainDisplayStack);
    QVBoxLayout *imageLayout = new QVBoxLayout(m_imageDisplayPage);
    imageLayout->setContentsMargins(0, 0, 0, 0);
    imageLayout->setSpacing(0);

    m_faxImageWidget = new FaxImageWidget(m_imageDisplayPage);
    imageLayout->addWidget(m_faxImageWidget);

    // v1.31/v1.42: SSTV is a QSO-bearing image mode and therefore gets the same
    // Qt Location / offline QSO map tab as the text/FT modes.  WEFAX is not a
    // QSO mode, so updateCentralDisplayForMode() removes the map tab and hides
    // the single-tab bar when MeteoFax/WEFAX is selected.
    m_imageDisplayPage = wrapTextDisplayPageWithMap(m_imageDisplayPage,
                                                    uiText("tab_sstv_image", "SSTV"),
                                                    QStringLiteral("SSTV"),
                                                    &m_sstvQsoMapWidget,
                                                    &m_imageDisplayTabs,
                                                    &m_sstvMapPage);
    setSstvQsoMapVisible(false);
    m_mainDisplayStack->addWidget(m_imageDisplayPage);

    if (ui->modeTabLayout != nullptr &&
        ui->tabModeSettings != nullptr &&
        ui->btnStartRx != nullptr &&
        ui->btnTxTone != nullptr) {
        QWidget *transportBar = new QWidget(ui->tabModeSettings);
        transportBar->setObjectName(QStringLiteral("transportBar"));
        m_sideTransportBar = transportBar;
        QHBoxLayout *transportLayout = new QHBoxLayout(transportBar);
        transportLayout->setContentsMargins(4, 4, 4, 4);
        transportLayout->setSpacing(6);

        ui->btnStartRx->setParent(transportBar);
        ui->btnStartRx->setVisible(true);
        ui->btnStartRx->setMinimumWidth(0);
        ui->btnStartRx->setMinimumHeight(30);
        ui->btnStartRx->setMaximumHeight(34);
        ui->btnStartRx->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

        ui->btnTxTone->setParent(transportBar);
        ui->btnTxTone->setVisible(true);
        ui->btnTxTone->setMinimumWidth(0);
        ui->btnTxTone->setMinimumHeight(30);
        ui->btnTxTone->setMaximumHeight(34);
        ui->btnTxTone->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

        // TX level: the digital gain of all TX audio, in dB as in JTDX (audio/TxLevel.h).
        // Remembered per band and mode, and per band for Tune.
        m_spinTxLevel = new QDoubleSpinBox(transportBar);
        m_spinTxLevel->setRange(TxLevel::DbMin, TxLevel::DbMax);
        m_spinTxLevel->setDecimals(1);
        m_spinTxLevel->setSingleStep(0.1);
        m_spinTxLevel->setSuffix(QStringLiteral(" dB"));
        m_spinTxLevel->setAlignment(Qt::AlignCenter);
        m_spinTxLevel->setAccelerated(true);
        m_spinTxLevel->setKeyboardTracking(false);
        m_spinTxLevel->setMinimumHeight(30);
        m_spinTxLevel->setMaximumHeight(34);
        m_spinTxLevel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        m_spinTxLevel->setToolTip(uiText("tx_level_tooltip", "TX level: digital gain of the transmitted audio, 0.0 dB = full scale. Sets the drive and so the RF power. Remembered for each band and mode; during Tune it sets the Tune level of the band."));
        m_spinTxLevel->setStatusTip(m_spinTxLevel->toolTip());
        m_txLevelSaveTimer.setSingleShot(true);
        m_txLevelSaveTimer.setInterval(1000);
        connect(&m_txLevelSaveTimer, &QTimer::timeout, this, &MainWindow::savePersistentSettings);
        connect(m_spinTxLevel, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                this, &MainWindow::handleTxLevelChanged);

        transportLayout->addWidget(ui->btnStartRx, 1);
        transportLayout->addWidget(ui->btnTxTone, 1);
        transportLayout->addWidget(m_spinTxLevel, 0);
        ui->modeTabLayout->insertWidget(0, transportBar, 0);
        restoreTxLevelForContext();

        // The TX button is red for exactly as long as the station transmits: rig PTT keyed (CAT readback) or TX audio
        // playback confirmed by the output (all PTT methods, also VOX). Updated on every such change and, as a
        // safety net, every 100 ms; the button is only touched when the state changes.
        auto *txIndicator = new QTimer(transportBar);
        txIndicator->setInterval(100);
        connect(txIndicator, &QTimer::timeout, this, [this]() { updateTxActiveIndicator(); });
        txIndicator->start();
    }

    if (ui->mainHorizontalSplitter != nullptr &&
        ui->sideTabWidget != nullptr) {
        const int sideIndex = ui->mainHorizontalSplitter->indexOf(ui->sideTabWidget);

        if (sideIndex >= 0) {
            QWidget *sideContainer = new QWidget(ui->mainHorizontalSplitter);
            // v1.18/v4.13ad: keep the side panel compact, but do not reserve a
            // separate global RX bar above the tabs.  RX/TX transport now lives
            // at the top of the Status tab, so all modes gain vertical room.
            // 0.5.1 keeps diagnostic Runtime Log access only in FT Mode.
            sideContainer->setMinimumWidth(280);
            sideContainer->setMaximumWidth(640);
            sideContainer->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);

            QVBoxLayout *sideLayout = new QVBoxLayout(sideContainer);
            sideLayout->setContentsMargins(0, 0, 0, 0);
            sideLayout->setSpacing(0);

            ui->sideTabWidget->setParent(nullptr);
            sideLayout->addWidget(ui->sideTabWidget, 1);

            ui->mainHorizontalSplitter->insertWidget(sideIndex, sideContainer);

            // Hidden side tabs (Contest, Status, Frequency ...) stay reachable
            // by Ctrl+Tab / Ctrl+PgDn in Qt; their page then showed without a
            // tab.  Move on to the next visible tab in the same direction.
            connect(ui->sideTabWidget, &QTabWidget::currentChanged, this, [this](int index) {
                QTabWidget *tabs = ui->sideTabWidget;
                QTabBar *bar = tabs->tabBar();
                const int n = tabs->count();
                if (index < 0 || n <= 0 || bar->isTabVisible(index)) { m_lastSideTabIndex = index; return; }
                const int step = (m_lastSideTabIndex >= 0 && ((index - m_lastSideTabIndex + n) % n) > n / 2) ? -1 : 1;
                for (int k = 1; k < n; ++k) {
                    const int next = ((index + step * k) % n + n) % n;
                    if (bar->isTabVisible(next)) { tabs->setCurrentIndex(next); return; }
                }
            });
        }
    }

    setupTextTerminalPages();
    setupRttyPage();
    setupBpsk31Page();
    setupMfskPage();
    setupCwPage();
    setupHellPage();
    setupRadioTelescopePage();
    setupMsk144Page();
    setupQ65Page();
    setupJs8Page();
    setupWsprPage();
    // Useful per-mode conditioning lives inside the relevant Mode pages.
    setupFt8Page();

    m_grpTxImage = new QGroupBox(QString(), ui->tabModeSettings);
    QGridLayout *txLayout = new QGridLayout(m_grpTxImage);
    txLayout->setContentsMargins(8, 8, 8, 8);
    txLayout->setHorizontalSpacing(6);
    txLayout->setVerticalSpacing(6);

    QLabel *txImageCaption = new QLabel("Image", m_grpTxImage);
    txImageCaption->setVisible(false);
    m_lblTxImageName = new QLabel("No TX image loaded", m_grpTxImage);
    m_lblTxImageName->setWordWrap(true);
    m_lblTxImageName->setVisible(false);

    QLabel *txModeCaption = new QLabel("TX mode", m_grpTxImage);
    txModeCaption->setVisible(false);
    m_lblTxMode = new QLabel("--", m_grpTxImage);
    m_lblTxMode->setWordWrap(true);
    m_lblTxMode->setVisible(false);

    m_lblSstvTxPreview = new QLabel(m_grpTxImage);
    m_lblSstvTxPreview->setMinimumSize(220, 110);
    m_lblSstvTxPreview->setMaximumHeight(145);
    m_lblSstvTxPreview->setFrameShape(QFrame::StyledPanel);
    m_lblSstvTxPreview->setAlignment(Qt::AlignCenter);
    m_lblSstvTxPreview->setText(M3I18n::text(QStringLiteral("SSTV preview")));

    m_progressTx = new QProgressBar(m_grpTxImage);
    m_progressTx->setRange(0, 100);
    m_progressTx->setValue(0);
    m_progressTx->setTextVisible(true);

    m_btnLoadTxImage = new QPushButton("Load image...", m_grpTxImage);
    m_btnSstvEditor = new QPushButton("Open SSTV editor...", m_grpTxImage);
    m_btnStartImageTx = new QPushButton("Start image TX", m_grpTxImage);
    m_btnStopImageTx = new QPushButton("Stop TX", m_grpTxImage);
    m_btnStopImageTx->setEnabled(false);

    m_editSstvTxCall = new QLineEdit(m_grpTxImage);
    m_editSstvTxName = new QLineEdit(m_grpTxImage);
    m_editSstvTxQth = new QLineEdit(m_grpTxImage);
    m_editSstvTxReport = new QLineEdit(m_grpTxImage);
    m_editSstvTxCall->setPlaceholderText(M3I18n::placeholder(QStringLiteral("Callsign")));
    m_editSstvTxName->setPlaceholderText(M3I18n::placeholder(QStringLiteral("Name")));
    m_editSstvTxQth->setPlaceholderText(M3I18n::placeholder(QStringLiteral("QTH")));
    m_editSstvTxReport->setPlaceholderText(M3I18n::placeholder(QStringLiteral("Report / note")));

    Q_UNUSED(txImageCaption);
    Q_UNUSED(txModeCaption);
    auto *imageButtons = new QVBoxLayout;
    imageButtons->addWidget(m_btnLoadTxImage);
    imageButtons->addWidget(m_btnSstvEditor);
    txLayout->addLayout(imageButtons, 0, 0, 1, 3);
    txLayout->addWidget(m_lblSstvTxPreview, 1, 0, 1, 3);
    m_lblSstvTxCall = new QLabel("Call", m_grpTxImage);
    m_lblSstvTxName = new QLabel("Name", m_grpTxImage);
    m_lblSstvTxQth = new QLabel("QTH", m_grpTxImage);
    m_lblSstvTxInfo = new QLabel("Info", m_grpTxImage);
    txLayout->addWidget(m_lblSstvTxCall, 2, 0);
    txLayout->addWidget(m_editSstvTxCall, 2, 1, 1, 2);
    txLayout->addWidget(m_lblSstvTxName, 3, 0);
    txLayout->addWidget(m_editSstvTxName, 3, 1, 1, 2);
    txLayout->addWidget(m_lblSstvTxQth, 4, 0);
    txLayout->addWidget(m_editSstvTxQth, 4, 1, 1, 2);
    txLayout->addWidget(m_lblSstvTxInfo, 5, 0);
    txLayout->addWidget(m_editSstvTxReport, 5, 1, 1, 2);
    txLayout->addWidget(m_progressTx, 6, 0, 1, 3);
    txLayout->addWidget(m_btnStartImageTx, 7, 0, 1, 2);
    txLayout->addWidget(m_btnStopImageTx, 7, 2);
    txLayout->setColumnStretch(1, 1);

    ui->modeTabLayout->addWidget(m_grpTxImage);

    m_btnFaxForceRx = new QPushButton(uiText("button.forceWefaxRx", "Force WEFAX RX now"), ui->grpFaxSettings);
    m_btnFaxForceRx->setMinimumHeight(34);
    m_btnFaxForceRx->setToolTip(uiText("tooltip.forceWefaxRx", "Start live RX and force MeteoFax to receive immediately, bypassing APT start/phasing wait."));
    if (ui->faxSettingsGridLayout != nullptr) {
        ui->faxSettingsGridLayout->addWidget(m_btnFaxForceRx, 24, 0, 1, 2);
    }

    // Operating: image actions (analyse, zoom, reset, save, force RX).  The
    // receiver parameters stay in grpFaxSettings -> Parameters tab.
    if (ui->pageFaxSettings != nullptr && ui->pageFaxSettings->layout() != nullptr) {
        auto *faxOpGroup = new QGroupBox(QStringLiteral("MeteoFax"), ui->pageFaxSettings);
        auto *opLayout = new QVBoxLayout(faxOpGroup);
        opLayout->setContentsMargins(8, 8, 8, 8);
        opLayout->setSpacing(6);
        auto *zoomRow = new QHBoxLayout();
        for (QPushButton *b : {ui->btnFaxZoomFit, ui->btnFaxZoom100, ui->btnFaxZoomOut, ui->btnFaxZoomIn})
            if (b != nullptr) zoomRow->addWidget(b);
        for (QWidget *w : {static_cast<QWidget *>(ui->btnFaxAnalyzeWav), static_cast<QWidget *>(nullptr)})
            if (w != nullptr) opLayout->addWidget(w);
        opLayout->addLayout(zoomRow);
        // Line start: a missed phasing leaves the margin inside the picture;
        // rotating every row moves it back to the edge (also a finished image).
        auto *lineStartRow = new QHBoxLayout();
        auto *lblLineStart = new QLabel(uiText("wefax_line_start", "Line start"), faxOpGroup);
        m_spinFaxLineStart = new QSpinBox(faxOpGroup);
        m_spinFaxLineStart->setRange(0, 9999);
        m_spinFaxLineStart->setSuffix(QStringLiteral(" px"));
        m_spinFaxLineStart->setSpecialValueText(uiText("wefax_line_start_received", "as received"));
        auto *btnLineStartReset = new QPushButton(QStringLiteral("0"), faxOpGroup);
        btnLineStartReset->setMaximumWidth(40);
        lineStartRow->addWidget(lblLineStart);
        lineStartRow->addWidget(m_spinFaxLineStart, 1);
        lineStartRow->addWidget(btnLineStartReset);
        opLayout->addLayout(lineStartRow);
        auto *lblLineStartHint = new QLabel(uiText("wefax_line_start_hint", "Shift+click in the image: that column becomes the left edge (e.g. the edge of the phasing bar)."), faxOpGroup);
        lblLineStartHint->setWordWrap(true);
        opLayout->addWidget(lblLineStartHint);
        const QString lineStartHelp = uiText("wefax_line_start_help", "Moves all rows of the WEFAX image horizontally (wrapping around), also a completed image. Display, PNG save and auto-save use it; 0 restores the received phase.");
        m_spinFaxLineStart->setToolTip(lineStartHelp);
        lblLineStart->setToolTip(lineStartHelp);
        connect(btnLineStartReset, &QPushButton::clicked, m_spinFaxLineStart, [this] { m_spinFaxLineStart->setValue(0); });
        connect(m_spinFaxLineStart, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int px) {
            if (m_faxImageWidget != nullptr && ui->cmbMode->currentText() == WeatherFaxDecoder::modeName())
                m_faxImageWidget->setLineStartOffset(px);
        });
        if (m_faxImageWidget != nullptr) {
            connect(m_faxImageWidget, &FaxImageWidget::lineStartPicked, this, [this](int x) {
                if (ui->cmbMode->currentText() != WeatherFaxDecoder::modeName()) return;
                m_spinFaxLineStart->setValue(x);
                appendLog(uiText("wefax_line_start_log", "MeteoFax: line start set to %1 px.").arg(x));
            });
        }
        for (QWidget *w : {static_cast<QWidget *>(ui->lblFaxZoomStatus), static_cast<QWidget *>(ui->btnFaxResetImage),
                           static_cast<QWidget *>(ui->btnFaxSaveImage), static_cast<QWidget *>(m_btnFaxForceRx)})
            if (w != nullptr) opLayout->addWidget(w);
        if (ui->lineFaxZoomSection != nullptr) ui->lineFaxZoomSection->hide();
        if (ui->lineFaxFileSection != nullptr) ui->lineFaxFileSection->hide();
        if (auto *pageLayout = qobject_cast<QBoxLayout *>(ui->pageFaxSettings->layout()))
            pageLayout->insertWidget(0, faxOpGroup);
        ui->grpFaxSettings->setProperty("modeSetup", true);
    }

    m_chkSstvAutoVis=new QCheckBox(uiText("text.auto_mode_vis", "Auto mode (VIS)"),ui->grpSstvSettings);
    m_chkSstvAutoVis->setObjectName("sstvAutoVis");
    m_chkSstvAutoVis->setChecked(m_settings.sstvAutoVis);
    if (auto *grid=qobject_cast<QGridLayout*>(ui->grpSstvSettings->layout()))
        grid->addWidget(m_chkSstvAutoVis,grid->rowCount(),0,1,2);
    connect(m_chkSstvAutoVis,&QCheckBox::toggled,this,[this](bool enabled){
        m_settings.sstvAutoVis=enabled;
        invokeRxDecoder(m_sstvDecoder,&SstvDecoder::setAutoVisEnabled,enabled);savePersistentSettings();
    });
    connect(m_sstvDecoder,&SstvDecoder::modeDetected,this,[this](const QString &mode){
        if(m_shutdownInProgress || m_runtimeShutdownComplete)return;
        const QSignalBlocker block(ui->cmbSstvMode);
        const int index=ui->cmbSstvMode->findText(mode);
        if(index>=0)ui->cmbSstvMode->setCurrentIndex(index);
        m_settings.sstvMode=mode;applySstvSettings();updateSstvTxPreparedImage();
        appendLog("SSTV VIS: "+mode);
    },Qt::QueuedConnection);
    m_btnSstvAdjust=new QToolButton(ui->grpSstvSettings);
    m_btnSstvAdjust->setObjectName("sstvAdjustImage");
    m_btnSstvAdjust->setText(uiText("sstv_adjust_image", "Adjust received image"));
    m_btnSstvAdjust->setCheckable(true);m_btnSstvAdjust->setArrowType(Qt::RightArrow);
    m_btnSstvAdjust->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_grpSstvAdjust=new QGroupBox(ui->grpSstvSettings);
    m_grpSstvAdjust->setObjectName("sstvImageAdjustments");
    auto *adjust=new QGridLayout(m_grpSstvAdjust);
    adjust->setVerticalSpacing(6);adjust->setColumnStretch(1,1);
    adjust->setSizeConstraint(QLayout::SetMinimumSize);
    m_grpSstvAdjust->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Minimum);
    for(QWidget *control : QList<QWidget*>{ui->lblSstvHorizontalShift,ui->spinSstvHorizontalShift,
        ui->lblSstvRedShift,ui->spinSstvRedShift,ui->lblSstvBlueShift,ui->spinSstvBlueShift})
        ui->sstvSettingsGridLayout->removeWidget(control);
    adjust->addWidget(ui->lblSstvHorizontalShift,0,0);adjust->addWidget(ui->spinSstvHorizontalShift,0,1);
    adjust->addWidget(ui->lblSstvRedShift,1,0);adjust->addWidget(ui->spinSstvRedShift,1,1);
    adjust->addWidget(ui->lblSstvBlueShift,2,0);adjust->addWidget(ui->spinSstvBlueShift,2,1);
    ui->spinSstvHorizontalShift->setRange(-800,800);
    ui->spinSstvHorizontalShift->setSingleStep(1);
    ui->spinSstvRedShift->setRange(-266,266);ui->spinSstvBlueShift->setRange(-266,266);
    m_btnSstvClearAdjust=new QPushButton(uiText("sstv_clear_adjust", "Reset adjustments"),m_grpSstvAdjust);
    m_btnSstvClearAdjust->setObjectName("sstvClearAdjustments");
    m_btnSstvClearAdjust->setMinimumHeight(28);
    adjust->addWidget(m_btnSstvClearAdjust,3,0,1,2);
    m_btnSstvForceRx = new QPushButton(uiText("sstv_start_free_run", "Start RX without synchronization"),m_grpSstvAdjust);
    m_btnSstvForceRx->setMinimumHeight(28);
    adjust->addWidget(m_btnSstvForceRx,4,0,1,2);
    m_lblSstvManualHelp=new QLabel(uiText("sstv_free_run_help", "Restarts the image and disables VIS and line sync."),m_grpSstvAdjust);
    m_lblSstvManualHelp->setWordWrap(true);
    m_lblSstvManualHelp->setMinimumHeight(m_lblSstvManualHelp->fontMetrics().lineSpacing()*3);
    adjust->addWidget(m_lblSstvManualHelp,5,0,1,2);
    const int row=ui->sstvSettingsGridLayout->rowCount();
    ui->sstvSettingsGridLayout->addWidget(m_btnSstvAdjust,row,0,1,3);
    ui->sstvSettingsGridLayout->addWidget(m_grpSstvAdjust,row+1,0,1,3);
    m_grpSstvAdjust->hide();
    connect(m_btnSstvAdjust,&QToolButton::toggled,this,[this](bool open){
        m_grpSstvAdjust->setVisible(open);m_btnSstvAdjust->setArrowType(open?Qt::DownArrow:Qt::RightArrow);
    });
    connect(m_btnSstvClearAdjust,&QPushButton::clicked,this,[this]{
        const QSignalBlocker h(ui->spinSstvHorizontalShift),r(ui->spinSstvRedShift),b(ui->spinSstvBlueShift);
        ui->spinSstvHorizontalShift->setValue(0);ui->spinSstvRedShift->setValue(0);ui->spinSstvBlueShift->setValue(0);
        applySstvSettings();
    });

    m_sstvImageArchive=new SstvImageArchive(this);
    if(m_settings.sstvOutputFolder.isEmpty()) {
        QString pictures=QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
        if(pictures.isEmpty())pictures=QDir::homePath();
        m_settings.sstvOutputFolder=QDir(pictures).filePath(QStringLiteral("MultiModeModem/SSTV"));
    }
    m_sstvImageArchive->configure(m_settings.sstvAutoSave,m_settings.sstvOutputFolder);
    auto *archiveControls=new QWidget(ui->grpSstvSettings);
    auto *archiveLayout=new QGridLayout(archiveControls);
    archiveLayout->setContentsMargins(0,6,0,0);archiveLayout->setColumnStretch(0,1);
    m_chkSstvAutoSave=new QCheckBox(uiText("sstv_auto_save", "Automatically save received images"),archiveControls);
    m_chkSstvAutoSave->setObjectName("sstvAutoSave");m_chkSstvAutoSave->setChecked(m_settings.sstvAutoSave);
    m_editSstvOutputFolder=new QLineEdit(m_settings.sstvOutputFolder,archiveControls);
    m_editSstvOutputFolder->setObjectName("sstvOutputFolder");m_editSstvOutputFolder->setReadOnly(true);
    m_editSstvOutputFolder->setToolTip(m_settings.sstvOutputFolder);
    m_btnSstvBrowseFolder=new QPushButton(QStringLiteral("..."),archiveControls);
    m_btnSstvBrowseFolder->setObjectName("sstvBrowseFolder");m_btnSstvBrowseFolder->setMaximumWidth(36);
    m_btnSstvBrowseFolder->setToolTip(uiText("sstv_choose_folder", "Choose received-image folder"));
    m_btnSstvOpenFolder=new QPushButton(uiText("sstv_open_folder", "Open received-image folder"),archiveControls);
    m_btnSstvOpenFolder->setObjectName("sstvOpenFolder");
    m_lblSstvArchiveStatus=new QLabel(uiText("sstv_save_off", "Automatic saving is off."),archiveControls);
    m_lblSstvArchiveStatus->setObjectName("sstvArchiveStatus");m_lblSstvArchiveStatus->setWordWrap(true);
    m_lblSstvArchiveStatus->setTextFormat(Qt::PlainText);
    m_lblSstvArchiveStatus->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Minimum);
    refreshSstvArchiveStatus();
    archiveLayout->addWidget(m_chkSstvAutoSave,0,0,1,2);
    archiveLayout->addWidget(m_editSstvOutputFolder,1,0);archiveLayout->addWidget(m_btnSstvBrowseFolder,1,1);
    archiveLayout->addWidget(m_btnSstvOpenFolder,2,0,1,2);archiveLayout->addWidget(m_lblSstvArchiveStatus,3,0,1,2);
    ui->sstvSettingsGridLayout->addWidget(archiveControls,ui->sstvSettingsGridLayout->rowCount(),0,1,3);
    connect(m_chkSstvAutoSave,&QCheckBox::toggled,this,[this](bool enabled){
        m_settings.sstvAutoSave=enabled;m_sstvImageArchive->configure(enabled,m_settings.sstvOutputFolder);
        m_sstvArchiveStatus=0;refreshSstvArchiveStatus();
        savePersistentSettings();
    });
    connect(m_btnSstvBrowseFolder,&QPushButton::clicked,this,&MainWindow::browseSstvOutputFolder);
    connect(m_btnSstvOpenFolder,&QPushButton::clicked,this,&MainWindow::openSstvOutputFolder);
    connect(m_sstvImageArchive,&SstvImageArchive::saveQueued,this,[this]{
        if(!m_shutdownInProgress){m_sstvArchiveStatus=1;refreshSstvArchiveStatus();}
    });
    connect(m_sstvImageArchive,&SstvImageArchive::imageSaved,this,[this](const QString &path){
        if(m_runtimeShutdownComplete || m_shutdownInProgress)return;
        m_sstvArchiveStatus=2;m_sstvArchiveDetail=path;refreshSstvArchiveStatus();
        appendLog(QStringLiteral("SSTV auto-save: ")+path);
    });
    connect(m_sstvImageArchive,&SstvImageArchive::saveFailed,this,[this](const QString &error){
        if(m_runtimeShutdownComplete || m_shutdownInProgress)return;
        m_sstvArchiveStatus=3;m_sstvArchiveDetail=error;refreshSstvArchiveStatus();
        appendLog(QStringLiteral("SSTV auto-save failed: ")+error);
    });

    // Keep the right-side tabs compact: Status holds live receiver/waterfall/clock
    // information, Mode contains only mode-specific controls.
    if (ui->grpLog != nullptr) {
        if (ui->statusTabLayout != nullptr) {
            ui->statusTabLayout->removeWidget(ui->grpLog);
        }
        ui->grpLog->setVisible(false);
        ui->grpLog->setMaximumHeight(0);
    }

    if (ui->statusTabLayout != nullptr) {
        ui->statusTabLayout->setAlignment(Qt::AlignTop);
        ui->statusTabLayout->setContentsMargins(8, 8, 8, 8);
        ui->statusTabLayout->setSpacing(12);
        m_lblRigFrequency = new QLabel(this);
        m_lblRigFrequency->setWordWrap(true);
        ui->statusTabLayout->insertWidget(0, m_lblRigFrequency);
        // Radio mode on TX, the same setting as in the rig settings; shown next to the RX mode and switchable here.
        m_rigTxModeRow = new QWidget(this);
        auto *txModeLayout = new QHBoxLayout(m_rigTxModeRow);
        txModeLayout->setContentsMargins(0, 0, 0, 0);
        m_lblRigRxMode = new QLabel(m_rigTxModeRow);
        m_lblRigRxMode->setObjectName(QStringLiteral("rigRxMode"));
        txModeLayout->addWidget(m_lblRigRxMode);
        auto *txModeLabel = new QLabel(uiText("rig_tx_mode", "TX mode") + QStringLiteral(":"), m_rigTxModeRow);
        txModeLabel->setObjectName(QStringLiteral("rigTxModeLabel"));
        m_cmbRigTxMode = new QComboBox(m_rigTxModeRow);
        m_cmbRigTxMode->setObjectName(QStringLiteral("rigTxMode"));
        m_cmbRigTxMode->addItem(uiText("rig_tx_mode_keep", "Unchanged"), QStringLiteral("default"));
        m_cmbRigTxMode->addItem(QStringLiteral("USB"), QStringLiteral("usb"));
        m_cmbRigTxMode->addItem(QStringLiteral("Data/Pkt"), QStringLiteral("data_pkt"));
        m_cmbRigTxMode->setToolTip(uiText("rig_tx_mode_tip", "Radio mode during TX (as Radio mode on TX in the rig settings). Unchanged: the radio stays in its current mode. USB or Data/Pkt: CAT sets this mode for the transmission and restores the previous mode afterwards. Locked while transmitting."));
        txModeLabel->setBuddy(m_cmbRigTxMode);
        txModeLayout->addWidget(txModeLabel);
        txModeLayout->addWidget(m_cmbRigTxMode);
        txModeLayout->addStretch(1);
        // Shown in the rig readout of the Frequency area (updateRigReadout); the Status tab is hidden (U-018).
        connect(m_cmbRigTxMode, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) {
            const QString route = m_cmbRigTxMode->currentData().toString();
            if (route.isEmpty() || route == m_settings.hamlibTxAudioRoute) return;
            if (m_txRunning || m_txPreparationPending || m_ftTxWorkerRunning || m_lastRigPttOn || m_pendingFt8PttKeyed) {
                updateRigControlStatusUi();   // back to the active value: never change the mode under a running TX
                return;
            }
            m_settings.hamlibTxAudioRoute = route;
            m_settings.save();
            if (m_rigController != nullptr)
                QMetaObject::invokeMethod(m_rigController, "setTxAudioRoute", Qt::QueuedConnection, Q_ARG(QString, route));
            appendLog(uiText("rig_tx_mode_log", "Radio mode on TX: %1").arg(m_cmbRigTxMode->currentText()));
            updateRigControlStatusUi();
        });
    }
    if (ui->grpStatusMeters != nullptr) {
        // The old Status page duplicated information and consumed too much space.
        // Audio level is now the vertical VU meter beside the waterfall.
        ui->grpStatusMeters->setVisible(false);
        ui->grpStatusMeters->setMaximumHeight(0);
    }
    if (ui->statusGridLayout != nullptr) {
        ui->statusGridLayout->setContentsMargins(14, 16, 14, 16);
        ui->statusGridLayout->setHorizontalSpacing(14);
        ui->statusGridLayout->setVerticalSpacing(14);
        for (int r = 0; r < 4; ++r) {
            ui->statusGridLayout->setRowStretch(r, 0);
            ui->statusGridLayout->setRowMinimumHeight(r, 30);
        }
        ui->statusGridLayout->setColumnStretch(0, 0);
        ui->statusGridLayout->setColumnStretch(1, 1);
    }
    const QList<QLabel *> statusLabels = {
        ui->lblAudioLevel,
        ui->lblAudioLevelCaption,
        ui->lblAudioLevelDb,
        ui->lblEstimatedFrequencyCaption,
        ui->lblEstimatedFrequency,
        ui->lblDecoderStateCaption,
        ui->lblDecoderState
    };
    for (QLabel *label : statusLabels) {
        if (label == nullptr) {
            continue;
        }
        label->setMinimumHeight(28);
        label->setAlignment(Qt::AlignVCenter | (label == ui->lblDecoderState ? Qt::AlignLeft : Qt::AlignLeft));
    }
    if (ui->lblDecoderState != nullptr) {
        ui->lblDecoderState->setWordWrap(false);
        ui->lblDecoderState->setMinimumWidth(260);
        ui->lblDecoderState->setToolTip(ui->lblDecoderState->text());
    }
    if (ui->progressAudioLevel != nullptr) {
        ui->progressAudioLevel->setMinimumHeight(120);
        ui->progressAudioLevel->setMaximumHeight(QWIDGETSIZE_MAX);
    }

    if (ui->modeTabLayout != nullptr && ui->stkModeSettings != nullptr && ui->stkModeSettings->parentWidget() != ui->tabModeSettings) {
        ui->stkModeSettings->setParent(ui->tabModeSettings);
        ui->modeTabLayout->insertWidget(0, ui->stkModeSettings, 1);
    }

    if (ui->modeTabLayout != nullptr && m_grpTxImage != nullptr && m_grpTxImage->parentWidget() != ui->tabModeSettings) {
        m_grpTxImage->setParent(ui->tabModeSettings);
        ui->modeTabLayout->addWidget(m_grpTxImage);
    }

    // Status tab cleanup: do not create the old Rig/CAT diagnostic block here.
    // CAT/PTT diagnostics remain in Settings and the FT runtime log when needed.

    // Runtime log: Help menu (setupHelpMenu), not in the side panel.

    m_settings.waterfallColorScalePercent = 80;
    m_settings.waterfallPalette = QStringLiteral("m3");
    if (m_waterfallWidget != nullptr) {
        m_waterfallWidget->setColorScalePercent(80);
        m_waterfallWidget->setPaletteName(QStringLiteral("m3"));
    }

    if (ui->statusTabLayout != nullptr) {
        ui->statusTabLayout->addStretch(1);
    }

    if (ui->sideTabWidget != nullptr) {
        ui->sideTabWidget->setMinimumWidth(280);
        ui->sideTabWidget->setMaximumWidth(640);
        ui->sideTabWidget->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
        // Keep the native platform tab look.  Expanding tabs make Stato/Modo/Time
        // reach the right edge of the side panel instead of floating at the left.
        ui->sideTabWidget->setStyleSheet(QString());
        if (ui->sideTabWidget->tabBar() != nullptr) {
            ui->sideTabWidget->tabBar()->show();
            ui->sideTabWidget->tabBar()->setUsesScrollButtons(false);
            ui->sideTabWidget->tabBar()->setExpanding(true);
        }
        if (ui->tabModeSettings != nullptr) {
            const int modeTabIndex = ui->sideTabWidget->indexOf(ui->tabModeSettings);
            if (modeTabIndex >= 0) {
                ui->sideTabWidget->setTabText(modeTabIndex, uiText("tab_operating", "Operating"));
                ui->sideTabWidget->setCurrentIndex(modeTabIndex);
            }
        }
        if (ui->tabStatus != nullptr && ui->sideTabWidget->tabBar() != nullptr) {
            const int statusIndex = ui->sideTabWidget->indexOf(ui->tabStatus);
            if (statusIndex >= 0) {
                ui->sideTabWidget->tabBar()->setTabVisible(statusIndex, false);
            }
        }
    }
}

QWidget *MainWindow::wrapTextDisplayPageWithMap(QWidget *mainPage,
                                                const QString &mainTabTitle,
                                                const QString &modeFilter,
                                                QsoMapWidget **mapOut,
                                                QTabWidget **tabsOut,
                                                QWidget **mapPageOut)
{
    if (mainPage == nullptr) {
        return nullptr;
    }

    QTabWidget *tabs = new QTabWidget(m_mainDisplayStack);
    tabs->setDocumentMode(false);
    tabs->setTabPosition(QTabWidget::North);
    // Keep native platform tab styling; the map/image page itself owns its background.
    tabs->setStyleSheet(QString());
    if (tabs->tabBar() != nullptr) {
        tabs->tabBar()->setExpanding(false);
    }

    mainPage->setParent(tabs);
    tabs->addTab(mainPage, mainTabTitle.isEmpty() ? uiText("tab_activity", "Activity") : mainTabTitle);

    QWidget *mapPage = new QWidget(tabs);
    mapPage->setAutoFillBackground(false);
    mapPage->setObjectName(QStringLiteral("qsoMapPage"));
    QVBoxLayout *outer = new QVBoxLayout(mapPage);
    outer->setContentsMargins(8, 8, 8, 8);
    outer->setSpacing(6);

    QsoMapWidget *map = new QsoMapWidget(mapPage);
    map->setAutoFillBackground(false);
    map->setObjectName(QStringLiteral("qsoMapCanvas"));

    map->setTextTranslator([this](const QString &source) {
        return uiTextFromSource(QStringLiteral("text"), source);
    });
    map->setModeFilter(modeFilter);
    map->setHomeGrid(m_settings.textMyLocator);
    map->setRecords(m_logbook.records());
    outer->addWidget(map->createControls(mapPage));
    outer->addWidget(map, 1);
    tabs->addTab(mapPage, uiText("qso_map_tab", "QSO map"));

    m_qsoMapWidgets.append(map);
    if (mapOut != nullptr) {
        *mapOut = map;
    }
    if (tabsOut != nullptr) {
        *tabsOut = tabs;
    }
    if (mapPageOut != nullptr) {
        *mapPageOut = mapPage;
    }
    return tabs;
}

QWidget *MainWindow::createTextTerminalPage(const QString &title,
                                            QPlainTextEdit **rxTerminal,
                                            QPlainTextEdit **txInput,
                                            QPushButton **clearRxButton,
                                            QPushButton **loadTextButton,
                                            QPushButton **clearInputButton,
                                            QPushButton **sendButton,
                                            QList<QPushButton *> *macroButtons,
                                            QsoFormWidgets **qsoForm)
{
    QWidget *page = new QWidget(m_mainDisplayStack);
    page->setAutoFillBackground(false);
    page->setStyleSheet(
        "QPlainTextEdit {"
        " padding: 4px;"
        " font-family: DejaVu Sans Mono, Consolas, monospace;"
        " font-size: 9pt;"
        "}"
        "QPushButton {"
        " padding: 3px 7px;"
        " min-height: 24px;"
        " font-size: 9pt;"
        "}"
        "QLabel {"
        " font-size: 9pt;"
        "}"
        );

    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(5);

    QLabel *caption = new QLabel(title, page);
    caption->setStyleSheet("font-weight: 500; font-size: 9pt;");

    *rxTerminal = new QPlainTextEdit(page);
    (*rxTerminal)->setReadOnly(true);
    (*rxTerminal)->setMaximumBlockCount(2500);
    (*rxTerminal)->setPlaceholderText(M3I18n::placeholder(QStringLiteral("Received and transmitted text appears here.")));
    (*rxTerminal)->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    (*rxTerminal)->setMinimumHeight(190);
    installRxTextContextMenu(*rxTerminal);

    QWidget *qsoPanel = createQsoFormPanel(page, title.section(' ', 0, 0), qsoForm);

    QGridLayout *macroLayout = new QGridLayout();
    macroLayout->setContentsMargins(0, 0, 0, 0);
    macroLayout->setHorizontalSpacing(4);
    macroLayout->setVerticalSpacing(4);

    if (macroButtons != nullptr) {
        macroButtons->clear();
        for (int i = 0; i < 6; ++i) {
            QPushButton *button = new QPushButton(QString("Macro %1").arg(i + 1), page);
            button->setMinimumHeight(26);
            button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            macroButtons->append(button);
            macroLayout->addWidget(button, i / 6, i % 6);
        }
    }

    QHBoxLayout *inputLayout = new QHBoxLayout();
    inputLayout->setContentsMargins(0, 0, 0, 0);
    inputLayout->setSpacing(6);

    *txInput = new QPlainTextEdit(page);
    (*txInput)->setMinimumHeight(50);
    (*txInput)->setMaximumHeight(68);
    (*txInput)->setPlaceholderText(M3I18n::placeholder(QStringLiteral("Type text to transmit, then press ➤.")));
    (*txInput)->setLineWrapMode(QPlainTextEdit::WidgetWidth);

    *sendButton = new QPushButton(QString::fromUtf8("➤"), page);
    (*sendButton)->setMinimumWidth(52);
    (*sendButton)->setMinimumHeight(50);
    (*sendButton)->setToolTip(M3I18n::text(QStringLiteral("Transmit the text typed in the input box.")));

    inputLayout->addWidget(*txInput, 1);
    inputLayout->addWidget(*sendButton);

    /*
     * The old text-mode utility row (Clear terminal / Load text... / Clear
     * input) consumed a full strip of vertical space in the central work area.
     * Keep the buttons allocated for older signal/slot code paths and future
     * context-menu actions, but do not add them to the visible layout.
     */
    *clearRxButton = new QPushButton("Clear terminal", page);
    *loadTextButton = new QPushButton("Load text...", page);
    *clearInputButton = new QPushButton("Clear input", page);
    (*clearRxButton)->hide();
    (*loadTextButton)->hide();
    (*clearInputButton)->hide();

    layout->addWidget(caption);
    layout->addWidget(*rxTerminal, 1);
    // QSO logging fields belong in the right-side Mode tab, not inside the
    // central RX/TX work area.  Keep the form object alive here; each mode
    // setup page reparents it into its compact Mode panel.
    qsoPanel->setVisible(false);
    layout->addLayout(macroLayout);
    layout->addLayout(inputLayout);

    return page;
}

QWidget *MainWindow::createCwTerminalPage()
{
    QWidget *page = new QWidget(m_mainDisplayStack);
    page->setAutoFillBackground(false);
    page->setStyleSheet(QStringLiteral(
        "QPlainTextEdit { padding: 4px; font-family: DejaVu Sans Mono, Consolas, monospace; font-size: 9pt; }"
        "QPushButton { padding: 3px 7px; min-height: 24px; font-size: 9pt; }"
        "QLabel { font-size: 9pt; }"));

    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(5);

    m_lblCwReceptionTitle = new QLabel(uiText("cw_reception", "CW reception"), page);
    m_lblCwReceptionTitle->setStyleSheet(QStringLiteral("font-weight: 600; font-size: 9pt;"));
    layout->addWidget(m_lblCwReceptionTitle);

    QSplitter *splitter = new QSplitter(Qt::Horizontal, page);
    splitter->setChildrenCollapsible(false);
    splitter->setHandleWidth(5);

    const auto makeReceiverPanel = [this, splitter](bool primary) {
        QFrame *panel = new QFrame(splitter);
        panel->setFrameShape(QFrame::StyledPanel);
        panel->setProperty("cockpitPanel", true);
        panel->setObjectName(primary ? QStringLiteral("cwRxAPanel") : QStringLiteral("cwRxBPanel"));

        QVBoxLayout *panelLayout = new QVBoxLayout(panel);
        panelLayout->setContentsMargins(6, 5, 6, 6);
        panelLayout->setSpacing(4);

        QHBoxLayout *header = new QHBoxLayout();
        header->setContentsMargins(0, 0, 0, 0);
        header->setSpacing(6);

        QLabel *title = new QLabel(panel);
        title->setObjectName(primary ? QStringLiteral("cwRxATitle") : QStringLiteral("cwRxBTitle"));
        title->setStyleSheet(QStringLiteral("font-weight: 700;"));
        M3Ui::setSemanticRole(title,
                                    primary ? QStringLiteral("rxPrimary")
                                            : QStringLiteral("rxSecondary"));
        QPushButton *clearButton = new QPushButton(panel);
        clearButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        clearButton->setMinimumWidth(92);

        QPlainTextEdit *terminal = new QPlainTextEdit(panel);
        terminal->setReadOnly(true);
        terminal->setMaximumBlockCount(2500);
        terminal->setLineWrapMode(QPlainTextEdit::WidgetWidth);
        terminal->setMinimumHeight(150);
        installRxTextContextMenu(terminal);

        header->addWidget(title);
        header->addStretch(1);
        header->addWidget(clearButton);
        panelLayout->addLayout(header);
        panelLayout->addWidget(terminal, 1);

        if (primary) {
            m_lblCwRxATitle = title;
            m_btnCwClearRx = clearButton;
            m_txtCwRx = terminal;
        } else {
            m_lblCwRxBTitle = title;
            m_btnCwClearRxB = clearButton;
            m_txtCwRxB = terminal;
        }
        return panel;
    };

    splitter->addWidget(makeReceiverPanel(true));
    splitter->addWidget(makeReceiverPanel(false));
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes(QList<int>() << 500 << 500);
    layout->addWidget(splitter, 1);

    QWidget *qsoPanel = createQsoFormPanel(page, QStringLiteral("CW"), &m_cwQsoForm);
    qsoPanel->setVisible(false);

    // Keep the CW operator surface aligned with RTTY: six macro buttons are
    // always available immediately above the TX editor. Outside Contest they
    // use the operator's standard text macros; with CW Contest enabled the
    // same six buttons mirror the active cw_rules contest macros.
    QGridLayout *macroLayout = new QGridLayout();
    macroLayout->setContentsMargins(0, 0, 0, 0);
    macroLayout->setHorizontalSpacing(4);
    macroLayout->setVerticalSpacing(4);
    m_cwMacroButtons.clear();
    for (int i = 0; i < 6; ++i) {
        QPushButton *button = new QPushButton(QStringLiteral("Macro %1").arg(i + 1), page);
        button->setMinimumHeight(26);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        m_cwMacroButtons.append(button);
        macroLayout->addWidget(button, i / 6, i % 6);
    }
    layout->addLayout(macroLayout);

    QHBoxLayout *inputLayout = new QHBoxLayout();
    inputLayout->setContentsMargins(0, 0, 0, 0);
    inputLayout->setSpacing(6);

    m_txtCwTx = new QPlainTextEdit(page);
    m_txtCwTx->setMinimumHeight(50);
    m_txtCwTx->setMaximumHeight(68);
    m_txtCwTx->setLineWrapMode(QPlainTextEdit::WidgetWidth);

    m_btnCwSend = new QPushButton(QString::fromUtf8("➤"), page);
    m_btnCwSend->setMinimumWidth(52);
    m_btnCwSend->setMinimumHeight(50);

    inputLayout->addWidget(m_txtCwTx, 1);
    inputLayout->addWidget(m_btnCwSend);
    layout->addLayout(inputLayout);

    // Preserve the legacy pointers used by TX/file actions without consuming a
    // visible utility row. RX clearing is now provided independently in each
    // receiver panel.
    m_btnCwLoadTxText = new QPushButton(page);
    m_btnCwClearTx = new QPushButton(page);
    m_btnCwLoadTxText->hide();
    m_btnCwClearTx->hide();

    return page;
}

void MainWindow::setupTextTerminalPages()
{
    if (m_mainDisplayStack == nullptr) {
        return;
    }

    m_rttyDisplayPage = createTextTerminalPage("RTTY terminal",
                                               &m_txtRttyRx,
                                               &m_txtRttyTx,
                                               &m_btnRttyClearRx,
                                               &m_btnRttyLoadTxText,
                                               &m_btnRttyClearTx,
                                               &m_btnRttySend,
                                               &m_rttyMacroButtons,
                                               &m_rttyQsoForm);
    if (QVBoxLayout *rttyLayout = qobject_cast<QVBoxLayout *>(m_rttyDisplayPage->layout())) {
        setupRttyBrowser();
        m_btnRttyMacroEdit = new QPushButton(uiText("edit_macros", "✎ Edit macros…"), m_rttyDisplayPage);
        m_btnRttyMacroEdit->setFlat(true);
        m_btnRttyMacroEdit->setCursor(Qt::PointingHandCursor);
        m_btnRttyMacroEdit->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
        m_btnRttyMacroEdit->setToolTip(uiText("edit_macros_tooltip", "Edit the label and transmitted text of the active RTTY macro bank."));
        rttyLayout->insertWidget(qMax(0, rttyLayout->count() - 1), m_btnRttyMacroEdit, 0, Qt::AlignRight);

        QHBoxLayout *quickLayout = new QHBoxLayout();
        quickLayout->setContentsMargins(0, 0, 0, 0);
        quickLayout->setSpacing(6);
        m_txtRttyQuickReply = new QPlainTextEdit(m_rttyDisplayPage);
        m_txtRttyQuickReply->setMinimumHeight(42);
        m_txtRttyQuickReply->setMaximumHeight(58);
        m_txtRttyQuickReply->setPlaceholderText(uiText("rtty_quick_reply_placeholder", "Quick reply — writable while the main TX buffer is transmitting"));
        m_btnRttyQuickReplySend = new QPushButton(QString::fromUtf8("➤"), m_rttyDisplayPage);
        m_btnRttyQuickReplySend->setMinimumWidth(52);
        m_btnRttyQuickReplySend->setMinimumHeight(42);
        m_btnRttyQuickReplySend->setToolTip(uiText("rtty_quick_reply_send", "Transmit this quick reply. If TX is busy, queue it for the next transmission."));
        quickLayout->addWidget(m_txtRttyQuickReply, 1);
        quickLayout->addWidget(m_btnRttyQuickReplySend);
        rttyLayout->addLayout(quickLayout);
        m_txtRttyQuickReply->hide();
        m_btnRttyQuickReplySend->hide();
    }
    m_rttyDisplayPage = wrapTextDisplayPageWithMap(m_rttyDisplayPage, uiText("tab_rtty", "RTTY"), QStringLiteral("RTTY"));
    m_mainDisplayStack->addWidget(m_rttyDisplayPage);

    m_bpsk31DisplayPage = createTextTerminalPage("PSK terminal",
                                                 &m_txtBpsk31Rx,
                                                 &m_txtBpsk31Tx,
                                                 &m_btnBpsk31ClearRx,
                                                 &m_btnBpsk31LoadTxText,
                                                 &m_btnBpsk31ClearTx,
                                                 &m_btnBpsk31Send,
                                                 &m_bpsk31MacroButtons,
                                                 &m_bpsk31QsoForm);
    m_bpsk31DisplayPage = wrapTextDisplayPageWithMap(m_bpsk31DisplayPage, uiText("tab_psk", "PSK"), QStringLiteral("PSK"));
    m_mainDisplayStack->addWidget(m_bpsk31DisplayPage);

    m_mfskDisplayPage = createTextTerminalPage("MFSK terminal",
                                               &m_txtMfskRx,
                                               &m_txtMfskTx,
                                               &m_btnMfskClearRx,
                                               &m_btnMfskLoadTxText,
                                               &m_btnMfskClearTx,
                                               &m_btnMfskSend,
                                               &m_mfskMacroButtons,
                                               &m_mfskQsoForm);
    m_mfskDisplayPage = wrapTextDisplayPageWithMap(m_mfskDisplayPage, uiText("tab_mfsk", "MFSK"), QStringLiteral("MFSK"));
    m_mainDisplayStack->addWidget(m_mfskDisplayPage);

    m_cwDisplayPage = createCwTerminalPage();

    /*
     * RX A and RX B now have separate terminals and independent clear buttons.
     * The waterfall character trails are sourced from the same exact-tone
     * receivers as these terminals, so the OSD cannot contradict the text panes.
     * createCwTerminalPage() has already populated the six CW macro buttons;
     * do not clear that authoritative UI bank here.
     */
    if (m_lblCwReceptionTitle != nullptr) m_lblCwReceptionTitle->setText(uiText("cw_reception", "CW reception"));
    if (m_cmbCwSkimmerDisplay) {
        m_cmbCwSkimmerDisplay->setItemText(0, uiText("cw_skimmer_text", "Text"));
        m_cmbCwSkimmerDisplay->setItemText(1, uiText("cw_skimmer_cq", "CQ calls only"));
    }
    if (m_cmbRttySkimmerDisplay) {
        m_cmbRttySkimmerDisplay->setItemText(0, uiText("cw_skimmer_text", "Text"));
        m_cmbRttySkimmerDisplay->setItemText(1, uiText("cw_skimmer_cq", "CQ calls only"));
    }
    if (m_lblCwRxATitle != nullptr) m_lblCwRxATitle->setText(uiText("cw_rx_a_panel", "RX A · green marker"));
    if (m_lblCwRxBTitle != nullptr) m_lblCwRxBTitle->setText(uiText("cw_rx_b_panel", "RX B · blue marker"));
    if (m_btnCwClearRx != nullptr) m_btnCwClearRx->setText(uiText("cw_clear_rx_a", "Clear RX A"));
    if (m_btnCwClearRxB != nullptr) m_btnCwClearRxB->setText(uiText("cw_clear_rx_b", "Clear RX B"));
    if (m_txtCwRx != nullptr) {
        m_txtCwRx->setPlaceholderText(uiText("cw_rx_a_placeholder", "Decoded CW from the green RX A marker appears here."));
    }
    if (m_txtCwRxB != nullptr) {
        m_txtCwRxB->setPlaceholderText(uiText("cw_rx_b_placeholder", "Decoded CW from the blue RX B marker appears here. Right-click the waterfall to enable or retune RX B."));
    }
    if (m_txtCwTx != nullptr) {
        m_txtCwTx->setPlaceholderText(uiText("placeholder.cw_tx", "Type CW text to transmit, then press ➤."));
    }
    m_cwDisplayPage = wrapTextDisplayPageWithMap(m_cwDisplayPage, uiText("tab_cw", "CW"),
                                                  QStringLiteral("CW"), nullptr,
                                                  &m_cwDisplayTabs);
    if (m_cwDisplayTabs != nullptr) {
        m_cwDiagnosticWidget = new CwDiagnosticWidget(m_cwDisplayTabs);
        m_cwDiagnosticWidget->setTextTranslator([this](const QString &key, const QString &fallback) {
            return uiText(key, fallback);
        });
        // Explicit stable keys keep the runtime diagnostic controls in the
        // canonical multilingual dictionary even though the widget asks for
        // them through a callback.
        const QStringList cwDiagnosticTranslations = {
            uiText("cw_diag_oldest", "Jump to the oldest paper"),
            uiText("cw_diag_back", "Move the paper backward"),
            uiText("cw_diag_live", "Return to the live edge"),
            uiText("cw_diag_forward", "Move the paper forward"),
            uiText("cw_diag_newest", "Jump to the live edge"),
            uiText("cw_diag_zoom_out", "Show more time"),
            uiText("cw_diag_zoom_in", "Magnify dits and dahs"),
            uiText("cw_diag_clear", "Clear this diagnostic paper"),
            uiText("cw_diag_live_button", "LIVE"),
            uiText("cw_diag_fft_caption", "Measured PSD ±300 Hz"),
            uiText("cw_diag_paper_caption", "Virtual paper"),
            uiText("cw_diag_rx_a", "RX A · green"),
            uiText("cw_diag_rx_b", "RX B · blue")
        };
        Q_UNUSED(cwDiagnosticTranslations);
        m_cwDisplayTabs->insertTab(1, m_cwDiagnosticWidget,
                                   uiText("cw_diagnostics_tab", "Diagnostics"));
    }
    m_mainDisplayStack->addWidget(m_cwDisplayPage);

    // MSK144 weak-signal meteor-scatter activity page: decoded messages table
    // plus the standard TX message list.  It intentionally follows the compact
    // WSJT/MSHV layout rather than a generic text terminal.
    m_msk144DisplayPage = new QWidget(m_mainDisplayStack);
    QVBoxLayout *mskLayout = new QVBoxLayout(m_msk144DisplayPage);
    mskLayout->setContentsMargins(6, 6, 6, 6);
    mskLayout->setSpacing(5);

    QLabel *mskCaption = new QLabel(uiText("msk144_activity", "MSK144 activity"), m_msk144DisplayPage);
    mskCaption->setStyleSheet(QStringLiteral("font-weight: 600;"));
    m_tableMsk144Rx = new QTableWidget(0, 6, m_msk144DisplayPage);
    m_tableMsk144Rx->setHorizontalHeaderLabels(QStringList() << "UTC" << "dB" << "T" << "DF" << "Message" << "ms");
    m_tableMsk144Rx->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableMsk144Rx->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableMsk144Rx->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableMsk144Rx->verticalHeader()->setVisible(false);
    m_tableMsk144Rx->horizontalHeader()->setStretchLastSection(true);
    m_tableMsk144Rx->setColumnWidth(0, 58);
    m_tableMsk144Rx->setColumnWidth(1, 42);
    m_tableMsk144Rx->setColumnWidth(2, 42);
    m_tableMsk144Rx->setColumnWidth(3, 52);
    // Ping duration (ms, 20 ms steps) after the message, as in MSK144ms.
    m_tableMsk144Rx->horizontalHeader()->setStretchLastSection(false);
    m_tableMsk144Rx->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    m_tableMsk144Rx->setColumnWidth(5, 54);
    if (QTableWidgetItem *header = m_tableMsk144Rx->horizontalHeaderItem(5)) {
        header->setToolTip(uiText("msk_ping_ms_tip", "Ping duration in ms (20 ms steps): how long the MSK144 band stayed 3 dB above the noise of the period around the decoded frame."));
    }
    applyDecodeTableVisualSettings(m_tableMsk144Rx);
    connect(m_tableMsk144Rx, &QTableWidget::cellClicked, this, [this](int row, int) {
        if (m_tableMsk144Rx == nullptr || row < 0 || row >= m_tableMsk144Rx->rowCount()) return;
        QTableWidgetItem *msgItem = m_tableMsk144Rx->item(row, 4);
        const QString call = (msgItem != nullptr) ? extractCallsignFromText(msgItem->text()) : QString();
        if (call.isEmpty() || call == stationCallsign()) return;
        if (m_msk144QsoForm != nullptr && m_msk144QsoForm->callsign != nullptr) {
            m_msk144QsoForm->callsign->setText(call);
        }
        if (m_editMsk144DxCall != nullptr) {
            m_editMsk144DxCall->setText(call);
        }
        appendLog(QStringLiteral("MSK144 QSO callsign autofill: %1").arg(call));
    });

    m_tableMsk144TxMessages = new QTableWidget(7, 2, m_msk144DisplayPage);
    m_tableMsk144TxMessages->setHorizontalHeaderLabels(QStringList() << "Tx" << "Message");
    m_tableMsk144TxMessages->verticalHeader()->setVisible(false);
    m_tableMsk144TxMessages->horizontalHeader()->setStretchLastSection(true);
    m_tableMsk144TxMessages->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableMsk144TxMessages->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableMsk144TxMessages->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    m_tableMsk144TxMessages->setMaximumHeight(190);
    m_tableMsk144TxMessages->setColumnWidth(0, 40);
    applyDecodeTableVisualSettings(m_tableMsk144TxMessages);

    m_btnMsk144ClearRx = new QPushButton(uiText("clear_messages", "Clear messages"), m_msk144DisplayPage);
    connect(m_btnMsk144ClearRx, &QPushButton::clicked, this, &MainWindow::clearMsk144RxTable);

    mskLayout->addWidget(mskCaption);
    mskLayout->addWidget(m_tableMsk144Rx, 1);
    mskLayout->addWidget(m_btnMsk144ClearRx, 0, Qt::AlignLeft);
    m_msk144DisplayPage = wrapTextDisplayPageWithMap(m_msk144DisplayPage, uiText("tab_msk144", "MSK144"), QStringLiteral("MSK144"));
    m_mainDisplayStack->addWidget(m_msk144DisplayPage);
    refreshMsk144StandardMessages();

    // Q65 weak-signal activity page.  Q65A/B/C/D share one clean table/QSO
    // layout; the selected mode chooses the MSHV submode multiplier.
    m_q65DisplayPage = new QWidget(m_mainDisplayStack);
    QVBoxLayout *q65Layout = new QVBoxLayout(m_q65DisplayPage);
    q65Layout->setContentsMargins(6, 6, 6, 6);
    q65Layout->setSpacing(5);

    QLabel *q65Caption = new QLabel(uiText("q65_activity", "Q65 activity"), m_q65DisplayPage);
    q65Caption->setStyleSheet(QStringLiteral("font-weight: 600;"));
    m_tableQ65Rx = new QTableWidget(0, 5, m_q65DisplayPage);
    m_tableQ65Rx->setHorizontalHeaderLabels(QStringList() << "UTC" << "dB" << "DT" << "DF" << "Message");
    m_tableQ65Rx->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableQ65Rx->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableQ65Rx->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableQ65Rx->verticalHeader()->setVisible(false);
    m_tableQ65Rx->horizontalHeader()->setStretchLastSection(true);
    m_tableQ65Rx->setColumnWidth(0, 58);
    m_tableQ65Rx->setColumnWidth(1, 42);
    m_tableQ65Rx->setColumnWidth(2, 42);
    m_tableQ65Rx->setColumnWidth(3, 52);
    applyDecodeTableVisualSettings(m_tableQ65Rx);
    connect(m_tableQ65Rx, &QTableWidget::cellClicked, this, [this](int row, int) {
        if (m_tableQ65Rx == nullptr || row < 0 || row >= m_tableQ65Rx->rowCount()) return;
        QTableWidgetItem *msgItem = m_tableQ65Rx->item(row, 4);
        const QString call = (msgItem != nullptr) ? extractCallsignFromText(msgItem->text()) : QString();
        if (call.isEmpty() || call == stationCallsign()) return;
        if (m_q65QsoForm != nullptr && m_q65QsoForm->callsign != nullptr) {
            m_q65QsoForm->callsign->setText(call);
        }
        if (m_editQ65DxCall != nullptr) {
            m_editQ65DxCall->setText(call);
        }
        appendLog(QStringLiteral("Q65 QSO callsign autofill: %1").arg(call));
    });

    m_tableQ65TxMessages = new QTableWidget(7, 2, m_q65DisplayPage);
    m_tableQ65TxMessages->setHorizontalHeaderLabels(QStringList() << "Tx" << "Message");
    m_tableQ65TxMessages->verticalHeader()->setVisible(false);
    m_tableQ65TxMessages->horizontalHeader()->setStretchLastSection(true);
    m_tableQ65TxMessages->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableQ65TxMessages->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableQ65TxMessages->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    m_tableQ65TxMessages->setMaximumHeight(190);
    m_tableQ65TxMessages->setColumnWidth(0, 40);
    applyDecodeTableVisualSettings(m_tableQ65TxMessages);

    m_btnQ65ClearRx = new QPushButton(uiText("clear_messages", "Clear messages"), m_q65DisplayPage);
    connect(m_btnQ65ClearRx, &QPushButton::clicked, this, &MainWindow::clearQ65RxTable);

    q65Layout->addWidget(q65Caption);
    q65Layout->addWidget(m_tableQ65Rx, 1);
    q65Layout->addWidget(m_btnQ65ClearRx, 0, Qt::AlignLeft);
    m_q65DisplayPage = wrapTextDisplayPageWithMap(m_q65DisplayPage, uiText("tab_q65", "Q65"), QStringLiteral("Q65"));
    m_mainDisplayStack->addWidget(m_q65DisplayPage);
    refreshQ65StandardMessages();

    setupJs8DisplayPage();
    setupWsprDisplayPage();

    m_radioTelescopeDisplayPage = new QWidget(m_mainDisplayStack);
    QVBoxLayout *rtLayout = new QVBoxLayout(m_radioTelescopeDisplayPage);
    rtLayout->setContentsMargins(6, 6, 6, 6);
    rtLayout->setSpacing(5);

    QLabel *rtCaption = new QLabel(uiText("radio_telescope_caption", "Radio telescope sky heatmap"), m_radioTelescopeDisplayPage);
    rtCaption->setStyleSheet(QStringLiteral("font-weight: 600;"));
    m_radioTelescopeHeatmapWidget = new RadioTelescopeHeatmapWidget(m_radioTelescopeDisplayPage);

    rtLayout->addWidget(rtCaption);
    rtLayout->addWidget(m_radioTelescopeHeatmapWidget, 1);
    m_mainDisplayStack->addWidget(m_radioTelescopeDisplayPage);

    /*
     * Hellschreiber is a text mode, but the received information is read visually
     * from a Hellschreiber paper tape rather than decoded into ASCII.  Keep the
     * same macro/input workflow as RTTY and BPSK, and place the virtual paper
     * where the text terminal normally lives.
     */
    m_hellDisplayPage = new QWidget(m_mainDisplayStack);
    m_hellDisplayPage->setAutoFillBackground(false);
    m_hellDisplayPage->setStyleSheet(
        "QLabel#hellPaperLabel { background: palette(base); color: palette(text); }"
        "QPlainTextEdit { padding: 5px;"
        " font-family: DejaVu Sans Mono, Consolas, monospace; font-size: 9pt; }"
        "QPushButton { padding: 3px 7px; min-height: 24px; font-size: 9pt; }"
        "QLabel { font-size: 9pt; }"
        );

    QVBoxLayout *hellLayout = new QVBoxLayout(m_hellDisplayPage);
    hellLayout->setContentsMargins(6, 6, 6, 6);
    hellLayout->setSpacing(5);

    QLabel *hellCaption = new QLabel(uiText("hellschreiber_paper", "Hellschreiber paper"), m_hellDisplayPage);
    hellCaption->setStyleSheet("font-weight: 500; font-size: 9pt;");

    m_lblHellRaster = new QLabel(m_hellDisplayPage);
    m_lblHellRaster->setObjectName("hellPaperLabel");
    m_lblHellRaster->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_lblHellRaster->setMinimumSize(760, 104);
    m_lblHellRaster->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_lblHellRaster->setScaledContents(false);

    m_scrollHellRaster = new QScrollArea(m_hellDisplayPage);
    m_scrollHellRaster->setWidget(m_lblHellRaster);
    m_scrollHellRaster->setWidgetResizable(false);
    m_scrollHellRaster->setMinimumHeight(88);
    m_scrollHellRaster->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_scrollHellRaster->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_scrollHellRaster->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_scrollHellRaster->viewport()->installEventFilter(this);
    m_hellPaperWidthTimer.setSingleShot(true);
    m_hellPaperWidthTimer.setInterval(120);
    connect(&m_hellPaperWidthTimer, &QTimer::timeout, this, &MainWindow::applyHellPaperWidth);

    QWidget *hellQsoPanel = createQsoFormPanel(m_hellDisplayPage, "Hell", &m_hellQsoForm);

    QGridLayout *hellMacroLayout = new QGridLayout();
    hellMacroLayout->setContentsMargins(0, 0, 0, 0);
    hellMacroLayout->setHorizontalSpacing(4);
    hellMacroLayout->setVerticalSpacing(4);

    m_hellMacroButtons.clear();
    for (int i = 0; i < 6; ++i) {
        QPushButton *button = new QPushButton(QString("Macro %1").arg(i + 1), m_hellDisplayPage);
        button->setMinimumHeight(26);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        m_hellMacroButtons.append(button);
        hellMacroLayout->addWidget(button, i / 6, i % 6);
    }

    QHBoxLayout *hellInputLayout = new QHBoxLayout();
    hellInputLayout->setContentsMargins(0, 0, 0, 0);
    hellInputLayout->setSpacing(6);

    m_txtHellTx = new QPlainTextEdit(m_hellDisplayPage);
    m_txtHellTx->setMinimumHeight(50);
    m_txtHellTx->setMaximumHeight(68);
    m_txtHellTx->setPlaceholderText(uiText("placeholder.hell_tx", "Type Hellschreiber text to transmit, then press ➤."));
    m_txtHellTx->setLineWrapMode(QPlainTextEdit::WidgetWidth);

    m_btnHellSend = new QPushButton(QString::fromUtf8("➤"), m_hellDisplayPage);
    m_btnHellSend->setMinimumWidth(52);
    m_btnHellSend->setMinimumHeight(50);
    m_btnHellSend->setToolTip(uiText("tooltip.hell_send", "Transmit the Hellschreiber text typed in the input box."));

    hellInputLayout->addWidget(m_txtHellTx, 1);
    hellInputLayout->addWidget(m_btnHellSend);

    QHBoxLayout *hellToolLayout = new QHBoxLayout();
    hellToolLayout->setContentsMargins(0, 0, 0, 0);
    hellToolLayout->setSpacing(6);

    m_btnHellLoadTxText = new QPushButton("Load text...", m_hellDisplayPage);
    m_btnHellClearTx = new QPushButton("Clear input", m_hellDisplayPage);
    m_btnHellResetImage = new QPushButton("Reset RX paper", m_hellDisplayPage);

    hellToolLayout->addWidget(m_btnHellResetImage);
    hellToolLayout->addWidget(m_btnHellLoadTxText);
    hellToolLayout->addWidget(m_btnHellClearTx);
    hellToolLayout->addStretch(1);

    hellLayout->addWidget(hellCaption);
    hellLayout->addWidget(m_scrollHellRaster, 1);
    hellQsoPanel->setVisible(false);
    hellLayout->addLayout(hellMacroLayout);
    hellLayout->addLayout(hellInputLayout);
    hellLayout->addLayout(hellToolLayout);

    m_hellDisplayPage = wrapTextDisplayPageWithMap(m_hellDisplayPage, uiText("tab_hell", "Hell"), QStringLiteral("HELL"));
    m_mainDisplayStack->addWidget(m_hellDisplayPage);

    populateQsoFormDefaults(m_rttyQsoForm, RttyDecoder::modeName());
    populateQsoFormDefaults(m_bpsk31QsoForm, Bpsk31Decoder::modeName());
    populateQsoFormDefaults(m_mfskQsoForm, MfskDecoder::modeName());
    populateQsoFormDefaults(m_cwQsoForm, CwDecoder::modeName());
    populateQsoFormDefaults(m_hellQsoForm, HellschreiberDecoder::modeName());
}

void MainWindow::updateCentralDisplayForMode(const QString &modeName)
{
    if (m_mainDisplayStack == nullptr) {
        return;
    }

    const bool sstvMode = (modeName == SstvModeDefinition::modeName());
    const bool wefaxMode = (modeName == WeatherFaxDecoder::modeName());
    const bool cwMode = (modeName == CwDecoder::modeName());
    const bool textMode = (modeName == RttyDecoder::modeName() ||
                           modeName == Bpsk31Decoder::modeName() ||
                           modeName == MfskDecoder::modeName() ||
                           cwMode ||
                           modeName == HellschreiberDecoder::modeName() ||
                           RadioTelescopeMode::isMode(modeName) ||
                           Ft8Mode::isFamilyMode(modeName) ||
                           Msk144Mode::isMode(modeName) ||
                           Q65Mode::isFamilyMode(modeName) ||
                           Js8Mode::isMode(modeName) ||
                           WsprMode::isMode(modeName));

    if (ui->frameSstvImage != nullptr) {
        // Keep the surrounding SSTV/WEFAX page on the native Qt palette.
        // The image widget itself paints only the actual picture/canvas area dark,
        // so the whole Mode page no longer becomes a black rectangle.
        ui->frameSstvImage->setStyleSheet(QString());
    }

    // Preserve the operator-controlled splitter ratio when changing modes.
    if (ui->grpWaterfall != nullptr) {
        ui->grpWaterfall->setMinimumHeight(modeName == HellschreiberDecoder::modeName() ? 125 : (cwMode ? 190 : (textMode ? 195 : 155)));
        ui->grpWaterfall->setMaximumHeight(QWIDGETSIZE_MAX);
        ui->grpWaterfall->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        if (ui->waterfallVerticalLayout != nullptr) {
            ui->waterfallVerticalLayout->setContentsMargins(0, 0, 0, 0);
            ui->waterfallVerticalLayout->setSpacing(0);
        }
        ui->grpWaterfall->setContentsMargins(0, 0, 0, 0);
    }
    if (ui->frameWaterfall != nullptr) {
        ui->frameWaterfall->setMinimumHeight(modeName == HellschreiberDecoder::modeName() ? 110 : (cwMode ? 175 : (textMode ? 180 : 145)));
        ui->frameWaterfall->setMaximumHeight(QWIDGETSIZE_MAX);
        ui->frameWaterfall->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        ui->frameWaterfall->setContentsMargins(0, 0, 0, 0);
        ui->frameWaterfall->setFrameShape(QFrame::NoFrame);
    }
    if (ui->mainLeftVerticalLayout != nullptr) {
        ui->mainLeftVerticalLayout->setStretch(0, cwMode ? 5 : 4);
        ui->mainLeftVerticalLayout->setStretch(1, 1);
        ui->mainLeftVerticalLayout->setSpacing(3);
    }

    if (modeName == RttyDecoder::modeName() && m_rttyDisplayPage != nullptr) {
        m_mainDisplayStack->setCurrentWidget(m_rttyDisplayPage);
        return;
    }

    if (modeName == Bpsk31Decoder::modeName() && m_bpsk31DisplayPage != nullptr) {
        m_mainDisplayStack->setCurrentWidget(m_bpsk31DisplayPage);
        return;
    }

    if (modeName == MfskDecoder::modeName() && m_mfskDisplayPage != nullptr) {
        m_mainDisplayStack->setCurrentWidget(m_mfskDisplayPage);
        return;
    }

    if (modeName == CwDecoder::modeName() && m_cwDisplayPage != nullptr) {
        m_mainDisplayStack->setCurrentWidget(m_cwDisplayPage);
        return;
    }

    if (modeName == HellschreiberDecoder::modeName() && m_hellDisplayPage != nullptr) {
        m_mainDisplayStack->setCurrentWidget(m_hellDisplayPage);
        return;
    }

    if (RadioTelescopeMode::isMode(modeName) && m_radioTelescopeDisplayPage != nullptr) {
        m_mainDisplayStack->setCurrentWidget(m_radioTelescopeDisplayPage);
        return;
    }

    if (WsprMode::isMode(modeName) && m_wsprDisplayPage != nullptr) {
        m_mainDisplayStack->setCurrentWidget(m_wsprDisplayPage);
        return;
    }

    if (Ft8Mode::isFamilyMode(modeName) && m_ft8DisplayPage != nullptr) {
        updateFtQsoMapModeFilter();
        m_mainDisplayStack->setCurrentWidget(m_ft8DisplayPage);
        return;
    }

    if (Msk144Mode::isMode(modeName) && m_msk144DisplayPage != nullptr) {
        m_mainDisplayStack->setCurrentWidget(m_msk144DisplayPage);
        return;
    }

    if (Q65Mode::isFamilyMode(modeName) && m_q65DisplayPage != nullptr) {
        m_mainDisplayStack->setCurrentWidget(m_q65DisplayPage);
        return;
    }

    if (Js8Mode::isMode(modeName) && m_js8DisplayPage != nullptr) {
        m_mainDisplayStack->setCurrentWidget(m_js8DisplayPage);
        return;
    }

    if (sstvMode && m_imageDisplayPage != nullptr) {
        setSstvQsoMapVisible(true);
        m_mainDisplayStack->setCurrentWidget(m_imageDisplayPage);
        return;
    }

    if (wefaxMode && m_imageDisplayPage != nullptr) {
        setSstvQsoMapVisible(false);
        m_mainDisplayStack->setCurrentWidget(m_imageDisplayPage);
        return;
    }

    if (m_imageDisplayPage != nullptr) {
        setSstvQsoMapVisible(false);
        m_mainDisplayStack->setCurrentWidget(m_imageDisplayPage);
    }
}

QString MainWindow::shortModeLabel(const QString &modeName) const
{
    if (modeName == WeatherFaxDecoder::modeName()) {
        return "MeteoFax / HF WEFAX";
    }

    if (modeName == SstvModeDefinition::modeName()) {
        return "SSTV";
    }

    if (modeName == RttyDecoder::modeName()) {
        return "RTTY";
    }

    if (modeName == Bpsk31Decoder::modeName()) {
        return "PSK";
    }

    if (modeName == MfskDecoder::modeName()) {
        return "MFSK";
    }

    if (modeName == CwDecoder::modeName()) {
        return "CW Morse";
    }

    if (modeName == HellschreiberDecoder::modeName()) {
        return "Feld Hell";
    }

    if (RadioTelescopeMode::isMode(modeName)) {
        return QStringLiteral("Radio Telescope");
    }

    if (WsprMode::isMode(modeName)) {
        return WsprMode::modeName();
    }

    if (Msk144Mode::isMode(modeName)) {
        return QStringLiteral("MSK144");
    }
    if (Js8Mode::isMode(modeName)) {
        return Js8Mode::familyName();
    }
    if (Q65Mode::isFamilyMode(modeName)) {
        if (modeName.trimmed().compare(Q65Mode::familyName(), Qt::CaseInsensitive) == 0) {
            return Q65Mode::familyName();
        }
        return Q65Mode::modeName(Q65Mode::submodeForMode(modeName));
    }

    if (Ft8Mode::isFamilyMode(modeName)) {
        const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
        return profile.experimental
            ? profile.shortLabel + QStringLiteral(" experimental")
            : profile.shortLabel;
    }

    return modeName;
}

void MainWindow::setupModeMenu()
{
    QMenu *modeMenu = new QMenu("Mode", this);
    m_menuMode = modeMenu;
    hardenPopupMenuForFullscreen(modeMenu);
    QActionGroup *modeGroup = new QActionGroup(modeMenu);
    modeGroup->setExclusive(true);

    auto addModeAction = [this, modeMenu, modeGroup](const QString &modeName) {
        QAction *action = modeMenu->addAction(shortModeLabel(modeName));
        action->setCheckable(true);
        action->setData(modeName);
        modeGroup->addAction(action);

        if (ui->cmbMode != nullptr && ui->cmbMode->currentText() == modeName) {
            action->setChecked(true);
        }

        connect(action, &QAction::triggered, this, [this, modeName]() {
            requestModeChange(modeName);
        });
    };

    addModeAction(WeatherFaxDecoder::modeName());
    addModeAction(SstvModeDefinition::modeName());
    addModeAction(RttyDecoder::modeName());
    addModeAction(Bpsk31Decoder::modeName());
    addModeAction(MfskDecoder::modeName());
    addModeAction(CwDecoder::modeName());
    addModeAction(HellschreiberDecoder::modeName());
    addModeAction(RadioTelescopeMode::modeName());
    addModeAction(Msk144Mode::modeName());
    addModeAction(Q65Mode::familyName());
    addModeAction(Js8Mode::familyName());
    addModeAction(WsprMode::modeName());
    for (const QString &ftModeName : Ft8Mode::allModeNames()) {
        addModeAction(ftModeName);
    }

    connect(ui->cmbMode, &QComboBox::currentTextChanged, this, [modeGroup](const QString &modeName) {
        for (QAction *action : modeGroup->actions()) {
            if (action->data().toString() == modeName) {
                action->setChecked(true);
                break;
            }
        }
    });

    // Settings is now a direct menubar action, not the original QMenu.  Insert
    // Mode before Settings explicitly; otherwise Qt appends Mode at the end
    // after the old menuSettings action has been removed from the menubar.
    QAction *before = m_actionAppSettings != nullptr ? m_actionAppSettings : nullptr;
    if (before == nullptr && ui->menuSettings != nullptr) {
        before = ui->menuSettings->menuAction();
    }
    if (before != nullptr && ui->menubar->actions().contains(before)) {
        ui->menubar->insertMenu(before, modeMenu);
    } else {
        QAction *helpAction = ui->menuHelp != nullptr ? ui->menuHelp->menuAction() : nullptr;
        if (helpAction != nullptr && ui->menubar->actions().contains(helpAction)) {
            ui->menubar->insertMenu(helpAction, modeMenu);
        } else {
            ui->menubar->addMenu(modeMenu);
        }
    }
}

void MainWindow::setupHelpTooltips()
{
    // v1.18: keep the side tabs full-width.  Older helper defaults narrowed the
    // QTabWidget after setupCustomWidgets(), leaving blank space at the right.
    ui->sideTabWidget->setMinimumWidth(300);
    ui->sideTabWidget->setMaximumWidth(640);
    ui->sideTabWidget->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    ui->sideTabWidget->tabBar()->setElideMode(Qt::ElideNone);
    ui->sideTabWidget->tabBar()->setUsesScrollButtons(false);
    ui->mainHorizontalSplitter->setStretchFactor(0, 1);
    ui->mainHorizontalSplitter->setStretchFactor(1, 0);
    ui->mainHorizontalSplitter->setHandleWidth(6);
    ui->mainHorizontalSplitter->setSizes(QList<int>() << 1500 << 420);

    ui->faxSettingsGridLayout->setColumnStretch(0, 0);
    ui->faxSettingsGridLayout->setColumnStretch(1, 1);
    ui->statusGridLayout->setColumnStretch(0, 0);
    ui->statusGridLayout->setColumnStretch(1, 1);

    ui->cmbFaxLpm->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    ui->spinFaxBlackHz->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    ui->spinFaxWhiteHz->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    ui->cmbFaxLinePreset->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    ui->spinFaxImageLines->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    ui->spinFaxEndTimeoutSec->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    ui->spinFaxSlantPpm->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    // v46: the old artificial WEFAX image buffer and slant controls are no
    // longer exposed. The received image grows line-by-line and slant
    // correction is intentionally disabled to preserve the known-good timing.
    ui->lblFaxImageLines->setVisible(false);
    ui->spinFaxImageLines->setVisible(false);
    ui->chkFaxAutoSlant->setVisible(false);
    ui->lblFaxSlantPpm->setVisible(false);
    ui->spinFaxSlantPpm->setVisible(false);

    // v50: keep automatic WEFAX saving simple.  The path field looked like a
    // loaded WAV filename and did not add value in the compact mode panel.
    // Auto-save still uses the default WeatherFAX directory internally.
    ui->editFaxOutputFolder->setVisible(false);
    ui->btnFaxBrowseOutputFolder->setVisible(false);
    ui->editFaxOutputFolder->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    ui->lblFaxLinePreset->setText(M3I18n::text(QStringLiteral("Station")));
    ui->lblFaxImageLines->setText(M3I18n::text(QStringLiteral("Max lines")));
    ui->lblFaxEndTimeout->setText(M3I18n::text(QStringLiteral("Stop wait")));
    ui->chkFaxAutoStartPhasing->setText(uiText("wefax_apt_start", "APT start"));
    ui->chkFaxAutoToneTracking->setText(uiText("wefax_auto_tones", "Auto tones"));
    ui->chkFaxInputBandpass->setText(uiText("wefax_bandpass", "Band-pass"));
    ui->chkFaxEndOfSignal->setText(M3I18n::text(QStringLiteral("Detect stop/end")));
    ui->chkFaxAutoSave->setText(M3I18n::text(QStringLiteral("Auto save")));
    ui->lblFaxZoomStatus->setText(M3I18n::text(QStringLiteral("Zoom: fit")));
    ui->lblFaxHint->setVisible(false);
    ui->cmbSstvMode->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    ui->lblSstvHint->setVisible(false);
    if (ui->pageSstvSettings != nullptr) {
        ui->pageSstvSettings->setProperty("cockpitCompactPanel", true);
    }
    if (ui->grpSstvSettings != nullptr) {
        ui->grpSstvSettings->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
        ui->grpSstvSettings->setMaximumHeight(QWIDGETSIZE_MAX);
    }
    if (ui->sstvSettingsGridLayout != nullptr) {
        ui->sstvSettingsGridLayout->setContentsMargins(5, 5, 5, 5);
        ui->sstvSettingsGridLayout->setHorizontalSpacing(5);
        ui->sstvSettingsGridLayout->setVerticalSpacing(3);
        for (int r = 0; r < ui->sstvSettingsGridLayout->rowCount(); ++r) {
            ui->sstvSettingsGridLayout->setRowStretch(r, 0);
        }
    }
    const QList<QPushButton *> sstvSideButtons = {
        ui->btnSstvAnalyzeWav, ui->btnSstvResetImage, ui->btnSstvSaveImage,
        ui->btnSstvZoomFit, ui->btnSstvZoom100, ui->btnSstvZoomOut, ui->btnSstvZoomIn
    };
    for (QPushButton *b : sstvSideButtons) {
        if (b != nullptr) {
            b->setMinimumHeight(24);
            b->setMaximumHeight(28);
            b->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        }
    }
    if (ui->lineSstvActionsSection != nullptr) {
        ui->lineSstvActionsSection->setVisible(false);
    }
    if (ui->lineSstvZoomSection != nullptr) {
        ui->lineSstvZoomSection->setVisible(false);
    }
    if (ui->sstvSettingsLayout != nullptr && ui->sstvSettingsLayout->count() > 1) {
        if (QLayoutItem *item = ui->sstvSettingsLayout->itemAt(1)) {
            if (QSpacerItem *spacer = item->spacerItem()) {
                spacer->changeSize(0, 0, QSizePolicy::Minimum, QSizePolicy::Fixed);
            }
        }
        ui->sstvSettingsLayout->setSpacing(4);
        ui->sstvSettingsLayout->invalidate();
    }
    if (ui->pageSstvSettings != nullptr) {
        ui->pageSstvSettings->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    }

    const QString modeHelp = uiText("tooltip.mode_selector", "Select the active modem mode: MeteoFax/WEFAX, SSTV, RTTY, PSK/QPSK, MFSK, CW Morse, Feld Hell, FT4 or FT8.");
    setHelpText(ui->cmbMode, modeHelp);
    setHelpText(ui->btnStartRx, uiText("tooltip.status_rx_stops_tx", "Start or stop reception from the selected audio input. During a transmission it ends the transmission."));
    setHelpText(ui->btnStopRx, "Compatibility stop control kept hidden; the Status RX button now toggles live RX.");
    ui->btnTxTone->setText(uiText("button.transport_tx", "● TX"));
    setHelpText(ui->btnTxTone, uiText("tooltip.status_tx", "Start or stop transmission for the active mode."));
    setHelpText(ui->btnTestPtt, "Pulse the configured RTS PTT serial line for a short hardware test from Settings/diagnostics.");
    setHelpText(m_grpTxImage, uiText("tooltip.image_tx_group", "Load a PNG/JPEG/BMP image, preview it adapted to WEFAX or SSTV, then transmit it as generated audio."));
    setHelpText(m_btnLoadTxImage, "Load a still image for TX. Supported formats depend on Qt image plugins, typically PNG, JPEG/JPG and BMP.");
    setHelpText(m_btnStartImageTx, "Transmit the loaded image using the active mode settings. Waterfall shows the generated TX audio; the image overlay shows transmitted rows.");
    setHelpText(m_btnStopImageTx, "Abort the active image transmission and release RTS PTT.");
    setHelpText(m_progressTx, "Image transmission progress. The shaded area on the preview shows pixels/lines already transmitted.");

    setHelpText(ui->progressAudioLevel, "Current input audio level. Keep it safely below clipping while still high enough for reliable decoding.");
    setHelpText(ui->lblAudioLevelDb, "RMS input level in dBFS. Very low values indicate no audio or wrong input device.");
    setHelpText(ui->lblEstimatedFrequency, "Dominant audio frequency estimated by the common DSP engine and shown on the waterfall.");
    setHelpText(ui->lblDecoderState, "Current decoder state and diagnostic text from the selected modem.");
    setHelpText(ui->txtLog, "Runtime status log. Use the dedicated runtime log button for longer CAT/FT diagnostics when debugging timing or PTT issues.");
    setHelpText(ui->cmbAudioInput, "Compatibility device selector. The real audio/PTT setup is in Settings > Audio / PTT settings; this field mirrors saved devices for older layouts.");
    setHelpText(ui->cmbAudioOutput, uiText("tooltip.compat_audio_output", "Compatibility output selector. Use Settings > Audio / PTT settings to choose the TX audio device used by text modes, SSTV/WEFAX and FT Tune."));
    setHelpText(ui->cmbPttPort, "Compatibility PTT serial selector. Prefer Settings > Audio / PTT settings or CAT / Rig for normal configuration.");
    setHelpText(ui->btnRefreshDevices, "Refresh visible audio and serial device lists after plugging/unplugging USB sound cards or radio interfaces.");
    if (m_waterfallWidget != nullptr) {
        const QString waterfallHelp = uiText("tooltip.waterfall_widget2",
                                            "Live audio waterfall. Click on a signal to tune the active mode marker. In FT4/FT8 green is RX and red is TX; in CW left click sets RX A, right click sets RX B, and Ctrl+click (or left+right together) sets the red TX tone.");
        // Do not use a normal hover tooltip on the GL waterfall: on several
        // Linux/Wayland/X11 themes it becomes a large black rectangle over the
        // spectrum.  Keep the help text available through the status bar and
        // What's This? context help only.
        m_waterfallWidget->setToolTip(QString());
        m_waterfallWidget->setStatusTip(waterfallHelp);
        m_waterfallWidget->setWhatsThis(waterfallHelp);
    }
    if (m_faxImageWidget != nullptr) {
        setHelpText(m_faxImageWidget, uiText("tooltip.image_preview", "Decoded image preview for WEFAX/SSTV. Mouse wheel zooms and drag pans when zoomed in."));
    }


    const QString lpmHelp = "WeatherFax line rate in lines per minute. Common HF WEFAX is 120 LPM; some signals use 60, 90, 180 or 240 LPM.";
    const QString blackHelp = uiText("tooltip.wefax_black_tone", "Black tone frequency in Hz. Typical HF WEFAX is near 1500 Hz; auto tone tracking can refine it during reception.");
    const QString whiteHelp = uiText("tooltip.wefax_white_tone", "White tone frequency in Hz. Typical HF WEFAX is near 2300 Hz; the decoder maps black-to-white tone range into grayscale.");
    const QString autoStartHelp = uiText("tooltip.wefax_apt_start", "Enable automatic WEFAX APT start detection and initial phasing. Disable it for manual/free-running test files.");
    const QString autoToneHelp = uiText("tooltip.wefax_auto_tones", "Enable AFC tracking of the black/white tone pair. The marker pair moves together and ignores start/sync guard periods.");
    const QString bandpassHelp = uiText("tooltip.wefax_bandpass", "Apply a decoder-only band-pass around the selected black/white tone range to reject noise outside the useful WEFAX audio band.");
    const QString slantHelp = "Removed in v45/v46: slant correction is disabled to preserve the stable WEFAX line timing path.";
    const QString presetHelp = "Select a station example. The entry sets practical WEFAX defaults and shows example RF frequencies in the tooltip/status text.";
    const QString linesHelp = "Internal safety maximum only. The received image grows line by line and no artificial image buffer is shown.";
    const QString eosHelp = "Complete and optionally auto-save the frame when the decoder sees an APT stop/end tone or when the useful WEFAX signal disappears for the timeout.";
    const QString timeoutHelp = "End-of-signal timeout in seconds. Increase it for noisy HF channels; decrease it for faster unattended saving after the control/end tone or signal loss.";
    const QString saveHelp = "Automatically save a completed WEFAX frame as PNG using WeatherFAX_YYYYMMDD_HHMMSS.png in the selected folder.";
    const QString folderHelp = "Folder used for automatic PNG saving. The folder is created automatically if it does not exist.";
    const QString wavHelp = "Decode a WAV recording directly through the MeteoFax DSP path without playing it to speakers. WAV analysis uses manual/free-running timing from the first sample, then locks the first stable WEFAX sync stripe before showing/saving rows.";
    const QString zoomHelp = "Image zoom controls. Mouse wheel zooms over the image; drag pans when zoomed in.";
    const QString resetHelp = "Clear the current MeteoFax image and restart the decoder start/stop state machine.";
    const QString manualSaveHelp = "Save the currently displayed MeteoFax image as a PNG file selected manually.";

    setHelpText(ui->cmbFaxLpm, lpmHelp);
    setHelpText(ui->spinFaxBlackHz, blackHelp);
    setHelpText(ui->spinFaxWhiteHz, whiteHelp);
    setHelpText(ui->chkFaxAutoStartPhasing, autoStartHelp);
    setHelpText(ui->chkFaxAutoToneTracking, autoToneHelp);
    setHelpText(ui->chkFaxInputBandpass, bandpassHelp);
    setHelpText(ui->chkFaxAutoSlant, slantHelp);
    setHelpText(ui->spinFaxSlantPpm, slantHelp);
    setHelpText(ui->cmbFaxLinePreset, presetHelp);
    setHelpText(ui->spinFaxImageLines, linesHelp);
    setHelpText(ui->chkFaxEndOfSignal, eosHelp);
    setHelpText(ui->spinFaxEndTimeoutSec, timeoutHelp);
    setHelpText(ui->chkFaxAutoSave, saveHelp);
    setHelpText(ui->editFaxOutputFolder, folderHelp);
    setHelpText(ui->btnFaxBrowseOutputFolder, folderHelp);
    setHelpText(ui->btnFaxAnalyzeWav, wavHelp);
    setHelpText(ui->btnFaxZoomFit, zoomHelp);
    setHelpText(ui->btnFaxZoom100, zoomHelp);
    setHelpText(ui->btnFaxZoomOut, zoomHelp);
    setHelpText(ui->btnFaxZoomIn, zoomHelp);
    setHelpText(ui->btnFaxResetImage, resetHelp);
    setHelpText(ui->btnFaxSaveImage, manualSaveHelp);
    if (m_btnFaxForceRx != nullptr) setHelpText(m_btnFaxForceRx, uiText("tooltip.forceWefaxRx", "Start live RX and force MeteoFax to receive immediately, bypassing APT start/phasing wait."));

    setHelpText(ui->cmbSstvMode, uiText("tooltip.sstv_mode", "Select the manual SSTV mode. Martin, Scottie, Robot and PD modes are supported for RX/TX; Robot/PD use classic SSTV YUV timing."));
    setHelpText(ui->chkSstvAutoSync, uiText("tooltip.sstv_auto_sync", "Lock each SSTV line using the 1200 Hz horizontal sync pulse. Disable only for controlled tests with stable timing."));
    setHelpText(ui->spinSstvHorizontalShift, uiText("sstv_adjust_phase_help", "Moves all received rows horizontally, including a completed image. Positive values move right. Returning to zero restores the original phase."));
    setHelpText(ui->spinSstvRedShift, uiText("sstv_adjust_red_help", "Aligns red against green across the received image. Returning to zero restores the original red channel."));
    setHelpText(ui->spinSstvBlueShift, uiText("sstv_adjust_blue_help", "Aligns blue against green across the received image. Returning to zero restores the original blue channel."));
    setHelpText(ui->btnSstvAnalyzeWav, uiText("tooltip.sstv_analyze_wav", "Decode an SSTV WAV recording directly through the active SSTV decoder without playing it to speakers."));
    setHelpText(ui->btnSstvResetImage, uiText("tooltip.sstv_reset_image", "Clear the current SSTV image and restart the selected SSTV decoder."));
    setHelpText(ui->btnSstvSaveImage, uiText("tooltip.sstv_save_png", "Save the currently displayed SSTV image as a PNG file selected manually."));
    setHelpText(ui->btnSstvZoomFit, zoomHelp);
    setHelpText(ui->btnSstvZoom100, zoomHelp);
    setHelpText(ui->btnSstvZoomOut, zoomHelp);
    setHelpText(ui->btnSstvZoomIn, zoomHelp);

    if (m_cmbRttyPreset != nullptr) {
        setHelpText(m_cmbRttyPreset, "Select a common RTTY baud/shift/tone preset. Use Custom for manual values.");
        setHelpText(m_spinRttyBaud, "RTTY symbol rate. Common amateur value is 45.45 baud; 50, 75 and 100 baud are also available for compatibility tests.");
        setHelpText(m_spinRttyShiftHz, "Frequency shift between mark and space tones. Common amateur narrow shift is 170 Hz; utility modes often use 425 or 850 Hz.");
        setHelpText(m_spinRttyMarkHz, "Audio mark tone in Hz. High-tone AFSK commonly uses 2125 Hz; low-tone AFSK often uses 1275 Hz. Waterfall click tuning sets this marker for the current session.");
        setHelpText(m_chkRttyReverse, "Invert mark/space logic. Enable when decoded text is garbage but the signal is otherwise strong and centered.");
        if (m_chkRttyNarrowFilter != nullptr) {
            setHelpText(m_chkRttyNarrowFilter, "Narrow dual-channel RTTY filter. Keeps only tight bands around Mark and Space and strongly rejects signals outside and between the two tones. Useful on crowded contest bands.");
        }
        setHelpText(m_chkRttyAfc, "Track a common RX offset around the RTTY markers. AFC preserves the selected shift and never changes the TX tones.");
        setHelpText(m_spinRttyAfcRangeHz, "Maximum AFC search window around each RTTY marker. Start with ±20 Hz; use smaller values for crowded contest bands.");
        setHelpText(m_chkRttyWaterfallTextOverlay, "Show the selected RTTY decoder text vertically between the Mark and Space tones on the waterfall. Disable it for an unobstructed spectrum.");
        setHelpText(m_chkRttyMultiDecode, "Run lightweight parallel RTTY shadow decoders over the waterfall while the main terminal remains tuned to the selected signal.");
        setHelpText(m_spinRttyMaxDecoders, "Maximum number of parallel RTTY shadow decoders. Lower this on older PCs.");
        if (m_rttyScopeWidget != nullptr) {
            setHelpText(m_rttyScopeWidget, "CRT-style RTTY Mark/Space tuning scope. It shows only the live tuning trace and the logical Mark/Space labels; decoded text belongs to the terminal or optional waterfall overlay.");
        }
        setHelpText(m_txtRttyRx, "Decoded RTTY text. Uses ITA2/Baudot letters/figures shift.");
        setHelpText(m_txtRttyTx, "Text to transmit as ITA2/Baudot AFSK RTTY. Unsupported characters are converted to spaces.");
        setHelpText(m_btnRttyClearRx, "Clear the received RTTY text window.");
        setHelpText(m_btnRttyLoadTxText, "Load plain text for RTTY transmission.");
        setHelpText(m_btnRttyClearTx, "Clear the RTTY transmission text.");
    }

    if (m_spinBpsk31ToneHz != nullptr) {
        if (m_cmbBpsk31Variant != nullptr) {
            setHelpText(m_cmbBpsk31Variant, "Select BPSK/QPSK symbol rate. Higher rates need stronger, cleaner and wider signals; QPSK variants in this build are experimental.");
        }
        setHelpText(m_spinBpsk31ToneHz, "PSK audio carrier tone. 1000 Hz is a safe default for sound-card testing; center the signal on this marker in the waterfall.");
        setHelpText(m_chkBpsk31Afc, "Enable narrow AFC around the selected PSK tone. Useful for small audio/radio drift; disable for exact loopback tests.");
        setHelpText(m_spinBpsk31AfcRangeHz, "Maximum AFC search window around the PSK marker. Start with ±20 Hz; use smaller values in crowded bands.");
        setHelpText(m_chkBpsk31Invert, "Invert decoded/transmitted bits for diagnostics. Normally leave OFF for standard PSK.");
        setHelpText(m_txtBpsk31Rx, "Decoded PSK text using the Varicode pipeline.");
        setHelpText(m_txtBpsk31Tx, "Text to transmit as BPSK/QPSK. The transmitter uses Varicode and shaped phase changes.");
        setHelpText(m_btnBpsk31ClearRx, "Clear the received PSK text window.");
        setHelpText(m_btnBpsk31LoadTxText, "Load plain text for PSK transmission.");
        setHelpText(m_btnBpsk31ClearTx, "Clear the PSK transmission text.");
    }

    if (m_spinMfskCenterHz != nullptr) {
        if (m_cmbMfskVariant != nullptr) {
            setHelpText(m_cmbMfskVariant, "Select standard MFSK16 Varicode/FEC or legacy experimental MFSK32.");
        }
        setHelpText(m_spinMfskCenterHz, "Center frequency of the MFSK tone set. Click the waterfall to retune it directly.");
        setHelpText(m_chkMfskAfc, "Enable slow AFC on the MFSK tone bank to follow small audio-frequency offsets.");
        setHelpText(m_spinMfskAfcRangeHz, "Maximum MFSK tone-bank AFC correction range around the selected center frequency.");
        setHelpText(m_txtMfskRx, "Received MFSK text. MFSK16 uses standard Varicode/FEC; MFSK32 remains experimental.");
        setHelpText(m_txtMfskTx, "Text to transmit. MFSK16 uses standard Varicode/FEC; MFSK32 uses the legacy experimental path.");
        setHelpText(m_btnMfskClearRx, "Clear the received MFSK text window.");
        setHelpText(m_btnMfskLoadTxText, "Load plain text for MFSK transmission.");
        setHelpText(m_btnMfskClearTx, "Clear the MFSK transmission text.");
    }

    if (m_spinCwToneHz != nullptr) {
        setHelpText(m_spinCwToneHz, uiText("cw_tone_help", "Green RX A CW marker. Left click the waterfall to move it to the signal you want to decode."));
        setHelpText(m_spinCwTxToneHz, uiText("cw_tx_tone_help", "Red CW TX audio tone marker. Edit this value or press left+right together on the waterfall to move the actual transmitted tone."));
        setHelpText(m_spinCwWpmA, uiText("cw_wpm_help", "Manual RX WPM hint used when Auto WPM is disabled. The displayed RX range is 5 to 50 WPM."));
        setHelpText(m_spinCwWpmB, uiText("cw_wpm_help", "Manual RX WPM hint used when Auto WPM is disabled. The displayed RX range is 5 to 50 WPM."));
        setHelpText(m_chkCwAutoWpmA, uiText("cw_auto_wpm_help", "Estimate Morse speed continuously. The speed field is used as the acquisition hint until enough timing evidence is available."));
        setHelpText(m_chkCwAutoWpmB, uiText("cw_auto_wpm_help", "Estimate Morse speed continuously. The speed field is used as the acquisition hint until enough timing evidence is available."));
        setHelpText(m_spinCwTxWpm, uiText("cw_tx_wpm_help", "CW transmit speed. This is independent from the automatic RX A/RX B speed estimates."));
        setHelpText(m_spinCwBandwidthHz, uiText("cw_bandwidth_help", "Manual CW selectivity used when Auto is off. Acquisition remains wider so AFC can still find the keyed carrier."));
        if (m_chkCwAutoBandwidth != nullptr)
            setHelpText(m_chkCwAutoBandwidth, uiText("cw_auto_bandwidth_help", "Choose selectivity independently for RX A and RX B from WPM, lock quality and nearby carriers."));
        setHelpText(m_chkCwAfc, uiText("cw_afc_help", "Track small tone offsets and drift independently for RX A and RX B without moving the operator markers."));
        setHelpText(m_spinCwAfcRangeHz, uiText("cw_afc_range_help", "Maximum internal AFC correction around each CW marker. Use a small range in crowded bands to avoid following a neighbouring station."));
        setHelpText(m_txtCwRx, uiText("cw_rx_a_help", "Decoded Morse text from the exact green RX A receiver."));
        setHelpText(m_txtCwRxB, uiText("cw_rx_b_help", "Decoded Morse text from the exact blue RX B receiver."));
        setHelpText(m_txtCwTx, uiText("cw_tx_help", "Text to transmit as CW. Unsupported characters are skipped or converted to spacing."));
        setHelpText(m_btnCwSend, uiText("cw_send_help", "Transmit the CW text, or stop the current CW transmission when already sending."));
        setHelpText(m_btnCwClearRx, uiText("cw_clear_rx_a_help", "Clear only RX A text and reset RX A acquisition; RX B keeps running."));
        setHelpText(m_btnCwClearRxB, uiText("cw_clear_rx_b_help", "Clear only RX B text and reset RX B acquisition; RX A keeps running."));
    }

    if (m_spinHellToneHz != nullptr) {
        setHelpText(m_cmbHellVariant, "Select classic keyed-amplitude Feld Hell or two-tone FSK-105 Hellschreiber.");
        setHelpText(m_spinHellToneHz, "Hellschreiber center carrier tone in Hz. Click the waterfall to retune this session-only marker directly.");
        setHelpText(m_spinHellColumnRate, "Paper speed / Hellschreiber column rate. Use this if received letters look horizontally compressed or stretched. Standard Feld Hell and FSK-105 use 17.5 columns per second.");
        setHelpText(m_spinHellBandwidthHz, "RX tone detector bandwidth for the visual Hell paper. FSK-105 uses two tones around the center marker.");
        setHelpText(m_chkHellAfc, "Enable narrow AFC around the Hellschreiber center marker. The paper follows the strongest local keyed-tone energy peak.");
        setHelpText(m_spinHellAfcRangeHz, "Maximum AFC search window around the Hellschreiber marker. ±10 to ±20 Hz is a good starting point.");
        setHelpText(m_sliderHellPaperScale, "Zoom the Hellschreiber paper on both axes. Existing RX/TX pixels are preserved; only the display scale changes.");
        setHelpText(m_txtHellTx, "Text to transmit as Hellschreiber. Local TX is printed in red on the same paper tape.");
        setHelpText(m_btnHellResetImage, "Clear the Hellschreiber virtual receive paper.");
        setHelpText(m_btnHellLoadTxText, "Load plain text for Hellschreiber transmission.");
        setHelpText(m_btnHellClearTx, "Clear the Hellschreiber transmission text.");
    }

    promoteToolTipsToContextHelp(this);

}

void MainWindow::setupProcessingConnections()
{
    connect(m_rxDecoderWorker,&RxDecoderWorker::imagesAvailable,this,[this](){
        if(m_shutdownInProgress || m_runtimeShutdownComplete)return;
        m_rxDecoderWorker->acknowledgeImages();
        const QString mode=ui->cmbMode->currentText();
        if(mode==WeatherFaxDecoder::modeName() && m_faxImageWidget)
            m_faxImageWidget->setImage(m_rxDecoderWorker->image(m_weatherFaxDecoder));
        else if(mode==SstvDecoder::modeName() && m_faxImageWidget)
            m_faxImageWidget->setImage(m_rxDecoderWorker->image(m_sstvDecoder));
        else if(mode==HellschreiberDecoder::modeName() && m_lblHellRaster)
            updateHellRasterDisplay(m_rxDecoderWorker->image(m_hellDecoder));
    },Qt::QueuedConnection);

    connect(m_audioEngine,&AudioEngine::audioBlockReady,m_rxDecoderWorker->queue(),&BoundedAudioDispatcher::enqueue,Qt::DirectConnection);
    if (m_rxUiAudioDispatcher != nullptr) {
        // This bounded branch supplies waterfall and GUI signal metering only. At
        // most one UI notification is queued, independently of capture rate.
        connect(m_audioEngine, &AudioEngine::audioBlockReady,
                m_rxUiAudioDispatcher, &BoundedAudioDispatcher::enqueue,
                Qt::DirectConnection);
        connect(m_rxUiAudioDispatcher, &BoundedAudioDispatcher::blocksAvailable,
                this, [this]() {
                    if (m_rxUiAudioDispatcher == nullptr) {
                        return;
                    }
                    int droppedBlocks = 0;
                    const QVector<AudioBlock> blocks = m_rxUiAudioDispatcher->takePending(2, &droppedBlocks);
                    if (droppedBlocks > 0) {
                        const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
                        if (nowMs - m_lastRxDispatcherDropLogUtcMs >= 2000) {
                            m_lastRxDispatcherDropLogUtcMs = nowMs;
                            appendLog(QStringLiteral("RX overload protection: dropped %1 stale display audio block(s); decoder queues were not affected.")
                                          .arg(droppedBlocks));
                        }
                    }
                    if (!m_rxRunning || m_txRunning || m_offlineAnalysisActive) {
                        return;
                    }
                    for (const AudioBlock &block : blocks) {
                        if (m_dspAudioDispatcher != nullptr) {
                            const AudioBlock waterfallBlock = conditionAudioForWaterfall(block);
                            m_dspAudioDispatcher->enqueue(waterfallBlock);
                        }
                        // GUI metering uses a cached waterfall metric; live
                        // decoders have an independent capture-to-worker path.
                        handleRxAudioBlock(block);
                        updateQsoSignalPeakTracking();
                    }
                },
                Qt::QueuedConnection);
    }

    // FT live audio bypasses MainWindow completely.  The sound-card callback
    // queues blocks straight to the FT decoder thread; MainWindow remains a UI
    // consumer and can no longer become an accidental DSP transport queue.
    if (m_ft8RxDecoder != nullptr) {
        auto *queue = new BoundedAudioDispatcher(64);
        queue->moveToThread(m_ft8RxThread);
        connect(m_ft8RxThread, &QThread::finished, queue, &QObject::deleteLater);
        connect(m_audioEngine, &AudioEngine::audioBlockReady,
                queue, &BoundedAudioDispatcher::enqueue, Qt::DirectConnection);
        connect(queue, &BoundedAudioDispatcher::blocksAvailable, m_ft8RxDecoder,
                [queue, decoder = m_ft8RxDecoder]() {
                    // Drain this bounded snapshot before later queued slot-boundary markers.
                    int dropped=0;const auto blocks=queue->takePending(64,&dropped);
                    if(dropped && decoder->liveInputEnabled())emit decoder->runtimeDiagnostic(QStringLiteral("audio queue overflow: %1 capture block(s) lost.").arg(dropped));
                    for (const AudioBlock &block : blocks) decoder->processAudioBlock(block);
                }, Qt::QueuedConnection);
    }

    if (m_rxAudioRecorder != nullptr) {
        auto *queue = new BoundedAudioDispatcher(128);
        queue->moveToThread(m_rxAudioRecorderThread);
        connect(m_rxAudioRecorderThread, &QThread::finished, queue, &QObject::deleteLater);
        connect(m_audioEngine, &AudioEngine::audioBlockReady,
                queue, &BoundedAudioDispatcher::enqueue, Qt::DirectConnection);
        connect(queue, &BoundedAudioDispatcher::blocksAvailable, m_rxAudioRecorder,
                [queue, recorder = m_rxAudioRecorder]() {
                    int dropped = 0;
                    const auto blocks = queue->takePending(128, &dropped);
                    if (dropped > 0 && recorder->isRecording()) {
                        recorder->stopRecording();
                        emit recorder->recordingError(QStringLiteral("Audio recording stopped: storage could not keep up with capture."));
                        return;
                    }
                    for (const auto &block : blocks) recorder->writeAudioBlock(block);
                }, Qt::QueuedConnection);
    }

    // Own TX in the waterfall (setting, all modes incl. FT): DspEngine shows
    // only the top 18 dB of the generated audio and keeps TX rows away from
    // the RX leveler, so there are no wide sideband stripes, no overdrive and
    // no relearning after TX. Hell paints its TX on the paper as well.
    const auto showTxMonitor = [this](const AudioBlock &block) {
        if (m_dspEngine == nullptr || !(m_txRunning || m_ftTxWorkerRunning) || ui == nullptr || ui->cmbMode == nullptr ||
            !m_settings.waterfallShowTxFor(waterfallModeKey(ui->cmbMode->currentText()))) return;
        QMetaObject::invokeMethod(m_dspEngine, "processTxMonitorBlock", Qt::QueuedConnection, Q_ARG(AudioBlock, block));
    };
    connect(m_txAudioEngine, &TxAudioEngine::audioBlockReady, this, showTxMonitor, Qt::QueuedConnection);
    if (m_ftTxWorker != nullptr)
        connect(m_ftTxWorker, &FtTxWorker::audioBlockReady, this, showTxMonitor, Qt::QueuedConnection);

    connect(m_txAudioEngine, &TxAudioEngine::rttyToneStateChanged,
            this, [this](bool mark, double progress) {
                Q_UNUSED(mark)
                Q_UNUSED(progress)

                /*
                 * The RTTY tuning scope is an RX instrument.  Do not draw a
                 * synthetic TX crossed ellipse: it looks like a perfect signal
                 * even when it says nothing about reception or decoding.
                 */
                if (m_rttyScopeWidget != nullptr && m_txRunning) {
                    m_rttyScopeWidget->setTrace(QVector<QPointF>(), 0.0, false);
                }
            },
            Qt::QueuedConnection);

    connect(m_txAudioEngine, &TxAudioEngine::logMessage, this, [this](const QString &message) {
        appendLog(message, message.startsWith(QStringLiteral("TX audio underrun"))
            ? M3::LogLevel::Error : M3::LogLevel::Detail);
    });
    connect(m_txAudioEngine, &TxAudioEngine::textPositionChanged, this, [this](int position) {
        if (m_txRunning && m_activeTextTxEditor == m_txtCwTx && m_txtCwTx != nullptr)
            updateTextTxHighlight(0.0, position);
        else if (!m_hellTxRaster.isNull())
            paintHellTxColumns(position);   // Hell: position = raster column played
    });
    connect(m_txAudioEngine, &TxAudioEngine::started,
            this, &MainWindow::handleTxStarted);

    connect(m_txAudioEngine, &TxAudioEngine::stopped,
            this, &MainWindow::handleTxStopped);

    connect(m_txAudioEngine, &TxAudioEngine::finished,
            this, &MainWindow::handleTxFinished);

    connect(m_txAudioEngine, &TxAudioEngine::errorOccurred,
            this, &MainWindow::handleTxError);

    connect(m_txAudioEngine, &TxAudioEngine::progressChanged,
            this, &MainWindow::handleTxProgress);

    if (m_ftTxWorker != nullptr) {
        // The dedicated FT worker must never feed its locally generated TX
        // waveform into the RX waterfall.  The waterfall remains an RX
        // instrument and freezes while the audio input is stopped for TX.
        connect(m_ftTxWorker, &FtTxWorker::rttyToneStateChanged,
                this, [this](bool mark, double progress) {
                    Q_UNUSED(mark)
                    Q_UNUSED(progress)
                    if (m_rttyScopeWidget != nullptr && m_txRunning) {
                        m_rttyScopeWidget->setTrace(QVector<QPointF>(), 0.0, false);
                    }
                },
                Qt::QueuedConnection);
        connect(m_ftTxWorker, &FtTxWorker::started,
                this, [this](quint64 requestId) {
                    if(requestId!=m_ftTxActiveRequest || m_ft8OperatorStopLatched)return;
                    m_ftTxWorkerRunning = true;
                    handleTxStarted();
                },
                Qt::QueuedConnection);
        connect(m_ftTxWorker, &FtTxWorker::stopped,
                this, [this](quint64 requestId) {
                    if(requestId==0 || requestId!=m_ftTxActiveRequest)return;
                    m_ftTxWorkerRunning = false;
                    m_ftTxActiveRequest = 0;
                    handleTxStopped();
                },
                Qt::QueuedConnection);
        connect(m_ftTxWorker, &FtTxWorker::finished,
                this, [this](quint64 requestId){
                    if(requestId==m_ftTxActiveRequest && !m_ft8OperatorStopLatched)handleTxFinished();
                },
                Qt::QueuedConnection);
        connect(m_ftTxWorker, &FtTxWorker::errorOccurred,
                this, [this](quint64 requestId,const QString &message) {
                    if(requestId!=m_ftTxActiveRequest)return;
                    m_ftTxWorkerRunning = false;
                    handleTxError(message);
                },
                Qt::QueuedConnection);
        connect(m_ftTxWorker, &FtTxWorker::progressChanged,
                this, &MainWindow::handleTxProgress,
                Qt::QueuedConnection);
        connect(m_ftTxWorker, &FtTxWorker::logMessage,
                this, [this](const QString &message) { appendLog(message); },
                Qt::QueuedConnection);
    }

    // Row time first, then the row: both queued from the DSP thread, so they
    // arrive in this order.
    connect(m_dspEngine, &DspEngine::waterfallRowTime,
            m_waterfallWidget, &WaterfallWidget::setNextRowUtcMs,
            Qt::QueuedConnection);
    connect(m_dspEngine, &DspEngine::waterfallLineReady,
            m_waterfallWidget, &WaterfallWidget::addLine,
            Qt::QueuedConnection);
    connect(m_waterfallWidget, &WaterfallWidget::displayColumnsWanted,
            m_dspEngine, &DspEngine::setColumns,
            Qt::QueuedConnection);
    connect(m_waterfallWidget, &WaterfallWidget::zoomRangeChanged,
            m_dspEngine, &DspEngine::setZoomRange,
            Qt::QueuedConnection);

    connect(m_dspEngine, &DspEngine::dominantFrequencyChanged,
            this, &MainWindow::handleDominantFrequency,
            Qt::QueuedConnection);

    connect(m_dspEngine, &DspEngine::signalPeakMetricReady,
            this, [this](double metricDb, bool valid) {
                m_qsoPeakLatestMetricDb = metricDb;
                m_qsoPeakLatestMetricValid = valid;
                m_qsoPeakLatestMetricMs = QDateTime::currentMSecsSinceEpoch();
            },
            Qt::QueuedConnection);

    connect(m_waterfallWidget, &WaterfallWidget::frequencyClicked,
            this, &MainWindow::handleWaterfallFrequencyClicked);
    connect(m_waterfallWidget, &WaterfallWidget::frequencyChordClicked,
            this, &MainWindow::handleWaterfallFrequencyChordClicked);
    connect(m_waterfallWidget, &WaterfallWidget::runtimeDiagnostic,
            this, [this](const QString &message) { appendLog(message); },
            Qt::QueuedConnection);

    if (m_ntpClient != nullptr) {
        m_ntpClient->setEnabled(false);
    }

    if (m_rigController != nullptr) {
        connect(m_rigController, &HamlibController::frequencyChanged,
                this, &MainWindow::handleRigFrequencyChanged,
                Qt::QueuedConnection);
        connect(m_rigController, &HamlibController::modeChanged,
                this, [this](const QString &modeName) {
                    const QString previousMode = m_lastRigModeName;
                    m_lastRigModeName = modeName.trimmed().toUpper();
                    // Entering an SSB/DATA mode (also from the front panel):
                    // passband to the waterfall's upper edge once.
                    static const QStringList dataModes = {QStringLiteral("USB"), QStringLiteral("LSB"),
                                                          QStringLiteral("PKTUSB"), QStringLiteral("PKTLSB")};
                    if (!previousMode.isEmpty() && previousMode != m_lastRigModeName &&
                        dataModes.contains(m_lastRigModeName))
                        applyRigPassbandForWaterfall();
                    updateRigControlStatusUi();
                    syncRigSideband();   // e.g. LSB wanted but the rig came back in USB
                    appendLog(m_lastRigModeName.isEmpty()
                                  ? QStringLiteral("CAT mode: unavailable")
                                  : QStringLiteral("CAT mode: %1").arg(m_lastRigModeName));
                },
                Qt::QueuedConnection);
        connect(m_rigController, &HamlibController::receiverFilterChanged,
                m_dspEngine, &DspEngine::configureReceiverFilter, Qt::QueuedConnection);
        connect(m_rigController, &HamlibController::infoMessage,
                this, [this](const QString &message) { appendLog(message); }, Qt::QueuedConnection);
        connect(m_rigController, &HamlibController::receiverFilterChanged,
                this, [this](const QString &mode, int width, int source) {
                    const bool changed = width != m_lastRigFilterWidthHz || source != m_lastRigFilterSource;
                    m_lastRigFilterWidthHz = width;
                    m_lastRigFilterSource = source;
                    updateRigControlStatusUi();
                    if (changed) appendLog(QStringLiteral("CAT RX filter: %1, %2 Hz, source=%3")
                        .arg(mode).arg(width).arg(source == 2 ? QStringLiteral("direct CAT") :
                                                 source == 1 ? QStringLiteral("Hamlib (may be nominal)") : QStringLiteral("unavailable")));
                }, Qt::QueuedConnection);
        connect(m_rigController, &HamlibController::statusChanged,
                this, [this](const QString &status) {
                    m_rigStatusMirror = status;
                    const bool wasConnected = m_rigCatConnected;
                    m_rigCatConnected = status.contains(QStringLiteral("connected"), Qt::CaseInsensitive);
                    // Once per connection: rig receive passband to the
                    // waterfall's upper edge (SSB/DATA modes only).
                    if (m_rigCatConnected && !wasConnected) applyRigPassbandForWaterfall();
                    handleRigStatusChanged(status);
                    appendLog(QStringLiteral("CAT: ") + status);
                },
                Qt::QueuedConnection);
        connect(m_rigController, &HamlibController::pttChanged,
                this, [this](bool enabled) {
                    m_lastRigPttOn = enabled;
                    updateTxActiveIndicator();
                    updateRigControlStatusUi();
                    appendLog(enabled ? QStringLiteral("PTT: ON") : QStringLiteral("PTT: OFF"));
                },
                Qt::QueuedConnection);
        connect(m_rigController, &HamlibController::txMetersChanged,
                this, [this](bool transmitting, double watts, double swr, double alc) {
                    m_rigTxMeterActive = transmitting;
                    m_rigTxWatts = watts;
                    m_rigTxSwr = swr;
                    m_rigTxAlc = alc;
                    // SWR protection: two readings in a row above the limit stop the
                    // transmission (not Tune, which is used to tune the ATU).
                    // Tune in any form (Tune button, FT Tune armed or running) is never stopped.
                    const bool tuning = m_tuneTxRunning || m_tuneTxRequested || m_pendingFt8TxPlan.tune ||
                                        (m_ftSession.lastTxPlan.tune && m_ftTxWorkerRunning && ui != nullptr && ui->cmbMode != nullptr &&
                                         Ft8Mode::isFamilyMode(ui->cmbMode->currentText())) ||
                                        (m_btnTune != nullptr && m_btnTune->isChecked());
                    if (transmitting && !tuning && m_settings.txSwrAbort &&
                        swr >= 1.0 && swr > m_settings.txSwrAbortLimit) {
                        if (++m_swrHighReadings >= 2) {
                            m_swrHighReadings = 0;
                            abortTxForSwr(swr);
                        }
                    } else {
                        m_swrHighReadings = 0;
                    }
                    updateRigReadout();
                },
                Qt::QueuedConnection);
        connect(m_rigController, &HamlibController::catLinkLost, this, &MainWindow::handleCatLinkLost, Qt::QueuedConnection);
        connect(m_rigController, &HamlibController::catLinkRestored, this, &MainWindow::handleCatLinkRestored, Qt::QueuedConnection);
        connect(m_rigController, &HamlibController::errorOccurred,
                this, [this](const QString &message) {
                    m_rigCatConnected = false;
                    appendLog(QStringLiteral("CAT ERROR: ") + message, M3::LogLevel::Error);
                    updateRigControlStatusUi();
                },
                Qt::QueuedConnection);
    }

    connect(m_weatherFaxDecoder, &WeatherFaxDecoder::statusChanged,
            this, &MainWindow::handleWeatherFaxStatus);

    connect(m_weatherFaxDecoder, &WeatherFaxDecoder::markersChanged,
            this, [this](const QVector<FrequencyMarker> &markers) {
                if (m_waterfallWidget != nullptr && ui != nullptr && ui->cmbMode != nullptr &&
                    ui->cmbMode->currentText() == WeatherFaxDecoder::modeName()) {
                    m_waterfallWidget->setMarkers(markers);
                }
            });

    connect(m_weatherFaxDecoder, &WeatherFaxDecoder::toneRangeUpdated,
            this, &MainWindow::handleWeatherFaxToneRangeUpdated);

    connect(m_weatherFaxDecoder, &WeatherFaxDecoder::imageCompleted,
            this, &MainWindow::handleWeatherFaxImageCompleted);

    connect(m_sstvDecoder, &SstvDecoder::statusChanged,
            this, &MainWindow::handleWeatherFaxStatus);

    connect(m_sstvDecoder, &SstvDecoder::imageCompleted,
            this, &MainWindow::handleSstvImageCompleted);
    connect(m_sstvDecoder,&SstvDecoder::imageCompleted,m_sstvImageArchive,
            &SstvImageArchive::enqueueCompleted,Qt::QueuedConnection);

    connect(m_rttyDecoder, &RttyDecoder::characterReceived,
            this, &MainWindow::handleRttyTextUpdated,
            Qt::QueuedConnection);

    connect(m_rttyDecoder, &RttyDecoder::tuningScopeChanged,
            this, [this](double markLevel, double spaceLevel, double snrLike, bool locked) {
                if (m_rttyScopeWidget == nullptr) {
                    return;
                }

                const bool rttyRxVisible =
                    m_rxRunning && ui->cmbMode->currentText() == RttyDecoder::modeName();

                if (!rttyRxVisible) {
                    m_rttyScopeWidget->setTrace(QVector<QPointF>(), 0.0, false);
                    return;
                }

                m_rttyScopeWidget->setTuningMetrics(markLevel, spaceLevel, snrLike, locked);
            });

    connect(m_rttyDecoder, &RttyDecoder::tuningScopeTraceChanged,
            this, [this](const QVector<QPointF> &tracePoints, double snrLike, bool locked) {
                if (m_rttyScopeWidget == nullptr) {
                    return;
                }

                const bool rttyRxVisible =
                    m_rxRunning && ui->cmbMode->currentText() == RttyDecoder::modeName();

                if (!rttyRxVisible) {
                    m_rttyScopeWidget->setTrace(QVector<QPointF>(), 0.0, false);
                    return;
                }

                m_rttyScopeWidget->setTrace(tracePoints, snrLike, locked);
            });

    connect(m_rttyDecoder, &RttyDecoder::markersChanged,
            this, [this](const QVector<FrequencyMarker> &markers) {
                if (m_waterfallWidget != nullptr && ui != nullptr && ui->cmbMode != nullptr &&
                    ui->cmbMode->currentText() == RttyDecoder::modeName()) {
                    m_waterfallWidget->setMarkers(markers);
                }
            });

    if (m_rttyMultiDecoder != nullptr) {
        connect(m_rttyMultiDecoder, &RttyMultiDecoder::skimmerSpotsChanged,
                this, [this](const QVector<SkimmerSpot> &spots) {
                    if (m_txRunning || ui->cmbMode->currentText() != RttyDecoder::modeName()) return;
                    m_rttySkimmerSpots = spots;
                    updateRttyBrowser(spots);
                    updateRttyWaterfallOverlays();
                    spotFromSkimmer(spots, QStringLiteral("RTTY"));
                });
    }

    connect(m_bpsk31Decoder, &Bpsk31Decoder::characterReceived,
            this, &MainWindow::handleBpsk31TextUpdated,
            Qt::QueuedConnection);

    connect(m_bpsk31Decoder, &Bpsk31Decoder::statusChanged,
            this, &MainWindow::handleWeatherFaxStatus);

    connect(m_bpsk31Decoder, &Bpsk31Decoder::markersChanged,
            this, [this](const QVector<FrequencyMarker> &markers) {
                if (m_waterfallWidget != nullptr && ui != nullptr && ui->cmbMode != nullptr &&
                    ui->cmbMode->currentText() == Bpsk31Decoder::modeName()) {
                    m_waterfallWidget->setMarkers(markers);
                }
            });

    connect(m_mfskDecoder, &MfskDecoder::characterReceived,
            this, &MainWindow::handleMfskTextUpdated,
            Qt::QueuedConnection);

    connect(m_mfskDecoder, &MfskDecoder::statusChanged,
            this, &MainWindow::handleWeatherFaxStatus);

    connect(m_mfskDecoder, &MfskDecoder::markersChanged,
            this, [this](const QVector<FrequencyMarker> &markers) {
                if (m_waterfallWidget != nullptr && ui != nullptr && ui->cmbMode != nullptr &&
                    ui->cmbMode->currentText() == MfskDecoder::modeName()) {
                    m_waterfallWidget->setMarkers(markers);
                }
            });

    // RX A/B text originates from the two native exact-tone receivers. The
    // full-passband scanner supplies carrier lanes only, never random glyphs.
    connect(m_cwDecoder, &CwDecoder::priorityTextReceived,
            this, [this](int rank, const QString &text) {
                spotFromDecodedText(rank <= 0 ? QStringLiteral("CW-A") : QStringLiteral("CW-B"), text,
                                    rank <= 0 ? (m_spinCwToneHz != nullptr ? m_spinCwToneHz->value() : 700)
                                              : m_cwSecondaryToneHz,
                                    QStringLiteral("CW"));
                if (rank <= 0) {
                    appendCwDecoderText(QStringLiteral("A"), text,
                                        M3Ui::themeColor(M3Ui::ThemeColorRole::RxPrimary),
                                        &m_cwPrimaryLineOpen);
                } else if (rank == 1) {
                    appendCwDecoderText(QStringLiteral("B"), text,
                                        M3Ui::themeColor(M3Ui::ThemeColorRole::RxSecondary),
                                        &m_cwSecondaryLineOpen);
                }
            },
            Qt::QueuedConnection);

    connect(m_cwDecoder, &CwDecoder::bandSkimmerChanged,
            this, [this](const QVector<SkimmerSpot>& spots) {
                if (!m_waterfallWidget || !ui || !ui->cmbMode || m_txRunning ||
                    ui->cmbMode->currentText() != CwDecoder::modeName() || !m_settings.cwSkimmerEnabled) return;
                m_waterfallWidget->setSkimmerSpots(spots, m_settings.cwSkimmerCqOnly);
                spotFromSkimmer(spots, QStringLiteral("CW"));
            }, Qt::QueuedConnection);

    connect(m_cwDecoder, &CwDecoder::diagnosticSamplesReady,
            this, [this](int rank, const QVector<CwDiagnosticPoint> &samples) {
                if (m_cwDiagnosticWidget != nullptr)
                    m_cwDiagnosticWidget->appendSamples(rank, samples);
            }, Qt::QueuedConnection);
    connect(m_cwDecoder, &CwDecoder::diagnosticSpectrumReady,
            this, [this](int rank, const QVector<float> &offsetsHz,
                         const QVector<float> &inputPsdDb,
                         const QVector<float> &filteredPsdDb,
                         const QVector<float> &theoreticalResponseDb,
                         float trackedOffsetHz,
                         float effectiveBandwidthHz,
                         float interfererOffsetHz,
                         float interfererConfidence,
                         float carrierProminenceDb,
                         float carrierPeakWidthHz,
                         float carrierToSecondDb) {
                if (m_cwDiagnosticWidget != nullptr)
                    m_cwDiagnosticWidget->setSpectrum(
                        rank, offsetsHz, inputPsdDb, filteredPsdDb,
                        theoreticalResponseDb, trackedOffsetHz,
                        effectiveBandwidthHz, interfererOffsetHz,
                        interfererConfidence, carrierProminenceDb,
                        carrierPeakWidthHz, carrierToSecondDb);
            }, Qt::QueuedConnection);
    connect(m_cwDecoder, &CwDecoder::diagnosticResetRequested,
            this, [this](int rank) {
                if (m_cwDiagnosticWidget != nullptr)
                    m_cwDiagnosticWidget->clearChannel(rank);
            }, Qt::QueuedConnection);

    connect(m_cwDecoder, &CwDecoder::liveLogLine,
            this, [this](int rank, const QString &message) {
                const QString timestamp = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz"));
                appendRuntimeLogLine(QStringLiteral("[%1] CW RX %2: %3")
                                     .arg(timestamp)
                                     .arg(rank <= 0 ? QStringLiteral("A") : QStringLiteral("B"))
                                     .arg(message));
            }, Qt::QueuedConnection);

    connect(m_cwDecoder, &CwDecoder::statusChanged,
            this, &MainWindow::handleWeatherFaxStatus);
    connect(m_cwDecoder, &CwDecoder::statusChanged,
            this, [this](const QString &) { updateCwDualRxStatusLabel(); },
            Qt::QueuedConnection);

    connect(m_cwDecoder, &CwDecoder::markersChanged,
            this, [this](const QVector<FrequencyMarker> &) {
                if (m_waterfallWidget != nullptr && ui != nullptr && ui->cmbMode != nullptr &&
                    ui->cmbMode->currentText() == CwDecoder::modeName()) {
                    updateWaterfallMarkers();
                    updateCwDualRxStatusLabel();
                }
            });

    connect(m_cwDecoder, &CwDecoder::speedEstimateChanged,
            this, [this](double wpm) {
                if (!(wpm > 0.1) || !std::isfinite(wpm)) return;
                m_cwTrackedWpmA = wpm;
                if (m_lblCwTrackedWpmA != nullptr) {
                    m_lblCwTrackedWpmA->setText(QString::number(wpm, 'f', 1));
                }
                updateCwDualRxStatusLabel();
                updateWaterfallMarkers();
            });

    connect(m_cwDecoder, &CwDecoder::receiverSpeedEstimateChanged,
            this, [this](int rank, double wpm) {
                if (!(wpm > 0.1) || !std::isfinite(wpm)) return;
                if (rank <= 0) {
                    m_cwTrackedWpmA = wpm;
                    if (m_lblCwTrackedWpmA != nullptr) {
                        m_lblCwTrackedWpmA->setText(QString::number(wpm, 'f', 1));
                    }
                } else if (rank == 1) {
                    m_cwTrackedWpmB = wpm;
                    if (m_lblCwTrackedWpmB != nullptr) {
                        m_lblCwTrackedWpmB->setText(m_cwSecondaryEnabled
                                                        ? QString::number(wpm, 'f', 1)
                                                        : QStringLiteral("--"));
                    }
                }
                updateCwDualRxStatusLabel();
            },
            Qt::QueuedConnection);

    // RX B is no longer a second decoder object. It is a user-selected marker
    // inside the single skimmer engine, so there are no secondary decoder
    // signal connections here.

    connect(m_hellDecoder, &HellschreiberDecoder::statusChanged,
            this, &MainWindow::handleWeatherFaxStatus);

    connect(m_hellDecoder, &HellschreiberDecoder::markersChanged,
            this, [this](const QVector<FrequencyMarker> &markers) {
                if (m_waterfallWidget != nullptr && ui != nullptr && ui->cmbMode != nullptr &&
                    ui->cmbMode->currentText() == HellschreiberDecoder::modeName()) {
                    m_waterfallWidget->setMarkers(markers);
                }
            });

    connect(m_ft8RxDecoder, &Ft8RxDecoder::decodeBatchStarted,
            this, &MainWindow::handleFt8DecodeBatchStarted,
            Qt::QueuedConnection);
    connect(m_ft8RxDecoder, &Ft8RxDecoder::decodeReady,
            this, &MainWindow::handleFt8DecodeReady,
            Qt::QueuedConnection);
    connect(m_ft8RxDecoder, &Ft8RxDecoder::decodeBatchFinished,
            this, &MainWindow::handleFt8DecodeBatchFinished,
            Qt::QueuedConnection);
    connect(m_ft8RxDecoder, &Ft8RxDecoder::statusChanged,
            this, &MainWindow::handleWeatherFaxStatus,
            Qt::QueuedConnection);
    connect(m_ft8RxDecoder, &Ft8RxDecoder::runtimeDiagnostic,
            this, [this](const QString &message) {
                appendLog(QStringLiteral("FT scheduler: ") + message, M3::LogLevel::Detail);
            },
            Qt::QueuedConnection);

    connect(m_ft8RxDecoder, &Ft8RxDecoder::performanceUpdated,
            this, &MainWindow::handleFt8DecodePerformance,
            Qt::QueuedConnection);

    connect(m_ft8RxDecoder, &Ft8RxDecoder::offlineAnalysisFinished,
            this, &MainWindow::handleFtOfflineAnalysisFinished,
            Qt::QueuedConnection);

    if (m_ntpClient != nullptr) {
        connect(m_ntpClient, &NtpClient::syncStatusChanged,
                this, &MainWindow::handleFt8NtpStatus,
                Qt::QueuedConnection);
        connect(m_ntpClient, &NtpClient::offsetUpdated,
                this, &MainWindow::handleFt8NtpOffset,
                Qt::QueuedConnection);
    }

    connect(m_faxImageWidget, &FaxImageWidget::zoomChanged,
            this, &MainWindow::handleFaxImageZoomChanged);
}

void MainWindow::setupUiConnections()
{
    m_actionSstvEditor = new QAction("SSTV image editor...", this);
    m_actionLogbook = new QAction("+ Logbook...", this);
    m_actionLogbook->setShortcut(QKeySequence(QStringLiteral("Ctrl+L")));
    m_actionAppSettings = new QAction("Settings...", this);
    m_actionStartRxRecording = new QAction(this);
    m_actionStopRxRecording = new QAction(this);
    m_actionStartRxRecording->setIcon(QIcon::fromTheme(QStringLiteral("media-record")));
    m_actionStopRxRecording->setIcon(style()->standardIcon(QStyle::SP_MediaStop));
    m_actionStartRxRecording->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+R")));
    m_actionHelpContents = new QAction("Help contents...", this);
    m_actionHelpContents->setShortcut(QKeySequence(QKeySequence::HelpContents));
    m_actionHelpContents->setStatusTip(M3I18n::text(QStringLiteral("Open MM inline help.")));
    m_actionHelpContents->setToolTip(M3I18n::text(QStringLiteral("Open MM inline help.")));
    m_actionWhatsThisMode = new QAction("What's This?", this);
    m_actionWhatsThisMode->setShortcut(QKeySequence(QStringLiteral("Shift+F1")));
    m_actionWhatsThisMode->setStatusTip(M3I18n::text(QStringLiteral("Click a control to read its context help.")));
    m_actionWhatsThisMode->setToolTip(M3I18n::text(QStringLiteral("Click a control to read its context help.")));
    m_actionRuntimeLog = new QAction(uiText("runtime_log_button", "Runtime log"), this);
    m_actionRuntimeLog->setStatusTip(uiText("runtime_log_menu_tip", "Open the runtime log: FT timing, CAT/PTT, decoder and CW diagnostics."));
    connect(m_actionRuntimeLog, &QAction::triggered, this, &MainWindow::showRuntimeLogDialog);
    m_actionCtyUpdate = new QAction(uiText("cty_update_action", "Update country file (cty.csv)"), this);
    m_actionCtyUpdate->setStatusTip(uiText("cty_update_tip", "Downloads the current cty.csv from country-files.com and uses it if it is complete and newer."));
    connect(m_actionCtyUpdate, &QAction::triggered, this, [this]() { startCtyUpdate(true); });
    if (ui->menuHelp != nullptr && ui->actionAboutM3 != nullptr) {
        ui->menuHelp->insertAction(ui->actionAboutM3, m_actionHelpContents);
        ui->menuHelp->insertAction(ui->actionAboutM3, m_actionWhatsThisMode);
        ui->menuHelp->insertAction(ui->actionAboutM3, m_actionRuntimeLog);
        ui->menuHelp->insertAction(ui->actionAboutM3, m_actionCtyUpdate);
        ui->menuHelp->insertSeparator(ui->actionAboutM3);
    }
    if (ui->menuFile != nullptr) {
        ui->menuFile->insertAction(ui->actionExit, m_actionSstvEditor);
        ui->menuFile->insertAction(ui->actionExit, m_actionLogbook);
        ui->menuFile->insertSeparator(ui->actionExit);
        ui->menuFile->insertAction(ui->actionExit, m_actionStartRxRecording);
        ui->menuFile->insertAction(ui->actionExit, m_actionStopRxRecording);
        ui->menuFile->insertSeparator(ui->actionExit);
    }
    connect(m_actionSstvEditor, &QAction::triggered,
            this, &MainWindow::openSstvImageEditor);
    connect(m_actionLogbook, &QAction::triggered,
            this, &MainWindow::showLogbookDialog);
    connect(m_actionStartRxRecording, &QAction::triggered,
            this, &MainWindow::startRxAudioRecording);
    connect(m_actionStopRxRecording, &QAction::triggered,
            this, &MainWindow::stopRxAudioRecording);
    updateRxAudioRecordingActions();

    if (ui->menuSettings != nullptr && ui->menubar != nullptr) {
        // 0.5.63: the Settings menubar item opens the unified settings dialog
        // directly.  The old Settings drop-down only contained Settings + FT
        // developer WAV tools, which made the menu feel like a junk drawer.
        QAction *oldMenuAction = ui->menuSettings->menuAction();
        QAction *insertBefore = nullptr;
        const QList<QAction *> menuActions = ui->menubar->actions();
        const int oldIndex = menuActions.indexOf(oldMenuAction);
        if (oldIndex >= 0 && oldIndex + 1 < menuActions.size()) {
            insertBefore = menuActions.at(oldIndex + 1);
        }
        ui->menuSettings->clear();
        ui->menubar->removeAction(oldMenuAction);
        ui->menubar->insertAction(insertBefore, m_actionAppSettings);
        m_actionAppSettings->setText(uiText("mi_all_settings", "All settings …"));
        m_actionAppSettings->setToolTip(uiText("action.appSettings", "Settings..."));
        m_actionAppSettings->setStatusTip(m_actionAppSettings->toolTip());
    }


    // v2.42: rotating startup mottos removed; menu bar corner remains empty.

    // F2 opens Settings from anywhere in the main window. The action lives
    // on the menu bar; adding it to the window keeps the shortcut active.
    m_actionAppSettings->setShortcut(QKeySequence(Qt::Key_F2));
    m_actionAppSettings->setShortcutContext(Qt::WindowShortcut);
    addAction(m_actionAppSettings);
    connect(m_actionAppSettings, &QAction::triggered,
            this, &MainWindow::showAppSettingsDialog);
    connect(ui->actionExit, &QAction::triggered,
            this, &MainWindow::close);

    connect(ui->actionOpenWeatherFaxWav, &QAction::triggered,
            this, &MainWindow::openWeatherFaxWavFile);

    connect(ui->actionAboutM3, &QAction::triggered,
            this, &MainWindow::showAboutM3);

    if (m_actionHelpContents != nullptr) {
        connect(m_actionHelpContents, &QAction::triggered,
                this, &MainWindow::showOnlineHelp);
    }
    if (m_actionWhatsThisMode != nullptr) {
        connect(m_actionWhatsThisMode, &QAction::triggered,
                this, &MainWindow::enterWhatsThisMode);
    }

    if (m_sliderWaterfallScale != nullptr) {
        connect(m_sliderWaterfallScale, &QSlider::valueChanged, this, [this](int value) {
            const int clamped = qBound(0, value, 100);
            m_settings.waterfallColorScalePercent = clamped;
            if (m_waterfallWidget != nullptr) {
                m_waterfallWidget->setColorScalePercent(clamped);
            }
            if (m_lblWaterfallScale != nullptr) {
                m_lblWaterfallScale->setText(uiText("waterfall_color_scale", "Colour scale") +
                                             QStringLiteral(": %1%").arg(clamped));
            }
            m_settings.save();
        });
    }

    if (m_cmbWaterfallPalette != nullptr) {
        connect(m_cmbWaterfallPalette, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int index) {
            QString palette = m_cmbWaterfallPalette->itemData(index).toString().trimmed().toLower();
            if (palette != QStringLiteral("raptor") && palette != QStringLiteral("grayscale")) {
                palette = QStringLiteral("m3");
            }
            m_settings.waterfallPalette = palette;
            if (m_waterfallWidget != nullptr) {
                m_waterfallWidget->setPaletteName(m_settings.waterfallPalette);
            }
            m_settings.save();
        });
    }

    connect(ui->btnRefreshDevices, &QPushButton::clicked,
            this, &MainWindow::refreshDevices);

    connect(ui->btnStartRx, &QPushButton::clicked,
            this, &MainWindow::toggleRxReady);

    connect(ui->btnStopRx, &QPushButton::clicked,
            this, &MainWindow::stopRx);

    connect(ui->btnTestPtt, &QPushButton::clicked,
            this, &MainWindow::testPtt);

    connect(ui->btnTxTone, &QPushButton::clicked,
            this, &MainWindow::txToneTest);

    connect(m_btnLoadTxImage, &QPushButton::clicked,
            this, &MainWindow::loadTxImage);

    connect(m_btnStartImageTx, &QPushButton::clicked,
            this, &MainWindow::startImageTx);

    connect(m_btnStopImageTx, &QPushButton::clicked,
            this, &MainWindow::stopImageTx);

    connect(m_btnSstvEditor, &QPushButton::clicked,
            this, &MainWindow::openSstvImageEditor);
    connect(m_editSstvTxCall, &QLineEdit::textChanged,
            this, [this](const QString &) { updateSstvTxPreparedImage(); });
    connect(m_editSstvTxName, &QLineEdit::textChanged,
            this, [this](const QString &) { updateSstvTxPreparedImage(); });
    connect(m_editSstvTxQth, &QLineEdit::textChanged,
            this, [this](const QString &) { updateSstvTxPreparedImage(); });
    connect(m_editSstvTxReport, &QLineEdit::textChanged,
            this, [this](const QString &) { updateSstvTxPreparedImage(); });

    connect(ui->cmbMode, &QComboBox::currentTextChanged,
            this, &MainWindow::handleModeChanged);

    connect(ui->cmbSstvMode, &QComboBox::currentTextChanged,
            this, [this](const QString &) {
                applySstvSettings();
                updateSstvTxPreparedImage();
            });

    connect(ui->chkSstvAutoSync, &QCheckBox::toggled,
            this, [this](bool) {
                applySstvSettings();
            });

    connect(ui->spinSstvHorizontalShift, QOverload<int>::of(&QSpinBox::valueChanged),
            this, [this](int) {
                applySstvSettings();
            });

    connect(ui->spinSstvRedShift, QOverload<int>::of(&QSpinBox::valueChanged),
            this, [this](int) {
                applySstvSettings();
            });

    connect(ui->spinSstvBlueShift, QOverload<int>::of(&QSpinBox::valueChanged),
            this, [this](int) {
                applySstvSettings();
            });

    connect(ui->btnSstvAnalyzeWav, &QPushButton::clicked,
            this, &MainWindow::openSstvWavFile);

    if (m_btnSstvForceRx != nullptr) {
        connect(m_btnSstvForceRx, &QPushButton::clicked,
                this, &MainWindow::forceSstvManualRx);
    }

    connect(ui->btnSstvResetImage, &QPushButton::clicked,
            this, &MainWindow::resetSstvImage);

    connect(ui->btnSstvSaveImage, &QPushButton::clicked,
            this, &MainWindow::saveSstvImage);

    connect(ui->btnSstvZoomFit, &QPushButton::clicked,
            m_faxImageWidget, &FaxImageWidget::setFitToWindow);

    connect(ui->btnSstvZoom100, &QPushButton::clicked,
            m_faxImageWidget, &FaxImageWidget::setActualSize);

    connect(ui->btnSstvZoomOut, &QPushButton::clicked,
            m_faxImageWidget, &FaxImageWidget::zoomOut);

    connect(ui->btnSstvZoomIn, &QPushButton::clicked,
            m_faxImageWidget, &FaxImageWidget::zoomIn);

    connect(ui->cmbFaxLpm, &QComboBox::currentTextChanged,
            this, [this](const QString &) {
                applyWeatherFaxSettings();
            });

    connect(ui->spinFaxBlackHz, QOverload<int>::of(&QSpinBox::valueChanged),
            this, [this](int) {
                applyWeatherFaxSettings();
            });

    connect(ui->spinFaxWhiteHz, QOverload<int>::of(&QSpinBox::valueChanged),
            this, [this](int) {
                applyWeatherFaxSettings();
            });

    connect(ui->chkFaxAutoStartPhasing, &QCheckBox::toggled,
            this, [this](bool) {
                applyWeatherFaxSettings();
            });

    connect(ui->chkFaxAutoToneTracking, &QCheckBox::toggled,
            this, [this](bool) {
                applyWeatherFaxSettings();
            });

    connect(ui->chkFaxInputBandpass, &QCheckBox::toggled,
            this, [this](bool) {
                applyWeatherFaxSettings();
            });

    connect(ui->chkFaxAutoSlant, &QCheckBox::toggled,
            this, [this](bool) {
                applyWeatherFaxSettings();
            });

    connect(ui->spinFaxSlantPpm, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, [this](double) {
                applyWeatherFaxSettings();
            });

    connect(ui->cmbFaxLinePreset, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::handleWeatherFaxLinePresetChanged);

    connect(ui->spinFaxImageLines, QOverload<int>::of(&QSpinBox::valueChanged),
            this, [this](int) {
                applyWeatherFaxSettings();
            });

    connect(ui->chkFaxEndOfSignal, &QCheckBox::toggled,
            this, [this](bool) {
                applyWeatherFaxSettings();
            });

    connect(ui->spinFaxEndTimeoutSec, QOverload<int>::of(&QSpinBox::valueChanged),
            this, [this](int) {
                applyWeatherFaxSettings();
            });

    connect(ui->chkFaxAutoSave, &QCheckBox::toggled,
            this, [this](bool) {
                applyWeatherFaxSettings();
            });

    connect(ui->editFaxOutputFolder, &QLineEdit::editingFinished,
            this, [this]() {
                applyWeatherFaxSettings();
            });

    connect(ui->btnFaxBrowseOutputFolder, &QPushButton::clicked,
            this, &MainWindow::browseWeatherFaxOutputFolder);

    connect(ui->btnFaxZoomFit, &QPushButton::clicked,
            m_faxImageWidget, &FaxImageWidget::setFitToWindow);

    connect(ui->btnFaxZoom100, &QPushButton::clicked,
            m_faxImageWidget, &FaxImageWidget::setActualSize);

    connect(ui->btnFaxZoomOut, &QPushButton::clicked,
            m_faxImageWidget, &FaxImageWidget::zoomOut);

    connect(ui->btnFaxZoomIn, &QPushButton::clicked,
            m_faxImageWidget, &FaxImageWidget::zoomIn);

    connect(ui->btnFaxAnalyzeWav, &QPushButton::clicked,
            this, &MainWindow::openWeatherFaxWavFile);

    if (m_btnFaxForceRx != nullptr) {
        connect(m_btnFaxForceRx, &QPushButton::clicked,
                this, &MainWindow::forceWeatherFaxManualRx);
    }

    connect(ui->btnFaxResetImage, &QPushButton::clicked,
            this, &MainWindow::resetWeatherFaxImage);

    connect(ui->btnFaxSaveImage, &QPushButton::clicked,
            this, &MainWindow::saveWeatherFaxImage);

    if (m_cmbRttyPreset != nullptr) {
        connect(m_cmbRttyPreset, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &MainWindow::handleRttyPresetChanged);
    }

    if (m_spinRttyBaud != nullptr) {
        connect(m_spinRttyBaud, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                this, [this](double) { applyRttySettings(); });
    }

    if (m_spinRttyShiftHz != nullptr) {
        connect(m_spinRttyShiftHz, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int) { applyRttySettings(); });
    }

    if (m_spinRttyMarkHz != nullptr) {
        connect(m_spinRttyMarkHz, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int) { applyRttySettings(); });
    }

    if (m_chkRttyReverse != nullptr) {
        connect(m_chkRttyReverse, &QCheckBox::toggled,
                this, [this](bool) { applyRttySettings(); });
    }

    if (m_chkRttyNarrowFilter != nullptr) {
        connect(m_chkRttyNarrowFilter, &QCheckBox::toggled,
                this, [this](bool) { applyRttySettings(); });
    }

    if (m_chkRttyAfc != nullptr) {
        connect(m_chkRttyAfc, &QCheckBox::toggled,
                this, [this](bool) { applyRttySettings(); });
    }

    if (m_spinRttyAfcRangeHz != nullptr) {
        connect(m_spinRttyAfcRangeHz, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int) { applyRttySettings(); });
    }

    auto connectRttyMonitorCheck = [this](QCheckBox *check) {
        if (check != nullptr) {
            connect(check, &QCheckBox::toggled, this, [this](bool) { applyRttySettings(); });
        }
    };
    connectRttyMonitorCheck(m_chkRttyMultiDecode);
    connect(m_cmbRttySkimmerDisplay, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { applyRttySettings(); });
    connectRttyMonitorCheck(m_chkRttyWaterfallTextOverlay);
    if (m_spinRttyMaxDecoders != nullptr) {
        connect(m_spinRttyMaxDecoders, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int) { applyRttySettings(); });
    }

    if (m_btnRttyClearRx != nullptr) {
        connect(m_btnRttyClearRx, &QPushButton::clicked,
                this, &MainWindow::clearRttyRxText);
    }

    if (m_btnRttyLoadTxText != nullptr) {
        connect(m_btnRttyLoadTxText, &QPushButton::clicked,
                this, &MainWindow::loadRttyTxTextFile);
    }

    if (m_btnRttyClearTx != nullptr) {
        connect(m_btnRttyClearTx, &QPushButton::clicked,
                this, &MainWindow::clearRttyTxText);
    }

    if (m_btnRttySend != nullptr) {
        connect(m_btnRttySend, &QPushButton::clicked,
                this, &MainWindow::sendRttyTxText);
    }
    if (m_btnRttyMacroEdit != nullptr) {
        connect(m_btnRttyMacroEdit, &QPushButton::clicked, this, &MainWindow::editRttyMacros);
    }
    if (m_btnRttyQuickReplySend != nullptr) {
        connect(m_btnRttyQuickReplySend, &QPushButton::clicked, this, &MainWindow::sendRttyQuickReply);
    }

    for (int i = 0; i < m_rttyMacroButtons.size(); ++i) {
        QPushButton *button = m_rttyMacroButtons.at(i);
        connect(button, &QPushButton::clicked,
                this, [this, i]() { sendTextMacro(i); });
    }

    if (m_txtRttyTx != nullptr) {
        connect(m_txtRttyTx, &QPlainTextEdit::textChanged,
                this, &MainWindow::updateTxPreview);
    }

    if (m_cmbBpsk31Variant != nullptr) {
        connect(m_cmbBpsk31Variant, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, [this](int) { applyBpsk31Settings(); populateQsoFormDefaults(m_bpsk31QsoForm, Bpsk31Decoder::modeName()); });
    }

    if (m_spinBpsk31ToneHz != nullptr) {
        connect(m_spinBpsk31ToneHz, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int) { applyBpsk31Settings(); });
    }

    if (m_chkBpsk31Afc != nullptr) {
        connect(m_chkBpsk31Afc, &QCheckBox::toggled,
                this, [this](bool) { applyBpsk31Settings(); });
    }

    if (m_spinBpsk31AfcRangeHz != nullptr) {
        connect(m_spinBpsk31AfcRangeHz, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int) { applyBpsk31Settings(); });
    }

    if (m_chkBpsk31Invert != nullptr) {
        connect(m_chkBpsk31Invert, &QCheckBox::toggled,
                this, [this](bool) { applyBpsk31Settings(); });
    }

    if (m_btnBpsk31ClearRx != nullptr) {
        connect(m_btnBpsk31ClearRx, &QPushButton::clicked,
                this, &MainWindow::clearBpsk31RxText);
    }

    if (m_btnBpsk31LoadTxText != nullptr) {
        connect(m_btnBpsk31LoadTxText, &QPushButton::clicked,
                this, &MainWindow::loadBpsk31TxTextFile);
    }

    if (m_btnBpsk31ClearTx != nullptr) {
        connect(m_btnBpsk31ClearTx, &QPushButton::clicked,
                this, &MainWindow::clearBpsk31TxText);
    }

    if (m_btnBpsk31Send != nullptr) {
        connect(m_btnBpsk31Send, &QPushButton::clicked,
                this, &MainWindow::sendBpsk31TxText);
    }

    for (int i = 0; i < m_bpsk31MacroButtons.size(); ++i) {
        QPushButton *button = m_bpsk31MacroButtons.at(i);
        connect(button, &QPushButton::clicked,
                this, [this, i]() { sendTextMacro(i); });
    }

    if (m_txtBpsk31Tx != nullptr) {
        connect(m_txtBpsk31Tx, &QPlainTextEdit::textChanged,
                this, &MainWindow::updateTxPreview);
    }

    if (m_cmbMfskVariant != nullptr) {
        connect(m_cmbMfskVariant, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, [this](int) { applyMfskSettings(); populateQsoFormDefaults(m_mfskQsoForm, MfskDecoder::modeName()); });
    }

    if (m_spinMfskCenterHz != nullptr) {
        connect(m_spinMfskCenterHz, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int) { applyMfskSettings(); });
    }

    if (m_chkMfskAfc != nullptr) {
        connect(m_chkMfskAfc, &QCheckBox::toggled,
                this, [this](bool) { applyMfskSettings(); });
    }

    if (m_spinMfskAfcRangeHz != nullptr) {
        connect(m_spinMfskAfcRangeHz, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int) { applyMfskSettings(); });
    }

    if (m_btnMfskClearRx != nullptr) {
        connect(m_btnMfskClearRx, &QPushButton::clicked,
                this, &MainWindow::clearMfskRxText);
    }

    if (m_btnMfskLoadTxText != nullptr) {
        connect(m_btnMfskLoadTxText, &QPushButton::clicked,
                this, &MainWindow::loadMfskTxTextFile);
    }

    if (m_btnMfskClearTx != nullptr) {
        connect(m_btnMfskClearTx, &QPushButton::clicked,
                this, &MainWindow::clearMfskTxText);
    }

    if (m_btnMfskSend != nullptr) {
        connect(m_btnMfskSend, &QPushButton::clicked,
                this, &MainWindow::sendMfskTxText);
    }

    for (int i = 0; i < m_mfskMacroButtons.size(); ++i) {
        QPushButton *button = m_mfskMacroButtons.at(i);
        connect(button, &QPushButton::clicked,
                this, [this, i]() { sendTextMacro(i); });
    }

    if (m_txtMfskTx != nullptr) {
        connect(m_txtMfskTx, &QPlainTextEdit::textChanged,
                this, &MainWindow::updateTxPreview);
    }

    if (m_spinCwToneHz != nullptr) {
        connect(m_spinCwToneHz, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int) { applyCwSettings(); });
    }
    if (m_spinCwTxToneHz != nullptr) {
        connect(m_spinCwTxToneHz, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int) { applyCwSettings(); });
    }

    for (QSpinBox *spin : {m_spinCwWpmA, m_spinCwWpmB, m_spinCwTxWpm}) {
        if (spin != nullptr) {
            connect(spin, QOverload<int>::of(&QSpinBox::valueChanged),
                    this, [this](int) { applyCwSettings(); });
        }
    }

    if (m_chkCwAutoWpmA != nullptr) {
        connect(m_chkCwAutoWpmA, &QCheckBox::toggled,
                this, [this](bool checked) {
                    if (m_spinCwWpmA != nullptr) m_spinCwWpmA->setEnabled(!checked);
                    applyCwSettings();
                });
    }
    if (m_chkCwAutoWpmB != nullptr) {
        connect(m_chkCwAutoWpmB, &QCheckBox::toggled,
                this, [this](bool checked) {
                    if (m_spinCwWpmB != nullptr) m_spinCwWpmB->setEnabled(!checked);
                    applyCwSettings();
                });
    }

    if (m_spinCwBandwidthHz != nullptr) {
        connect(m_spinCwBandwidthHz, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int) { applyCwSettings(); });
    }

    if (m_chkCwAutoBandwidth != nullptr) {
        connect(m_chkCwAutoBandwidth, &QCheckBox::toggled,
                this, [this](bool checked) {
                    if (m_spinCwBandwidthHz != nullptr) m_spinCwBandwidthHz->setEnabled(!checked);
                    applyCwSettings();
                });
    }

    if (m_chkCwAfc != nullptr) {
        connect(m_chkCwAfc, &QCheckBox::toggled,
                this, [this](bool) { applyCwSettings(); });
    }

    if (m_spinCwAfcRangeHz != nullptr) {
        connect(m_spinCwAfcRangeHz, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int) { applyCwSettings(); });
    }

    if (m_btnCwClearRx != nullptr) {
        connect(m_btnCwClearRx, &QPushButton::clicked,
                this, &MainWindow::clearCwRxAText);
    }
    if (m_btnCwClearRxB != nullptr) {
        connect(m_btnCwClearRxB, &QPushButton::clicked,
                this, &MainWindow::clearCwRxBText);
    }
    if (m_btnCwLoadTxText != nullptr) {
        connect(m_btnCwLoadTxText, &QPushButton::clicked,
                this, &MainWindow::loadCwTxTextFile);
    }
    if (m_btnCwClearTx != nullptr) {
        connect(m_btnCwClearTx, &QPushButton::clicked,
                this, &MainWindow::clearCwTxText);
    }
    if (m_btnCwSend != nullptr) {
        connect(m_btnCwSend, &QPushButton::clicked,
                this, &MainWindow::sendCwTxText);
    }
    for (int i = 0; i < m_cwMacroButtons.size(); ++i) {
        QPushButton *button = m_cwMacroButtons.at(i);
        connect(button, &QPushButton::clicked,
                this, [this, i]() { sendTextMacro(i); });
    }
    if (m_txtCwTx != nullptr) {
        connect(m_txtCwTx, &QPlainTextEdit::textChanged,
                this, &MainWindow::updateTxPreview);
    }

    if (m_cmbHellVariant != nullptr) {
        connect(m_cmbHellVariant, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, [this](int) {
                    const bool fsk105 = (m_cmbHellVariant != nullptr &&
                                         m_cmbHellVariant->currentData().toString() == "FSK105");
                    if (fsk105 && m_spinHellColumnRate != nullptr && qAbs(m_spinHellColumnRate->value() - 17.5) > 0.01) {
                        const QSignalBlocker blockRate(m_spinHellColumnRate);
                        m_spinHellColumnRate->setValue(17.5);
                    }
                    if (fsk105 && m_spinHellBandwidthHz != nullptr && m_spinHellBandwidthHz->value() == 245) {
                        const QSignalBlocker blockBandwidth(m_spinHellBandwidthHz);
                        m_spinHellBandwidthHz->setValue(220);
                    }
                    applyHellSettings();
                    populateQsoFormDefaults(m_hellQsoForm, HellschreiberDecoder::modeName());
                });
    }

    if (m_spinHellToneHz != nullptr) {
        connect(m_spinHellToneHz, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int) { applyHellSettings(); });
    }

    if (m_spinHellColumnRate != nullptr) {
        connect(m_spinHellColumnRate, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                this, [this](double) { applyHellSettings(); });
    }

    if (m_spinHellBandwidthHz != nullptr) {
        connect(m_spinHellBandwidthHz, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int) { applyHellSettings(); });
    }

    if (m_chkHellAfc != nullptr) {
        connect(m_chkHellAfc, &QCheckBox::toggled,
                this, [this](bool) { applyHellSettings(); });
    }

    if (m_spinHellAfcRangeHz != nullptr) {
        connect(m_spinHellAfcRangeHz, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int) { applyHellSettings(); });
    }

    if (m_sliderHellPaperScale != nullptr) {
        connect(m_sliderHellPaperScale, &QSlider::valueChanged,
                this, [this](int) { applyHellSettings(); });
    }

    if (m_btnHellLoadTxText != nullptr) {
        connect(m_btnHellLoadTxText, &QPushButton::clicked,
                this, &MainWindow::loadHellTxTextFile);
    }

    if (m_btnHellClearTx != nullptr) {
        connect(m_btnHellClearTx, &QPushButton::clicked,
                this, &MainWindow::clearHellTxText);
    }

    if (m_btnHellResetImage != nullptr) {
        connect(m_btnHellResetImage, &QPushButton::clicked,
                this, [this]() {
                    if (m_hellDecoder != nullptr) {
                        invokeRxDecoder(m_hellDecoder, &HellschreiberDecoder::reset);
                    }
                });
    }

    if (m_btnHellSend != nullptr) {
        connect(m_btnHellSend, &QPushButton::clicked,
                this, &MainWindow::sendHellTxText);
    }

    for (int i = 0; i < m_hellMacroButtons.size(); ++i) {
        QPushButton *button = m_hellMacroButtons.at(i);
        connect(button, &QPushButton::clicked,
                this, [this, i]() { sendTextMacro(i); });
    }

    if (m_txtHellTx != nullptr) {
        connect(m_txtHellTx, &QPlainTextEdit::textChanged,
                this, &MainWindow::updateTxPreview);
    }



    if (m_editFt8DxCall != nullptr) {
        connect(m_editFt8DxCall, &QLineEdit::textChanged,
                this, [this](const QString &) { applyFt8Settings(); });
    }
    if (m_editFt8DxGrid != nullptr) {
        connect(m_editFt8DxGrid, &QLineEdit::textChanged,
                this, [this](const QString &) { applyFt8Settings(); });
    }
    if (m_cmbFt8Band != nullptr) {
        connect(m_cmbFt8Band, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, [this](int) {
                    pauseAutoStage(QStringLiteral("band change"));   // new situation: the operator selects the Auto stage again
                    retireFtBandHistory(m_settings.ft8Band, m_cmbFt8Band->currentText());
                    applyFt8Settings();
                    qsyRigToSelectedFtBand();
                    updateFtBandFrequencyUi();
                    updateCatRotatorQsoTarget(QStringLiteral("FT band changed"));
                });
    }
    if (m_spinFt8RxFreq != nullptr) {
        connect(m_spinFt8RxFreq, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int) {
                    applyFt8Settings();   // the decode table's filters do not depend on the RX marker
                });
    }
    if (m_spinFt8TxFreq != nullptr) {
        connect(m_spinFt8TxFreq, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int) { applyFt8Settings(); });
    }
    // v2.19: no FT decoder-engine combo. The receive path is fixed;
    // operators only choose the Fast or Deep decode mode.
    if (m_radioFt8TxFirst != nullptr) {
        connect(m_radioFt8TxFirst, &QRadioButton::toggled,
                this, [this](bool checked) { if (checked) applyFt8Settings(); });
    }
    if (m_radioFt8TxSecond != nullptr) {
        connect(m_radioFt8TxSecond, &QRadioButton::toggled,
                this, [this](bool checked) { if (checked) applyFt8Settings(); });
    }
    if (m_btnFt8GenerateStd != nullptr) {
        connect(m_btnFt8GenerateStd, &QPushButton::clicked,
                this, &MainWindow::refreshFt8StandardMessages);
    }
    if (m_tableFt8Rx != nullptr) {
        connect(m_tableFt8Rx, &QTableWidget::itemDoubleClicked,
                this, &MainWindow::handleFt8DecodeDoubleClicked);
    }
    if (m_tableFt8QsoHistory != nullptr) {
        m_tableFt8QsoHistory->setToolTip(uiText("ft_history_activation_tooltip",
            "Double-click a valid FT QSO activity row to select its correspondent/message. Press TX explicitly to transmit."));
        connect(m_tableFt8QsoHistory, &QTableWidget::itemDoubleClicked,
                this, &MainWindow::handleFt8QsoHistoryDoubleClicked);
    }
    if (m_tableFt8TxMessages != nullptr) {
        connect(m_tableFt8TxMessages, &QTableWidget::itemSelectionChanged,
                this, [this]() {
                    if (m_tableFt8TxMessages == nullptr) {
                        return;
                    }
                    const QList<QTableWidgetItem *> selected = m_tableFt8TxMessages->selectedItems();
                    if (!selected.isEmpty() && !m_ft8PendingTxArmed && !m_txRunning) {
                        setFt8ActiveTxRow(selected.first()->row());
                        updateFt8SequencerUi();
                    }
                });
    }
    if (m_btnFt8ClearRx != nullptr) {
        connect(m_btnFt8ClearRx, &QPushButton::clicked,
                this, &MainWindow::clearFt8DecodeList);
    }
    if (m_btnFt8Rx != nullptr) {
        connect(m_btnFt8Rx, &QPushButton::clicked,
                this, &MainWindow::startFt8RxShell);
    }
    if (m_btnFt8Tx != nullptr) {
        connect(m_btnFt8Tx, &QPushButton::clicked,
                this, &MainWindow::startFt8TxShell);
    }
    M3ButtonFeedback::install();   // pressed buttons flash; STOP buttons red
    for (QAbstractButton *stop : {static_cast<QAbstractButton *>(m_btnFt8Stop), static_cast<QAbstractButton *>(m_btnMsk144Stop),
                                  static_cast<QAbstractButton *>(m_btnQ65Stop), static_cast<QAbstractButton *>(m_btnJs8Stop),
                                  static_cast<QAbstractButton *>(m_btnStopImageTx), static_cast<QAbstractButton *>(m_btnRadioTelescopeStopScan)})
        M3ButtonFeedback::markStop(stop);
    if (m_btnFt8Stop != nullptr) {
        connect(m_btnFt8Stop, &QPushButton::clicked, this, [this]() {
            // A second click on the red STOP lifts the STOP lock (not within the first 800 ms, so a hasty double-click
            // never undoes a STOP). Nothing is sent by this click; with Auto mode on, the paused stage still has to be
            // selected again.
            if (m_ft8OperatorStopLatched && m_ft8StopLatchedSinceMs > 0 &&
                QDateTime::currentMSecsSinceEpoch() - m_ft8StopLatchedSinceMs > 800) {
                m_ft8OperatorStopLatched = false;
                m_ft8StopLatchedSinceMs = 0;
                appendLog(m_ft8AutoModeEnabled
                              ? uiText("ft_stop_released_auto_log", "STOP released. Automatic transmissions stay paused until the Auto stage is selected again.")
                              : uiText("ft_stop_released_log", "STOP released. Manual operation continues."));
                updateStopLatchIndicator();
                updateAutoStageStatus();
                return;
            }
            stopFt8Shell();
        });
    }
    if (m_btnFt8ClearDx != nullptr) {
        connect(m_btnFt8ClearDx, &QPushButton::clicked, this, &MainWindow::clearFt8Dx);
    }
    if (m_chkFt8AutoSeq != nullptr) {
        connect(m_chkFt8AutoSeq, &QCheckBox::toggled,
                this, [this](bool) { applyFt8Settings(); });
    }
    if (m_chkFt8CqRepeat != nullptr) {
        connect(m_chkFt8CqRepeat, &QCheckBox::toggled,
                this, &MainWindow::handleFt8AutoCqToggled);
    }
    if (m_chkFt8AutoLog != nullptr) {
        connect(m_chkFt8AutoLog, &QCheckBox::toggled,
                this, [this](bool) { applyFt8Settings(); });
    }
    if (m_chkFt8CallerQueue != nullptr) {
        connect(m_chkFt8CallerQueue, &QCheckBox::toggled, this, [this](bool enabled) {
            m_settings.ft8QueueCallers = enabled;
            if (!enabled) {
                clearFt8CallerQueue(QStringLiteral("operator disabled caller queue"));
            } else {
                updateFt8SessionQueueUi();
                showFt8CallerQueue();
                QTimer::singleShot(0, this, [this]() { activateNextFt8QueuedCaller(); });
            }
            applyFt8Settings();
        });
    }
    if (m_chkFt8FullAutoQso != nullptr) {
        connect(m_chkFt8FullAutoQso, &QCheckBox::toggled,
                this, &MainWindow::handleFt8FullAutoQsoToggled);
    }
    if (m_chkFt8HoldTxFreq != nullptr) {
        connect(m_chkFt8HoldTxFreq, &QCheckBox::toggled,
                this, [this](bool checked) {
                    // Hold TX frequency is the TX strategy "fixed marker": ticking selects it, unticking goes back to
                    // the automatic free slot. (Unticking used to keep "fixed", so the box ticked itself again.)
                    if (m_cmbFt8TxStrategy != nullptr &&
                        (checked || ft8TxFrequencyStrategyKey() == QStringLiteral("fixed"))) {
                        const int idx = m_cmbFt8TxStrategy->findData(checked ? QStringLiteral("fixed") : QStringLiteral("auto_free"));
                        if (idx >= 0) {
                            const QSignalBlocker block(m_cmbFt8TxStrategy);
                            m_cmbFt8TxStrategy->setCurrentIndex(idx);
                        }
                    }
                    applyFt8Settings();
                });
    }
    if (m_cmbFt8TxStrategy != nullptr) {
        connect(m_cmbFt8TxStrategy, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, [this](int) {
                    const bool fixed = ft8TxFrequencyStrategyKey() == QStringLiteral("fixed");
                    if (m_chkFt8HoldTxFreq != nullptr && m_chkFt8HoldTxFreq->isChecked() != fixed) {
                        const QSignalBlocker block(m_chkFt8HoldTxFreq);
                        m_chkFt8HoldTxFreq->setChecked(fixed);
                    }
                    applyFt8Settings();
                });
    }
    if (m_chkFt8DeepDecode != nullptr) {
        connect(m_chkFt8DeepDecode, &QCheckBox::toggled,
                this, [this](bool enabled) {
                    // Deprecated compatibility checkbox.  The visible UI now
                    // exposes only Fast and Adaptive decode depth.
                    if (enabled && m_chkFt8DspPlusDecode != nullptr && m_chkFt8DspPlusDecode->isChecked()) {
                        const QSignalBlocker block(m_chkFt8DspPlusDecode);
                        m_chkFt8DspPlusDecode->setChecked(false);
                    }
                    applyFt8Settings();
                });
    }
    if (m_chkFt8DspPlusDecode != nullptr) {
        connect(m_chkFt8DspPlusDecode, &QCheckBox::toggled,
                this, [this](bool enabled) {
                    // Deprecated compatibility checkbox.  v3.25 no longer
                    // exposes Deep/DSP++ modes.
                    if (enabled && m_chkFt8DeepDecode != nullptr && m_chkFt8DeepDecode->isChecked()) {
                        const QSignalBlocker block(m_chkFt8DeepDecode);
                        m_chkFt8DeepDecode->setChecked(false);
                    }
                    applyFt8Settings();
                });
    }
    if (m_cmbFtLiveDecodeDepth != nullptr) {
        connect(m_cmbFtLiveDecodeDepth, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, [this](int) { applyFt8Settings(); });
    }
    if (m_btnFt8AnalyzeWav != nullptr) {
        connect(m_btnFt8AnalyzeWav, &QPushButton::clicked,
                this, &MainWindow::openFtWavFile);
    }
    if (m_btnFtDecodeAnalyzeWav != nullptr) {
        connect(m_btnFtDecodeAnalyzeWav, &QPushButton::clicked,
                this, &MainWindow::openFtWavFile);
    }
    if (m_spinFt8CqTimeoutMin != nullptr) {
        connect(m_spinFt8CqTimeoutMin, QOverload<int>::of(&QSpinBox::valueChanged),
                this, &MainWindow::handleFt8CqRepeatCountChanged);
    }
    if (m_spinFt8NoResponseLimit != nullptr) {
        connect(m_spinFt8NoResponseLimit, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int) { applyFt8Settings(); });
    }

    connect(&m_pttTestTimer, &QTimer::timeout,
            this, &MainWindow::finishPttTest);

    connect(m_audioEngine, &AudioEngine::levelChanged,
            this, &MainWindow::handleAudioLevel);

    connect(m_audioEngine, &AudioEngine::inputRequestFinished, this,
            [this](quint64 request, bool starting, bool success) {
                if (request != m_audioInputRequest || m_shutdownInProgress) return;
                m_rxStartPending = false;
                m_rxStopPending = false;
                if (starting) {
                    if (success) handleAudioStarted();
                    else { setReceiverRunning(false); appendLog("RX start failed."); }
                } else {
                    auto completion = std::move(m_audioStopCompletion);
                    m_audioStopCompletion = {};
                    handleAudioStopped();
                    if (completion) completion();
                }
            });

    connect(m_audioEngine, &AudioEngine::errorOccurred,
            this, &MainWindow::handleAudioError);

    connect(m_audioEngine, &AudioEngine::diagnosticMessage,
            this, [this](const QString &message) {
                appendLog(message);
            });

    if (m_rxAudioRecorder != nullptr) {
        connect(m_rxAudioRecorder, &RxAudioRecorder::recordingStarted,
                this, [this](const QString &fileName, int sampleRate) {
                    m_rxAudioRecordingActive = true;
                    m_pendingRxRecordingPath.clear();
                    appendLog(uiText("log.rx_recording_started",
                                     "RX audio recording started:") +
                              QStringLiteral(" %1 (%2 Hz mono PCM)")
                                  .arg(fileName)
                                  .arg(sampleRate));
                    statusBar()->showMessage(uiText("status.rx_recording",
                                                    "Recording RX audio") +
                                             QStringLiteral(": %1")
                                                 .arg(QFileInfo(fileName).fileName()));
                    updateRxAudioRecordingActions();
                }, Qt::QueuedConnection);
        connect(m_rxAudioRecorder, &RxAudioRecorder::recordingStopped,
                this, [this](const QString &fileName, quint64 samples, qint64 bytes) {
                    m_rxAudioRecordingActive = false;
                    const double seconds = m_audioEngine != nullptr && m_audioEngine->sampleRate() > 0
                        ? static_cast<double>(samples) / m_audioEngine->sampleRate() : 0.0;
                    appendLog(uiText("log.rx_recording_stopped",
                                     "RX audio recording saved:") +
                              QStringLiteral(" %1 (%2 s, %3 bytes)")
                                  .arg(fileName)
                                  .arg(seconds, 0, 'f', 1)
                                  .arg(bytes));
                    statusBar()->clearMessage();
                    updateRxAudioRecordingActions();
                }, Qt::QueuedConnection);
        connect(m_rxAudioRecorder, &RxAudioRecorder::recordingError,
                this, [this](const QString &message) {
                    m_rxAudioRecordingActive = false;
                    m_pendingRxRecordingPath.clear();
                    appendLog(message);
                    QMessageBox::warning(this, uiText("audio_recording_title",
                                                      "RX audio recording"),
                                         message);
                    statusBar()->clearMessage();
                    updateRxAudioRecordingActions();
                }, Qt::QueuedConnection);
    }
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (event != nullptr && m_tableFt8Rx != nullptr && watched == m_tableFt8Rx->viewport() &&
        (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::ContextMenu)) {
        // Ctrl + right click on a decode line: put its station in the queue, without opening the queue window.
        const bool ctrl = QApplication::keyboardModifiers() & Qt::ControlModifier;
        if (event->type() == QEvent::ContextMenu && ctrl) return true;
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (event->type() == QEvent::MouseButtonPress && mouse->button() == Qt::RightButton && (mouse->modifiers() & Qt::ControlModifier)) {
            const int row = m_tableFt8Rx->rowAt(mouse->pos().y());
            QTableWidgetItem *line = row >= 0 ? m_tableFt8Rx->item(row, 4) : nullptr;
            // Copied first: adding can end a CQ series and refresh the table under the item.
            const QString lineMessage = line != nullptr ? line->data(kFtDecodeRole).value<Ft8RxDecoder::Decode>().message : QString();
            const bool added = line != nullptr && addFtDecodeToCqWorkList(line, false);
            const QString addedCall = added ? FtDecodedText::parse(lineMessage, stationCallsign()).senderCall : QString();
            const QString cqCall = added ? FtDecodedText::cqersCall(lineMessage) : QString();
            appendLog(added ? uiText("ft_queue_added_one_log", "FT queue: %1 added; %2 entries.").arg(cqCall.isEmpty() ? addedCall : cqCall).arg(m_workQueue.size())
                            : uiText("ft_queue_add_refused_log", "FT queue: this line has no station to add (own TX, hash, blocked, my call or already a caller)."));
            if (added) { refreshFtCqWorkListUi(); updateFt8SessionQueueUi(); }
            return true;
        }
    }
    if (event != nullptr && event->type() == QEvent::MouseButtonPress && m_tableFt8TxMessages != nullptr &&
        watched == m_tableFt8TxMessages->viewport()) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() == Qt::LeftButton && (mouse->modifiers() & Qt::ControlModifier) &&
            m_tableFt8TxMessages->rowAt(mouse->pos().y()) == FtStandardMessageSet::Tx2Locator) {
            toggleFt8SkipLocatorAnswer();
            return true;   // no selection change: Ctrl+click only switches Tx2
        }
    }
    if (event != nullptr && m_scrollHellRaster != nullptr && watched == m_scrollHellRaster->viewport() &&
        (event->type() == QEvent::Resize || event->type() == QEvent::Show)) {
        m_hellPaperWidthTimer.start();
    }
    if (event != nullptr && event->type() == QEvent::Wheel) {
        if (auto *combo = qobject_cast<QComboBox *>(watched)) {
            if (combo->view() == nullptr || !combo->view()->isVisible()) {
                // Hand the wheel to the surrounding scroll area instead.
                for (QWidget *p = combo->parentWidget(); p != nullptr; p = p->parentWidget()) {
                    if (auto *area = qobject_cast<QAbstractScrollArea *>(p)) {
                        QCoreApplication::sendEvent(area->viewport(), event);
                        break;
                    }
                }
                return true;
            }
        }
    }
    if (event != nullptr && watched != nullptr && watched == m_quickBandRow && event->type() == QEvent::Wheel) {
        auto *wheelEvent = static_cast<QWheelEvent *>(event);
        if ((wheelEvent->modifiers() & Qt::ControlModifier) && wheelEvent->angleDelta().y() != 0)
            stepBandByWheel(wheelEvent->angleDelta().y() > 0 ? 1 : -1);
        return true;
    }
    if (event != nullptr && watched != nullptr && watched == m_rigDigitOverlay && event->type() == QEvent::Paint) {
        QPainter painter(m_rigDigitOverlay);
        painter.fillRect(m_rigDigitOverlay->rect(), QColor(0xF2, 0x8C, 0x00));   // bar under the digit
        return true;
    }
    if (event != nullptr && watched != nullptr && watched == m_lcdRigReadoutFrequency) {
        // No mouse-wheel tuning (accidental QSYs while scrolling): click a digit,
        // then change it with the arrow keys or the small arrow buttons.
        if (event->type() == QEvent::Wheel) {
            // Ctrl + wheel changes the band (preferred bands); the plain wheel does nothing.
            auto *wheelEvent = static_cast<QWheelEvent *>(event);
            if ((wheelEvent->modifiers() & Qt::ControlModifier) && wheelEvent->angleDelta().y() != 0)
                stepBandByWheel(wheelEvent->angleDelta().y() > 0 ? 1 : -1);
            event->accept();
            return true;
        }
        if (event->type() == QEvent::MouseButtonPress) {
            auto *mouse = static_cast<QMouseEvent *>(event);
            if (mouse->button() == Qt::LeftButton) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
                selectRigDigit(rigDigitPowerAt(mouse->position().x()));
#else
                selectRigDigit(rigDigitPowerAt(mouse->pos().x()));
#endif
                m_lcdRigReadoutFrequency->setFocus(Qt::MouseFocusReason);
                return true;
            }
        }
        if (event->type() == QEvent::KeyPress && m_rigDigitPower >= 0) {
            const int key = static_cast<QKeyEvent *>(event)->key();
            if (key == Qt::Key_Up || key == Qt::Key_Down) { tuneRigByStep(key == Qt::Key_Up ? 1 : -1, m_rigDigitPower); return true; }
            if (key == Qt::Key_Left) { selectRigDigit(qMin(m_rigDigitPower + 1, m_lcdRigReadoutFrequency->digitCount() - 1)); return true; }
            if (key == Qt::Key_Right) { selectRigDigit(qMax(m_rigDigitPower - 1, 0)); return true; }
            if (key == Qt::Key_Escape) { selectRigDigit(-1); return true; }
        }
        if (event->type() == QEvent::FocusOut) {
            // The arrow buttons take no focus; anything else ends the selection.
            selectRigDigit(-1);
        }
        if (event->type() == QEvent::Resize) layoutRigDigitMarkers();
        if (event->type() == QEvent::MouseButtonDblClick) {
            promptRigFrequency();
            event->accept();
            return true;
        }
    }
    if (event != nullptr && event->type() == QEvent::MouseButtonRelease) {
        QWidget *viewport = qobject_cast<QWidget *>(watched);
        QPlainTextEdit *terminal = (viewport != nullptr) ? qobject_cast<QPlainTextEdit *>(viewport->parentWidget()) : nullptr;
        if (terminal == m_txtRttyRx || terminal == m_txtBpsk31Rx ||
            terminal == m_txtMfskRx || terminal == m_txtCwRx || terminal == m_txtCwRxB) {
            auto *mouse = static_cast<QMouseEvent *>(event);
            if (mouse != nullptr && mouse->button() == Qt::LeftButton) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
                const QPoint pos = mouse->position().toPoint();
#else
                const QPoint pos = mouse->pos();
#endif
                const QTextCursor clickedCursor = terminal->cursorForPosition(pos);
                const int clickPos = clickedCursor.position();
                const QString text = terminal->toPlainText().toUpper();
                if ((terminal == m_txtRttyRx || terminal == m_txtCwRx || terminal == m_txtCwRxB) &&
                    fillRttyContestFieldFromClick(terminal, clickPos, text)) {
                    event->accept();
                    return true;
                }
                const QRegularExpression re(QStringLiteral("(?<![A-Z0-9/])(?:[A-Z0-9]{1,4}/)?[A-Z0-9]{1,3}[0-9][A-Z]{1,4}(?:/[A-Z0-9]{1,4})?(?![A-Z0-9/])"),
                                            QRegularExpression::CaseInsensitiveOption);
                QRegularExpressionMatchIterator it = re.globalMatch(text);
                while (it.hasNext()) {
                    const QRegularExpressionMatch match = it.next();
                    if (clickPos < match.capturedStart() || clickPos >= match.capturedEnd()) {
                        continue;
                    }
                    const QString call = AdifLogbook::normalizeCallsign(match.captured(0));
                    if (call.size() < 3) {
                        break;
                    }
                    QsoFormWidgets *form = qsoFormForTerminal(terminal);
                    if (form != nullptr && form->callsign != nullptr) {
                        form->callsign->setText(call);
                        if (form->mode != nullptr && form->mode->text().trimmed().isEmpty()) {
                            form->mode->setText(currentAdifMode());
                        }
                        appendLog(QStringLiteral("QSO callsign autofill from RX text: %1").arg(call));
                    }
                    event->accept();
                    return true;
                }
            }
        }
    }
    return QMainWindow::eventFilter(watched, event);
}
