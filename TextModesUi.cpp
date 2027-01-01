// Text modes of MainWindow (RTTY, BPSK/QPSK, MFSK, CW, Feld Hell): pages, settings, RX/TX text, macros, TX highlighting.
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
#include "widgets/LedVuMeterWidget.h"
#include "MainWindowDetail.h"   // after all includes: its helpers use them

using namespace m3mw;

void MainWindow::setupRttyPage()
{
    if (ui->stkModeSettings == nullptr) {
        return;
    }

    // Frequency groups of all modes live in the Frequency tab (see
    // ModeFrequencyUi.cpp); SSTV and weather fax pages come from the .ui file.
    installModeFrequencyGroup(QStringLiteral("SSTV"));
    installModeFrequencyGroup(QStringLiteral("WEFAX"));

    m_pageRttySettings = new QWidget(ui->stkModeSettings);
    QVBoxLayout *outerLayout = new QVBoxLayout(m_pageRttySettings);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(8);
    installModeFrequencyGroup(QStringLiteral("RTTY"));

    QGroupBox *settingsGroup = new QGroupBox("RTTY settings", m_pageRttySettings);
    settingsGroup->setProperty("modeSetup", true);   // -> Parameters tab (organizeSidePanel)
    settingsGroup->setStyleSheet(QString());
    QGridLayout *grid = new QGridLayout(settingsGroup);
    grid->setContentsMargins(8, 8, 8, 8);
    grid->setHorizontalSpacing(6);
    grid->setVerticalSpacing(6);

    m_cmbRttyPreset = new QComboBox(settingsGroup);
    m_spinRttyBaud = new QDoubleSpinBox(settingsGroup);
    m_spinRttyShiftHz = new QSpinBox(settingsGroup);
    m_spinRttyMarkHz = new QSpinBox(settingsGroup);
    m_chkRttyReverse = new QCheckBox("Reverse polarity", settingsGroup);
    m_chkRttyNarrowFilter = new QCheckBox("Narrow Mark/Space filter", settingsGroup);
    m_chkRttyAfc = new QCheckBox("AFC", settingsGroup);
    m_chkRttyWaterfallTextOverlay = new QCheckBox(
        uiText("rtty_waterfall_text_overlay", "Show decoded text on waterfall"),
        settingsGroup);
    m_spinRttyAfcRangeHz = new QSpinBox(settingsGroup);

    m_spinRttyBaud->setRange(10.0, 300.0);
    m_spinRttyBaud->setDecimals(2);
    m_spinRttyBaud->setSingleStep(0.01);
    m_spinRttyBaud->setSuffix(" baud");

    m_spinRttyShiftHz->setRange(50, 1200);
    m_spinRttyShiftHz->setSingleStep(5);
    m_spinRttyShiftHz->setSuffix(" Hz");

    m_spinRttyMarkHz->setRange(300, 4900);
    m_spinRttyMarkHz->setSingleStep(5);
    m_spinRttyMarkHz->setSuffix(" Hz");

    m_spinRttyAfcRangeHz->setRange(5, 100);
    m_spinRttyAfcRangeHz->setSingleStep(5);
    m_spinRttyAfcRangeHz->setPrefix(QString::fromUtf8("±"));
    m_spinRttyAfcRangeHz->setSuffix(" Hz");

    grid->addWidget(new QLabel("Preset", settingsGroup), 0, 0);
    grid->addWidget(m_cmbRttyPreset, 0, 1, 1, 2);
    grid->addWidget(new QLabel("Baud", settingsGroup), 1, 0);
    grid->addWidget(m_spinRttyBaud, 1, 1, 1, 2);
    grid->addWidget(new QLabel("Shift", settingsGroup), 2, 0);
    grid->addWidget(m_spinRttyShiftHz, 2, 1, 1, 2);
    grid->addWidget(new QLabel("Mark", settingsGroup), 3, 0);
    grid->addWidget(m_spinRttyMarkHz, 3, 1, 1, 2);
    grid->addWidget(m_chkRttyReverse, 4, 0, 1, 3);
    grid->addWidget(m_chkRttyNarrowFilter, 5, 0, 1, 3);
    grid->addWidget(m_chkRttyAfc, 6, 0, 1, 1);
    grid->addWidget(new QLabel("AFC range", settingsGroup), 6, 1);
    grid->addWidget(m_spinRttyAfcRangeHz, 6, 2);
    grid->addWidget(m_chkRttyWaterfallTextOverlay, 7, 0, 1, 3);
    grid->setColumnStretch(1, 1);

    m_chkRttyMultiDecode = new QCheckBox(QStringLiteral("Skimmer"), settingsGroup);
    m_chkRttyMultiDecode->setObjectName(QStringLiteral("rttySkimmerEnabled"));
    m_cmbRttySkimmerDisplay = new QComboBox(settingsGroup);
    m_cmbRttySkimmerDisplay->setObjectName(QStringLiteral("rttySkimmerDisplay"));
    m_cmbRttySkimmerDisplay->addItem(uiText("cw_skimmer_text", "Text"), false);
    m_cmbRttySkimmerDisplay->addItem(uiText("cw_skimmer_cq", "CQ calls only"), true);
    m_spinRttyMaxDecoders = new QSpinBox(settingsGroup);
    m_spinRttyMaxDecoders->setRange(2, 16);
    m_spinRttyMaxDecoders->setObjectName(QStringLiteral("rttySkimmerChannels"));
    m_chkRttyMultiDecode->setToolTip(uiText("rtty_skimmer_help2", "Decode independent Mark/Space pairs across 100–4900 Hz using the selected baud, shift and polarity. The radio filter limits the received band. Text and CQ labels do not change the selected QSO or start TX."));
    grid->addWidget(m_chkRttyMultiDecode, 8, 0);
    grid->addWidget(m_cmbRttySkimmerDisplay, 8, 1, 1, 2);
    grid->addWidget(new QLabel(uiText("skimmer_channels", "Channels"), settingsGroup), 9, 0);
    grid->addWidget(m_spinRttyMaxDecoders, 9, 1, 1, 2);

    QGroupBox *scopeGroup = new QGroupBox("RTTY tuning scope", m_pageRttySettings);
    scopeGroup->setStyleSheet(QString());
    QVBoxLayout *scopeLayout = new QVBoxLayout(scopeGroup);
    scopeLayout->setContentsMargins(10, 12, 10, 10);
    scopeLayout->setSpacing(8);

    m_rttyScopeWidget = new RttyScopeWidget(scopeGroup);
    scopeLayout->addWidget(m_rttyScopeWidget, 0, Qt::AlignHCenter);

    // Contest operation has its own side tab.  Keep the normal RTTY Mode page
    // focused on modem/tuning controls; the contest tab becomes the single
    // operating surface for rules, exchange, score, macros and QSO data.
    m_tabRttyContest = new QWidget(ui->sideTabWidget);
    QVBoxLayout *contestTabOuter = new QVBoxLayout(m_tabRttyContest);
    contestTabOuter->setContentsMargins(0, 0, 0, 0);
    contestTabOuter->setSpacing(0);

    QScrollArea *contestScroll = new QScrollArea(m_tabRttyContest);
    contestScroll->setWidgetResizable(true);
    contestScroll->setFrameShape(QFrame::NoFrame);
    // The side panel is deliberately only 300-340 px wide. Horizontal
    // scrolling made the contest page look about 40% wider than its tab and
    // clipped group titles and the second half of the QSO form. The page is a
    // vertical tool panel: width always follows the viewport, height scrolls.
    contestScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    contestScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    QWidget *contestContent = new QWidget(contestScroll);
    contestContent->setObjectName(QStringLiteral("rttyContestContent"));
    contestContent->setProperty("cockpitCompactPanel", true);
    contestContent->setMinimumWidth(0);
    contestContent->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    contestContent->setStyleSheet(QStringLiteral(
        "QWidget#rttyContestContent QPushButton { padding-left: 4px; padding-right: 4px; min-height: 22px; }"
        "QWidget#rttyContestContent QGroupBox::title { padding-left: 4px; padding-right: 4px; }"));
    QVBoxLayout *contestPageLayout = new QVBoxLayout(contestContent);
    contestPageLayout->setContentsMargins(4, 4, 4, 4);
    contestPageLayout->setSpacing(5);

    QGroupBox *contestGroup = new QGroupBox(uiText("rtty_contest_mode", "Contest mode"), contestContent);
    QGridLayout *contestLayout = new QGridLayout(contestGroup);
    contestLayout->setContentsMargins(6, 6, 6, 6);
    contestLayout->setHorizontalSpacing(5);
    contestLayout->setVerticalSpacing(4);

    m_chkRttyContestMode = new QCheckBox(uiText("rtty_contest_enable", "Enable contest mode"), contestGroup);
    m_cmbRttyContest = new QComboBox(contestGroup);
    m_btnRttyContestReloadRules = new QPushButton(uiText("rtty_rules_reload", "Reload rules"), contestGroup);
    m_btnRttyContestNewSession = new QPushButton(uiText("rtty_contest_new_session", "New contest session"), contestGroup);
    m_spinRttyContestSerial = new QSpinBox(contestGroup);
    m_spinRttyContestSerial->setRange(1, 999999);
    m_lblRttyContestSerial = new QLabel(uiText("rtty_next_serial", "Next serial"), contestGroup);
    m_lblRttyContestRuleStatus = new QLabel(contestGroup);
    m_lblRttyContestRuleStatus->setWordWrap(true);
    m_lblRttyContestSessionStatus = new QLabel(contestGroup);
    m_lblRttyContestSessionStatus->setWordWrap(true);
    m_lblRttyContestExchange = new QLabel(uiText("rtty_contest_exchange_empty", "Exchange: —"), contestGroup);
    m_lblRttyContestExchange->setWordWrap(true);
    m_lblRttyContestBandSource = new QLabel(uiText("rtty_band_source_manual", "Band: %1 · Manual").arg(QStringLiteral("—")), contestGroup);
    m_lblRttyContestBandSource->setWordWrap(true);

    // Long contest names must not dictate the minimum width of the whole page.
    // The compact action buttons keep their text-sized width and sit on their
    // own rows, so translated labels cannot create a third oversized column.
    m_cmbRttyContest->setMinimumWidth(0);
    m_cmbRttyContest->setMinimumContentsLength(8);
    m_cmbRttyContest->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_cmbRttyContest->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    m_spinRttyContestSerial->setMinimumWidth(0);
    m_spinRttyContestSerial->setMaximumWidth(100);
    m_spinRttyContestSerial->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    for (QPushButton *button : {m_btnRttyContestReloadRules, m_btnRttyContestNewSession}) {
        button->setMinimumWidth(0);
        button->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    }

    contestLayout->addWidget(m_chkRttyContestMode, 0, 0, 1, 2);
    contestLayout->addWidget(new QLabel(uiText("rtty_contest", "Contest"), contestGroup), 1, 0);
    contestLayout->addWidget(m_cmbRttyContest, 1, 1);
    contestLayout->addWidget(m_lblRttyContestSerial, 2, 0);
    contestLayout->addWidget(m_spinRttyContestSerial, 2, 1, Qt::AlignLeft);
    contestLayout->addWidget(m_btnRttyContestReloadRules, 3, 0, 1, 2, Qt::AlignRight);
    contestLayout->addWidget(m_btnRttyContestNewSession, 4, 0, 1, 2, Qt::AlignRight);
    contestLayout->addWidget(m_lblRttyContestSessionStatus, 5, 0, 1, 2);
    contestLayout->addWidget(m_lblRttyContestExchange, 6, 0, 1, 2);
    contestLayout->addWidget(m_lblRttyContestBandSource, 7, 0, 1, 2);

    m_rttyContestFieldsHost = new QWidget(contestGroup);
    m_rttyContestFieldsLayout = new QGridLayout(m_rttyContestFieldsHost);
    m_rttyContestFieldsLayout->setContentsMargins(0, 2, 0, 2);
    m_rttyContestFieldsLayout->setHorizontalSpacing(6);
    m_rttyContestFieldsLayout->setVerticalSpacing(4);
    m_rttyContestFieldsLayout->setColumnStretch(1, 1);
    contestLayout->addWidget(m_rttyContestFieldsHost, 8, 0, 1, 2);

    QGroupBox *scoreBox = new QGroupBox(uiText("rtty_contest_score", "Contest score"), contestGroup);
    QGridLayout *scoreLayout = new QGridLayout(scoreBox);
    m_lblRttyContestSessionQsoCount = new QLabel(QStringLiteral("0"), scoreBox);
    m_lblRttyContestQsoCount = new QLabel(QStringLiteral("0"), scoreBox);
    m_lblRttyContestMultiplierCount = new QLabel(QStringLiteral("0"), scoreBox);
    m_lblRttyContestPoints = new QLabel(QStringLiteral("0"), scoreBox);
    m_lblRttyContestTotal = new QLabel(QStringLiteral("0"), scoreBox);
    QFont totalFont = m_lblRttyContestTotal->font();
    totalFont.setBold(true);
    m_lblRttyContestTotal->setFont(totalFont);
    scoreLayout->addWidget(new QLabel(uiText("rtty_score_session_qso", "Session QSOs"), scoreBox), 0, 0);
    scoreLayout->addWidget(m_lblRttyContestSessionQsoCount, 0, 1);
    scoreLayout->addWidget(new QLabel(uiText("rtty_score_qso", "Valid QSOs"), scoreBox), 1, 0);
    scoreLayout->addWidget(m_lblRttyContestQsoCount, 1, 1);
    scoreLayout->addWidget(new QLabel(uiText("rtty_score_mult", "Multipliers"), scoreBox), 2, 0);
    scoreLayout->addWidget(m_lblRttyContestMultiplierCount, 2, 1);
    scoreLayout->addWidget(new QLabel(uiText("rtty_score_points", "QSO points"), scoreBox), 3, 0);
    scoreLayout->addWidget(m_lblRttyContestPoints, 3, 1);
    scoreLayout->addWidget(new QLabel(uiText("rtty_score_total", "Total"), scoreBox), 4, 0);
    scoreLayout->addWidget(m_lblRttyContestTotal, 4, 1);
    scoreLayout->setContentsMargins(6, 6, 6, 6);
    scoreLayout->setHorizontalSpacing(5);
    scoreLayout->setVerticalSpacing(3);
    contestLayout->addWidget(scoreBox, 9, 0, 1, 2);
    contestLayout->addWidget(m_lblRttyContestRuleStatus, 10, 0, 1, 2);
    contestLayout->setColumnStretch(1, 1);
    contestPageLayout->addWidget(contestGroup);

    // Mirror the real RTTY QSO form, rather than creating a second QSO state.
    // Both views edit the same fields bidirectionally and the contest Add button
    // logs through m_rttyQsoForm, keeping serial/scoring transactions single-owner.
    QGroupBox *contestQsoBox = new QGroupBox(uiText("rtty_contest_qso", "Contest QSO"), contestContent);
    QGridLayout *contestQsoLayout = new QGridLayout(contestQsoBox);
    contestQsoLayout->setContentsMargins(6, 6, 6, 6);
    contestQsoLayout->setHorizontalSpacing(5);
    contestQsoLayout->setVerticalSpacing(4);

    m_editRttyContestQsoCall = new QLineEdit(contestQsoBox);
    m_editRttyContestQsoBand = new QLineEdit(contestQsoBox);
    m_editRttyContestQsoRstSent = new QLineEdit(contestQsoBox);
    m_editRttyContestQsoRstReceived = new QLineEdit(contestQsoBox);
    m_editRttyContestQsoMode = new QLineEdit(contestQsoBox);
    m_editRttyContestQsoGrid = new QLineEdit(contestQsoBox);
    m_editRttyContestQsoUtc = new QLineEdit(contestQsoBox);
    m_editRttyContestQsoUtc->setReadOnly(true);
    m_btnRttyContestAddQso = new QPushButton(uiText("qso_add_to_log", "+ Add to log"), contestQsoBox);

    for (QLineEdit *edit : {m_editRttyContestQsoCall,
                            m_editRttyContestQsoBand,
                            m_editRttyContestQsoRstSent,
                            m_editRttyContestQsoRstReceived,
                            m_editRttyContestQsoMode,
                            m_editRttyContestQsoGrid,
                            m_editRttyContestQsoUtc}) {
        edit->setMinimumWidth(0);
        edit->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    }
    m_btnRttyContestAddQso->setMinimumWidth(0);
    m_btnRttyContestAddQso->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);

    contestQsoLayout->addWidget(new QLabel(uiText("qso_callsign", "Callsign"), contestQsoBox), 0, 0);
    contestQsoLayout->addWidget(m_editRttyContestQsoCall, 0, 1);
    contestQsoLayout->addWidget(new QLabel(uiText("band", "Band"), contestQsoBox), 1, 0);
    contestQsoLayout->addWidget(m_editRttyContestQsoBand, 1, 1);
    contestQsoLayout->addWidget(new QLabel(uiText("qso_mode", "Mode"), contestQsoBox), 2, 0);
    contestQsoLayout->addWidget(m_editRttyContestQsoMode, 2, 1);
    contestQsoLayout->addWidget(new QLabel(uiText("qso_rst_sent", "RST sent"), contestQsoBox), 3, 0);
    contestQsoLayout->addWidget(m_editRttyContestQsoRstSent, 3, 1);
    contestQsoLayout->addWidget(new QLabel(uiText("qso_rst_received", "RST received"), contestQsoBox), 4, 0);
    contestQsoLayout->addWidget(m_editRttyContestQsoRstReceived, 4, 1);
    contestQsoLayout->addWidget(new QLabel(uiText("qso_grid", "Grid"), contestQsoBox), 5, 0);
    contestQsoLayout->addWidget(m_editRttyContestQsoGrid, 5, 1);
    contestQsoLayout->addWidget(new QLabel(uiText("qso_utc", "UTC save time"), contestQsoBox), 6, 0);
    contestQsoLayout->addWidget(m_editRttyContestQsoUtc, 6, 1);
    contestQsoLayout->addWidget(m_btnRttyContestAddQso, 7, 0, 1, 2, Qt::AlignRight);
    contestQsoLayout->setColumnStretch(1, 1);
    contestPageLayout->addWidget(contestQsoBox);

    auto connectContestMaster = [this](QsoFormWidgets *form, QLineEdit *field) {
        if (form == nullptr || field == nullptr) return;
        connect(field, &QLineEdit::textChanged, this, [this, form]() {
            if (contestQsoForm() == form) syncContestQsoMirrorFromActiveForm();
        });
    };
    for (QsoFormWidgets *form : {m_rttyQsoForm, m_cwQsoForm}) {
        if (form == nullptr) continue;
        connectContestMaster(form, form->callsign);
        connectContestMaster(form, form->band);
        connectContestMaster(form, form->rstSent);
        connectContestMaster(form, form->rstReceived);
        connectContestMaster(form, form->mode);
        connectContestMaster(form, form->grid);
        connectContestMaster(form, form->utc);
    }
    auto mirrorToActive = [this](QLineEdit *mirror, QLineEdit *QsoFormWidgets::*member) {
        if (mirror == nullptr) return;
        connect(mirror, &QLineEdit::textChanged, this, [this, mirror, member](const QString &text) {
            QsoFormWidgets *form = contestQsoForm();
            QLineEdit *target = form != nullptr ? form->*member : nullptr;
            if (target != nullptr && target->text() != text) target->setText(text);
        });
    };
    mirrorToActive(m_editRttyContestQsoCall, &QsoFormWidgets::callsign);
    mirrorToActive(m_editRttyContestQsoBand, &QsoFormWidgets::band);
    mirrorToActive(m_editRttyContestQsoRstSent, &QsoFormWidgets::rstSent);
    mirrorToActive(m_editRttyContestQsoRstReceived, &QsoFormWidgets::rstReceived);
    mirrorToActive(m_editRttyContestQsoMode, &QsoFormWidgets::mode);
    mirrorToActive(m_editRttyContestQsoGrid, &QsoFormWidgets::grid);
    connect(m_btnRttyContestAddQso, &QPushButton::clicked, this, [this]() {
        addQsoToLogFromForm(contestQsoForm());
    });
    syncContestQsoMirrorFromActiveForm();

    // Contest macros use the single central RTTY macro bar; no duplicate bank here.
    contestPageLayout->addStretch(1);
    contestScroll->setWidget(contestContent);
    contestTabOuter->addWidget(contestScroll);

    if (ui->sideTabWidget != nullptr) {
        const int modeIndex = ui->tabModeSettings != nullptr ? ui->sideTabWidget->indexOf(ui->tabModeSettings) : -1;
        const int insertIndex = modeIndex >= 0 ? modeIndex + 1 : ui->sideTabWidget->count();
        ui->sideTabWidget->insertTab(insertIndex, m_tabRttyContest, uiText("rtty_contest", "Contest"));
    }

    connect(m_chkRttyContestMode, &QCheckBox::toggled, this, [this](bool enabled) {
        QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
        settings.setValue(contestSettingsRoot() + QStringLiteral("/enabled"), enabled);
        refreshRttyContestUi();
    });
    connect(m_cmbRttyContest, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        const RttyContestProfile *profile = currentRttyContestProfile();
        if (profile != nullptr) {
            QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
            settings.setValue(contestSettingsRoot() + QStringLiteral("/profileId"), profile->id);
        }
        refreshRttyContestUi();
    });
    connect(m_spinRttyContestSerial, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int value) {
        const RttyContestProfile *profile = currentRttyContestProfile();
        if (profile == nullptr) return;
        QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
        settings.setValue(contestSettingsRoot() + QStringLiteral("/serial/%1").arg(profile->id), value);
        if (m_lblRttyContestExchange != nullptr) {
            m_lblRttyContestExchange->setText(uiText("rtty_contest_exchange_value", "Exchange: %1").arg(rttyContestExchange(true)));
        }
    });
    connect(m_btnRttyContestReloadRules, &QPushButton::clicked, this, [this]() {
        if (contestContextIsCw()) loadCwContestRules(true);
        else loadRttyContestRules(true);
    });
    connect(m_btnRttyContestNewSession, &QPushButton::clicked, this, [this]() {
        ensureRttyContestSession(true);
        queueContestIndexRebuild();
        refreshRttyContestScore();
    });

    outerLayout->addWidget(settingsGroup);
    placeQsoFormInModePanel(outerLayout, m_rttyQsoForm);
    if (m_rttyQsoForm != nullptr) {
        if (m_rttyQsoForm->band != nullptr) {
            connect(m_rttyQsoForm->band, &QLineEdit::textChanged, this, [this]() {
                updateRttyContestBandFromCat();
                refreshRttyContestScore();
            });
        }
        const QList<QLineEdit *> exchangeEdits = {m_rttyQsoForm->callsign, m_rttyQsoForm->rstSent, m_rttyQsoForm->rstReceived, m_rttyQsoForm->grid};
        for (QLineEdit *edit : exchangeEdits) {
            if (edit == nullptr) continue;
            connect(edit, &QLineEdit::textChanged, this, [this]() {
                if (m_lblRttyContestExchange != nullptr && m_chkRttyContestMode != nullptr && m_chkRttyContestMode->isChecked()) {
                    m_lblRttyContestExchange->setText(uiText("rtty_contest_exchange_value", "Exchange: %1").arg(rttyContestExchange(true)));
                }
                refreshTextMacroButtons();
            });
        }
    }
    outerLayout->addWidget(scopeGroup);
    outerLayout->addStretch(1);

    ui->stkModeSettings->addWidget(m_pageRttySettings);

    populateRttyPresets();
    loadRttySettingsToUi();
    loadRttyContestRules(false);
    loadCwContestRules(false);
    refreshTextMacroButtons();
    updateRttyContestTabVisibility(ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString());
}

void MainWindow::populateRttyPresets()
{
    if (m_cmbRttyPreset == nullptr) {
        return;
    }

    const QSignalBlocker block(m_cmbRttyPreset);
    m_cmbRttyPreset->clear();

    for (const RttyPreset &preset : rttyPresets()) {
        m_cmbRttyPreset->addItem(M3I18n::text(preset.label), preset.key);
    }
}

void MainWindow::loadRttySettingsToUi()
{
    if (m_cmbRttyPreset == nullptr ||
        m_spinRttyBaud == nullptr ||
        m_spinRttyShiftHz == nullptr ||
        m_spinRttyMarkHz == nullptr ||
        m_chkRttyReverse == nullptr ||
        m_chkRttyNarrowFilter == nullptr ||
        m_chkRttyAfc == nullptr ||
        m_spinRttyAfcRangeHz == nullptr) {
        return;
    }

    const QSignalBlocker blockPreset(m_cmbRttyPreset);
    const QSignalBlocker blockBaud(m_spinRttyBaud);
    const QSignalBlocker blockShift(m_spinRttyShiftHz);
    const QSignalBlocker blockMark(m_spinRttyMarkHz);
    const QSignalBlocker blockReverse(m_chkRttyReverse);
    const QSignalBlocker blockNarrowFilter(m_chkRttyNarrowFilter);
    const QSignalBlocker blockAfc(m_chkRttyAfc);
    const QSignalBlocker blockAfcRange(m_spinRttyAfcRangeHz);
    const QSignalBlocker blockDisplay(m_cmbRttySkimmerDisplay);
    m_cmbRttySkimmerDisplay->setCurrentIndex(m_settings.rttySkimmerCqOnly ? 1 : 0);
    m_cmbRttySkimmerDisplay->setEnabled(m_settings.rttyMultiDecodeEnabled);
    m_chkRttyWaterfallTextOverlay->setEnabled(!m_settings.rttyMultiDecodeEnabled);
    const QSignalBlocker blockMulti(m_chkRttyMultiDecode);
    const QSignalBlocker blockWaterfallText(m_chkRttyWaterfallTextOverlay);
    const QSignalBlocker blockMax(m_spinRttyMaxDecoders);

    const int presetIndex = m_cmbRttyPreset->findData(m_settings.rttyPreset);
    m_cmbRttyPreset->setCurrentIndex(qMax(0, presetIndex));

    const RttyPreset preset = rttyPresetByKey(m_cmbRttyPreset->currentData().toString());
    const bool customPreset = (preset.key == "CUSTOM");

    m_spinRttyBaud->setValue(qBound(10.0, customPreset ? m_settings.rttyBaudRate : preset.baud, 300.0));
    m_spinRttyShiftHz->setValue(qBound(50, customPreset ? m_settings.rttyShiftHz : preset.shiftHz, 1200));
    m_spinRttyMarkHz->setValue(qBound(300, preset.markHz, 4900));
    m_chkRttyReverse->setChecked(m_settings.rttyReverse);
    m_chkRttyNarrowFilter->setChecked(m_settings.rttyNarrowFilterEnabled);
    m_chkRttyAfc->setChecked(m_settings.rttyAfcEnabled);
    m_spinRttyAfcRangeHz->setValue(qBound(5, m_settings.rttyAfcRangeHz, 100));
    if (m_chkRttyMultiDecode != nullptr) m_chkRttyMultiDecode->setChecked(m_settings.rttyMultiDecodeEnabled);
    if (m_chkRttyWaterfallTextOverlay != nullptr) m_chkRttyWaterfallTextOverlay->setChecked(m_settings.rttyWaterfallTextOverlayEnabled);
    if (m_spinRttyMaxDecoders != nullptr) m_spinRttyMaxDecoders->setValue(qBound(2, m_settings.rttyMaxParallelDecoders, 16));
    if (m_spinRttyMaxDecoders != nullptr) m_spinRttyMaxDecoders->setEnabled(m_settings.rttyMultiDecodeEnabled);

    m_cmbRttyPreset->setToolTip(preset.details);
    m_cmbRttyPreset->setStatusTip(preset.details);
}

void MainWindow::setupBpsk31Page()
{
    if (ui->stkModeSettings == nullptr) {
        return;
    }

    m_pageBpsk31Settings = new QWidget(ui->stkModeSettings);
    QVBoxLayout *outerLayout = new QVBoxLayout(m_pageBpsk31Settings);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(8);
    installModeFrequencyGroup(QStringLiteral("PSK"));

    QGroupBox *settingsGroup = new QGroupBox("PSK settings", m_pageBpsk31Settings);
    QGridLayout *grid = new QGridLayout(settingsGroup);
    grid->setContentsMargins(8, 8, 8, 8);
    grid->setHorizontalSpacing(6);
    grid->setVerticalSpacing(6);

    m_cmbBpsk31Variant = new QComboBox(settingsGroup);
    m_cmbBpsk31Variant->addItem("BPSK31 / 31.25 baud", "BPSK31");
    m_cmbBpsk31Variant->addItem("BPSK63 / 62.5 baud", "BPSK63");
    m_cmbBpsk31Variant->addItem("BPSK125 / 125 baud", "BPSK125");
    m_cmbBpsk31Variant->addItem("BPSK250 / 250 baud", "BPSK250");
    m_cmbBpsk31Variant->addItem("BPSK500 / 500 baud", "BPSK500");
    m_cmbBpsk31Variant->addItem("BPSK1000 / 1000 baud", "BPSK1000");
    m_cmbBpsk31Variant->addItem("QPSK31 / 31.25 baud", "QPSK31");
    m_cmbBpsk31Variant->addItem("QPSK63 / 62.5 baud", "QPSK63");
    m_cmbBpsk31Variant->addItem("QPSK125 / 125 baud", "QPSK125");
    m_cmbBpsk31Variant->addItem("QPSK250 / 250 baud", "QPSK250");
    m_cmbBpsk31Variant->addItem("QPSK500 / 500 baud", "QPSK500");

    m_spinBpsk31ToneHz = new QSpinBox(settingsGroup);
    m_spinBpsk31ToneHz->setRange(300, 3500);
    m_spinBpsk31ToneHz->setSingleStep(10);
    m_spinBpsk31ToneHz->setSuffix(" Hz");

    m_chkBpsk31Afc = new QCheckBox("AFC", settingsGroup);
    m_spinBpsk31AfcRangeHz = new QSpinBox(settingsGroup);
    m_chkBpsk31Invert = new QCheckBox("Invert bits", settingsGroup);

    m_spinBpsk31AfcRangeHz->setRange(5, 100);
    m_spinBpsk31AfcRangeHz->setSingleStep(5);
    m_spinBpsk31AfcRangeHz->setPrefix(QString::fromUtf8("±"));
    m_spinBpsk31AfcRangeHz->setSuffix(" Hz");

    grid->addWidget(new QLabel("Variant", settingsGroup), 0, 0);
    grid->addWidget(m_cmbBpsk31Variant, 0, 1, 1, 2);
    grid->addWidget(new QLabel("Tone", settingsGroup), 1, 0);
    grid->addWidget(m_spinBpsk31ToneHz, 1, 1, 1, 2);
    grid->addWidget(m_chkBpsk31Afc, 2, 0, 1, 1);
    grid->addWidget(new QLabel("AFC range", settingsGroup), 2, 1);
    grid->addWidget(m_spinBpsk31AfcRangeHz, 2, 2);
    grid->addWidget(m_chkBpsk31Invert, 3, 0, 1, 3);
    grid->setColumnStretch(1, 1);

    setHelpText(settingsGroup, uiText("psk_settings_tooltip", "Select PSK/QPSK speed, audio tone, AFC and inversion. The RX terminal, TX box and macros are shown in the central text area above the waterfall."));

    outerLayout->addWidget(settingsGroup);
    placeQsoFormInModePanel(outerLayout, m_bpsk31QsoForm);
    outerLayout->addStretch(1);

    ui->stkModeSettings->addWidget(m_pageBpsk31Settings);

    loadBpsk31SettingsToUi();
    refreshTextMacroButtons();
}

void MainWindow::loadBpsk31SettingsToUi()
{
    if (m_cmbBpsk31Variant == nullptr ||
        m_spinBpsk31ToneHz == nullptr ||
        m_chkBpsk31Afc == nullptr ||
        m_spinBpsk31AfcRangeHz == nullptr ||
        m_chkBpsk31Invert == nullptr) {
        return;
    }

    const QSignalBlocker blockVariant(m_cmbBpsk31Variant);
    const QSignalBlocker blockTone(m_spinBpsk31ToneHz);
    const QSignalBlocker blockAfc(m_chkBpsk31Afc);
    const QSignalBlocker blockAfcRange(m_spinBpsk31AfcRangeHz);
    const QSignalBlocker blockInvert(m_chkBpsk31Invert);

    const int variantIndex = m_cmbBpsk31Variant->findData(m_settings.bpsk31Variant);
    m_cmbBpsk31Variant->setCurrentIndex(qMax(0, variantIndex));
    m_spinBpsk31ToneHz->setValue(qBound(300, m_settings.bpsk31ToneHz, 3500));
    m_chkBpsk31Afc->setChecked(m_settings.bpsk31AfcEnabled);
    m_spinBpsk31AfcRangeHz->setValue(qBound(5, m_settings.bpsk31AfcRangeHz, 100));
    m_chkBpsk31Invert->setChecked(m_settings.bpsk31InvertBits);
}

void MainWindow::setupMfskPage()
{
    if (ui->stkModeSettings == nullptr) {
        return;
    }

    m_pageMfskSettings = new QWidget(ui->stkModeSettings);
    QVBoxLayout *outerLayout = new QVBoxLayout(m_pageMfskSettings);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(8);
    installModeFrequencyGroup(QStringLiteral("MFSK"));

    QGroupBox *settingsGroup = new QGroupBox("MFSK settings", m_pageMfskSettings);
    QGridLayout *grid = new QGridLayout(settingsGroup);
    grid->setContentsMargins(8, 8, 8, 8);
    grid->setHorizontalSpacing(6);
    grid->setVerticalSpacing(6);

    m_cmbMfskVariant = new QComboBox(settingsGroup);
    m_cmbMfskVariant->addItem("MFSK16 / 15.625 baud", "MFSK16");
    m_cmbMfskVariant->addItem("MFSK32 / 31.25 baud", "MFSK32");

    m_spinMfskCenterHz = new QSpinBox(settingsGroup);
    m_spinMfskCenterHz->setRange(300, 3300);
    m_spinMfskCenterHz->setSingleStep(10);
    m_spinMfskCenterHz->setSuffix(" Hz");

    m_chkMfskAfc = new QCheckBox("AFC", settingsGroup);
    m_chkMfskAfc->setToolTip(M3I18n::text(QStringLiteral("Enable slow AFC for the MFSK tone-bank receiver.")));
    m_spinMfskAfcRangeHz = new QSpinBox(settingsGroup);
    m_spinMfskAfcRangeHz->setRange(5, 200);
    m_spinMfskAfcRangeHz->setSingleStep(5);
    m_spinMfskAfcRangeHz->setPrefix(QString::fromUtf8("±"));
    m_spinMfskAfcRangeHz->setSuffix(" Hz");

    grid->addWidget(new QLabel("Variant", settingsGroup), 0, 0);
    grid->addWidget(m_cmbMfskVariant, 0, 1, 1, 2);
    grid->addWidget(new QLabel("Center", settingsGroup), 1, 0);
    grid->addWidget(m_spinMfskCenterHz, 1, 1, 1, 2);
    grid->addWidget(m_chkMfskAfc, 2, 0, 1, 1);
    grid->addWidget(new QLabel("AFC range", settingsGroup), 2, 1);
    grid->addWidget(m_spinMfskAfcRangeHz, 2, 2);
    grid->setColumnStretch(1, 1);

    setHelpText(settingsGroup, uiText("mfsk_settings_tooltip", "MFSK16 uses standard Varicode/FEC. MFSK32 is still a legacy experimental mode."));

    outerLayout->addWidget(settingsGroup);
    placeQsoFormInModePanel(outerLayout, m_mfskQsoForm);
    outerLayout->addStretch(1);

    ui->stkModeSettings->addWidget(m_pageMfskSettings);

    loadMfskSettingsToUi();
    refreshTextMacroButtons();
}

void MainWindow::loadMfskSettingsToUi()
{
    if (m_cmbMfskVariant == nullptr ||
        m_spinMfskCenterHz == nullptr ||
        m_chkMfskAfc == nullptr ||
        m_spinMfskAfcRangeHz == nullptr) {
        return;
    }

    const QSignalBlocker blockVariant(m_cmbMfskVariant);
    const QSignalBlocker blockCenter(m_spinMfskCenterHz);
    const QSignalBlocker blockAfc(m_chkMfskAfc);
    const QSignalBlocker blockAfcRange(m_spinMfskAfcRangeHz);

    const int variantIndex = m_cmbMfskVariant->findData(m_settings.mfskVariant);
    m_cmbMfskVariant->setCurrentIndex(qMax(0, variantIndex));
    m_spinMfskCenterHz->setValue(qBound(300, m_settings.mfskCenterHz, 3300));
    m_chkMfskAfc->setChecked(m_settings.mfskAfcEnabled);
    m_spinMfskAfcRangeHz->setValue(qBound(5, m_settings.mfskAfcRangeHz, 200));
}

void MainWindow::setupCwPage()
{
    if (ui->stkModeSettings == nullptr) {
        return;
    }

    m_pageCwSettings = new QWidget(ui->stkModeSettings);
    QVBoxLayout *outerLayout = new QVBoxLayout(m_pageCwSettings);
    outerLayout->setContentsMargins(0, 0, 1, 0);
    outerLayout->setSpacing(8);
    installModeFrequencyGroup(QStringLiteral("CW"));

    QGroupBox *settingsGroup = new QGroupBox(uiText("cw_settings_group", "CW Morse RX/TX settings"), m_pageCwSettings);
    QGridLayout *grid = new QGridLayout(settingsGroup);
    grid->setContentsMargins(8, 8, 9, 8);
    grid->setHorizontalSpacing(6);
    grid->setVerticalSpacing(6);

    m_cmbCwDecodeEngine = new QComboBox(settingsGroup);
    m_cmbCwDecodeEngine->setObjectName(QStringLiteral("cwDecodeEngine"));
    m_cmbCwDecodeEngine->addItem(uiText("cw_engine_native", "Native R12"), QStringLiteral("native"));
    m_cmbCwDecodeEngine->addItem(uiText("cw_engine_neural", "Neural R13 (experimental)"), QStringLiteral("neural_search"));
    m_cmbCwDecodeEngine->setToolTip(uiText("cw_engine_help", "Select Native R12 or Neural R13 for RX A/B. Place each marker on its signal. Native filter, AFC and WPM controls apply to Native R12. The band skimmer always uses Native R12. Neural R13 uses causal envelope normalization and CTC search without a dictionary."));

    m_spinCwToneHz = new QSpinBox(settingsGroup);
    m_spinCwToneHz->setRange(250, 4900);   // RX: full-rate decoder; TX tone stays below 3000 Hz
    m_spinCwToneHz->setSingleStep(10);
    m_spinCwToneHz->setSuffix(" Hz");

    m_spinCwTxToneHz = new QSpinBox(settingsGroup);
    m_spinCwTxToneHz->setRange(250, 3000);
    m_spinCwTxToneHz->setSingleStep(10);
    m_spinCwTxToneHz->setSuffix(" Hz");

    m_spinCwWpmA = new QSpinBox(settingsGroup);
    m_spinCwWpmB = new QSpinBox(settingsGroup);
    m_spinCwTxWpm = new QSpinBox(settingsGroup);
    for (QSpinBox *spin : {m_spinCwWpmA, m_spinCwWpmB}) {
        spin->setRange(5, 50);
        spin->setSingleStep(1);
        spin->setSuffix(" WPM");
    }
    m_spinCwTxWpm->setRange(5, 80);
    m_spinCwTxWpm->setSingleStep(1);
    m_spinCwTxWpm->setSuffix(" WPM");
    m_chkCwAutoWpmA = new QCheckBox(uiText("cw_auto_short", "Auto"), settingsGroup);
    m_chkCwAutoWpmB = new QCheckBox(uiText("cw_auto_short", "Auto"), settingsGroup);
    m_lblCwTrackedWpmA = new QLabel(QStringLiteral("--"), settingsGroup);
    m_lblCwTrackedWpmB = new QLabel(QStringLiteral("--"), settingsGroup);
    m_lblCwTrackedWpmA->setMinimumWidth(42);
    m_lblCwTrackedWpmB->setMinimumWidth(42);
    m_lblCwTrackedWpmA->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_lblCwTrackedWpmB->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_lblCwTrackedWpmA->setStyleSheet(QStringLiteral("font-weight:600;"));
    m_lblCwTrackedWpmB->setStyleSheet(QStringLiteral("font-weight:600;"));
    M3Ui::setSemanticRole(m_lblCwTrackedWpmA, QStringLiteral("rxPrimary"));
    M3Ui::setSemanticRole(m_lblCwTrackedWpmB, QStringLiteral("rxSecondary"));
    m_lblCwDualRx = new QLabel(uiText("cw_dual_rx_status2", "RX A: left click · RX B: right click · TX: Ctrl+click (or left+right) on the waterfall"), settingsGroup);
    m_lblCwDualRx->setWordWrap(true);
    m_lblCwDualRx->setStyleSheet(QStringLiteral("font-weight: 500;"));

    m_btnCwDisableSecondary = new QPushButton(uiText("cw_disable_rx_b", "Disable RX B"), settingsGroup);
    m_btnCwDisableSecondary->setToolTip(uiText("cw_disable_rx_b_tooltip", "Remove the blue secondary CW marker. RX A keeps running."));
    connect(m_btnCwDisableSecondary, &QPushButton::clicked, this, &MainWindow::disableCwSecondaryRx);

    m_spinCwBandwidthHz = new QSpinBox(settingsGroup);
    m_chkCwAutoBandwidth = new QCheckBox(uiText("cw_auto_short", "Auto"), settingsGroup);
    m_chkCwAfc = new QCheckBox(uiText("cw_afc_label", "AFC"), settingsGroup);
    m_spinCwAfcRangeHz = new QSpinBox(settingsGroup);
    m_spinCwBandwidthHz->setRange(40, 500);
    m_spinCwBandwidthHz->setSingleStep(10);
    m_spinCwBandwidthHz->setSuffix(" Hz");

    m_spinCwAfcRangeHz->setRange(5, 100);
    m_spinCwAfcRangeHz->setSingleStep(5);
    m_spinCwAfcRangeHz->setPrefix(QString::fromUtf8("±"));
    m_spinCwAfcRangeHz->setSuffix(" Hz");

    // RX A/RX B use the real narrow selected-tone front-end below.

    QLabel *rxALabel = new QLabel(uiText("cw_rx_a_short", "RX A"), settingsGroup);
    QLabel *rxBLabel = new QLabel(uiText("cw_rx_b_short", "RX B"), settingsGroup);
    QLabel *txLabel = new QLabel(uiText("cw_tx_tone", "TX tone"), settingsGroup);
    rxALabel->setStyleSheet(QStringLiteral("font-weight:600;"));
    rxBLabel->setStyleSheet(QStringLiteral("font-weight:600;"));
    M3Ui::setSemanticRole(rxALabel, QStringLiteral("rxPrimary"));
    M3Ui::setSemanticRole(rxBLabel, QStringLiteral("rxSecondary"));
    txLabel->setStyleSheet(QStringLiteral("font-weight:600;"));

    // Operating: receiver tones and speeds, TX tone/speed, dual-RX status.
    // Engine, filter, AFC, skimmer and TX method stay in settingsGroup,
    // which goes to the Parameters tab.
    QGroupBox *cwOpGroup = new QGroupBox(QStringLiteral("CW"), m_pageCwSettings);
    QGridLayout *opGrid = new QGridLayout(cwOpGroup);
    opGrid->setContentsMargins(8, 8, 8, 8);
    opGrid->setHorizontalSpacing(6);
    opGrid->setVerticalSpacing(6);
    opGrid->setColumnStretch(3, 1);
    opGrid->addWidget(new QLabel(uiText("cw_rx_a_tone", "RX A tone"), cwOpGroup), 0, 0);
    opGrid->addWidget(m_spinCwToneHz, 0, 1, 1, 3);
    opGrid->addWidget(rxALabel, 1, 0);
    opGrid->addWidget(m_chkCwAutoWpmA, 1, 1);
    opGrid->addWidget(m_spinCwWpmA, 1, 2);
    opGrid->addWidget(m_lblCwTrackedWpmA, 1, 3);
    opGrid->addWidget(rxBLabel, 2, 0);
    opGrid->addWidget(m_chkCwAutoWpmB, 2, 1);
    opGrid->addWidget(m_spinCwWpmB, 2, 2);
    opGrid->addWidget(m_lblCwTrackedWpmB, 2, 3);
    opGrid->addWidget(txLabel, 3, 0);
    opGrid->addWidget(m_spinCwTxToneHz, 3, 1, 1, 3);
    opGrid->addWidget(new QLabel(uiText("cw_tx_speed", "TX speed"), cwOpGroup), 4, 0);
    opGrid->addWidget(m_spinCwTxWpm, 4, 1, 1, 3);
    auto *filterLabel = new QLabel(uiText("cw_filter_short", "CW filter"), settingsGroup);
    filterLabel->setWordWrap(true);
    grid->addWidget(filterLabel, 6, 0);
    grid->addWidget(m_chkCwAutoBandwidth, 6, 1);
    grid->addWidget(m_spinCwBandwidthHz, 6, 2, 1, 2);
    grid->addWidget(m_chkCwAfc, 7, 0, 1, 2);
    m_spinCwAfcRangeHz->setToolTip(uiText("cw_afc_range", "AFC range"));
    grid->addWidget(m_spinCwAfcRangeHz, 7, 2, 1, 2);
    m_chkCwNoiseGate = new QCheckBox(uiText("cw_noise_gate", "Suppress noise text"), settingsGroup);
    m_chkCwNoiseGate->setChecked(m_settings.cwNoiseTextGate);
    m_chkCwNoiseGate->setToolTip(uiText("cw_noise_gate_tip", "Holds decoded text back until it reads like Morse traffic. Noise, fading carriers and birdies come out as runs of E, T, I, A, N and M; that text is not shown. A single short first word on a new tone appears once more text follows. Off shows the raw decoder output."));
    grid->addWidget(m_chkCwNoiseGate, 8, 0, 1, 4);
    connect(m_chkCwNoiseGate, &QCheckBox::toggled, this, [this](bool on) {
        m_settings.cwNoiseTextGate = on;
        if (m_cwDecoder) invokeRxDecoder(m_cwDecoder, &CwDecoder::setTextGateEnabled, on);
        savePersistentSettings();
    });
    opGrid->addWidget(m_lblCwDualRx, 5, 0, 1, 4);
    opGrid->addWidget(m_btnCwDisableSecondary, 6, 0, 1, 4);
    m_chkCwSkimmer = new QCheckBox(QStringLiteral("Skimmer"), settingsGroup);
    m_chkCwSkimmer->setObjectName(QStringLiteral("cwSkimmerEnabled"));
    m_cmbCwSkimmerDisplay = new QComboBox(settingsGroup);
    m_cmbCwSkimmerDisplay->setObjectName(QStringLiteral("cwSkimmerDisplay"));
    m_cmbCwSkimmerDisplay->addItem(uiText("cw_skimmer_text", "Text"), false);
    m_cmbCwSkimmerDisplay->addItem(uiText("cw_skimmer_cq", "CQ calls only"), true);
    const QString skimmerHelp = uiText("cw_skimmer_help2", "Decode up to 16 independent CW signals in the received audio passband (100–4900 Hz). A narrow radio filter limits what can be received. CQ calls require two matching callsigns after CQ. Zoom the waterfall to separate crowded columns.");
    m_chkCwSkimmer->setToolTip(skimmerHelp);
    m_cmbCwSkimmerDisplay->setToolTip(skimmerHelp);
    grid->addWidget(m_chkCwSkimmer, 10, 0, 1, 2);
    grid->addWidget(m_cmbCwSkimmerDisplay, 10, 2, 1, 2);
    m_lblCwTxMethodNotice = new QLabel(settingsGroup);
    m_lblCwTxMethodNotice->setObjectName(QStringLiteral("cwTxMethodNotice"));
    m_lblCwTxMethodNotice->setWordWrap(true);
    grid->addWidget(m_lblCwTxMethodNotice, 11, 0, 1, 4);
    m_btnCwTxSettings = new QPushButton(uiText("cw_tx_settings", "CW transmission"), settingsGroup);
    m_btnCwTxSettings->setObjectName(QStringLiteral("cwTxSettingsButton"));
    grid->addWidget(m_btnCwTxSettings, 12, 0, 1, 4);
    grid->addWidget(new QLabel(uiText("cw_rx_engine", "RX engine"), settingsGroup), 0, 0);
    grid->addWidget(m_cmbCwDecodeEngine, 0, 1, 1, 3);
    connect(m_cmbCwDecodeEngine, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { applyCwSettings(); });
    connect(m_btnCwTxSettings,&QPushButton::clicked,this,&MainWindow::configureCwTransmission);
    updateCwTxMethodNotice();
    m_cwSerialTx = new CwSerialTransmitter(this);
    connect(m_cwSerialTx,&CwSerialTransmitter::keyingStarted,this,[this] {
        if (!m_cwSerialActive || m_shutdownInProgress) return;
        appendLog(QStringLiteral("CW serial KEY started."));
        beginTextTxHighlight(m_txtCwTx);
    });
    connect(m_cwSerialTx,&CwSerialTransmitter::characterSent,this,[this](double progress,int position) {
        if (!m_cwSerialActive || m_shutdownInProgress) return;
        handleTxProgress(progress);updateTextTxHighlight(progress,position);
    });
    connect(m_cwSerialTx,&CwSerialTransmitter::messageCompleted,this,[this](bool natural,const QString& error) {
        m_cwKeyReleaseFailed = !m_cwSerialTx->linesReleased();
        finishCwSerialTransmission(natural,error);
    });
    auto applySkimmer = [this]() {
        m_settings.cwSkimmerEnabled = m_chkCwSkimmer->isChecked();
        m_settings.cwSkimmerCqOnly = m_cmbCwSkimmerDisplay->currentData().toBool();
        m_cmbCwSkimmerDisplay->setEnabled(m_settings.cwSkimmerEnabled);
        invokeRxDecoder(m_cwDecoder, &CwDecoder::setDecodeEngine, m_settings.cwDecodeEngine);
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setBandSkimmerEnabled, m_settings.cwSkimmerEnabled);
        if (m_waterfallWidget) m_waterfallWidget->clearSkimmer();
        savePersistentSettings();
    };
    connect(m_chkCwSkimmer, &QCheckBox::toggled, this, [applySkimmer](bool) { applySkimmer(); });
    connect(m_cmbCwSkimmerDisplay, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [applySkimmer](int) { applySkimmer(); });
    for (auto *spin : {m_spinCwWpmA, m_spinCwWpmB, m_spinCwTxWpm, m_spinCwTxToneHz})
        spin->setMinimumWidth(spin->sizeHint().width());
    grid->setColumnStretch(2, 1);

    settingsGroup->setProperty("modeSetup", true);   // -> Parameters tab
    outerLayout->addWidget(cwOpGroup);
    placeQsoFormInModePanel(outerLayout, m_cwQsoForm);
    outerLayout->addWidget(settingsGroup);
    if (m_cwQsoForm != nullptr) {
        const QList<QLineEdit *> contestEdits = {m_cwQsoForm->callsign, m_cwQsoForm->band, m_cwQsoForm->rstSent, m_cwQsoForm->rstReceived, m_cwQsoForm->grid};
        for (QLineEdit *edit : contestEdits) {
            if (edit == nullptr) continue;
            connect(edit, &QLineEdit::textChanged, this, [this]() {
                if (contestContextIsCw()) {
                    syncContestQsoMirrorFromActiveForm();
                    if (m_lblRttyContestExchange != nullptr && m_chkRttyContestMode != nullptr && m_chkRttyContestMode->isChecked())
                        m_lblRttyContestExchange->setText(uiText("rtty_contest_exchange_value", "Exchange: %1").arg(rttyContestExchange(true)));
                    refreshTextMacroButtons();
                }
            });
        }
        if (m_cwQsoForm->band != nullptr) connect(m_cwQsoForm->band, &QLineEdit::textChanged, this, [this]() { if (contestContextIsCw()) { updateRttyContestBandFromCat(); refreshRttyContestScore(); } });
    }
    outerLayout->addStretch(1);

    ui->stkModeSettings->addWidget(m_pageCwSettings);

    loadCwSettingsToUi();
}

void MainWindow::loadCwSettingsToUi()
{
    if (m_spinCwToneHz == nullptr ||
        m_spinCwTxToneHz == nullptr ||
        m_spinCwWpmA == nullptr ||
        m_spinCwWpmB == nullptr ||
        m_spinCwTxWpm == nullptr ||
        m_chkCwAutoWpmA == nullptr ||
        m_chkCwAutoWpmB == nullptr ||
        m_spinCwBandwidthHz == nullptr ||
        m_chkCwAutoBandwidth == nullptr ||
        m_chkCwAfc == nullptr ||
        m_spinCwAfcRangeHz == nullptr) {
        return;
    }

    const QSignalBlocker blockEngine(m_cmbCwDecodeEngine);
    m_cmbCwDecodeEngine->setCurrentIndex(qMax(0, m_cmbCwDecodeEngine->findData(m_settings.cwDecodeEngine)));
    const QSignalBlocker blockSkimmer(m_chkCwSkimmer);
    const QSignalBlocker blockSkimmerDisplay(m_cmbCwSkimmerDisplay);
    m_chkCwSkimmer->setChecked(m_settings.cwSkimmerEnabled);
    m_cmbCwSkimmerDisplay->setCurrentIndex(m_settings.cwSkimmerCqOnly ? 1 : 0);
    m_cmbCwSkimmerDisplay->setEnabled(m_settings.cwSkimmerEnabled);
    const QSignalBlocker blockTone(m_spinCwToneHz);
    const QSignalBlocker blockTxTone(m_spinCwTxToneHz);
    const QSignalBlocker blockWpmA(m_spinCwWpmA);
    const QSignalBlocker blockWpmB(m_spinCwWpmB);
    const QSignalBlocker blockTxWpm(m_spinCwTxWpm);
    const QSignalBlocker blockAutoWpmA(m_chkCwAutoWpmA);
    const QSignalBlocker blockAutoWpmB(m_chkCwAutoWpmB);
    const QSignalBlocker blockBandwidth(m_spinCwBandwidthHz);
    const QSignalBlocker blockAutoBandwidth(m_chkCwAutoBandwidth);
    const QSignalBlocker blockAfc(m_chkCwAfc);
    const QSignalBlocker blockAfcRange(m_spinCwAfcRangeHz);

    m_spinCwToneHz->setValue(qBound(250, m_settings.cwToneHz, 4900));
    m_spinCwTxToneHz->setValue(qBound(250, m_settings.cwTxToneHz, 3000));
    m_cwSecondaryEnabled = m_settings.cwSecondaryEnabled;
    m_cwSecondaryToneHz = qBound(250, m_settings.cwSecondaryToneHz, 4900);
    updateCwDualRxStatusLabel();
    m_spinCwWpmA->setValue(qBound(5, m_settings.cwWpmA, 50));
    m_spinCwWpmB->setValue(qBound(5, m_settings.cwWpmB, 50));
    m_spinCwTxWpm->setValue(qBound(5, m_settings.cwTxWpm, 80));
    m_chkCwAutoWpmA->setChecked(m_settings.cwAutoWpmA);
    m_chkCwAutoWpmB->setChecked(m_settings.cwAutoWpmB);
    m_spinCwWpmA->setEnabled(!m_settings.cwAutoWpmA);
    m_spinCwWpmB->setEnabled(!m_settings.cwAutoWpmB);
    if (m_lblCwTrackedWpmA != nullptr) m_lblCwTrackedWpmA->setText(QStringLiteral("--"));
    if (m_lblCwTrackedWpmB != nullptr) m_lblCwTrackedWpmB->setText(QStringLiteral("--"));
    m_spinCwBandwidthHz->setValue(qBound(40, m_settings.cwBandwidthHz, 500));
    m_chkCwAutoBandwidth->setChecked(m_settings.cwAutoBandwidth);
    m_spinCwBandwidthHz->setEnabled(!m_settings.cwAutoBandwidth);
    m_chkCwAfc->setChecked(m_settings.cwAfcEnabled);
    m_spinCwAfcRangeHz->setValue(qBound(5, m_settings.cwAfcRangeHz, 100));
    m_settings.cwAgcEnabled = false;
    if (m_settings.cwDecodeEngine != QStringLiteral("native")) {
        for (QWidget* w : QList<QWidget*>{m_spinCwWpmA, m_spinCwWpmB, m_chkCwAutoWpmA,
                m_chkCwAutoWpmB, m_chkCwAutoBandwidth, m_spinCwBandwidthHz, m_chkCwAfc, m_spinCwAfcRangeHz})
            w->setEnabled(false);
    }
    updateCwTxMethodNotice();
}

void MainWindow::setupHellPage()
{
    if (ui->stkModeSettings == nullptr) {
        return;
    }

    m_pageHellSettings = new QWidget(ui->stkModeSettings);
    QVBoxLayout *outerLayout = new QVBoxLayout(m_pageHellSettings);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(8);
    installModeFrequencyGroup(QStringLiteral("HELL"));

    QGroupBox *settingsGroup = new QGroupBox("Hellschreiber settings", m_pageHellSettings);
    QGridLayout *grid = new QGridLayout(settingsGroup);
    grid->setContentsMargins(8, 8, 8, 8);
    grid->setHorizontalSpacing(6);
    grid->setVerticalSpacing(6);

    m_cmbHellVariant = new QComboBox(settingsGroup);
    m_cmbHellVariant->addItem("Feld Hell", "FeldHell");
    m_cmbHellVariant->addItem("FSK-105", "FSK105");

    m_spinHellToneHz = new QSpinBox(settingsGroup);
    m_spinHellToneHz->setRange(250, 4900);
    m_spinHellToneHz->setSingleStep(10);
    m_spinHellToneHz->setSuffix(" Hz");

    m_spinHellColumnRate = new QDoubleSpinBox(settingsGroup);
    m_spinHellColumnRate->setRange(2.0, 80.0);
    m_spinHellColumnRate->setDecimals(2);
    m_spinHellColumnRate->setSingleStep(0.5);
    m_spinHellColumnRate->setSuffix(QLatin1Char(' ') + M3I18n::text(QStringLiteral("col/s")));

    m_spinHellBandwidthHz = new QSpinBox(settingsGroup);
    m_chkHellAfc = new QCheckBox("AFC", settingsGroup);
    m_spinHellAfcRangeHz = new QSpinBox(settingsGroup);
    m_spinHellBandwidthHz->setRange(40, 800);
    m_spinHellBandwidthHz->setSingleStep(5);
    m_spinHellBandwidthHz->setSuffix(" Hz");

    m_spinHellAfcRangeHz->setRange(5, 100);
    m_spinHellAfcRangeHz->setSingleStep(5);
    m_spinHellAfcRangeHz->setPrefix(QString::fromUtf8("±"));
    m_spinHellAfcRangeHz->setSuffix(" Hz");

    m_sliderHellPaperScale = new QSlider(Qt::Horizontal, settingsGroup);
    m_sliderHellPaperScale->setRange(1, 12);
    m_sliderHellPaperScale->setSingleStep(1);
    m_sliderHellPaperScale->setPageStep(1);
    m_sliderHellPaperScale->setTickPosition(QSlider::TicksBelow);
    m_sliderHellPaperScale->setTickInterval(1);
    m_lblHellPaperScale = new QLabel(settingsGroup);
    m_lblHellPaperScale->setMinimumWidth(46);

    grid->addWidget(new QLabel("Variant", settingsGroup), 0, 0);
    grid->addWidget(m_cmbHellVariant, 0, 1, 1, 2);
    grid->addWidget(new QLabel("Center tone", settingsGroup), 1, 0);
    grid->addWidget(m_spinHellToneHz, 1, 1, 1, 2);
    grid->addWidget(new QLabel("Paper speed", settingsGroup), 2, 0);
    grid->addWidget(m_spinHellColumnRate, 2, 1, 1, 2);
    grid->addWidget(new QLabel("Bandwidth", settingsGroup), 3, 0);
    grid->addWidget(m_spinHellBandwidthHz, 3, 1, 1, 2);
    grid->addWidget(m_chkHellAfc, 4, 0, 1, 1);
    grid->addWidget(new QLabel("AFC range", settingsGroup), 4, 1);
    grid->addWidget(m_spinHellAfcRangeHz, 4, 2);
    grid->addWidget(new QLabel("Paper zoom", settingsGroup), 5, 0);
    grid->addWidget(m_sliderHellPaperScale, 5, 1);
    grid->addWidget(m_lblHellPaperScale, 5, 2);
    grid->setColumnStretch(1, 1);

    outerLayout->addWidget(settingsGroup);
    placeQsoFormInModePanel(outerLayout, m_hellQsoForm);
    outerLayout->addStretch(1);

    ui->stkModeSettings->addWidget(m_pageHellSettings);

    loadHellSettingsToUi();
    refreshTextMacroButtons();
}

void MainWindow::loadHellSettingsToUi()
{
    if (m_cmbHellVariant == nullptr ||
        m_spinHellToneHz == nullptr ||
        m_spinHellColumnRate == nullptr ||
        m_spinHellBandwidthHz == nullptr ||
        m_chkHellAfc == nullptr ||
        m_spinHellAfcRangeHz == nullptr ||
        m_sliderHellPaperScale == nullptr ||
        m_lblHellPaperScale == nullptr) {
        return;
    }

    const QSignalBlocker blockVariant(m_cmbHellVariant);
    const QSignalBlocker blockTone(m_spinHellToneHz);
    const QSignalBlocker blockRate(m_spinHellColumnRate);
    const QSignalBlocker blockBandwidth(m_spinHellBandwidthHz);
    const QSignalBlocker blockAfc(m_chkHellAfc);
    const QSignalBlocker blockAfcRange(m_spinHellAfcRangeHz);
    const QSignalBlocker blockPaperScale(m_sliderHellPaperScale);

    const int variantIndex = m_cmbHellVariant->findData(m_settings.hellVariant);
    m_cmbHellVariant->setCurrentIndex(variantIndex >= 0 ? variantIndex : 0);
    m_spinHellToneHz->setValue(qBound(250, m_settings.hellToneHz, 4900));
    m_spinHellColumnRate->setValue(qBound(2.0, m_settings.hellColumnRate, 80.0));
    m_spinHellBandwidthHz->setValue(qBound(40, m_settings.hellBandwidthHz, 800));
    m_chkHellAfc->setChecked(m_settings.hellAfcEnabled);
    m_spinHellAfcRangeHz->setValue(qBound(5, m_settings.hellAfcRangeHz, 100));
    const int paperScale = qBound(1, m_settings.hellPaperScale, 12);
    m_sliderHellPaperScale->setValue(paperScale);
    m_lblHellPaperScale->setText(QStringLiteral("x%1").arg(paperScale));
}

void MainWindow::applyRttySettings()
{
    if (m_rttyDecoder == nullptr ||
        m_spinRttyBaud == nullptr ||
        m_spinRttyShiftHz == nullptr ||
        m_spinRttyMarkHz == nullptr ||
        m_chkRttyReverse == nullptr ||
        m_chkRttyNarrowFilter == nullptr ||
        m_chkRttyAfc == nullptr ||
        m_spinRttyAfcRangeHz == nullptr) {
        return;
    }

    const QString presetKey = (m_cmbRttyPreset != nullptr)
                                  ? m_cmbRttyPreset->currentData().toString()
                                  : QString("CUSTOM");
    const double baud = m_spinRttyBaud->value();
    const int shiftHz = m_spinRttyShiftHz->value();
    const int markHz = m_spinRttyMarkHz->value();
    const int spaceHz = markHz + shiftHz;
    const bool reverse = m_chkRttyReverse->isChecked();
    const bool narrowFilter = (m_chkRttyNarrowFilter != nullptr) ? m_chkRttyNarrowFilter->isChecked() : true;
    const bool afc = (m_chkRttyAfc != nullptr) ? m_chkRttyAfc->isChecked() : true;
    const int afcRangeHz = (m_spinRttyAfcRangeHz != nullptr) ? m_spinRttyAfcRangeHz->value() : 20;
    const bool multiDecode = (m_chkRttyMultiDecode != nullptr)
                                 ? m_chkRttyMultiDecode->isChecked()
                                 : m_settings.rttyMultiDecodeEnabled;
    const bool waterfallTextOverlay = (m_chkRttyWaterfallTextOverlay != nullptr)
                                          ? m_chkRttyWaterfallTextOverlay->isChecked()
                                          : m_settings.rttyWaterfallTextOverlayEnabled;
    const int maxDecoders = (m_spinRttyMaxDecoders != nullptr)
                                ? m_spinRttyMaxDecoders->value()
                                : m_settings.rttyMaxParallelDecoders;

    invokeRxDecoder(m_rttyDecoder, &RttyDecoder::setBaudRate, baud);
    invokeRxDecoder(m_rttyDecoder, &RttyDecoder::setTones, static_cast<double>(markHz), static_cast<double>(spaceHz));
    invokeRxDecoder(m_rttyDecoder, &RttyDecoder::setReverse, reverse);
    invokeRxDecoder(m_rttyDecoder, &RttyDecoder::setNarrowFilterEnabled, narrowFilter);
    if (m_rttyScopeWidget != nullptr) m_rttyScopeWidget->setReversePolarity(reverse);

    m_settings.rttyPreset = presetKey;
    m_settings.rttyBaudRate = baud;
    m_settings.rttyShiftHz = shiftHz;
    m_settings.rttyMarkHz = markHz;
    m_settings.rttyReverse = reverse;
    m_settings.rttyNarrowFilterEnabled = narrowFilter;
    m_settings.rttyAfcEnabled = afc;
    m_settings.rttyAfcRangeHz = afcRangeHz;
    m_settings.rttyMultiDecodeEnabled = multiDecode;
    m_settings.rttySkimmerCqOnly = m_cmbRttySkimmerDisplay->currentData().toBool();
    m_cmbRttySkimmerDisplay->setEnabled(multiDecode);
    m_chkRttyWaterfallTextOverlay->setEnabled(!multiDecode);
    if (!multiDecode) m_rttySkimmerSpots.clear();
    updateRttyWaterfallOverlays();
    m_settings.rttyWaterfallTextOverlayEnabled = waterfallTextOverlay;
    m_settings.rttyMaxParallelDecoders = maxDecoders;

    if (m_rttyMultiDecoder != nullptr) {
        invokeRxDecoder(m_rttyMultiDecoder, &RttyMultiDecoder::configure, baud, shiftHz, reverse, multiDecode, maxDecoders);
    }
    if (m_spinRttyMaxDecoders != nullptr) m_spinRttyMaxDecoders->setEnabled(multiDecode);

    if (!waterfallTextOverlay && m_waterfallWidget != nullptr) {
        // Removing the active overlay must also erase already stamped glyphs;
        // omitting the stream from setTextOverlays() only prevents new ones.
        m_waterfallWidget->clearTextOverlayStream(QStringLiteral("rtty-live"));
    }

    savePersistentSettings();
    scheduleLiveRxConfig();
    updateCwDualRxStatusLabel();
    updateWaterfallMarkers();
    updateTxPreview();
}

void MainWindow::clearRttyRxText()
{
    if (m_rttyDecoder != nullptr) {
        invokeRxDecoder(m_rttyDecoder, &RttyDecoder::reset);
    }
    if (m_rttyMultiDecoder != nullptr) {
        invokeRxDecoder(m_rttyMultiDecoder, &RttyMultiDecoder::reset);
    }
    m_rttySkimmerSpots.clear();
    m_rttyWaterfallLiveText.clear();
    if (m_waterfallWidget != nullptr) {
        m_waterfallWidget->clearTextOverlayStream(QStringLiteral("rtty-live"));
    }
    updateRttyWaterfallOverlays();

    m_lastRttyDecodedText.clear();
    m_rttyPendingRxLineBreak = false;

    if (m_txtRttyRx != nullptr) {
        m_txtRttyRx->clear();
    }
}

void MainWindow::clearRttyTxText()
{
    if (m_txtRttyTx != nullptr) {
        if (m_activeTextTxEditor == m_txtRttyTx) {
            endTextTxHighlight();
        }
        m_txtRttyTx->clear();
    }

    updateTxPreview();
}

void MainWindow::loadRttyTxTextFile()
{
    const QString fileName = QFileDialog::getOpenFileName(
        this,
        M3I18n::text(QStringLiteral("Load RTTY TX text")),
        QDir::homePath(),
        M3I18n::text(QStringLiteral("Text files (*.txt *.log);;All files (*)"))
        );

    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this,
                             M3I18n::text(QStringLiteral("Load RTTY text failed")),
                             M3I18n::text(QStringLiteral("Unable to open the selected text file.")));
        appendLog("RTTY text load failed: " + file.errorString());
        return;
    }

    QTextStream stream(&file);
    const QString text = stream.readAll();

    if (m_txtRttyTx != nullptr) {
        m_txtRttyTx->setPlainText(text);
    }

    appendLog("RTTY TX text loaded: " + fileName);
    updateTxPreview();
}

void MainWindow::handleRttyTextUpdated(const QString &text)
{
    if (m_txtRttyRx == nullptr || text.isEmpty()) {
        return;
    }

    /*
     * The decoder now emits incremental characters.  RTTY still carries CR
     * and LF as separate Baudot control codes, and noisy start-bit recovery can
     * occasionally decode a lone LF between printable letters.  Require a CR/LF
     * pair for an actual terminal newline; a lone CR or LF is discarded instead
     * of turning every received character into a vertical column.
     */
    appendRxTextTerminal(m_txtRttyRx, text, true, &m_rttyPendingRxLineBreak);
    {
        const int mark = m_spinRttyMarkHz != nullptr ? m_spinRttyMarkHz->value() : 2125;
        const int shift = m_spinRttyShiftHz != nullptr ? m_spinRttyShiftHz->value() : 170;
        spotFromDecodedText(QStringLiteral("RTTY"), text, mark + shift / 2.0, QStringLiteral("RTTY"));
    }

    // Keep the waterfall text trail from the incremental character stream.
    // The old textUpdated connection queued the decoder's complete growing
    // history for every character, creating needless allocations/copies on the
    // GUI thread during long RTTY sessions.
    m_rttyWaterfallLiveText.append(text);
    if (m_rttyWaterfallLiveText.size() > 256) {
        m_rttyWaterfallLiveText = m_rttyWaterfallLiveText.right(256);
    }
    updateRttyWaterfallOverlays();

    // Contest parsing is handled asynchronously by TextAssistWorker.
}

void MainWindow::handleRttyPresetChanged(int index)
{
    Q_UNUSED(index)

    if (m_cmbRttyPreset == nullptr ||
        m_spinRttyBaud == nullptr ||
        m_spinRttyShiftHz == nullptr ||
        m_spinRttyMarkHz == nullptr ||
        m_chkRttyReverse == nullptr ||
        m_chkRttyNarrowFilter == nullptr ||
        m_chkRttyAfc == nullptr ||
        m_spinRttyAfcRangeHz == nullptr) {
        return;
    }

    const RttyPreset preset = rttyPresetByKey(m_cmbRttyPreset->currentData().toString());
    m_cmbRttyPreset->setToolTip(preset.details);
    m_cmbRttyPreset->setStatusTip(preset.details);

    if (preset.key != "CUSTOM") {
        const QSignalBlocker blockBaud(m_spinRttyBaud);
        const QSignalBlocker blockShift(m_spinRttyShiftHz);
        const QSignalBlocker blockMark(m_spinRttyMarkHz);
        const QSignalBlocker blockReverse(m_chkRttyReverse);
        const QSignalBlocker blockAfc(m_chkRttyAfc);
        const QSignalBlocker blockAfcRange(m_spinRttyAfcRangeHz);
        m_spinRttyBaud->setValue(preset.baud);
        m_spinRttyShiftHz->setValue(preset.shiftHz);
        m_spinRttyMarkHz->setValue(preset.markHz);
        m_chkRttyReverse->setChecked(preset.reverse);
    }

    applyRttySettings();
}

void MainWindow::applyBpsk31Settings()
{
    if (m_bpsk31Decoder == nullptr ||
        m_cmbBpsk31Variant == nullptr ||
        m_spinBpsk31ToneHz == nullptr ||
        m_chkBpsk31Afc == nullptr ||
        m_spinBpsk31AfcRangeHz == nullptr ||
        m_chkBpsk31Invert == nullptr) {
        return;
    }

    const QString variant = m_cmbBpsk31Variant->currentData().toString();
    const double symbolRate = bpskSymbolRateForVariant(variant);
    const int toneHz = m_spinBpsk31ToneHz->value();
    const bool afc = m_chkBpsk31Afc->isChecked();
    const int afcRangeHz = m_spinBpsk31AfcRangeHz->value();
    const bool invert = m_chkBpsk31Invert->isChecked();
    const bool coherentTracking = (m_chkDspBpskCoherentTracking != nullptr)
                                      ? m_chkDspBpskCoherentTracking->isChecked()
                                      : m_settings.bpsk31CoherentTrackingEnabled;

    invokeRxDecoder(m_bpsk31Decoder, &Bpsk31Decoder::setSymbolRate, symbolRate);
    invokeRxDecoder(m_bpsk31Decoder, &Bpsk31Decoder::setQpskMode, pskVariantIsQpsk(variant));
    invokeRxDecoder(m_bpsk31Decoder, &Bpsk31Decoder::setToneHz, static_cast<double>(toneHz));
    invokeRxDecoder(m_bpsk31Decoder, &Bpsk31Decoder::setAfcEnabled, afc);
    invokeRxDecoder(m_bpsk31Decoder, &Bpsk31Decoder::setAfcRangeHz, static_cast<double>(afcRangeHz));
    invokeRxDecoder(m_bpsk31Decoder, &Bpsk31Decoder::setInvertBits, invert);
    invokeRxDecoder(m_bpsk31Decoder, &Bpsk31Decoder::setCoherentTrackingEnabled, coherentTracking);

    m_settings.bpsk31Variant = variant.isEmpty() ? QString("BPSK31") : variant;
    m_settings.bpsk31ToneHz = toneHz;
    m_settings.bpsk31AfcEnabled = afc;
    m_settings.bpsk31AfcRangeHz = afcRangeHz;
    m_settings.bpsk31InvertBits = invert;
    m_settings.bpsk31CoherentTrackingEnabled = coherentTracking;

    savePersistentSettings();
    updateCwDualRxStatusLabel();
    updateWaterfallMarkers();
    updateTxPreview();
}

void MainWindow::clearBpsk31RxText()
{
    if (m_bpsk31Decoder != nullptr) {
        invokeRxDecoder(m_bpsk31Decoder, &Bpsk31Decoder::reset);
    }

    m_lastBpsk31DecodedText.clear();
    m_bpsk31PendingRxLineBreak = false;

    if (m_txtBpsk31Rx != nullptr) {
        m_txtBpsk31Rx->clear();
    }
}

void MainWindow::clearBpsk31TxText()
{
    if (m_txtBpsk31Tx != nullptr) {
        if (m_activeTextTxEditor == m_txtBpsk31Tx) {
            endTextTxHighlight();
        }
        m_txtBpsk31Tx->clear();
    }

    updateTxPreview();
}

void MainWindow::loadBpsk31TxTextFile()
{
    const QString fileName = QFileDialog::getOpenFileName(
        this,
        M3I18n::text(QStringLiteral("Load PSK TX text")),
        QDir::homePath(),
        M3I18n::text(QStringLiteral("Text files (*.txt *.log);;All files (*)"))
        );

    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this,
                             M3I18n::text(QStringLiteral("Load PSK text failed")),
                             M3I18n::text(QStringLiteral("Unable to open the selected text file.")));
        appendLog("PSK text load failed: " + file.errorString());
        return;
    }

    QTextStream stream(&file);
    const QString text = stream.readAll();

    if (m_txtBpsk31Tx != nullptr) {
        m_txtBpsk31Tx->setPlainText(text);
    }

    appendLog("PSK TX text loaded: " + fileName);
    updateTxPreview();
}

void MainWindow::handleBpsk31TextUpdated(const QString &text)
{
    if (m_txtBpsk31Rx == nullptr || text.isEmpty()) {
        return;
    }

    /*
     * BPSK Varicode commonly emits printable characters one at a time. Feed
     * them to the terminal as a stream and only honour explicit line controls.
     */
    appendRxTextTerminal(m_txtBpsk31Rx, text, false, &m_bpsk31PendingRxLineBreak);
    // PSK Reporter names PSK31/PSK63... without the leading B.
    QString pskMode = m_cmbBpsk31Variant != nullptr ? m_cmbBpsk31Variant->currentData().toString().toUpper()
                                                    : QStringLiteral("BPSK31");
    if (pskMode.startsWith(QLatin1String("BPSK"))) pskMode.remove(0, 1);
    spotFromDecodedText(QStringLiteral("PSK"), text, m_spinBpsk31ToneHz != nullptr ? m_spinBpsk31ToneHz->value() : 1000,
                        pskMode);
}

void MainWindow::applyMfskSettings()
{
    if (m_mfskDecoder == nullptr ||
        m_cmbMfskVariant == nullptr ||
        m_spinMfskCenterHz == nullptr ||
        m_chkMfskAfc == nullptr ||
        m_spinMfskAfcRangeHz == nullptr) {
        return;
    }

    const QString variantKey = m_cmbMfskVariant->currentData().toString().toUpper();
    const MfskDecoder::Variant variant = MfskDecoder::variantFromKey(variantKey);
    const int centerHz = m_spinMfskCenterHz->value();
    const bool afc = m_chkMfskAfc->isChecked();
    const int afcRangeHz = m_spinMfskAfcRangeHz->value();

    invokeRxDecoder(m_mfskDecoder, &MfskDecoder::setVariant, variant);
    invokeRxDecoder(m_mfskDecoder, &MfskDecoder::setCenterHz, static_cast<double>(centerHz));
    invokeRxDecoder(m_mfskDecoder, &MfskDecoder::setAfcEnabled, afc);
    invokeRxDecoder(m_mfskDecoder, &MfskDecoder::setAfcRangeHz, static_cast<double>(afcRangeHz));

    m_settings.mfskVariant = variantKey.isEmpty() ? QString("MFSK16") : variantKey;
    m_settings.mfskCenterHz = centerHz;
    m_settings.mfskAfcEnabled = afc;
    m_settings.mfskAfcRangeHz = afcRangeHz;

    savePersistentSettings();
    updateCwDualRxStatusLabel();
    updateWaterfallMarkers();
    updateTxPreview();
}

void MainWindow::clearMfskRxText()
{
    if (m_mfskDecoder != nullptr) {
        invokeRxDecoder(m_mfskDecoder, &MfskDecoder::reset);
    }

    m_mfskPendingRxLineBreak = false;

    if (m_txtMfskRx != nullptr) {
        m_txtMfskRx->clear();
    }
}

void MainWindow::clearMfskTxText()
{
    if (m_txtMfskTx != nullptr) {
        if (m_activeTextTxEditor == m_txtMfskTx) {
            endTextTxHighlight();
        }
        m_txtMfskTx->clear();
    }

    updateTxPreview();
}

void MainWindow::loadMfskTxTextFile()
{
    const QString fileName = QFileDialog::getOpenFileName(
        this,
        M3I18n::text(QStringLiteral("Load MFSK TX text")),
        QDir::homePath(),
        M3I18n::text(QStringLiteral("Text files (*.txt *.log);;All files (*)"))
        );

    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this,
                             M3I18n::text(QStringLiteral("Load MFSK text failed")),
                             M3I18n::text(QStringLiteral("Unable to open the selected text file.")));
        appendLog("MFSK text load failed: " + file.errorString());
        return;
    }

    QTextStream stream(&file);
    const QString text = stream.readAll();

    if (m_txtMfskTx != nullptr) {
        m_txtMfskTx->setPlainText(text);
    }

    appendLog("MFSK TX text loaded: " + fileName);
    updateTxPreview();
}

void MainWindow::handleMfskTextUpdated(const QString &text)
{
    if (m_txtMfskRx == nullptr || text.isEmpty()) {
        return;
    }

    appendRxTextTerminal(m_txtMfskRx, text, false, &m_mfskPendingRxLineBreak);
    spotFromDecodedText(QStringLiteral("MFSK"), text, m_spinMfskCenterHz != nullptr ? m_spinMfskCenterHz->value() : 1000,
                        m_cmbMfskVariant != nullptr ? m_cmbMfskVariant->currentData().toString().toUpper()
                                                    : QStringLiteral("MFSK16"));
}

void MainWindow::applyCwSettings()
{
    if (m_cwDecoder == nullptr ||
        m_spinCwToneHz == nullptr ||
        m_spinCwTxToneHz == nullptr ||
        m_spinCwWpmA == nullptr ||
        m_spinCwWpmB == nullptr ||
        m_spinCwTxWpm == nullptr ||
        m_chkCwAutoWpmA == nullptr ||
        m_chkCwAutoWpmB == nullptr ||
        m_spinCwBandwidthHz == nullptr ||
        m_chkCwAutoBandwidth == nullptr ||
        m_chkCwAfc == nullptr ||
        m_spinCwAfcRangeHz == nullptr) {
        return;
    }

    const QString engine = m_cmbCwDecodeEngine ? m_cmbCwDecodeEngine->currentData().toString() : QStringLiteral("native");
    m_settings.cwDecodeEngine = engine;
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setDecodeEngine, engine);
    const bool nativeEngine = engine == QStringLiteral("native");
    const bool editable = !m_txRunning && !m_offlineAnalysisActive;
    for (QWidget* w : QList<QWidget*>{m_chkCwAutoWpmA, m_chkCwAutoWpmB,
             m_chkCwAutoBandwidth, m_chkCwAfc}) w->setEnabled(editable && nativeEngine);
    m_spinCwWpmA->setEnabled(editable && nativeEngine && !m_chkCwAutoWpmA->isChecked());
    m_spinCwWpmB->setEnabled(editable && nativeEngine && !m_chkCwAutoWpmB->isChecked());
    m_spinCwBandwidthHz->setEnabled(editable && nativeEngine && !m_chkCwAutoBandwidth->isChecked());
    m_spinCwAfcRangeHz->setEnabled(editable && nativeEngine);

    const int toneHz = m_spinCwToneHz->value();
    const int txToneHz = m_spinCwTxToneHz->value();
    const int wpmA = m_spinCwWpmA->value();
    const int wpmB = m_spinCwWpmB->value();
    const int txWpm = m_spinCwTxWpm->value();
    const bool autoWpmA = m_chkCwAutoWpmA->isChecked();
    const bool autoWpmB = m_chkCwAutoWpmB->isChecked();
    const int bandwidthHz = m_spinCwBandwidthHz->value();
    const bool autoBandwidth = m_chkCwAutoBandwidth->isChecked();
    const bool afc = m_chkCwAfc->isChecked();
    const int afcRangeHz = m_spinCwAfcRangeHz->value();

    invokeRxDecoder(m_cwDecoder, &CwDecoder::setToneHz, static_cast<double>(toneHz));
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setSecondaryToneHz, static_cast<double>(m_cwSecondaryToneHz));
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setSecondaryEnabled, m_cwSecondaryEnabled);
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setReceiverAutoWpm, 0, autoWpmA);
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setReceiverWpm, 0, static_cast<double>(wpmA));
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setReceiverAutoWpm, 1, autoWpmB);
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setReceiverWpm, 1, static_cast<double>(wpmB));
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setBandwidthHz, static_cast<double>(bandwidthHz));
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setAutoBandwidth, autoBandwidth);
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setAfcEnabled, afc);
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setTextGateEnabled, m_settings.cwNoiseTextGate);
    invokeRxDecoder(m_cwDecoder, &CwDecoder::setAfcRangeHz, static_cast<double>(afcRangeHz));
    m_settings.cwToneHz = toneHz;
    m_settings.cwTxToneHz = txToneHz;
    m_settings.cwSecondaryEnabled = m_cwSecondaryEnabled;
    m_settings.cwSecondaryToneHz = m_cwSecondaryToneHz;
    m_settings.cwWpmA = wpmA;
    m_settings.cwWpmB = wpmB;
    m_settings.cwTxWpm = txWpm;
    m_settings.cwAutoWpmA = autoWpmA;
    m_settings.cwAutoWpmB = autoWpmB;
    m_settings.cwBandwidthHz = bandwidthHz;
    m_settings.cwAutoBandwidth = autoBandwidth;
    m_settings.cwAfcEnabled = afc;
    m_settings.cwAfcRangeHz = afcRangeHz;
    if (m_settings.cwAgcEnabled) {
        m_settings.cwAgcEnabled = false;
        m_decoderConditioner.reset();
    }

    savePersistentSettings();
    updateCwDualRxStatusLabel();
    updateWaterfallMarkers();
    updateTxPreview();
}

void MainWindow::clearCwRxAText()
{
    if (m_cwDecoder != nullptr) {
        invokeRxDecoder(m_cwDecoder, &CwDecoder::clearReceiver, 0);
    }
    m_cwPrimaryLineOpen = false;
    m_cwTrackedWpmA = 0.0;
    if (m_lblCwTrackedWpmA != nullptr) m_lblCwTrackedWpmA->setText(QStringLiteral("--"));
    if (m_txtCwRx != nullptr) {
        m_txtCwRx->clear();
    }
    if (m_cwDiagnosticWidget != nullptr) m_cwDiagnosticWidget->clearChannel(0);
    if (m_waterfallWidget != nullptr) {
        m_waterfallWidget->clearTextOverlayStream(QStringLiteral("CW_A"));
    }
    updateCwDualRxStatusLabel();
}

void MainWindow::clearCwRxBText()
{
    if (m_cwDecoder != nullptr) {
        invokeRxDecoder(m_cwDecoder, &CwDecoder::clearReceiver, 1);
    }
    m_cwSecondaryLineOpen = false;
    m_cwTrackedWpmB = 0.0;
    if (m_lblCwTrackedWpmB != nullptr) m_lblCwTrackedWpmB->setText(QStringLiteral("--"));
    if (m_txtCwRxB != nullptr) {
        m_txtCwRxB->clear();
    }
    if (m_cwDiagnosticWidget != nullptr) m_cwDiagnosticWidget->clearChannel(1);
    if (m_waterfallWidget != nullptr) {
        m_waterfallWidget->clearTextOverlayStream(QStringLiteral("CW_B"));
    }
    updateCwDualRxStatusLabel();
}

void MainWindow::clearCwTxText()
{
    if (m_txtCwTx != nullptr) {
        if (m_activeTextTxEditor == m_txtCwTx) {
            endTextTxHighlight();
        }
        m_txtCwTx->clear();
    }

    updateTxPreview();
}

void MainWindow::loadCwTxTextFile()
{
    const QString fileName = QFileDialog::getOpenFileName(
        this,
        M3I18n::text(QStringLiteral("Load CW TX text")),
        QDir::homePath(),
        M3I18n::text(QStringLiteral("Text files (*.txt *.log);;All files (*)"))
        );

    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this,
                             M3I18n::text(QStringLiteral("Load CW text failed")),
                             M3I18n::text(QStringLiteral("Unable to open the selected text file.")));
        appendLog("CW text load failed: " + file.errorString());
        return;
    }

    QTextStream stream(&file);
    const QString text = stream.readAll();
    if (m_txtCwTx != nullptr) {
        m_txtCwTx->setPlainText(text);
    }
    updateTxPreview();
}

void MainWindow::sendCwTxText()
{
    if (m_txPreparationPending || m_txRunning || m_cwKeyReleaseFailed) {
        stopImageTx();
        return;
    }

    const QString text = (m_txtCwTx != nullptr) ? m_txtCwTx->toPlainText() : QString();
    startTextModeTx(text);
}

void MainWindow::appendCwDecoderText(const QString &channel, const QString &text, const QColor &color, bool *lineOpen)
{
    Q_UNUSED(color);
    QPlainTextEdit *terminal = channel == QLatin1String("B") ? m_txtCwRxB : m_txtCwRx;
    if (terminal == nullptr || text.isEmpty()) {
        return;
    }

    QString normalized = text;
    normalized.replace("\r\n", "\n");
    normalized.replace('\r', '\n');
    normalized.remove(QChar('\a'));
    if (normalized.isEmpty()) {
        return;
    }

    QTextCursor cursor = terminal->textCursor();
    cursor.movePosition(QTextCursor::End);
    cursor.insertText(normalized);
    terminal->setTextCursor(cursor);
    terminal->ensureCursorVisible();

    if (lineOpen != nullptr) {
        *lineOpen = !normalized.endsWith(QLatin1Char('\n'));
    }
    // Contest parsing is handled asynchronously by TextAssistWorker.
    scheduleTerminalHighlight(terminal);
}

void MainWindow::recolorCwChannelPrefixes(QPlainTextEdit *terminal)
{
    Q_UNUSED(terminal);
    // RX A and RX B are displayed in separate panes; channel prefixes are no
    // longer inserted into the decoded text.
}

void MainWindow::updateCwDualRxStatusLabel()
{
    if (m_lblCwDualRx == nullptr) {
        return;
    }

    const auto localizedState = [this](const QString &state) {
        if (state == QStringLiteral("TRACK")) {
            return uiText("cw_state_track", "TRACK");
        }
        if (state == QStringLiteral("HOLD")) {
            return uiText("cw_state_hold", "HOLD");
        }
        return uiText("cw_state_acquire", "ACQUIRE");
    };

    const int requestedBw = (m_spinCwBandwidthHz != nullptr)
                                ? m_spinCwBandwidthHz->value()
                                : m_settings.cwBandwidthHz;
    const int markerA = (m_spinCwToneHz != nullptr)
                            ? m_spinCwToneHz->value()
                            : m_settings.cwToneHz;
    const int trackedA = m_cwDecoder != nullptr
                             ? qRound(m_rxDecoderWorker->cwSnapshot().tone[0])
                             : markerA;
    const int effectiveA = m_cwDecoder != nullptr
                               ? qRound(m_rxDecoderWorker->cwSnapshot().bandwidth[0])
                               : requestedBw;
    const QString stateA = localizedState(m_cwDecoder != nullptr
                                              ? m_rxDecoderWorker->cwSnapshot().state[0]
                                              : QStringLiteral("ACQUIRE"));

    QStringList lines;
    lines << uiText("cw_receiver_status_line",
                    "RX %1: marker %2 Hz → tracked %3 Hz · %4 · decode BW %5 Hz (set %6 Hz)")
                 .arg(QStringLiteral("A"))
                 .arg(markerA)
                 .arg(trackedA)
                 .arg(stateA)
                 .arg(effectiveA)
                 .arg(requestedBw);

    if (m_cwSecondaryEnabled) {
        const int trackedB = m_cwDecoder != nullptr
                                 ? qRound(m_rxDecoderWorker->cwSnapshot().tone[1])
                                 : m_cwSecondaryToneHz;
        const int effectiveB = m_cwDecoder != nullptr
                                   ? qRound(m_rxDecoderWorker->cwSnapshot().bandwidth[1])
                                   : requestedBw;
        const QString stateB = localizedState(m_cwDecoder != nullptr
                                                  ? m_rxDecoderWorker->cwSnapshot().state[1]
                                                  : QStringLiteral("ACQUIRE"));
        lines << uiText("cw_receiver_status_line",
                        "RX %1: marker %2 Hz → tracked %3 Hz · %4 · decode BW %5 Hz (set %6 Hz)")
                     .arg(QStringLiteral("B"))
                     .arg(m_cwSecondaryToneHz)
                     .arg(trackedB)
                     .arg(stateB)
                     .arg(effectiveB)
                     .arg(requestedBw);
    } else {
        lines << uiText("cw_receiver_status_off", "RX B: off · right-click the waterfall to enable it");
    }

    const int txTone = (m_spinCwTxToneHz != nullptr)
                           ? m_spinCwTxToneHz->value()
                           : m_settings.cwTxToneHz;
    lines << uiText("cw_tx_status_line", "TX: %1 Hz · red marker · left+right click together to retune")
                 .arg(txTone);

    m_lblCwDualRx->setToolTip(lines.join(QLatin1Char('\n')) + QLatin1Char('\n') +
        uiText("cw_filter_alignment_help", "With a narrow radio CW filter, tune the received tone inside the radio passband and align RX A with that tone. The radio CW pitch and USB data audio can differ."));
    QStringList summary;
    summary << uiText("cw_status_compact", "RX A: %1 Hz · %2 · %3 Hz filter")
        .arg(trackedA).arg(stateA).arg(effectiveA);
    if (m_cwSecondaryEnabled)
        summary << uiText("cw_status_b_compact", "RX B: %1 Hz").arg(m_cwSecondaryToneHz);
    summary << (m_txRunning ? uiText("cw_tx_waterfall_paused", "CW TX · RX waterfall paused")
                            : uiText("cw_status_details", "Hover here for receiver details"));
    m_lblCwDualRx->setText(summary.join(QLatin1Char('\n')));
    m_lblCwDualRx->setMinimumHeight(m_lblCwDualRx->fontMetrics().lineSpacing() * (summary.size() + 1));

    if (m_btnCwDisableSecondary != nullptr) {
        m_btnCwDisableSecondary->setEnabled(m_cwSecondaryEnabled);
    }
}

void MainWindow::disableCwSecondaryRx()
{
    m_cwSecondaryEnabled = false;
    m_settings.cwSecondaryEnabled = false;
    m_cwSecondaryLineOpen = false;
    m_cwTrackedWpmB = 0.0;
    if (m_lblCwTrackedWpmB != nullptr) m_lblCwTrackedWpmB->setText(QStringLiteral("--"));
    if (m_cwDecoder != nullptr) {
        invokeRxDecoder(m_cwDecoder, &CwDecoder::setSecondaryEnabled, false);
    }
    if (m_waterfallWidget != nullptr) {
        m_waterfallWidget->clearTextOverlayStream(QStringLiteral("CW_B"));
    }
    savePersistentSettings();
    updateCwDualRxStatusLabel();
    updateWaterfallMarkers();
    appendLog(uiText("log.cw_rx_b_disabled", "CW RX B disabled."));
}

int MainWindow::hellPaperScale() const
{
    if (m_sliderHellPaperScale != nullptr) {
        return qBound(1, m_sliderHellPaperScale->value(), 12);
    }
    return qBound(1, m_settings.hellPaperScale, 12);
}

void MainWindow::updateHellRasterDisplay(const QImage &image)
{
    if (m_lblHellRaster == nullptr || image.isNull()) {
        return;
    }

    const QSize previousSize = m_lblHellRaster->size();

    m_lblHellRaster->setPixmap(QPixmap::fromImage(image));
    m_lblHellRaster->setMinimumSize(image.size());
    m_lblHellRaster->resize(image.size());

    /* Paper scale is a zoom, not a reset.  When the image changes size keep
     * the visible tape anchored at the top/left instead of letting the scroll
     * area appear to slide the text underneath the viewport.
     */
    if (m_scrollHellRaster != nullptr && !previousSize.isEmpty() && previousSize != image.size()) {
        if (QScrollBar *bar = m_scrollHellRaster->verticalScrollBar()) {
            bar->setValue(0);
        }
        if (QScrollBar *bar = m_scrollHellRaster->horizontalScrollBar()) {
            bar->setValue(0);
        }
    }
}

void MainWindow::applyHellPaperWidth()
{
    if (m_hellDecoder == nullptr || m_scrollHellRaster == nullptr || !m_scrollHellRaster->isVisible()) {
        return;   // a hidden page has no meaningful width; Show triggers again
    }
    const int zoom = qBound(1, m_sliderHellPaperScale != nullptr ? m_sliderHellPaperScale->value() : m_settings.hellPaperScale, 12);
    // Leave room for the vertical scroll bar so it never forces a horizontal one.
    const int scrollBar = m_scrollHellRaster->style()->pixelMetric(QStyle::PM_ScrollBarExtent);
    const int width = m_scrollHellRaster->viewport()->width() -
                      (m_scrollHellRaster->verticalScrollBar()->isVisible() ? 0 : scrollBar) - 2;
    if (width < 40 * zoom) {
        return;
    }
    invokeRxDecoder(m_hellDecoder, &HellschreiberDecoder::setPaperColumns, width / zoom);
}

void MainWindow::paintHellTxColumns(int columns)
{
    if (m_hellTxRaster.isNull() || m_hellDecoder == nullptr) {
        return;
    }
    const int width = m_hellTxRaster.width();
    const int target = qBound(0, columns, width);
    if (target > m_hellTxColumnsPainted) {
        invokeRxDecoder(m_hellDecoder, &HellschreiberDecoder::appendTransmitRaster,
                        m_hellTxRaster.copy(m_hellTxColumnsPainted, 0, target - m_hellTxColumnsPainted, m_hellTxRaster.height()));
        m_hellTxColumnsPainted = target;
    }
}

void MainWindow::applyHellSettings()
{
    if (m_hellDecoder == nullptr ||
        m_cmbHellVariant == nullptr ||
        m_spinHellToneHz == nullptr ||
        m_spinHellColumnRate == nullptr ||
        m_spinHellBandwidthHz == nullptr ||
        m_chkHellAfc == nullptr ||
        m_spinHellAfcRangeHz == nullptr ||
        m_sliderHellPaperScale == nullptr ||
        m_lblHellPaperScale == nullptr) {
        return;
    }

    const HellschreiberDecoder::Variant variant = HellschreiberDecoder::variantFromKey(m_cmbHellVariant->currentData().toString());
    const int toneHz = m_spinHellToneHz->value();
    const double columnRate = m_spinHellColumnRate->value();
    const int bandwidthHz = m_spinHellBandwidthHz->value();
    const bool afc = m_chkHellAfc->isChecked();
    const int afcRangeHz = m_spinHellAfcRangeHz->value();
    const int paperScale = qBound(1, m_sliderHellPaperScale->value(), 12);

    invokeRxDecoder(m_hellDecoder, &HellschreiberDecoder::setVariant, variant);
    invokeRxDecoder(m_hellDecoder, &HellschreiberDecoder::setToneHz, static_cast<double>(toneHz));
    invokeRxDecoder(m_hellDecoder, &HellschreiberDecoder::setColumnRate, columnRate);
    invokeRxDecoder(m_hellDecoder, &HellschreiberDecoder::setBandwidthHz, static_cast<double>(bandwidthHz));
    invokeRxDecoder(m_hellDecoder, &HellschreiberDecoder::setVerticalScale, paperScale);
    applyHellPaperWidth();
    invokeRxDecoder(m_hellDecoder, &HellschreiberDecoder::setFskShiftHz, HellschreiberDecoder::fsk105ShiftHz());

    /* Tone is a waterfall marker and remains session-only per v0.50 policy. */
    m_settings.hellVariant = HellschreiberDecoder::variantKey(variant);
    m_settings.hellColumnRate = columnRate;
    m_settings.hellBandwidthHz = bandwidthHz;
    m_settings.hellAfcEnabled = afc;
    m_settings.hellAfcRangeHz = afcRangeHz;
    m_settings.hellPaperScale = paperScale;
    m_lblHellPaperScale->setText(QStringLiteral("x%1").arg(paperScale));

    savePersistentSettings();
    updateCwDualRxStatusLabel();
    updateWaterfallMarkers();
    updateTxPreview();
}

void MainWindow::clearHellTxText()
{
    if (m_txtHellTx != nullptr) {
        if (m_activeTextTxEditor == m_txtHellTx) {
            endTextTxHighlight();
        }
        m_txtHellTx->clear();
    }

    updateTxPreview();
}

void MainWindow::loadHellTxTextFile()
{
    const QString fileName = QFileDialog::getOpenFileName(
        this,
        M3I18n::text(QStringLiteral("Load Hellschreiber TX text")),
        QDir::homePath(),
        M3I18n::text(QStringLiteral("Text files (*.txt *.log);;All files (*)"))
        );

    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this,
                             M3I18n::text(QStringLiteral("Load Hellschreiber text failed")),
                             M3I18n::text(QStringLiteral("Unable to open the selected text file.")));
        appendLog("Hellschreiber text load failed: " + file.errorString());
        return;
    }

    QTextStream stream(&file);
    const QString text = stream.readAll();

    if (m_txtHellTx != nullptr) {
        m_txtHellTx->setPlainText(text);
    }

    appendLog("Hellschreiber TX text loaded: " + fileName);
    updateTxPreview();
}

void MainWindow::sendHellTxText()
{
    if (m_txPreparationPending || m_txRunning) {
        stopImageTx();
        return;
    }

    const QString text = (m_txtHellTx != nullptr) ? m_txtHellTx->toPlainText() : QString();
    startTextModeTx(text);
}

void MainWindow::editRttyMacros()
{
    const bool contestActive = m_chkRttyContestMode != nullptr && m_chkRttyContestMode->isChecked() &&
                               !contestContextIsCw() && currentRttyContestProfile() != nullptr;
    bool ok = false;
    const int index = QInputDialog::getInt(this, uiText("edit_macros", "Edit macros"),
                                           uiText("macro_number", "Macro number (1-6)"), 1, 1, 6, 1, &ok) - 1;
    if (!ok) return;

    if (contestActive) {
        const RttyContestProfile *profile = currentRttyContestProfile();
        if (profile == nullptr || index >= profile->macros.size()) return;
        QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
        const QString base = contestSettingsRoot() + QStringLiteral("/macroOverrides/%1/%2/").arg(profile->id).arg(index);
        const QString currentLabel = settings.value(base + QStringLiteral("label"), profile->macros.at(index).label).toString();
        const QString currentText = settings.value(base + QStringLiteral("text"), profile->macros.at(index).text).toString();
        const QString label = QInputDialog::getText(this, uiText("macro_label", "Macro label"), uiText("macro_label_prompt", "Button label"), QLineEdit::Normal, currentLabel, &ok);
        if (!ok) return;
        const QString text = QInputDialog::getMultiLineText(this, uiText("macro_text", "Macro text"), uiText("macro_text_prompt", "Text to transmit"), currentText, &ok);
        if (!ok) return;
        settings.setValue(base + QStringLiteral("label"), label);
        settings.setValue(base + QStringLiteral("text"), text);
    } else {
        QStringList labels = m_settings.textMacroLabels;
        QStringList texts = m_settings.textMacroTexts;
        while (labels.size() < 6) labels << QStringLiteral("Macro %1").arg(labels.size() + 1);
        while (texts.size() < 6) texts << QString();
        const QString label = QInputDialog::getText(this, uiText("macro_label", "Macro label"), uiText("macro_label_prompt", "Button label"), QLineEdit::Normal, labels.at(index), &ok);
        if (!ok) return;
        const QString text = QInputDialog::getMultiLineText(this, uiText("macro_text", "Macro text"), uiText("macro_text_prompt", "Text to transmit"), texts.at(index), &ok);
        if (!ok) return;
        labels[index] = label;
        texts[index] = text;
        m_settings.textMacroLabels = labels;
        m_settings.textMacroTexts = texts;
        QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
        settings.setValue(QStringLiteral("Text/macroLabels"), labels);
        settings.setValue(QStringLiteral("Text/macroTexts"), texts);
    }
    refreshTextMacroButtons();
}

void MainWindow::sendRttyQuickReply()
{
    QString text = m_pendingRttyQuickReply;
    if (text.isEmpty() && m_txtRttyQuickReply != nullptr) text = m_txtRttyQuickReply->toPlainText();
    if (text.trimmed().isEmpty()) return;
    if (m_txRunning || m_txPreparationPending) {
        m_pendingRttyQuickReply = text;
        appendLog("RTTY quick reply queued until current TX completes.");
        return;
    }
    if (ui == nullptr || ui->cmbMode == nullptr || ui->cmbMode->currentText() != RttyDecoder::modeName()) return;
    if (!ensureStationIdentityForTx(RttyDecoder::modeName())) return;
    const QString expanded = expandTextTemplate(text);
    if (m_catCommand->busy()) {
        m_pendingRttyQuickReply = text;
        return;
    }
    m_rttyTxOverrideText = expanded;
    startImageTx();
    m_rttyTxOverrideText = QString();
    if (m_txRunning || m_txPreparationPending) {
        m_pendingRttyQuickReply.clear();
        if (m_txtRttyQuickReply != nullptr) m_txtRttyQuickReply->clear();
        updateTxPreview();
    }
}

void MainWindow::sendRttyTxText()
{
    if (m_txPreparationPending || m_txRunning) {
        stopImageTx();
        return;
    }

    const QString text = (m_txtRttyTx != nullptr) ? m_txtRttyTx->toPlainText() : QString();
    startTextModeTx(text);
}

void MainWindow::sendBpsk31TxText()
{
    if (m_txPreparationPending || m_txRunning) {
        stopImageTx();
        return;
    }

    const QString text = (m_txtBpsk31Tx != nullptr) ? m_txtBpsk31Tx->toPlainText() : QString();
    startTextModeTx(text);
}

void MainWindow::sendMfskTxText()
{
    if (m_txPreparationPending || m_txRunning) {
        stopImageTx();
        return;
    }

    const QString text = (m_txtMfskTx != nullptr) ? m_txtMfskTx->toPlainText() : QString();
    startTextModeTx(text);
}

// A shared macro as JTTY sends it: a general CQ goes out as "CQ <call> CQ", one frame as from WSJT-X (P-64).
// Anything beyond that (CQ DX, a locator, a name) stays as the operator wrote it.
static QString jttyMacroTemplate(const QString &text, const QString &myCall)
{
    static const QString token = QStringLiteral("{MYCALL}");
    QString plain = text.simplified().toUpper();
    if (!myCall.trimmed().isEmpty())
        plain.replace(QRegularExpression(QStringLiteral("(?<!\\S)%1(?!\\S)").arg(QRegularExpression::escape(myCall.trimmed().toUpper()))), token);
    static const QRegularExpression generalCq(QStringLiteral("^(CQ )+(DE )?\\{MYCALL\\}( \\{MYCALL\\})*( PSE)?( K| CQ)?$"));
    return generalCq.match(plain).hasMatch() ? QStringLiteral("CQ {MYCALL} CQ") : text;
}

void MainWindow::refreshTextMacroButtons()
{
    auto applyLabels = [this](const QList<QPushButton *> &buttons, bool jtty = false) {
        for (int i = 0; i < buttons.size(); ++i) {
            QPushButton *button = buttons.at(i);
            if (button == nullptr) {
                continue;
            }

            const QString label = m_settings.textMacroLabels.value(i, QString("Macro %1").arg(i + 1));
            const QString stored = m_settings.textMacroTexts.value(i);
            const QString text = jtty ? jttyMacroTemplate(stored, m_settings.textMyCallsign) : stored;
            button->setText(label);
            button->setToolTip(M3I18n::text(QStringLiteral("Transmit macro: %1\n\n%2")).arg(label, text) +
                               QStringLiteral("\n\n") + QKeySequence(Qt::CTRL | Qt::Key(Qt::Key_F1 + i)).toString(QKeySequence::NativeText));
            button->setStatusTip(button->toolTip());
        }
    };

    const RttyContestProfile *contestProfile = currentRttyContestProfile();
    const bool contestActive = m_chkRttyContestMode != nullptr && m_chkRttyContestMode->isChecked() && contestProfile != nullptr;
    const bool rttyContestActive = contestActive && !contestContextIsCw();
    const bool cwContestActive = contestActive && contestContextIsCw();
    auto applyRttyContestLabels = [this, contestProfile](const QList<QPushButton *> &buttons) {
        for (int i = 0; i < buttons.size(); ++i) {
            QPushButton *button = buttons.at(i);
            if (button == nullptr) continue;
            if (contestProfile != nullptr && i < contestProfile->macros.size()) {
                const RttyContestMacroRule &macro = contestProfile->macros.at(i);
                QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
                const QString base = contestSettingsRoot() + QStringLiteral("/macroOverrides/%1/%2/").arg(contestProfile->id).arg(i);
                const QString label = settings.value(base + QStringLiteral("label"), macro.label).toString();
                const QString macroText = settings.value(base + QStringLiteral("text"), macro.text).toString();
                button->setEnabled(true);
                button->setText(label);
                const QString expanded = expandRttyContestTemplate(macroText);
                button->setToolTip(QStringLiteral("%1\n\n%2").arg(label, expanded));
                button->setStatusTip(button->toolTip());
            } else {
                button->setEnabled(false);
                button->setText(QStringLiteral("—"));
                button->setToolTip(QString());
                button->setStatusTip(QString());
            }
        }
    };
    // One RTTY macro bank only. Contest mode replaces the standard labels/text
    // on the central bar instead of creating a second set in the side tab.
    if (rttyContestActive) {
        applyRttyContestLabels(m_rttyMacroButtons);
    } else {
        applyLabels(m_rttyMacroButtons);
        for (QPushButton *button : m_rttyMacroButtons) {
            if (button != nullptr) button->setEnabled(true);
        }
    }
    applyLabels(m_bpsk31MacroButtons);
    applyLabels(m_mfskMacroButtons);
    applyLabels(m_jttyMacroButtons, true);
    if (cwContestActive) {
        applyRttyContestLabels(m_cwMacroButtons);
    } else {
        applyLabels(m_cwMacroButtons);
        for (QPushButton *button : m_cwMacroButtons) {
            if (button != nullptr) button->setEnabled(true);
        }
    }
    applyLabels(m_hellMacroButtons);
    js8RefreshMacroButtons();
}

QString MainWindow::expandTextTemplate(const QString &source) const
{
    QString expanded = source;
    const QDateTime now = QDateTime::currentDateTime();
    const QDateTime utc = now.toUTC();

    auto replaceToken = [&expanded](const QString &token, const QString &value) {
        expanded.replace("{" + token + "}", value, Qt::CaseInsensitive);
    };

    replaceToken("MYCALL", m_settings.textMyCallsign);
    replaceToken("OPCALL", operatorCallsign());
    replaceToken("MYNAME", m_settings.textMyName);
    replaceToken("MYQTH", m_settings.textMyQth);
    replaceToken("LOC", m_settings.textMyLocator);
    QsoFormWidgets *form = activeQsoForm();
    const QString qsoCall = (form != nullptr && form->callsign != nullptr)
                                ? form->callsign->text().trimmed().toUpper()
                                : QString();
    const QString qsoRstSent = (form != nullptr && form->rstSent != nullptr && !form->rstSent->text().trimmed().isEmpty())
                                   ? form->rstSent->text().trimmed().toUpper()
                                   : QString("599");
    const QString qsoRstRcvd = (form != nullptr && form->rstReceived != nullptr && !form->rstReceived->text().trimmed().isEmpty())
                                   ? form->rstReceived->text().trimmed().toUpper()
                                   : QString("599");
    const QString qsoBand = (form != nullptr && form->band != nullptr)
                                ? form->band->text().trimmed()
                                : QString();
    const QString qsoMode = (form != nullptr && form->mode != nullptr && !form->mode->text().trimmed().isEmpty())
                                ? form->mode->text().trimmed().toUpper()
                                : currentAdifMode();

    replaceToken("CALL", qsoCall);
    replaceToken("NAME", QString());
    replaceToken("QTH", QString());
    replaceToken("RST", qsoRstSent);
    replaceToken("RST_SENT", qsoRstSent);
    replaceToken("RST_RCVD", qsoRstRcvd);
    replaceToken("BAND", qsoBand);
    replaceToken("RIG", m_settings.textRig);
    replaceToken("ANT", m_settings.antennaForBand(qsoBand.isEmpty() ? bandFromFrequencyHz(m_lastRigFrequencyHz) : qsoBand));
    replaceToken("PWR", m_settings.textPower);
    replaceToken("MODE", qsoMode);
    replaceToken("DATE", now.date().toString("yyyy-MM-dd"));
    replaceToken("TIME", now.time().toString("HH:mm"));
    replaceToken("UTC", utc.toString("yyyy-MM-dd HH:mm 'UTC'"));
    replaceToken("NL", "\n");
    replaceToken("CRLF", "\n");

    return expanded;
}

void MainWindow::appendRxTextTerminal(QPlainTextEdit *terminal,
                                      const QString &text,
                                      bool requireLineBreakPair,
                                      bool *pendingLineBreak)
{
    if (terminal == nullptr || text.isEmpty()) {
        return;
    }

    /*
     * Decoder signals may arrive very quickly, one character at a time.  Build
     * the text chunk first and insert it once through QPlainTextEdit.  Avoid
     * keeping and re-applying QTextCursor instances after clear()/mode changes:
     * that could make Qt print "QTextCursor::setPosition: Position ... out of
     * range" on the terminal even though the received text was otherwise fine.
     */
    QString chunk;
    chunk.reserve(text.size());

    bool pending = pendingLineBreak != nullptr ? *pendingLineBreak : false;

    for (QChar ch : text) {
        if (ch == QChar('\a') || ch.isNull()) {
            continue;
        }

        const bool isLineControl = (ch == QChar('\r') || ch == QChar('\n'));
        if (isLineControl) {
            if (requireLineBreakPair) {
                if (pending) {
                    chunk.append('\n');
                    pending = false;
                } else {
                    pending = true;
                }
            } else {
                if (!pending) {
                    chunk.append('\n');
                }
                pending = true;
            }
            continue;
        }

        if (pending) {
            /*
             * For RTTY, a single CR or LF without its companion is usually a
             * false control character from marginal demodulation.  Drop it so
             * normal text keeps flowing horizontally.  For BPSK31 the newline
             * was already inserted above, and this just closes the CR/LF pair
             * suppression window.
             */
            pending = false;
        }

        chunk.append(ch);
    }

    if (pendingLineBreak != nullptr) {
        *pendingLineBreak = pending;
    }

    if (chunk.isEmpty()) {
        return;
    }

    terminal->moveCursor(QTextCursor::End);
    terminal->insertPlainText(chunk);
    // MaximumBlockCount limits paragraphs, not a continuous character stream.
    // RTTY/CW can run for hours with few CR/LF characters, so bound the actual
    // document length as well to keep layout/highlighting cost constant.
    constexpr int kMaximumTerminalCharacters = 100000;
    constexpr int kTerminalTrimChunk = 10000;
    const int excessCharacters = terminal->document()->characterCount() - kMaximumTerminalCharacters;
    if (excessCharacters > 0) {
        // Trim in chunks.  Removing one leading character for every newly
        // decoded character turns into repeated whole-document work once the
        // terminal reaches its cap.
        const int documentEnd = safeDocumentEndPosition(terminal->document());
        const int trimCharacters = qMin(documentEnd, qMax(excessCharacters, kTerminalTrimChunk));
        QTextCursor trimCursor(terminal->document());
        if (selectDocumentRange(trimCursor, 0, trimCharacters)) {
            trimCursor.removeSelectedText();
        }
    }
    terminal->moveCursor(QTextCursor::End);
    terminal->ensureCursorVisible();
    scheduleTerminalHighlight(terminal);
}

void MainWindow::appendTextTerminal(QPlainTextEdit *terminal, const QString &prefix, const QString &text)
{
    if (terminal == nullptr || text.isEmpty()) {
        return;
    }

    QString normalized = text;
    normalized.replace("\r\n", "\n");
    normalized.replace('\r', '\n');
    normalized.remove(QChar('\a'));

    if (normalized.isEmpty()) {
        return;
    }

    QString chunk;

    if (prefix.isEmpty()) {
        /*
         * RX decoders often emit one character at a time.  Do not use
         * appendPlainText() and do not insert an artificial newline for
         * each update, otherwise BPSK31/RTTY/CW text appears as a vertical
         * column.  Let real CR/LF characters from the modem stream control
         * the terminal formatting.
         */
        chunk = normalized;
    } else {
        if (!terminal->toPlainText().isEmpty()) {
            chunk.append('\n');
        }

        const QStringList lines = normalized.split('\n');
        for (int i = 0; i < lines.size(); ++i) {
            if (i > 0) {
                chunk.append('\n');
            }
            chunk.append(prefix);
            chunk.append(lines.at(i));
        }

        if (!normalized.endsWith('\n')) {
            chunk.append('\n');
        }
    }

    if (chunk.isEmpty()) {
        return;
    }

    terminal->moveCursor(QTextCursor::End);
    terminal->insertPlainText(chunk);
    // MaximumBlockCount limits paragraphs, not a continuous character stream.
    // RTTY/CW can run for hours with few CR/LF characters, so bound the actual
    // document length as well to keep layout/highlighting cost constant.
    constexpr int kMaximumTerminalCharacters = 100000;
    constexpr int kTerminalTrimChunk = 10000;
    const int excessCharacters = terminal->document()->characterCount() - kMaximumTerminalCharacters;
    if (excessCharacters > 0) {
        // Trim in chunks.  Removing one leading character for every newly
        // decoded character turns into repeated whole-document work once the
        // terminal reaches its cap.
        const int documentEnd = safeDocumentEndPosition(terminal->document());
        const int trimCharacters = qMin(documentEnd, qMax(excessCharacters, kTerminalTrimChunk));
        QTextCursor trimCursor(terminal->document());
        if (selectDocumentRange(trimCursor, 0, trimCharacters)) {
            trimCursor.removeSelectedText();
        }
    }
    terminal->moveCursor(QTextCursor::End);
    terminal->ensureCursorVisible();
    if (terminal == m_txtRttyRx || terminal == m_txtBpsk31Rx || terminal == m_txtMfskRx || terminal == m_txtJttyRx || terminal == m_txtCwRx || terminal == m_txtCwRxB) {
        scheduleTerminalHighlight(terminal);
    }
}

/**
 * @brief Prepares one text TX editor for live progress highlighting.
 *
 * Purpose:
 * - Reset old color/underline formatting from previous transmissions.
 * - Remember the editor that belongs to the currently active text TX.
 * - Let TX progress paint transmitted characters without moving user text.
 */
void MainWindow::beginTextTxHighlight(QPlainTextEdit *editor)
{
    m_activeTextTxEditor = editor;
    m_activeTextTxLength = (editor != nullptr) ? editor->toPlainText().size() : 0;
    m_textTxHighlightedChars = -1;

    resetTextTxHighlight(editor);
    updateTextTxHighlight(0.0);
}

/**
 * @brief Clears character formatting in one text TX editor.
 *
 * Purpose:
 * - Restore the active theme's normal, non-underlined input text before TX.
 * - Use bounded document positions to avoid QTextCursor range warnings.
 */
void MainWindow::resetTextTxHighlight(QPlainTextEdit *editor)
{
    if (editor == nullptr || editor->document() == nullptr) {
        return;
    }

    const int documentEnd = safeDocumentEndPosition(editor->document());
    if (documentEnd <= 0) {
        return;
    }

    QSignalBlocker block(editor);
    editor->setExtraSelections(QList<QTextEdit::ExtraSelection>());

    QTextCharFormat normalFormat;
    normalFormat.setForeground(editor->palette().color(QPalette::Text));
    normalFormat.setFontUnderline(false);
    normalFormat.setUnderlineStyle(QTextCharFormat::NoUnderline);

    QTextCursor cursor(editor->document());
    if (selectDocumentRange(cursor, 0, documentEnd)) {
        cursor.mergeCharFormat(normalFormat);
    }
}

/**
 * @brief Paints already-transmitted text characters in green.
 *
 * Purpose:
 * - Provide a contest-style visual TX progress cue for RTTY/BPSK.
 * - Avoid clearing the text box, so the operator can see what has been sent.
 * - Keep formatting updates idempotent and bounded for Qt cursor safety.
 */
void MainWindow::updateTextTxHighlight(double progress, int characterPosition)
{
    if (m_activeTextTxEditor == nullptr ||
        m_activeTextTxEditor->document() == nullptr ||
        m_activeTextTxLength <= 0) {
        return;
    }

    const int documentEnd = safeDocumentEndPosition(m_activeTextTxEditor->document());
    const int safeLength = qMin(m_activeTextTxLength, documentEnd);
    if (safeLength <= 0) {
        return;
    }

    // CW uses its immutable Morse timeline and backend playback position. A
    // linear fraction of text is wrong because E, T, Q, spaces, etc. differ.
    const bool cw = m_activeTextTxEditor == m_txtCwTx;
    if (cw && characterPosition < 0 && progress < 1.0) return;
    const int wanted = qBound(0, characterPosition >= 0 ? characterPosition
        : static_cast<int>(qFloor(progress * safeLength + 0.5)), safeLength);
    if (wanted == m_textTxHighlightedChars) {
        return;
    }

    // Use ExtraSelection overlays instead of rewriting the QTextDocument on
    // every audio progress callback.  This keeps the sent part visibly green
    // even while the TX editor is read-only and avoids repeated whole-document
    // format merges on the GUI thread.
    QList<QTextEdit::ExtraSelection> selections;

    if (wanted > 0) {
        QTextEdit::ExtraSelection sentSelection;
        sentSelection.format.setForeground(M3Ui::themeColor(M3Ui::ThemeColorRole::Positive));
        QTextCursor sentCursor(m_activeTextTxEditor->document());
        if (selectDocumentRange(sentCursor, 0, wanted)) {
            sentSelection.cursor = sentCursor;
            selections.append(sentSelection);
        }
    }

    if (wanted < safeLength) {
        QTextEdit::ExtraSelection currentSelection;
        const QColor currentColor = M3Ui::themeColor(M3Ui::ThemeColorRole::Accent);
        currentSelection.format.setForeground(currentColor);
        currentSelection.format.setFontUnderline(true);
        currentSelection.format.setUnderlineColor(currentColor);
        currentSelection.format.setUnderlineStyle(QTextCharFormat::SingleUnderline);
        if (cw) {
            currentSelection.format.setBackground(currentColor);
            currentSelection.format.setForeground(currentColor.lightness() < 128 ? QColor(Qt::white) : QColor(Qt::black));
            currentSelection.format.setFontUnderline(false);
            currentSelection.format.setUnderlineStyle(QTextCharFormat::NoUnderline);
            currentSelection.format.setFontWeight(QFont::Bold);
        }
        QTextCursor currentCursor(m_activeTextTxEditor->document());
        if (selectDocumentRange(currentCursor, wanted, wanted + 1)) {
            currentSelection.cursor = currentCursor;
            selections.append(currentSelection);
        }
    }

    m_activeTextTxEditor->setExtraSelections(selections);
    if (cw && wanted < safeLength) {
        QTextCursor visible(m_activeTextTxEditor->document());
        moveCursorToDocumentPosition(visible, wanted);
        m_activeTextTxEditor->setTextCursor(visible);
        m_activeTextTxEditor->ensureCursorVisible();
    }
    m_textTxHighlightedChars = wanted;
}

/**
 * @brief Clears the active text TX highlighter state.
 *
 * Purpose:
 * - Detach progress updates after TX stops or errors.
 * - Leave the already-painted text visible for operator review.
 */
void MainWindow::endTextTxHighlight()
{
    if (m_activeTextTxEditor != nullptr) {
        resetTextTxHighlight(m_activeTextTxEditor);
    }

    m_activeTextTxEditor = nullptr;
    m_activeTextTxLength = 0;
    m_textTxHighlightedChars = -1;
}

bool MainWindow::startTextModeTx(const QString &text)
{
    if (ui != nullptr && ui->cmbMode != nullptr && ui->cmbMode->currentText() == JttyDecoder::modeName())
    {
        // Reports are SNR values, as in WSJT-X: "UR RST {RST}" of the shared macros goes out as "UR SNR -05".
        static const QRegularExpression word(QStringLiteral("\\bRST(?=\\s*:?\\s*\\{RST(_SENT|_RCVD)?\\})"), QRegularExpression::CaseInsensitiveOption);
        const auto missing = [&text](const char *token, const QLineEdit *edit) {
            return text.contains(QLatin1String(token), Qt::CaseInsensitive) && (edit == nullptr || edit->text().trimmed().isEmpty());
        };
        if (m_jttyQsoForm != nullptr && (missing("{RST}", m_jttyQsoForm->rstSent) || missing("{RST_SENT}", m_jttyQsoForm->rstSent) ||
                                         missing("{RST_RCVD}", m_jttyQsoForm->rstReceived))) {
            const QString why = uiText("jtty_no_report", "No SNR for this station yet: click its callsign in the received text or enter the SNR in the QSO form.");
            appendLog(why);
            if (m_lblJttyStatus != nullptr) m_lblJttyStatus->setText(why);
            return false;
        }
        const bool started = startJttyTx(expandTextTemplate(jttyMacroTemplate(text, m_settings.textMyCallsign).replace(word, QStringLiteral("SNR"))), false);   // a macro: also while a JTTY transmission runs
        if (started && m_jttyQsoForm != nullptr && (text.contains(QLatin1String("{RST}"), Qt::CaseInsensitive) || text.contains(QLatin1String("{RST_SENT}"), Qt::CaseInsensitive)))
            M3QsoReport::keep(m_jttyQsoForm->rstSent, m_jttyQsoForm->rstSent->text().trimmed());
        return started;
    }

    if (m_txRunning || m_txPreparationPending) {
        appendLog("Text TX blocked: another TX is active.");
        return false;
    }

    /*
     * Text modes are contest/QSO modes: RX is normally left running.  The
     * actual transition to TX is handled by startImageTx(), which pauses live
     * RX for the duration of the transmission and returns to RX afterwards.
     */

    if (m_offlineAnalysisActive) {
        appendLog("Text TX blocked: WAV analysis is active.");
        return false;
    }

    const QString modeLabel = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("Text");
    if (!ensureStationIdentityForTx(modeLabel)) {
        return false;
    }

    const QString expanded = expandTextTemplate(text);

    if (expanded.trimmed().isEmpty()) {
        appendLog("Text TX blocked: empty text.");
        return false;
    }

    const QString modeName = ui->cmbMode->currentText();

    if (modeName == RttyDecoder::modeName()) {
        if (m_txtRttyTx == nullptr) {
            return false;
        }

        m_txtRttyTx->setPlainText(expanded);
        startImageTx();

        if (m_txRunning || m_txPreparationPending) {
            updateTxPreview();
            return true;
        }

        resetTextTxHighlight(m_txtRttyTx);
        endTextTxHighlight();
        return false;
    }

    if (modeName == Bpsk31Decoder::modeName()) {
        if (m_txtBpsk31Tx == nullptr) {
            return false;
        }

        m_txtBpsk31Tx->setPlainText(expanded);
        startImageTx();

        if (m_txRunning || m_txPreparationPending) {
            updateTxPreview();
            return true;
        }

        resetTextTxHighlight(m_txtBpsk31Tx);
        endTextTxHighlight();
        return false;
    }

    if (modeName == MfskDecoder::modeName()) {
        if (m_txtMfskTx == nullptr) {
            return false;
        }

        m_txtMfskTx->setPlainText(expanded);
        startImageTx();

        if (m_txRunning || m_txPreparationPending) {
            updateTxPreview();
            return true;
        }

        resetTextTxHighlight(m_txtMfskTx);
        endTextTxHighlight();
        return false;
    }

    if (modeName == CwDecoder::modeName()) {
        if (m_txtCwTx == nullptr) {
            return false;
        }

        m_txtCwTx->setPlainText(expanded);
        /* CW now uses a pre-rendered clean sine/BPF audio stream.  The TX text
         * editor is only an operator note here; do not run per-character
         * QTextCursor progress highlighting on it.  On short CW strings such as
         * "ciao", QPlainTextEdit/QTextCursor can print harmless but noisy
         * "Position ... out of range" warnings while the audio worker reports
         * progress.  Keeping CW text static avoids those terminal warnings and
         * does not affect the generated Morse audio.
         */
        m_activeTextTxEditor = nullptr;
        m_activeTextTxLength = 0;
        m_textTxHighlightedChars = -1;
        startImageTx();

        if (m_txRunning || m_txPreparationPending) {
            updateTxPreview();
            return true;
        }

        endTextTxHighlight();
        return false;
    }

    if (modeName == HellschreiberDecoder::modeName()) {
        if (m_txtHellTx == nullptr) {
            return false;
        }

        m_txtHellTx->setPlainText(expanded);
        /* Hell TX audio is now fully pre-rendered before playback, so the editor
         * can safely show text progress again.  The highlighter uses cursor
         * movement instead of absolute QTextCursor::setPosition() calls, which
         * avoids Qt out-of-range warnings when the document is edited or rebuilt.
         */
        startImageTx();

        if (m_txRunning || m_txPreparationPending) {
            updateTxPreview();
            return true;
        }

        endTextTxHighlight();
        return false;
    }

    appendLog("Text TX blocked: select RTTY, PSK, MFSK, CW or Hellschreiber mode.");
    return false;
}

void MainWindow::sendTextMacro(int index)
{
    const QString mode = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QString();
    const bool rttyContestActive = mode == RttyDecoder::modeName() &&
                                   m_chkRttyContestMode != nullptr &&
                                   m_chkRttyContestMode->isChecked() &&
                                   !contestContextIsCw() &&
                                   currentRttyContestProfile() != nullptr;
    if (rttyContestActive) {
        sendRttyContestMacro(index);
        return;
    }
    const bool cwContestActive = mode == CwDecoder::modeName() &&
                                 m_chkRttyContestMode != nullptr &&
                                 m_chkRttyContestMode->isChecked() &&
                                 contestContextIsCw() &&
                                 currentRttyContestProfile() != nullptr;
    if (cwContestActive) {
        // The six CW buttons never disappear in Contest mode: they simply
        // switch from standard macros to the selected cw_rules profile.
        sendRttyContestMacro(index);
        return;
    }
    if (index < 0 || index >= m_settings.textMacroTexts.size()) {
        return;
    }
    startTextModeTx(m_settings.textMacroTexts.at(index));
}

void MainWindow::updateRttyWaterfallOverlays()
{
    if (m_waterfallWidget == nullptr || ui == nullptr || ui->cmbMode == nullptr ||
        ui->cmbMode->currentText() != RttyDecoder::modeName()) {
        return;
    }

    QVector<WaterfallTextOverlay> overlays;
    if (m_settings.rttyMultiDecodeEnabled) {
        m_waterfallWidget->clearTextOverlayStream(QStringLiteral("rtty-live"));
        m_waterfallWidget->setTextOverlays({});
        m_waterfallWidget->setSkimmerSpots(m_rttySkimmerSpots, m_settings.rttySkimmerCqOnly);
        return;
    }
    m_waterfallWidget->clearSkimmer();

    if (m_settings.rttyWaterfallTextOverlayEnabled &&
        !m_rttyWaterfallLiveText.trimmed().isEmpty()) {
        const double markHz = (m_spinRttyMarkHz != nullptr)
                                  ? m_spinRttyMarkHz->value()
                                  : 2125.0;
        const double shiftHz = (m_spinRttyShiftHz != nullptr)
                                   ? m_spinRttyShiftHz->value()
                                   : 170.0;
        WaterfallTextOverlay live;
        live.frequencyHz = markHz + (shiftHz * 0.5);
        live.label = m_rttyWaterfallLiveText;
        live.textColor = QColor(215, 255, 220);
        live.backgroundColor = QColor(0, 0, 0, 205);
        live.verticalTrail = true;
        live.streamId = QStringLiteral("rtty-live");
        overlays.append(live);
    }

    m_waterfallWidget->setTextOverlays(overlays);
}

void MainWindow::retuneRttyFromAfc(int markHz, int spaceHz)
{
    if (m_rttyDecoder == nullptr || m_spinRttyMarkHz == nullptr || m_spinRttyShiftHz == nullptr) {
        return;
    }

    // AFC is RX-only. Operator controls remain the immutable TX tone pair.
    if (spaceHz - markHz != m_spinRttyShiftHz->value()) return;
    invokeRxDecoder(m_rttyDecoder, &RttyDecoder::retuneTones, markHz, spaceHz);
}
