// FT8/FT4 page of MainWindow: controls, settings, TX frequency choice, standard messages, slot clock, decoder performance, WAV analysis.
// Split off mainwindow.cpp unchanged (refactoring of mainwindow.cpp, see tools/mainwindow_split.py).

#include <chrono>
#include <QScopedValueRollback>
#include "utils/ButtonFeedback.h"
#include "utils/AppIcon.h"
#include "utils/ApplicationIdentity.h"
#include "runtime/SessionDiagnostics.h"
#include "modems/ft8/FtDiagnostics.h"
#include "widgets/CqSpots.h"
#include "widgets/ElidedLabel.h"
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
#include "utils/AutoStageBadge.h"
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
#include "widgets/FtDecodeRowDelegate.h"

using namespace m3mw;


void MainWindow::setupFt8Page()
{
    if (m_mainDisplayStack == nullptr || ui->stkModeSettings == nullptr) {
        return;
    }

    m_ft8DisplayPage = new QWidget(m_mainDisplayStack);
    QVBoxLayout *mainLayout = new QVBoxLayout(m_ft8DisplayPage);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(8);

    QSplitter *splitter = new QSplitter(Qt::Horizontal, m_ft8DisplayPage);

    QGroupBox *rxGroup = new QGroupBox(uiText("received_decodes", "Received decodes"), splitter);
    QVBoxLayout *rxLayout = new QVBoxLayout(rxGroup);
    rxLayout->setContentsMargins(8, 8, 8, 8);

    QHBoxLayout *rxToolsLayout = new QHBoxLayout();
    rxToolsLayout->setContentsMargins(0, 0, 0, 0);
    rxToolsLayout->setSpacing(8);
    m_btnFt8ClearRx = new QPushButton(uiText("ft_clear_decodes", "Clear decodes"), rxGroup);
    m_chkFt8AutoScroll = new QCheckBox(uiText("ft_auto_scroll", "Auto-scroll"), rxGroup);
    m_chkFt8AutoScroll->setChecked(true);
    m_btnFt8ClearRx->setToolTip(uiText("ft_clear_decodes_tooltip", "Clears the visible FT4/FT8 decode list and transient waterfall CQ/reply callouts."));
    m_chkFt8AutoScroll->setToolTip(uiText("ft_auto_scroll_tooltip", "Keep the decode table scrolled to the newest line while receiving."));
    rxToolsLayout->addWidget(m_btnFt8ClearRx);
    rxToolsLayout->addWidget(m_chkFt8AutoScroll);
    // Decode filters (as in JTDX): only CQ calls and QSO ends (RR73/73), and
    // stations already worked - all of them, or only those worked within the
    // last N days. Lines to me and my own TX lines always stay visible.
    m_btnFt8DecodeFilter = new QToolButton(rxGroup);
    m_btnFt8DecodeFilter->setObjectName(QStringLiteral("btnFt8DecodeFilter"));
    m_btnFt8DecodeFilter->setPopupMode(QToolButton::InstantPopup);
    m_btnFt8DecodeFilter->setToolButtonStyle(Qt::ToolButtonTextOnly);
    m_btnFt8DecodeFilter->setToolTip(uiText("ft_filter_tooltip", "Filters for the decode list. Lines to your call and your own transmissions always stay visible."));
    QMenu *filterMenu = new QMenu(m_btnFt8DecodeFilter);
    m_actFt8FilterCqEnd = filterMenu->addAction(uiText("ft_filter_cq_end", "Only CQ/RR73/73"));
    m_actFt8FilterCqEnd->setCheckable(true);
    m_actFt8FilterCqEnd->setChecked(m_settings.ftDecodeFilterCqEnd);
    m_actFt8FilterCqEnd->setToolTip(uiText("ft_filter_cq_end_tooltip", "Shows only decodes that call CQ or end a QSO with RR73 or 73. Lines to your call and your own transmissions stay visible."));
    m_actFt8FilterWorked = filterMenu->addAction(uiText("ft_filter_worked", "Hide worked stations"));
    m_actFt8FilterWorked->setCheckable(true);
    m_actFt8FilterWorked->setChecked(m_settings.ftDecodeFilterWorked);
    m_actFt8FilterWorked->setToolTip(uiText("ft_filter_worked_tooltip", "Hides stations that are already in the logbook (any band and mode). Auto QSO does not call them either."));
    {
        QWidget *daysRow = new QWidget(filterMenu);
        QHBoxLayout *daysLayout = new QHBoxLayout(daysRow);
        daysLayout->setContentsMargins(24, 2, 8, 4);
        daysLayout->setSpacing(6);
        QLabel *daysLabel = new QLabel(uiText("ft_filter_worked_days", "Last QSO within"), daysRow);
        m_spinFt8FilterWorkedDays = new QSpinBox(daysRow);
        m_spinFt8FilterWorkedDays->setObjectName(QStringLiteral("spinFt8FilterWorkedDays"));
        m_spinFt8FilterWorkedDays->setRange(0, 3650);
        m_spinFt8FilterWorkedDays->setSuffix(QStringLiteral(" ") + uiText("ft_filter_days_suffix", "days"));
        m_spinFt8FilterWorkedDays->setSpecialValueText(uiText("ft_filter_worked_all", "all worked"));
        m_spinFt8FilterWorkedDays->setValue(qBound(0, m_settings.ftDecodeFilterWorkedDays, 3650));
        const QString daysTip = uiText("ft_filter_worked_days_tooltip", "Hide a worked station only if its last QSO is at most this many days ago; older contacts are shown again. 0 hides every worked station.");
        daysLabel->setToolTip(daysTip);
        m_spinFt8FilterWorkedDays->setToolTip(daysTip);
        daysLayout->addWidget(daysLabel);
        daysLayout->addWidget(m_spinFt8FilterWorkedDays, 1);
        QWidgetAction *daysAction = new QWidgetAction(filterMenu);
        daysAction->setDefaultWidget(daysRow);
        filterMenu->addAction(daysAction);
    }
    // Menu bar "Filter": the block list (countries/continents) for every automatic mode,
    // and the switches that say how the views and the automation use it.
    m_menuFilter = new QMenu(uiText("ft_filter", "Filter"), this);
    m_menuFilter->setToolTipsVisible(true);
    // JTDX-style country filter: DXCC primary prefixes (cty.dat).
    m_actFt8FilterCountries = m_menuFilter->addAction(uiText("filter_block_countries", "Block countries"));
    m_actFt8FilterCountries->setCheckable(true);
    m_actFt8FilterCountries->setChecked(m_settings.ftDecodeFilterCountries);
    m_actFt8FilterCountries->setToolTip(uiText("filter_block_countries_tooltip", "Stations from the DXCC countries listed below are never answered or called automatically (FT8/FT4 Auto QSO, JS8 auto reply). Stations on the watch list stay allowed."));
    {
        QWidget *countriesRow = new QWidget(filterMenu);
        QHBoxLayout *countriesLayout = new QHBoxLayout(countriesRow);
        countriesLayout->setContentsMargins(24, 2, 8, 4);
        countriesLayout->setSpacing(6);
        m_editFt8FilterCountries = new QLineEdit(countriesRow);
        m_editFt8FilterCountries->setObjectName(QStringLiteral("editFt8FilterCountries"));
        m_editFt8FilterCountries->setMinimumWidth(220);
        m_editFt8FilterCountries->setValidator(new QRegularExpressionValidator(
            QRegularExpression(QStringLiteral("[A-Za-z0-9,/* ]*")), m_editFt8FilterCountries));
        m_editFt8FilterCountries->setText(FtDecodeFilter::countryPrefixList(m_settings.ftDecodeFilterCountryList).join(QLatin1Char(',')));
        m_editFt8FilterCountries->setToolTip(uiText("ft_filter_country_list_tooltip", "Comma separated DXCC prefixes as in cty.dat, e.g. UA,UA9,JA or DL,F,I. The prefix of a station is shown in the tooltip of the Country column."));
        countriesLayout->addWidget(m_editFt8FilterCountries, 1);
        QWidgetAction *countriesAction = new QWidgetAction(filterMenu);
        // What each entry hides (and which entries match no DXCC entity).
        QWidget *resolvedRow = new QWidget(filterMenu);
        QHBoxLayout *resolvedLayout = new QHBoxLayout(resolvedRow);
        resolvedLayout->setContentsMargins(24, 0, 8, 4);
        m_lblFt8FilterCountriesResolved = new QLabel(resolvedRow);
        m_lblFt8FilterCountriesResolved->setWordWrap(true);
        m_lblFt8FilterCountriesResolved->setMaximumWidth(360);
        resolvedLayout->addWidget(m_lblFt8FilterCountriesResolved, 1);
        QWidgetAction *resolvedAction = new QWidgetAction(filterMenu);
        resolvedAction->setDefaultWidget(resolvedRow);
        const auto showResolved = [this](const QString &text) {
            QStringList unknown;
            m_lblFt8FilterCountriesResolved->setText(describeCountryFilter(text, &unknown));
            M3Ui::setSemanticRole(m_lblFt8FilterCountriesResolved, unknown.isEmpty() ? QStringLiteral("muted") : QStringLiteral("negative"));
        };
        showResolved(m_editFt8FilterCountries->text());
        connect(m_editFt8FilterCountries, &QLineEdit::textChanged, this, showResolved);
        countriesAction->setDefaultWidget(countriesRow);
        m_menuFilter->addAction(countriesAction);
        m_menuFilter->addAction(resolvedAction);
        connect(m_editFt8FilterCountries, &QLineEdit::textEdited, this, [this](const QString &text) {
            const int pos = m_editFt8FilterCountries->cursorPosition();
            m_editFt8FilterCountries->setText(text.toUpper());
            m_editFt8FilterCountries->setCursorPosition(pos);
        });
    }
    // JTDX "Hide messages from continents".
    m_menuFt8FilterContinents = m_menuFilter->addMenu(uiText("filter_block_continents", "Block continents"));
    m_menuFt8FilterContinents->setToolTipsVisible(true);
    m_menuFt8FilterContinents->setToolTip(uiText("filter_block_continents_tooltip", "Stations from the ticked continents (cty.dat) are never answered or called automatically. Stations on the watch list stay allowed."));
    {
        const QStringList hiddenContinents = FtDecodeFilter::continentList(m_settings.ftDecodeFilterContinentList);
        const QStringList continentNames = {
            uiText("continent_af", "Africa"), uiText("continent_an", "Antarctica"), uiText("continent_as", "Asia"),
            uiText("continent_eu", "Europe"), uiText("continent_na", "North America"),
            uiText("continent_oc", "Oceania"), uiText("continent_sa", "South America")};
        const QStringList &codes = FtDecodeFilter::continentCodes();
        for (int i = 0; i < codes.size(); ++i) {
            QAction *action = m_menuFt8FilterContinents->addAction(
                QStringLiteral("%1  %2").arg(codes.at(i), continentNames.value(i)));
            action->setCheckable(true);
            action->setData(codes.at(i));
            action->setChecked(hiddenContinents.contains(codes.at(i)));
            m_actFt8FilterContinents << action;
        }
    }
    m_menuFilter->addSeparator();
    m_actFilterHideBlocked = m_menuFilter->addAction(uiText("filter_hide_blocked", "Hide blocked countries and continents in the views"));
    m_actFilterHideBlocked->setCheckable(true);
    m_actFilterHideBlocked->setChecked(m_settings.ftDecodeFilterHideBlocked);
    m_actFilterHideBlocked->setToolTip(uiText("filter_hide_blocked_tooltip", "Decode lists (FT8/FT4, RTTY skimmer) do not show stations from blocked countries and continents. Off: they are shown, but still not answered automatically."));
    m_actFilterKeepMine = m_menuFilter->addAction(uiText("filter_keep_mine", "Always show messages to me"));
    m_actFilterKeepMine->setCheckable(true);
    m_actFilterKeepMine->setChecked(m_settings.ftDecodeFilterKeepMine);
    m_actFilterKeepMine->setToolTip(uiText("filter_keep_mine_tooltip", "Messages addressed to your station (also to a special call shown as <CALL>) stay visible whatever the filters hide. Off: they are filtered like all others."));
    m_actFilterAnswerCalls = m_menuFilter->addAction(uiText("filter_answer_calls", "Answer calls without own CQ"));
    m_actFilterAnswerCalls->setCheckable(true);
    m_actFilterAnswerCalls->setChecked(m_settings.ftAnswerUnsolicited);
    m_actFilterAnswerCalls->setToolTip(uiText("filter_answer_calls_tooltip", "Auto mode answers a station that calls you although you are in standby (no CQ, no QSO). Off: such calls are only shown; answer them yourself (double-click). The station you just worked is always answered (repeated report)."));
    {
        QAction *insertBefore = m_actionAppSettings != nullptr ? m_actionAppSettings : (ui->menuHelp != nullptr ? ui->menuHelp->menuAction() : nullptr);
        if (insertBefore != nullptr && ui->menubar->actions().contains(insertBefore)) ui->menubar->insertMenu(insertBefore, m_menuFilter);
        else ui->menubar->addMenu(m_menuFilter);
    }
    filterMenu->addSeparator();
    filterMenu->addAction(uiText("filter_open_block_menu", "Blocked countries and continents …"), this, [this]() {
        if (m_menuFilter != nullptr) m_menuFilter->popup(QCursor::pos());
    });
    filterMenu->setToolTipsVisible(true);
    m_btnFt8DecodeFilter->setMenu(filterMenu);
    const auto filterChanged = [this]() {
        m_settings.ftDecodeFilterCqEnd = m_actFt8FilterCqEnd->isChecked();
        m_settings.ftDecodeFilterWorked = m_actFt8FilterWorked->isChecked();
        m_settings.ftDecodeFilterHideBlocked = m_actFilterHideBlocked->isChecked();
        m_settings.ftDecodeFilterKeepMine = m_actFilterKeepMine->isChecked();
        m_settings.ftAnswerUnsolicited = m_actFilterAnswerCalls->isChecked();
        m_settings.ftDecodeFilterWorkedDays = m_spinFt8FilterWorkedDays->value();
        m_settings.ftDecodeFilterCountryList =
            FtDecodeFilter::countryPrefixList(m_editFt8FilterCountries->text()).join(QLatin1Char(','));
        // Typing a list switches the filter on, emptying it switches it off (JTDX).
        if (sender() == m_editFt8FilterCountries) {
            const QSignalBlocker block(m_actFt8FilterCountries);
            m_actFt8FilterCountries->setChecked(!m_settings.ftDecodeFilterCountryList.isEmpty());
        }
        m_settings.ftDecodeFilterCountries = m_actFt8FilterCountries->isChecked() &&
                                             !m_settings.ftDecodeFilterCountryList.isEmpty();
        QStringList hiddenContinents;
        for (const QAction *action : std::as_const(m_actFt8FilterContinents)) {
            if (action->isChecked()) hiddenContinents << action->data().toString();
        }
        m_settings.ftDecodeFilterContinentList = hiddenContinents.join(QLatin1Char(','));
        updateFt8DecodeFilterButton();
        applyFt8DecodeFilter();
        renderRttyBrowser();
        m_settings.save();
    };
    connect(m_actFt8FilterCqEnd, &QAction::toggled, this, filterChanged);
    connect(m_actFilterHideBlocked, &QAction::toggled, this, filterChanged);
    connect(m_actFilterKeepMine, &QAction::toggled, this, filterChanged);
    connect(m_actFilterAnswerCalls, &QAction::toggled, this, filterChanged);
    connect(m_actFt8FilterWorked, &QAction::toggled, this, filterChanged);
    connect(m_spinFt8FilterWorkedDays, QOverload<int>::of(&QSpinBox::valueChanged), this, filterChanged);
    connect(m_actFt8FilterCountries, &QAction::toggled, this, filterChanged);
    connect(m_editFt8FilterCountries, &QLineEdit::editingFinished, this, filterChanged);
    for (QAction *action : std::as_const(m_actFt8FilterContinents)) {
        connect(action, &QAction::toggled, this, filterChanged);
    }
    updateFt8DecodeFilterButton();
    rxToolsLayout->addWidget(m_btnFt8DecodeFilter);
    rxToolsLayout->addStretch(1);
    rxLayout->addLayout(rxToolsLayout);

    m_tableFt8Rx = new QTableWidget(0, 9, rxGroup);
    m_tableFt8Rx->viewport()->installEventFilter(this);   // Ctrl + right click: add the station to the queue
    m_tableFt8Rx->setHorizontalHeaderLabels(QStringList()
        << "UTC" << uiText("db", "dB") << uiText("dt", "DT") << QStringLiteral("Hz")
        << uiText("message", "Message") << uiText("callsign", "Call")
        << uiText("locator", "Locator") << uiText("bearing", "Bearing")
        << uiText("country", "Country"));
    m_tableFt8Rx->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableFt8Rx->setSelectionMode(QAbstractItemView::ExtendedSelection);
    M3Ui::installDecodeTableCopy(m_tableFt8Rx);
    m_tableFt8Rx->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableFt8Rx->verticalHeader()->setVisible(false);
    m_tableFt8Rx->horizontalHeader()->setStretchLastSection(true);
    m_tableFt8Rx->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_tableFt8Rx->setColumnWidth(0, 58);  // UTC HHMMSS
    m_tableFt8Rx->setColumnWidth(1, 42);  // dB
    m_tableFt8Rx->setColumnWidth(2, 42);  // DT
    m_tableFt8Rx->setColumnWidth(3, 58);  // Hz
    m_tableFt8Rx->setColumnWidth(4, 260); // Message
    m_tableFt8Rx->setColumnWidth(5, 90);  // Call
    m_tableFt8Rx->setColumnWidth(6, 72);  // Locator
    m_tableFt8Rx->setColumnWidth(7, 66);  // Bearing
    m_tableFt8Rx->setColumnWidth(8, 130); // Country
    m_tableFt8Rx->setAlternatingRowColors(true);
    m_tableFt8Rx->setItemDelegate(new FtDecodeRowDelegate(m_tableFt8Rx));
    applyDecodeTableVisualSettings(m_tableFt8Rx);
    rxLayout->addWidget(m_tableFt8Rx);

    QGroupBox *qsoActivityGroup = new QGroupBox(uiText("ft_qso_activity", "QSO activity / RX frequency"), splitter);
    QVBoxLayout *qsoActivityLayout = new QVBoxLayout(qsoActivityGroup);
    qsoActivityLayout->setContentsMargins(8, 8, 8, 8);
    auto *openLogbook = new QPushButton(uiText("ft_open_logbook", "Open logbook"), qsoActivityGroup);
    openLogbook->setObjectName(QStringLiteral("ftOpenLogbook"));
    connect(openLogbook, &QPushButton::clicked, this, &MainWindow::showLogbookDialog);
    qsoActivityLayout->addWidget(openLogbook, 0, Qt::AlignRight);
    m_tableFt8QsoHistory = new QTableWidget(0, 6, qsoActivityGroup);
    m_tableFt8QsoHistory->setHorizontalHeaderLabels(QStringList()
        << "UTC" << uiText("direction", "Dir") << QStringLiteral("dB/TX")
        << uiText("dt", "DT") << QStringLiteral("Hz") << uiText("message", "Message"));
    m_tableFt8QsoHistory->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableFt8QsoHistory->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableFt8QsoHistory->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableFt8QsoHistory->verticalHeader()->setVisible(false);
    m_tableFt8QsoHistory->horizontalHeader()->setStretchLastSection(true);
    m_tableFt8QsoHistory->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_tableFt8QsoHistory->setColumnWidth(0, 58); // UTC HHMMSS
    m_tableFt8QsoHistory->setColumnWidth(1, 34); // Dir
    m_tableFt8QsoHistory->setColumnWidth(2, 54); // dB/TX
    m_tableFt8QsoHistory->setColumnWidth(3, 42); // DT
    m_tableFt8QsoHistory->setColumnWidth(4, 58); // Hz
    m_tableFt8QsoHistory->setAlternatingRowColors(false);
    applyDecodeTableVisualSettings(m_tableFt8QsoHistory);
    qsoActivityLayout->addWidget(m_tableFt8QsoHistory);

    splitter->addWidget(rxGroup);
    splitter->addWidget(qsoActivityGroup);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    mainLayout->addWidget(splitter, 1);

    QGroupBox *qsoGroup = new QGroupBox(QStringLiteral("QSO"), m_ft8DisplayPage);
    QGridLayout *qsoGrid = new QGridLayout(qsoGroup);
    qsoGrid->setContentsMargins(8, 8, 8, 8);
    qsoGrid->setHorizontalSpacing(8);
    qsoGrid->setVerticalSpacing(6);

    // Station identity is not part of the FT activity page.  My Call and My
    // Locator live only in Settings -> User/QTH; TX is blocked until those
    // station settings are explicitly configured.
    m_editFt8MyCall = nullptr;
    m_editFt8MyGrid = nullptr;

    m_editFt8DxCall = new QLineEdit(qsoGroup);
    m_editFt8DxGrid = new QLineEdit(qsoGroup);

    m_cmbFt8Band = new QComboBox(qsoGroup);
    if (M3Profile::isCb()) m_cmbFt8Band->addItems(M3StandardFrequencies::allBands());
    else m_cmbFt8Band->addItems(QStringList() << "160m" << "80m" << "60m" << "40m" << "30m"
                                         << "20m" << "17m" << "15m" << "12m" << "10m"
                                         << "6m" << "2m" << "70cm" << "23cm");
    m_cmbFt8Band->setToolTip(uiText("ft_band_tooltip", "Select a band to QSY the CAT-connected rig to the standard FT4/FT8 frequency. Off-slot operation is allowed and shown in red."));
    m_lblFt8BandStatus = new QLabel(qsoGroup);
    m_lblFt8BandStatus->setWordWrap(true);
    m_lblFt8BandStatus->setStyleSheet(QStringLiteral("font-weight: 500;"));

    m_editFt8DxCall->setPlaceholderText(uiText("dx_callsign", "DX callsign"));
    m_editFt8DxGrid->setPlaceholderText(uiText("dx_grid", "DX grid"));

    m_cmbFt8Band->setMinimumContentsLength(8);
    m_cmbFt8Band->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_cmbFt8Band->setMinimumWidth(150);

    {
        // Band, stored FT frequencies, free entry and the band status live in
        // the Frequency area above the side tabs (with the CAT readout).
        QWidget *page = frequencyTabPage(QStringLiteral("FT"));
        auto *pane = new QWidget(page);
        auto *grid = new QGridLayout(pane);
        grid->setContentsMargins(0, 0, 0, 0);
        grid->setVerticalSpacing(4);
        m_cmbFt8Band->setParent(pane);
        m_lblFt8BandStatus->setParent(pane);
        grid->addWidget(new QLabel(uiText("band", "Band"), pane), 0, 0);
        grid->addWidget(m_cmbFt8Band, 0, 1);
        int frow = addFrequencyPickerRows(grid, 1, pane,
            [this]() {
                const QString mode = ui != nullptr && ui->cmbMode != nullptr ? M3StandardFrequencies::listModeForName(ui->cmbMode->currentText()) : QString();
                return mode == QStringLiteral("FT4") ? mode : QStringLiteral("FT8");
            },
            [this]() { return m_cmbFt8Band != nullptr ? m_cmbFt8Band->currentText() : QString(); });
        grid->addWidget(m_lblFt8BandStatus, frow, 0, 1, 2);
        grid->setColumnStretch(1, 1);
        static_cast<QVBoxLayout *>(page->layout())->insertWidget(0, pane);
        connect(m_cmbFt8Band, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() { refreshFrequencyPickers(); });
    }
    auto *dxCallLabel = new QLabel(uiText("dx_call", "DX Call"), qsoGroup);
    auto *dxGridLabel = new QLabel(uiText("dx_grid", "DX Grid"), qsoGroup);
    qsoGrid->addWidget(dxCallLabel, 0, 0);
    qsoGrid->addWidget(m_editFt8DxCall, 0, 1);
    qsoGrid->addWidget(dxGridLabel, 0, 2);
    qsoGrid->addWidget(m_editFt8DxGrid, 0, 3);
    m_btnFt8GenerateStd = new QPushButton(uiText("ft_reset_messages", "Reset Tx1–Tx6"), qsoGroup);
    m_btnFt8GenerateStd->setToolTip(uiText("ft_reset_messages_help", "Rebuild the six standard messages using your callsign, locator, CQ target and current QSO. Replaces manual message edits; does not start transmission."));
    qsoGrid->addWidget(m_btnFt8GenerateStd, 1, 0, 1, 2);
    qsoGrid->setColumnStretch(1, 2);
    qsoGrid->setColumnStretch(3, 1);

    // Automation only: RX, TX, TX slot and STOP sit once, in the transport bar above the side tabs (P-31).
    QGroupBox *controlGroup = new QGroupBox(uiText("ft_queue_group", "Queue"), m_ft8DisplayPage);
    QGridLayout *controlGrid = new QGridLayout(controlGroup);
    controlGrid->setContentsMargins(8, 8, 8, 8);
    controlGrid->setHorizontalSpacing(8);
    controlGrid->setVerticalSpacing(6);

    m_radioFt8TxFirst = new QRadioButton(uiText("ft_tx_first_short", "TX I"), controlGroup);
    m_radioFt8TxSecond = new QRadioButton(uiText("ft_tx_second_short", "TX II"), controlGroup);
    m_radioFt8TxFirst->setToolTip(uiText("tx_first_period", "TX first period"));
    m_radioFt8TxSecond->setToolTip(uiText("tx_second_period", "TX second period"));
    m_btnFt8Rx = new QPushButton(uiText("rx", "RX"), controlGroup);
    m_btnFt8Tx = new QPushButton(uiText("tx", "TX"), controlGroup);
    m_btnFt8Stop = new QPushButton(uiText("button.stop", "STOP"), controlGroup);
    m_btnFt8Stop->hide();   // U-034: the transport "■ Stop" serves FT (the STOP lock included)
    m_btnFt8ClearDx = new QPushButton(uiText("ft_clear_dx", "Clear DX"), controlGroup);
    m_btnFt8ClearDx->setObjectName(QStringLiteral("ftClearDx"));
    m_btnFt8ClearDx->setToolTip(uiText("ft_clear_dx_tooltip", "Ends the current QSO (a running transmission for it stops), clears the DX call and grid, resets Tx1–Tx6 and then answers the next station waiting in the caller queue. Automation stays on; the cleared station is not answered automatically for 15 minutes."));
    m_chkFt8AutoSeq = new QCheckBox(uiText("ft8_auto_sequence", "Auto sequence"), controlGroup);
    // Auto-sequence is the normal FT4/FT8 operating model.  Keep the widget as
    // an internal compatibility setting, but do not expose it as an operator
    // toggle in the hot path.
    m_chkFt8CqRepeat = new QCheckBox(uiText("ft8_cq_retry", "CQ retry"), controlGroup);
    m_chkFt8CqRepeat->setToolTip(uiText("ft_cq_repeat_help","Starts a fresh CQ series. The count includes the first call. The no-response limit applies to QSO exchanges. The option turns off when the series finishes."));
    m_chkFt8AutoLog = new QCheckBox(uiText("ft8_auto_log", "Auto log completed QSOs"), controlGroup);
    m_chkFt8CallerQueue = new QCheckBox(uiText("ft8_queue_callers", "Queue stations calling me"), controlGroup);
    m_chkFt8CallerQueue->setToolTip(uiText("ft8_queue_callers_tooltip",
        "Puts stations that call you directly into the queue (first come first served). Manual TX: nothing is sent by itself; double-click a caller to answer. Auto: the next caller is answered after the current QSO; only one QSO at a time."));
    m_lblFt8SessionQueue = new QLabel(controlGroup);
    m_lblFt8SessionQueue->setAlignment(Qt::AlignCenter);
    m_lblFt8SessionQueue->setStyleSheet(QStringLiteral("QLabel { font-weight: 600; }"));
    M3Ui::setSemanticRole(m_lblFt8SessionQueue, QStringLiteral("muted"));
    m_lblFt8SessionQueue->setToolTip(uiText("ft8_session_stats_tooltip",
        "Counts completed FT4/FT8 QSOs since MultiModeModem was started and shows callers waiting in the passive FIFO."));
    m_chkFt8FullAutoQso = new QCheckBox(uiText("ft8_auto_qso", "Auto QSO"), controlGroup);
    m_chkFt8FullAutoQso->setToolTip(uiText("ft8_auto_qso_tooltip", "WSJT-Z-style gated automation. Decoded CQs are buffered and prioritized by new country, new grid square, new band, new mode, distance and SNR before answering."));
    // Shown as a real push button beside STOP (orange frame, orange when on); the
    // checkbox stays the model all Auto QSO logic reads.
    m_btnFt8AutoQso = new QPushButton(m_chkFt8FullAutoQso->text(), controlGroup);
    m_btnFt8AutoQso->setObjectName(QStringLiteral("ftAutoQsoButton"));
    m_btnFt8AutoQso->setCheckable(true);
    m_btnFt8AutoQso->setToolTip(m_chkFt8FullAutoQso->toolTip());
    m_btnFt8AutoQso->setStyleSheet(QStringLiteral(
        "QPushButton#ftAutoQsoButton { border: 2px solid #F28C00; border-radius: 4px; padding: 4px 10px; }"
        "QPushButton#ftAutoQsoButton:checked { background-color: #F28C00; color: #1A1A1A; font-weight: bold; }"
        "QPushButton#ftAutoQsoButton:disabled { border-color: palette(mid); color: palette(mid); }"));
    connect(m_btnFt8AutoQso, &QPushButton::toggled, this, [this](bool on) {
        if (m_chkFt8FullAutoQso != nullptr && m_chkFt8FullAutoQso->isChecked() != on) m_chkFt8FullAutoQso->setChecked(on);
    });
    connect(m_chkFt8FullAutoQso, &QCheckBox::toggled, this, [this](bool on) {
        if (m_btnFt8AutoQso == nullptr) return;
        const QSignalBlocker block(m_btnFt8AutoQso);
        m_btnFt8AutoQso->setChecked(on);
    });
    m_chkFt8HoldTxFreq = new QCheckBox(uiText("hold_tx_frequency", "Hold TX frequency"), controlGroup);
    m_chkFt8HoldTxFreq->setToolTip(uiText("hold_tx_frequency_tooltip", "Legacy shortcut: force the red TX marker to stay fixed. The TX strategy selector in the FT settings page is the primary control."));
    m_cmbFt8TxStrategy = new QComboBox(controlGroup);
    // Where the TX signal sits in the passband (red marker); the label "TX position" stands before the list (P-31).
    m_cmbFt8TxStrategy->addItem(uiText("ft_tx_position_auto_free", "automatically free"), QStringLiteral("auto_free"));
    m_cmbFt8TxStrategy->addItem(uiText("ft_tx_position_fixed", "fixed (marker)"), QStringLiteral("fixed"));
    m_cmbFt8TxStrategy->addItem(uiText("ft_tx_position_follow_rx", "as the other station"), QStringLiteral("follow_rx"));
    m_cmbFt8TxStrategy->setToolTip(uiText("ft_tx_strategy_tooltip", "Controls the red FT TX marker. Auto-free chooses a clear audio slot with side guards; fixed uses the manual red marker; follow uses the selected/correspondent RX frequency."));
    m_spinFt8CqTimeoutMin = new QSpinBox(controlGroup);
    m_spinFt8CqTimeoutMin->setRange(1, 99);
    m_spinFt8CqTimeoutMin->setSuffix(QStringLiteral(" x"));
    m_spinFt8CqTimeoutMin->setToolTip(uiText("ft8_cq_series_count_tooltip", "Number of CQ transmissions per series (the first one included). After the last unanswered CQ, stage 2 starts a new series; stages 3 and 4 go back to answering."));

    m_spinFt8NoResponseLimit = new QSpinBox(controlGroup);
    m_spinFt8NoResponseLimit->setRange(1, 12);
    m_spinFt8NoResponseLimit->setSuffix(QStringLiteral(" x"));
    m_spinFt8NoResponseLimit->setToolTip(uiText("ft8_no_response_limit_tooltip", "Maximum number of unanswered transmissions for a started FT QSO, including the first call. If the DX does not reply, MM cancels the action and returns to RX standby."));

    // One toggle button instead of two radio buttons; the radios keep the
    // state for the sequencer and settings code and are not shown.
    m_btnFt8TxPeriod = new QPushButton(controlGroup);
    m_btnFt8TxPeriod->setObjectName(QStringLiteral("ftTxPeriodToggle"));
    m_radioFt8TxFirst->hide();
    m_radioFt8TxSecond->hide();
    connect(m_btnFt8TxPeriod, &QPushButton::clicked, this, [this]() {
        if (m_radioFt8TxSecond->isChecked()) m_radioFt8TxFirst->setChecked(true);
        else m_radioFt8TxSecond->setChecked(true);
    });
    connect(m_radioFt8TxFirst, &QRadioButton::toggled, this, [this](bool) { updateFt8TxPeriodButton(); });
    connect(m_radioFt8TxSecond, &QRadioButton::toggled, this, [this](bool) { updateFt8TxPeriodButton(); });
    updateFt8TxPeriodButton();
    // P-31: one place for transmit and receive. The TX slot and STOP join the transport bar (RX, TX, TX level)
    // above the side tabs and show only in FT4/FT8 (updateFtTransportButtons); that bar's RX and TX run the FT
    // receive and transmit in these modes, so the former FT RX/TX buttons stay hidden. Clear DX goes to the QSO group.
    m_btnFt8Rx->hide();
    m_btnFt8Tx->hide();
    if (m_sideTransportBar != nullptr) {
        if (auto *transport = qobject_cast<QHBoxLayout *>(m_sideTransportBar->layout())) {
            for (QPushButton *button : {m_btnFt8TxPeriod}) {
                button->setParent(m_sideTransportBar);
                button->setMinimumHeight(30);
                button->setMaximumHeight(34);
                button->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
            }
            transport->insertWidget(0, m_btnFt8TxPeriod, 0);
        }
    }
    m_btnFt8ClearDx->setParent(qsoGroup);
    qsoGrid->addWidget(m_btnFt8ClearDx, 1, 2, 1, 2);
    // Tune: the button beside the frequency display (all modes).
    m_chkFt8AutoSeq->setChecked(true);
    m_chkFt8AutoSeq->hide();
    // The CQ retry box is only the model of the CQ phase now (hidden); the stage selector drives it.
    m_chkFt8CqRepeat->hide();
    m_lblFt8CqTimeout = new QLabel(uiText("ft8_cq_series_count", "CQs per series"), controlGroup);
    m_lblFt8CqTimeout->setToolTip(m_spinFt8CqTimeoutMin->toolTip());
    // CQ series length, no-response limit, wait slots, caller queue and auto log live in the Automodes dialog
    // (buildAutomodesDialog() moves them there); hidden until then.
    for (QWidget *w : {static_cast<QWidget *>(m_lblFt8CqTimeout), static_cast<QWidget *>(m_spinFt8CqTimeoutMin)}) w->hide();
    m_lblFt8NoResponseLimit = new QLabel(uiText("ft8_no_response_limit", "No-response limit"), controlGroup);
    m_lblFt8NoResponseLimit->setToolTip(m_spinFt8NoResponseLimit->toolTip());
    // (moved to the Automodes dialog) no-response limit and auto log
    for (QWidget *w : {static_cast<QWidget *>(m_lblFt8NoResponseLimit), static_cast<QWidget *>(m_spinFt8NoResponseLimit),
                       static_cast<QWidget *>(m_chkFt8AutoLog)}) w->hide();
    // Two rows (P-31): stage and its state; then TX strategy, add call and the queue. "Hold TX frequency" is the
    // strategy "fixed marker" and is chosen in the strategy list; its box stays as hidden model for the settings.
    m_chkFt8HoldTxFreq->hide();
    // P-31: RX and TX audio frequency with the TX position in their own group beside the automation.
    QGroupBox *audioGroup = new QGroupBox(uiText("ft_audio_frequency_group", "Audio frequency"), m_ft8DisplayPage);
    audioGroup->setObjectName(QStringLiteral("ftAudioFrequency"));
    QGridLayout *audioGrid = new QGridLayout(audioGroup);
    audioGrid->setContentsMargins(8, 8, 8, 8);
    audioGrid->setHorizontalSpacing(6);
    audioGrid->setVerticalSpacing(6);
    {
        auto *positionRow = new QWidget(audioGroup);
        auto *positionLayout = new QHBoxLayout(positionRow);
        positionLayout->setContentsMargins(0, 0, 0, 0);
        auto *positionLabel = new QLabel(uiText("ft_tx_position", "TX position"), positionRow);
        positionLabel->setToolTip(m_cmbFt8TxStrategy->toolTip());
        positionLabel->setBuddy(m_cmbFt8TxStrategy);
        m_cmbFt8TxStrategy->setParent(positionRow);
        positionLayout->addWidget(positionLabel);
        positionLayout->addWidget(m_cmbFt8TxStrategy, 1);
        audioGrid->addWidget(positionRow, 0, 4);   // U-034: RX, TX and TX position in one row
    }

    // Auto QSO sits directly below Auto log; the caller queue gets its own
    // row laid out like the CQ queue row (checkbox left, list button right).
    // Auto QSO as a button beside STOP (orange when on); same checkbox object underneath.
    m_btnFt8AutoQso->hide();   // replaced by the stage selector below
    m_chkFt8FullAutoQso->hide();
    m_cmbAutoStage = new QComboBox(controlGroup);
    m_cmbAutoStage->setObjectName(QStringLiteral("ftAutoStage"));
    // Each stage: its number as a mark (icon) beside a short text; screen readers and text output get "Stage N: text".
    m_cmbAutoStage->setIconSize(QSize(18, 18));
    const QStringList stageTexts{uiText("ft_auto_stage_0", "No automatic transmitting"), uiText("ft_auto_stage_1", "Respond (CQ/RR73/73)"),
                                 uiText("ft_auto_stage_2", "Call CQ"), uiText("ft_auto_stage_3", "CQ and respond alternately"),
                                 uiText("ft_auto_stage_4", "Answer, CQ when idle")};
    for (int stage = 0; stage <= 4; ++stage) {
        const QString text = stageTexts.at(stage);
        m_cmbAutoStage->addItem(M3AutoStage::badge(stage), text, stage);
        m_cmbAutoStage->setItemData(stage, uiText("automodes_ft_stage_box", "Stage") + QStringLiteral(" %1: ").arg(stage) + text,
                                    Qt::AccessibleTextRole);
    }
    // The closed field reports its current item text only: its accessible name carries the stage number of the
    // selected entry ("Stage 4: Answer, CQ when idle").
    const auto nameStage = [](QComboBox *combo) {
        if (combo == nullptr) return;
        combo->setAccessibleName(combo->currentData(Qt::AccessibleTextRole).toString());
        // Qt 5 on Linux reports the item text as the name of a closed combo box: the description carries the number.
        combo->setAccessibleDescription(combo->currentData(Qt::AccessibleTextRole).toString());
    };
    nameStage(m_cmbAutoStage);
    connect(m_cmbAutoStage, QOverload<int>::of(&QComboBox::currentIndexChanged), m_cmbAutoStage,
            [this, nameStage](int) { nameStage(m_cmbAutoStage); });
    m_cmbAutoStage->setStyleSheet(QStringLiteral(
        "QComboBox#ftAutoStage { border: 2px solid #F28C00; border-radius: 4px; padding: 3px 6px; }"
        "QComboBox#ftAutoStage:disabled { border-color: palette(mid); }"));
    // Wide enough for the longest stage text beside its number mark in every language, with frame, padding and arrow
    // (the size hint alone cut the last letter of stage 0 in German).
    {
        int widest = 0;
        for (int i = 0; i < m_cmbAutoStage->count(); ++i)
            widest = qMax(widest, m_cmbAutoStage->fontMetrics().horizontalAdvance(m_cmbAutoStage->itemText(i)));
        m_cmbAutoStage->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        m_cmbAutoStage->setMinimumWidth(widest + m_cmbAutoStage->iconSize().width() + 64);
    }
    m_cmbAutoStage->hide();   // TX design 16.12.: the stage is chosen top right; this combo stays the FT stage model
    // The list of stages is wider than the combo in the panel: make the pop-up as wide as its longest entry.
    m_cmbAutoStage->view()->setMinimumWidth(m_cmbAutoStage->view()->sizeHintForColumn(0) + 36);
    // U-034 (P-44 point 3): the queue area is one narrow row: Queue (n), Add call, then the status in one line
    // (shortened to the width left, the full text as tooltip).
    m_lblAutoStageStatus = new ElidedLabel(controlGroup);
    m_lblAutoStageStatus->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_lblAutoStageStatus->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    M3Ui::setSemanticRole(m_lblAutoStageStatus, QStringLiteral("muted"));
    controlGrid->addWidget(m_lblAutoStageStatus, 0, 2);
    m_spinAutoAlternate = new QSpinBox(controlGroup);
    m_spinAutoAlternate->setRange(1, 20);
    m_spinAutoAlternate->setValue(qBound(1, m_settings.ftAutoAlternateCount, 20));
    m_spinAutoAlternate->setSuffix(QStringLiteral(" QSO"));
    m_spinAutoAlternate->setToolTip(uiText("ft_auto_alternate_tooltip", "Stage 3: number of completed QSOs after which Auto mode switches between answering and calling CQ."));
    m_spinAutoNoTarget = new QSpinBox(controlGroup);
    m_spinAutoNoTarget->setRange(1, 20);
    m_spinAutoNoTarget->setValue(qBound(1, m_settings.ftAutoNoTargetSlots, 20));
    m_spinAutoNoTarget->setSuffix(QStringLiteral(" Slots"));
    m_spinAutoNoTarget->setToolTip(uiText("ft_auto_no_target_tooltip", "Stages 3 and 4: number of slots without a station to answer after which Auto mode calls CQ."));
    m_spinAutoAlternate->hide();   // both live in the Automodes dialog
    m_spinAutoNoTarget->hide();
    {
        const int idx = m_cmbAutoStage->findData(qBound(0, m_settings.ftAutoStage, 4));
        m_cmbAutoStage->setCurrentIndex(idx >= 0 ? idx : 0);
    }
    configureAutoPlanner();
    connect(m_cmbAutoStage, QOverload<int>::of(&QComboBox::activated), this, [this](int) { rearmAutoStage(); });
    connect(m_spinAutoAlternate, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int v) {
        m_settings.ftAutoAlternateCount = v;
        m_settings.save();
        configureAutoPlanner();
        applyAutoPhase();
    });
    connect(m_spinAutoNoTarget, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int v) {
        m_settings.ftAutoNoTargetSlots = v;
        m_settings.save();
        configureAutoPlanner();
        applyAutoPhase();
    });
    m_btnFt8CallerList=new QPushButton(controlGroup);
    m_btnFt8CallerList->setObjectName(QStringLiteral("ftCallerQueueOpen"));
    m_spinFt8CqResumeWait = new QSpinBox(controlGroup);
    m_spinFt8CqResumeWait->setRange(0, 10);
    m_spinFt8CqResumeWait->setValue(qBound(0, m_settings.ft8CqResumeWaitSlots, 10));
    m_spinFt8CqResumeWait->setToolTip(uiText("ft8_cq_resume_wait_tooltip", "Auto mode: after a started QSO got no reply, the CQ series continues after this many slots (0 = in the next own slot)."));
    m_spinFt8CqResumeWait->hide();   // lives in the Automodes dialog
    connect(m_spinFt8CqResumeWait, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int v) {
        m_settings.ft8CqResumeWaitSlots = v;
        m_settings.save();
    });
    m_chkFt8CallerQueue->hide();   // lives in the Automodes dialog; the list button stays here
    controlGrid->addWidget(m_btnFt8CallerList, 0, 0);
    connect(m_btnFt8CallerList,&QPushButton::clicked,this,&MainWindow::showFt8CallerQueue);
    m_btnFt8CallerList->setToolTip(uiText("ft_queue_open_tip", "Opens the FT queue; F3 opens and closes it. \"Add call\" or Ctrl + right click on a decode line queues a station. A double-click always selects a station for immediate TX."));

    m_btnFtCqAdd = new QPushButton(uiText("ft_queue_add_call", "Add call"), controlGroup);
    m_btnFtCqAdd->setObjectName(QStringLiteral("ftCqWorkListAdd"));
    m_btnFtCqAdd->setToolTip(uiText("ft_queue_add_call_tip", "Adds the sending stations of the lines selected in the decode table, whatever they sent; a station is called as soon as it calls CQ or ends a QSO. Ctrl + right click on a line adds its station directly."));
    m_btnFtCqList = new QPushButton(controlGroup);
    m_btnFtCqList->setObjectName(QStringLiteral("ftCqWorkListOpen"));
    m_chkFtCqQueue = new QCheckBox(uiText("ft_cq_queue_enable", "Manage CQ queue"), controlGroup);
    m_chkFtCqQueue->setObjectName(QStringLiteral("ftCqQueueEnable"));
    m_chkFtCqQueue->setToolTip(uiText("ft_queue_open_tip", "Opens the FT queue; F3 opens and closes it. \"Add call\" or Ctrl + right click on a decode line queues a station. A double-click always selects a station for immediate TX."));
    // One queue for callers, Auto CQs and the operator's picks: "Add selected CQs" and "Queue (n)" are all that is left here.
    m_chkFtCqQueue->hide();
    m_btnFtCqList->hide();
    controlGrid->addWidget(m_btnFtCqAdd, 0, 1);
    connect(m_btnFtCqAdd, &QPushButton::clicked, this, &MainWindow::addSelectedFtCqsToWorkList);
    m_ftCqWorkListTimer.setInterval(1000);
    connect(&m_ftCqWorkListTimer, &QTimer::timeout, this, [this]{
        activateNextFt8QueuedCaller();
        updateStopLatchIndicator();
        if(m_ftCqDialog && m_ftCqDialog->isVisible()) refreshFtCqWorkListUi();
    });
    m_ftCqWorkListTimer.start();
    m_ftEarlyCatTimer.setSingleShot(true);
    m_ftEarlyCatTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_ftEarlyCatTimer, &QTimer::timeout, this, &MainWindow::ftEarlyCatPrepTick);
    scheduleFtEarlyCatPrep();
    refreshFtCqWorkListUi();
    updateFt8SessionQueueUi();
    updateFt8AutoModeVisibility();

    controlGrid->setColumnStretch(2, 1);   // the status takes what is left
    controlGroup->setObjectName(QStringLiteral("ftOperatorControls"));

    {
        auto *controlRow = new QWidget(m_ft8DisplayPage);
        auto *controlRowLayout = new QHBoxLayout(controlRow);
        controlRowLayout->setContentsMargins(0, 0, 0, 0);
        controlRowLayout->addWidget(controlGroup, 5);
        controlRowLayout->addWidget(audioGroup, 6);
        mainLayout->addWidget(controlRow);
    }

    m_ft8DisplayPage = wrapTextDisplayPageWithMap(m_ft8DisplayPage, uiText("tab_ft_activity", "FT activity"), QStringLiteral("FT8"), &m_ftQsoMapWidget);
    m_mainDisplayStack->addWidget(m_ft8DisplayPage);

    m_pageFt8Settings = new QWidget(ui->stkModeSettings);
    QVBoxLayout *settingsLayout = new QVBoxLayout(m_pageFt8Settings);
    settingsLayout->setContentsMargins(0, 0, 0, 0);
    settingsLayout->setSpacing(8);
    auto *statusPanel = new QWidget(m_pageFt8Settings);
    auto *statusLayout = new QVBoxLayout(statusPanel);
    statusLayout->setContentsMargins(0, 0, 0, 0);
    statusLayout->setSpacing(settingsLayout->spacing());
    m_lblFt8TxBanner = new QLabel(statusPanel);
    m_lblFt8TxBanner->setObjectName(QStringLiteral("ftCompactState"));
    m_lblFt8TxBanner->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_lblFt8TxBanner->setWordWrap(true);
    m_lblFt8TxBanner->setMaximumWidth(360);
    m_lblFt8TxBanner->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_lblFt8TxBanner->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_lblFt8TxBanner->setProperty("ftBannerState", QStringLiteral("idle"));
    m_lblFt8TxBanner->setText(uiText("ft_tx_banner_rx", "RX"));


    QGroupBox *clockGroup = new QGroupBox(uiText("ft_period_clock", "FT periods"), m_pageFt8Settings);
    m_grpFt8UtcClock = clockGroup;
    clockGroup->setObjectName(QStringLiteral("ftUtcClockGroup"));
    clockGroup->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    QHBoxLayout *clockLayout = new QHBoxLayout(clockGroup);
    clockLayout->setContentsMargins(8, 8, 8, 8);
    clockLayout->setSpacing(6);
    clockLayout->setSizeConstraint(QLayout::SetMinimumSize);

    m_ft8SlotClock = new Ft8SlotClockWidget(clockGroup);
    m_ft8SlotClock->setObjectName(QStringLiteral("ftSlotClock"));
    m_lcdFt8UtcClock = new QLCDNumber(clockGroup);
    m_lcdFt8UtcClock->setObjectName(QStringLiteral("ftUtcClock"));
    m_lcdFt8UtcClock->setDigitCount(8);
    m_lcdFt8UtcClock->setSegmentStyle(QLCDNumber::Filled);
    m_lcdFt8UtcClock->setMinimumHeight(40);
    m_lcdFt8UtcClock->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_lblFt8WindowStatus = nullptr;
    clockLayout->addWidget(m_ft8SlotClock, 1, Qt::AlignVCenter);
    clockLayout->addWidget(m_lcdFt8UtcClock, 1, Qt::AlignVCenter);
    clockGroup->setMinimumHeight(clockLayout->minimumSize().height());

    // The period bars and TX banner already show the period and selected
    // message. Do not reserve rows above the clock for duplicate labels.
    // Detailed sequencer state is available in the clock tooltip.

    // The old separate "FT8 signal report" box duplicated information already
    // shown by the decode table and the active sequence status.  Keep the
    // pointers null so updateFt8SignalReportUi() becomes a cheap no-op.
    m_lblFt8LastSnr = nullptr;
    m_lblFt8TxReport = nullptr;

    // Keep the compact FT clock with the mode controls, visible only in FT4/FT8.
    m_pageFt8Time = nullptr;
    // The obsolete FT decode diagnostics tab is fully removed from the UI.
    // Keep only the hidden decode-depth combo used by legacy settings loaders.
    m_tabFtDecodeDiagnostics = nullptr;
    m_cmbFtLiveDecodeDepth = new QComboBox(this);
    m_cmbFtLiveDecodeDepth->addItem(uiText("ft_live_decode_unified", "Unified"), QStringLiteral("adaptive"));
    m_cmbFtLiveDecodeDepth->setCurrentIndex(0);
    m_cmbFtLiveDecodeDepth->hide();
    m_grpFt8DecodePerformance = nullptr;
    m_lblFt8DecodePerformance = nullptr;

    // FT WAV analysis is kept as a manual diagnostic tool; bundled auto-tests were removed from production builds.
    m_btnFtDecodeAnalyzeWav = nullptr;

    updateFtUtcClockVisibility(ui != nullptr && ui->cmbMode != nullptr
                                   ? ui->cmbMode->currentText()
                                   : QString());
    updateFt8DecodePerformanceUi();

    // P-31: the decoder name was information only and the RX/TX audio frequencies moved to the middle, so this
    // group is no longer shown; it keeps the widgets the settings code reads.
    QGroupBox *settingsGroup = new QGroupBox(m_pageFt8Settings);
    settingsGroup->hide();
    QGridLayout *settingsGrid = new QGridLayout(settingsGroup);
    settingsGrid->setContentsMargins(8, 8, 8, 8);
    settingsGrid->setHorizontalSpacing(6);
    settingsGrid->setVerticalSpacing(6);

    m_spinFt8RxFreq = new QSpinBox(settingsGroup);
    m_spinFt8TxFreq = new QSpinBox(settingsGroup);
    // v4.10: converge to one operator-facing FT receive engine.  Fast/Deep/Deep Max
    // remain internal pipeline stages and diagnostics only, not UI modes.
    m_lblFt8DecodeEngine = new QLabel(uiText("ft_engine_unified_native", "FT unified adaptive decoder"), settingsGroup);
    m_lblFt8DecodeEngine->setWordWrap(true);
    m_lblFt8DecodeEngine->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_lblFt8DecodeEngine->setToolTip(uiText("ft_engine_tooltip_unified_native", "Single FT decoder path: baseline decode, CRC-valid subtract/residual recovery, and AP/OSD lab attempts on promising candidates."));
    // v2.91: live/offline FT decode stays on the fast single-pass path.  Keep
    // hidden compatibility widgets so older settings/signal code remains safe,
    // but do not expose the former Deep/DSP++ check boxes in the UI.
    m_chkFt8DeepDecode = new QCheckBox(settingsGroup);
    m_chkFt8DeepDecode->setChecked(false);
    m_chkFt8DeepDecode->hide();
    m_chkFt8DspPlusDecode = new QCheckBox(settingsGroup);
    m_chkFt8DspPlusDecode->setChecked(false);
    m_chkFt8DspPlusDecode->hide();
    m_btnFt8AnalyzeWav = nullptr;
    const QList<QSpinBox *> ft8FrequencySpins = {m_spinFt8RxFreq, m_spinFt8TxFreq};
    for (QSpinBox *spin : ft8FrequencySpins) {
        spin->setRange(100, 3000);
        spin->setSingleStep(10);
        spin->setSuffix(" Hz");
    }

    settingsGrid->addWidget(new QLabel(uiText("ft_decode_engine", "FT decoder"), settingsGroup), 0, 0);
    settingsGrid->addWidget(m_lblFt8DecodeEngine, 0, 1);
    settingsGrid->setColumnStretch(1, 1);
    {
        auto *rxLabel = new QLabel(uiText("rx", "RX"), audioGroup);
        auto *txLabel = new QLabel(uiText("tx", "TX"), audioGroup);
        rxLabel->setToolTip(uiText("rx_audio_marker", "RX audio marker"));
        txLabel->setToolTip(uiText("tx_audio_marker", "TX audio marker"));
        m_spinFt8RxFreq->setParent(audioGroup);
        m_spinFt8TxFreq->setParent(audioGroup);
        if (m_spinFt8RxFreq->toolTip().isEmpty()) m_spinFt8RxFreq->setToolTip(rxLabel->toolTip());
        if (m_spinFt8TxFreq->toolTip().isEmpty()) m_spinFt8TxFreq->setToolTip(txLabel->toolTip());
        rxLabel->setBuddy(m_spinFt8RxFreq);
        txLabel->setBuddy(m_spinFt8TxFreq);
        audioGrid->addWidget(rxLabel, 0, 0);
        audioGrid->addWidget(m_spinFt8RxFreq, 0, 1);
        audioGrid->addWidget(txLabel, 0, 2);
        audioGrid->addWidget(m_spinFt8TxFreq, 0, 3);
        audioGrid->setColumnStretch(1, 1);
        audioGrid->setColumnStretch(3, 1);
        audioGrid->setColumnStretch(4, 2);
    }

    QGroupBox *txGroup = new QGroupBox(m_pageFt8Settings);
    QVBoxLayout *txLayout = new QVBoxLayout(txGroup);
    txLayout->setContentsMargins(8, 8, 8, 8);
    txLayout->setSpacing(4);
    auto *cqTargetRow = new QWidget(txGroup);
    auto *cqTargetLayout = new QHBoxLayout(cqTargetRow);
    cqTargetLayout->setContentsMargins(0, 0, 0, 0);
    m_cmbFtCqTarget = new QComboBox(cqTargetRow);
    m_cmbFtCqTarget->setObjectName(QStringLiteral("ftCqTarget"));
    m_cmbFtCqTarget->addItem(uiText("ft_cq_all", "General CQ"), QString());
    for (const QString &target : {QStringLiteral("DX"), QStringLiteral("USA"), QStringLiteral("JA"),
         QStringLiteral("EU"), QStringLiteral("AF"), QStringLiteral("AS"), QStringLiteral("NA"),
         QStringLiteral("SA"), QStringLiteral("OC"), QStringLiteral("VK"), QStringLiteral("ZL")})
        m_cmbFtCqTarget->addItem(QStringLiteral("CQ %1").arg(target), target);
    {   // destinations the operator typed before
        const QStringList own = QSettings(AppSettings::settingsFilePath(), QSettings::IniFormat).value(QStringLiteral("FT8/cqTargetList")).toStringList();
        for (const QString &target : own + QStringList{m_settings.ft8CqTarget}) {
            const auto form = FtStandardMessageSet::cqForm(target, QString());
            if (form != FtStandardMessageSet::CqForm::General && form != FtStandardMessageSet::CqForm::Invalid && m_cmbFtCqTarget->findData(target) < 0)
                m_cmbFtCqTarget->addItem(QStringLiteral("CQ %1").arg(target), target);
        }
    }
    m_cmbFtCqTarget->setEditable(true);
    m_cmbFtCqTarget->setInsertPolicy(QComboBox::NoInsert);
    m_cmbFtCqTarget->setCompleter(nullptr);   // it would turn a typed "CQ D" into "CQ DX"
    m_cmbFtCqTarget->setCurrentIndex(qMax(0, m_cmbFtCqTarget->findData(m_settings.ft8CqTarget)));
    m_settings.ft8CqTarget = m_cmbFtCqTarget->currentData().toString();
    m_cmbFtCqTarget->setToolTip(uiText("ft_cq_target_help_tx6", "Saved CQ destination for the FT8/FT4 CQ (Tx6) and CQ repeat. Select General CQ to call everyone.") +
        QLatin1Char('\n') + uiText("ft_cq_target_type_tip", "Or type a continent or a country prefix (DL, PA, 9A): up to 4 characters, then Enter."));
    cqTargetLayout->addWidget(new QLabel(uiText("ft_cq_target", "CQ destination"), cqTargetRow));
    cqTargetLayout->addWidget(m_cmbFtCqTarget, 1);
    txLayout->addWidget(cqTargetRow);
    m_lblFtCqTargetHint = new QLabel(txGroup);
    m_lblFtCqTargetHint->setObjectName(QStringLiteral("ftCqTargetHint"));
    m_lblFtCqTargetHint->setTextFormat(Qt::PlainText);
    m_lblFtCqTargetHint->setWordWrap(true);
    m_lblFtCqTargetHint->hide();
    txLayout->addWidget(m_lblFtCqTargetHint);
    connect(m_cmbFtCqTarget->lineEdit(), &QLineEdit::editingFinished, this, [this]() { commitFtCqTarget(m_cmbFtCqTarget->currentText()); });
    connect(m_cmbFtCqTarget, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        m_settings.ft8CqTarget = m_cmbFtCqTarget->currentData().toString();
        QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
        settings.setValue(QStringLiteral("FT8/cqTarget"), m_settings.ft8CqTarget);
        refreshFt8StandardMessages();
    });
    m_tableFt8TxMessages = new QTableWidget(6, 3, txGroup);
    QFont ftTxTableFont = m_tableFt8TxMessages->font();
    if (ftTxTableFont.pointSize() > 0) {
        // Autoscale the standard-message table font instead of adding a fixed
        // +2 pt.  That fixed bump looked fine on some Windows DPI settings but
        // became oversized on Linux themes such as Mint/Cinnamon.
#if defined(Q_OS_LINUX)
        const int targetPointSize = qBound(8, QApplication::font().pointSize(), 10);
#else
        const int targetPointSize = qBound(9, QApplication::font().pointSize() + 1, 12);
#endif
        ftTxTableFont.setPointSize(targetPointSize);
        m_tableFt8TxMessages->setFont(ftTxTableFont);
        m_tableFt8TxMessages->horizontalHeader()->setFont(ftTxTableFont);
    }
    m_tableFt8TxMessages->setHorizontalHeaderLabels(QStringList() << QString() << uiText("tx", "Tx") << uiText("message", "Message"));
    m_tableFt8TxMessages->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableFt8TxMessages->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableFt8TxMessages->verticalHeader()->setVisible(false);
    m_tableFt8TxMessages->horizontalHeader()->setStretchLastSection(true);
    m_tableFt8TxMessages->horizontalHeader()->setStyleSheet(QStringLiteral("QHeaderView::section { padding: 1px 3px; }"));
    m_tableFt8TxMessages->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    m_tableFt8TxMessages->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_tableFt8TxMessages->setColumnWidth(0, 28);
    m_tableFt8TxMessages->setColumnWidth(1, 34); // v1.89: TX label column reduced by about 50%.
    m_tableFt8TxMessages->setAlternatingRowColors(true);
    m_tableFt8TxMessages->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    for (int i = 0; i < 6; ++i) {
        QTableWidgetItem *arrow = new QTableWidgetItem(QString());
        arrow->setTextAlignment(Qt::AlignCenter);
        arrow->setFlags(arrow->flags() & ~Qt::ItemIsEditable);
        QTableWidgetItem *label = new QTableWidgetItem(QString("Tx %1").arg(ftTxNumber(i)));
        label->setFlags(label->flags() & ~Qt::ItemIsEditable);
        QTableWidgetItem *message = new QTableWidgetItem(QString());
        m_tableFt8TxMessages->setItem(i, 0, arrow);
        m_tableFt8TxMessages->setItem(i, 1, label);
        m_tableFt8TxMessages->setItem(i, 2, message);
    }
    m_tableFt8TxMessages->setToolTip(uiText("ft_tx_rows_tooltip", "Double-click a row: send this message in the next TX slot. To change a text select the row and type (or F2). The arrow marks the message selected or armed by the sequencer."));
    // TX design 16.12. (P U-P015 point 4): double-click is the send gesture; selection by click, arrow keys, rebuild or
    // language change never sends. Editing therefore starts by typing or F2, not by a double-click.
    m_tableFt8TxMessages->setEditTriggers(QAbstractItemView::EditKeyPressed | QAbstractItemView::AnyKeyPressed);
    connect(m_tableFt8TxMessages, &QTableWidget::cellDoubleClicked, this, [this](int row, int) { sendFt8TxRowFromUser(row); });
    // As WSJT-X/JTDX: Tx1 locator ... Tx5 73, Tx6 CQ at the bottom. Only the view moves the CQ row: every row index in
    // the code (selection, arrow, sequencer, plans) stays the message index of FtStandardMessageSet.
    m_tableFt8TxMessages->verticalHeader()->moveSection(m_tableFt8TxMessages->verticalHeader()->visualIndex(FtStandardMessageSet::Tx1Cq),
                                                        FtStandardMessageSet::RowCount - 1);
    m_tableFt8TxMessages->selectRow(0);
    m_tableFt8TxMessages->viewport()->installEventFilter(this);   // Ctrl+click on Tx1 (locator): skip it
    connect(m_tableFt8TxMessages->horizontalHeader(), &QHeaderView::geometriesChanged, this, [this]() {
        QTimer::singleShot(0, this, [this]() { fitFt8TxTableHeight(); });
    });
    updateFt8SkipLocatorRowStyle();
    setFt8ActiveTxRow(0);
    applyDecodeTableVisualSettings(m_tableFt8TxMessages);
    txLayout->addWidget(m_tableFt8TxMessages);

    // P-31: fixed order, the same at every window size (nothing moves between areas): slot bars and UTC clock
    // under the transport bar, then the QSO partner, the six messages and the state line. The tab scrolls when
    // the window is too low; RX, TX and STOP stay visible in the transport bar above it.
    settingsLayout->addWidget(clockGroup);
    settingsLayout->addWidget(qsoGroup);
    settingsLayout->addWidget(txGroup);
    statusLayout->addWidget(m_lblFt8TxBanner);
    statusLayout->addWidget(m_lblFt8SessionQueue);
    settingsLayout->addWidget(statusPanel);
    settingsLayout->addStretch(1);
    ui->stkModeSettings->addWidget(m_pageFt8Settings);

    loadFt8SettingsToUi();
    refreshFt8StandardMessages();
    updateFt8SlotStatus();
    updateFt8SignalReportUi();
    updateFt8TxBannerUi();
}

void MainWindow::loadFt8SettingsToUi()
{
    if (m_editFt8DxCall == nullptr || m_editFt8DxGrid == nullptr ||
        m_cmbFt8Band == nullptr || m_spinFt8RxFreq == nullptr ||
        m_spinFt8TxFreq == nullptr || m_lblFt8DecodeEngine == nullptr ||
        m_radioFt8TxFirst == nullptr ||
        m_radioFt8TxSecond == nullptr || m_chkFt8AutoSeq == nullptr ||
        m_chkFt8CqRepeat == nullptr || m_chkFt8AutoLog == nullptr ||
        m_chkFt8HoldTxFreq == nullptr || m_spinFt8CqTimeoutMin == nullptr ||
        m_spinFt8NoResponseLimit == nullptr ||
        m_cmbFtLiveDecodeDepth == nullptr) {
        return;
    }

    const QSignalBlocker blockDxCall(m_editFt8DxCall);
    const QSignalBlocker blockDxGrid(m_editFt8DxGrid);
    const QSignalBlocker blockBand(m_cmbFt8Band);
    const QSignalBlocker blockRx(m_spinFt8RxFreq);
    const QSignalBlocker blockTx(m_spinFt8TxFreq);
    const QSignalBlocker blockEngine(m_lblFt8DecodeEngine);
    const QSignalBlocker blockFirst(m_radioFt8TxFirst);
    const QSignalBlocker blockSecond(m_radioFt8TxSecond);
    const QSignalBlocker blockAutoSeq(m_chkFt8AutoSeq);
    const QSignalBlocker blockCqRepeat(m_chkFt8CqRepeat);
    const QSignalBlocker blockAutoLog(m_chkFt8AutoLog);
    const QSignalBlocker blockCallerQueue(m_chkFt8CallerQueue);
    const QSignalBlocker blockFullAuto(m_chkFt8FullAutoQso);
    const QSignalBlocker blockHoldTx(m_chkFt8HoldTxFreq);
    const QSignalBlocker blockTxStrategy(m_cmbFt8TxStrategy);
    const QSignalBlocker blockDeepDecode(m_chkFt8DeepDecode);
    const QSignalBlocker blockDspPlusDecode(m_chkFt8DspPlusDecode);
    const QSignalBlocker blockCqTimeout(m_spinFt8CqTimeoutMin);
    const QSignalBlocker blockNoResponseLimit(m_spinFt8NoResponseLimit);
    const QSignalBlocker blockLiveDecodeDepth(m_cmbFtLiveDecodeDepth);

    m_editFt8DxCall->setText(m_settings.ft8DxCallsign);
    m_editFt8DxGrid->setText(m_settings.ft8DxGrid);
    const int bandIndex = m_cmbFt8Band->findText(m_settings.ft8Band);
    m_cmbFt8Band->setCurrentIndex(bandIndex >= 0 ? bandIndex : m_cmbFt8Band->findText("20m"));
    m_spinFt8RxFreq->setValue(qBound(100, m_settings.ft8RxFrequencyHz, 3000));
    m_spinFt8TxFreq->setValue(qBound(100, m_settings.ft8TxFrequencyHz, 3000));
    m_settings.ft8DecodeEngine = QStringLiteral("mshv");
    m_lblFt8DecodeEngine->setText(uiText("ft_engine_unified_native", "FT unified adaptive decoder"));
    m_radioFt8TxFirst->setChecked(m_settings.ft8TxFirstPeriod);
    m_radioFt8TxSecond->setChecked(!m_settings.ft8TxFirstPeriod);
    updateFt8TxPeriodButton();
    m_settings.ft8AutoSequence = true;
    m_chkFt8AutoSeq->setChecked(true);
    m_chkFt8AutoSeq->hide();
    m_chkFt8CqRepeat->setChecked(m_settings.ft8CqRepeat);
    m_chkFt8AutoLog->setChecked(m_settings.ft8AutoLog);
    if (m_chkFt8CallerQueue != nullptr) {
        m_chkFt8CallerQueue->setChecked(m_settings.ft8QueueCallers);
    }
    updateFt8SessionQueueUi();
    if (m_chkFt8FullAutoQso != nullptr) {
        m_chkFt8FullAutoQso->setChecked(false);
    }
    // Auto mode (Auto QSO) only after it was enabled in Settings with the notice.
    // The running stage (m_settings.ftAutoModeEnabled is only its mirror, never loaded from the file: off after a start).
    // Reloading the FT settings (Settings apply) neither selects nor ends a stage.
    m_ft8AutoModeEnabled = m_settings.ftAutoModeEnabled;
    updateFt8AutoModeVisibility();
    syncAutoModeUi();
    m_chkFt8HoldTxFreq->setChecked(m_settings.ft8TxFrequencyStrategy == QStringLiteral("fixed") || m_settings.ft8HoldTxFrequency);
    const int strategyIndex = m_cmbFt8TxStrategy->findData(m_settings.ft8TxFrequencyStrategy);
    m_cmbFt8TxStrategy->setCurrentIndex(strategyIndex >= 0 ? strategyIndex : m_cmbFt8TxStrategy->findData(QStringLiteral("auto_free")));
    const QString liveDepth = QStringLiteral("adaptive");
    const int depthIndex = m_cmbFtLiveDecodeDepth->findData(liveDepth);
    m_cmbFtLiveDecodeDepth->setCurrentIndex(depthIndex >= 0 ? depthIndex : 0);
    m_settings.ft8LiveDecodeDepth = liveDepth;
    m_settings.ft8DeepDecode = true;
    m_settings.ft8DspPlusDecode = true;
    if (m_chkFt8DeepDecode != nullptr) {
        m_chkFt8DeepDecode->setChecked(m_settings.ft8DeepDecode);
    }
    if (m_chkFt8DspPlusDecode != nullptr) {
        m_chkFt8DspPlusDecode->setChecked(m_settings.ft8DspPlusDecode);
    }
    m_spinFt8CqTimeoutMin->setValue(qBound(1, m_settings.ft8CqRepeatCount, 99));
    m_spinFt8NoResponseLimit->setValue(qBound(1, m_settings.ft8NoResponseRetryCount, 12));
    updateFtBandFrequencyUi();
    updateFt8SequencerUi();
}

// All six rows visible without scrolling: the header as it is laid out (it can be taller than its size hint, e.g. with
// the theme's header font), so the fixed height is measured again once the window is shown.
void MainWindow::fitFt8TxTableHeight()
{
    QTableWidget *table = m_tableFt8TxMessages;
    if (table == nullptr) return;
    const int header = qMax(table->horizontalHeader()->sizeHint().height(), table->horizontalHeader()->isVisible() ? table->horizontalHeader()->height() : 0);
    int height = header + 2 * table->frameWidth();
    for (int r = 0; r < table->rowCount(); ++r) height += table->rowHeight(r);
    if (table->height() != height) table->setFixedHeight(height);
    table->verticalScrollBar()->setValue(0);
}

void MainWindow::applyFt8Settings()
{
    if (m_editFt8DxCall == nullptr || m_editFt8DxGrid == nullptr ||
        m_cmbFt8Band == nullptr || m_spinFt8RxFreq == nullptr ||
        m_spinFt8TxFreq == nullptr || m_lblFt8DecodeEngine == nullptr ||
        m_radioFt8TxFirst == nullptr ||
        m_chkFt8AutoSeq == nullptr || m_chkFt8CqRepeat == nullptr ||
        m_chkFt8AutoLog == nullptr || m_chkFt8CallerQueue == nullptr ||
        m_chkFt8HoldTxFreq == nullptr || m_cmbFt8TxStrategy == nullptr ||
        m_chkFt8DeepDecode == nullptr || m_chkFt8DspPlusDecode == nullptr ||
        m_spinFt8CqTimeoutMin == nullptr || m_spinFt8NoResponseLimit == nullptr ||
        m_cmbFtLiveDecodeDepth == nullptr) {
        return;
    }

    m_settings.ft8MyCallsign = stationCallsign();
    m_settings.ft8MyGrid = stationLocator();
    m_settings.ft8DxCallsign = m_editFt8DxCall->text().trimmed().toUpper();
    m_settings.ft8DxGrid = m_editFt8DxGrid->text().trimmed().toUpper();
    m_settings.ft8Band = m_cmbFt8Band->currentText();
    m_settings.ft8RxFrequencyHz = m_spinFt8RxFreq->value();
    m_settings.ft8TxFrequencyHz = m_spinFt8TxFreq->value();
    // v2.19: single FT RX pipeline.  Keep the setting key only for backwards
    // profile compatibility; do not expose or persist pseudo-engine choices.
    m_settings.ft8DecodeEngine = QStringLiteral("mshv");
    m_settings.ft8TxFirstPeriod = m_radioFt8TxFirst->isChecked();
    m_settings.ft8AutoSequence = true;
    m_settings.ft8CqRepeat = m_chkFt8CqRepeat->isChecked();
    m_settings.ft8AutoLog = m_chkFt8AutoLog->isChecked();
    m_settings.ft8QueueCallers = m_chkFt8CallerQueue->isChecked();
    m_settings.ft8TxFrequencyStrategy = ft8TxFrequencyStrategyKey();
    m_settings.ft8HoldTxFrequency = (m_settings.ft8TxFrequencyStrategy == QStringLiteral("fixed"));
    if (m_chkFt8HoldTxFreq->isChecked() != m_settings.ft8HoldTxFrequency) {
        const QSignalBlocker blockHold(m_chkFt8HoldTxFreq);
        m_chkFt8HoldTxFreq->setChecked(m_settings.ft8HoldTxFrequency);
    }
    const QString liveDepth = QStringLiteral("adaptive");
    m_settings.ft8LiveDecodeDepth = liveDepth;
    m_settings.ft8DeepDecode = true;
    m_settings.ft8DspPlusDecode = true;
    if (m_chkFt8DeepDecode != nullptr) {
        const QSignalBlocker blockDeep(m_chkFt8DeepDecode);
        m_chkFt8DeepDecode->setChecked(m_settings.ft8DeepDecode);
    }
    if (m_chkFt8DspPlusDecode != nullptr) {
        const QSignalBlocker blockDsp(m_chkFt8DspPlusDecode);
        m_chkFt8DspPlusDecode->setChecked(m_settings.ft8DspPlusDecode);
    }
    m_settings.ft8CqRepeatCount = m_spinFt8CqTimeoutMin->value();
    m_settings.ft8NoResponseRetryCount = m_spinFt8NoResponseLimit->value();

    const QString activeModeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    if (m_ft8RxDecoder != nullptr) {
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
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setQsoDeadlineActive", Qt::QueuedConnection, Q_ARG(bool, m_ftSession.qsoActive));
    }
    if (m_ftSlotScheduler != nullptr) {
        QMetaObject::invokeMethod(m_ftSlotScheduler,
                                  "configure",
                                  Qt::QueuedConnection,
                                  Q_ARG(QString, activeModeName),
                                  Q_ARG(bool, m_settings.ft8TxFirstPeriod));
    }

    refreshFt8StandardMessages();
    updateFt8SlotStatus();
    updateFtBandFrequencyUi();
    updateWaterfallMarkers();
    updateFt8SequencerUi();
    savePersistentSettings();
}

QString MainWindow::ft8TxFrequencyStrategyKey() const
{
    QString key;
    if (m_cmbFt8TxStrategy != nullptr) {
        key = m_cmbFt8TxStrategy->currentData().toString().trimmed().toLower();
    }
    if (key.isEmpty()) {
        key = m_settings.ft8TxFrequencyStrategy.trimmed().toLower();
    }
    if (key != QStringLiteral("fixed") && key != QStringLiteral("auto_free") && key != QStringLiteral("follow_rx")) {
        key = (m_chkFt8HoldTxFreq != nullptr && m_chkFt8HoldTxFreq->isChecked())
            ? QStringLiteral("fixed")
            : QStringLiteral("auto_free");
    }
    return key;
}

void MainWindow::pruneFt8AudioActivity()
{
    const qint64 nowMs = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
    const QString modeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
    const qint64 keepMs = static_cast<qint64>(qMax(profile.slotMs * 4, 45000));
    QVector<Ft8AudioActivity> kept;
    kept.reserve(m_ft8RecentAudioActivity.size());
    for (const Ft8AudioActivity &a : std::as_const(m_ft8RecentAudioActivity)) {
        const qint64 t = a.heardUtc.isValid() ? a.heardUtc.toMSecsSinceEpoch() : a.slotStartUtcMs;
        if (a.frequencyHz >= 100 && a.frequencyHz <= 3000 && t > 0 && nowMs - t <= keepMs) {
            kept.append(a);
        }
    }
    if (kept.size() > 300) {
        kept = kept.mid(kept.size() - 300);
    }
    m_ft8RecentAudioActivity = kept;
}

void MainWindow::rememberFt8AudioActivity(const Ft8RxDecoder::Decode &decode, const QString &callHint)
{
    if (decode.frequencyHz < 100 || decode.frequencyHz > 3000) {
        return;
    }
    Ft8AudioActivity a;
    a.frequencyHz = decode.frequencyHz;
    a.slotStartUtcMs = decode.slotStartUtcMs;
    a.heardUtc = QDateTime::currentDateTimeUtc();
    a.call = callHint.trimmed().toUpper();
    m_ft8RecentAudioActivity.append(a);
    pruneFt8AudioActivity();
}

int MainWindow::chooseFt8AutoFreeTxFrequency(int wantedHz, QString *reason) const
{
    const int low = 300;
    const int high = 2700;
    const int preferredLow = 900;
    const int preferredHigh = 2100;
    const int stepHz = 10;
    const int guardHz = qBound(60, m_settings.ft8TxGuardHz, 220);

    QVector<int> occupied;
    occupied.reserve(m_ft8RecentAudioActivity.size() + 8);
    const qint64 nowMs = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
    const QString modeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
    const qint64 keepMs = static_cast<qint64>(qMax(profile.slotMs * 4, 45000));
    for (const Ft8AudioActivity &a : m_ft8RecentAudioActivity) {
        const qint64 t = a.heardUtc.isValid() ? a.heardUtc.toMSecsSinceEpoch() : a.slotStartUtcMs;
        if (a.frequencyHz >= 100 && a.frequencyHz <= 3000 && t > 0 && nowMs - t <= keepMs) {
            occupied.append(a.frequencyHz);
        }
    }
    if (m_spinFt8RxFreq != nullptr) {
        occupied.append(m_spinFt8RxFreq->value());
    }
    if (wantedHz >= 100 && wantedHz <= 3000) {
        occupied.append(wantedHz);
    }

    auto clearAt = [&](int hz) -> bool {
        if (hz < low || hz > high) {
            return false;
        }
        for (int f : occupied) {
            if (qAbs(f - hz) <= guardHz) {
                return false;
            }
        }
        return true;
    };

    int bestHz = 0;
    int bestScore = -1000000;
    for (int hz = low; hz <= high; hz += stepHz) {
        if (!clearAt(hz)) {
            continue;
        }
        int score = 10000;
        if (hz >= preferredLow && hz <= preferredHigh) {
            score += 2500;
        }
        // Prefer the middle of the audio passband, but avoid gratuitous jumps
        // if the current TX marker is already clear.
        score -= qAbs(hz - 1500) / 2;
        if (m_spinFt8TxFreq != nullptr) {
            score -= qAbs(hz - m_spinFt8TxFreq->value()) / 8;
        }
        if (score > bestScore) {
            bestScore = score;
            bestHz = hz;
        }
    }

    if (bestHz <= 0) {
        bestHz = qBound(low, wantedHz > 0 ? wantedHz : 1500, high);
        if (reason != nullptr) {
            *reason = QStringLiteral("no clear slot found; using bounded fallback %1 Hz").arg(bestHz);
        }
        return bestHz;
    }

    if (reason != nullptr) {
        *reason = QStringLiteral("auto-free %1 Hz, guard ±%2 Hz from recent decodes").arg(bestHz).arg(guardHz);
    }
    return bestHz;
}

int MainWindow::resolveFt8TxFrequencyForStrategy(int correspondentHz, QString *reason) const
{
    const QString strategy = ft8TxFrequencyStrategyKey();
    if (strategy == QStringLiteral("fixed")) {
        const int tx = (m_spinFt8TxFreq != nullptr) ? m_spinFt8TxFreq->value() : m_settings.ft8TxFrequencyHz;
        if (reason != nullptr) {
            *reason = QStringLiteral("fixed/manual TX marker %1 Hz").arg(tx);
        }
        return qBound(100, tx, 3000);
    }
    if (strategy == QStringLiteral("follow_rx")) {
        const int tx = qBound(100, correspondentHz > 0 ? correspondentHz : ((m_spinFt8RxFreq != nullptr) ? m_spinFt8RxFreq->value() : 1500), 3000);
        if (reason != nullptr) {
            *reason = QStringLiteral("following correspondent/RX frequency %1 Hz").arg(tx);
        }
        return tx;
    }
    return chooseFt8AutoFreeTxFrequency(correspondentHz, reason);
}

void MainWindow::applyFt8RuntimeFrequencySelection(int rxHz, const QString &source, bool updateTx)
{
    const int boundedRx = qBound(100, rxHz, 3000);
    const int oldRx = (m_spinFt8RxFreq != nullptr) ? m_spinFt8RxFreq->value() : m_settings.ft8RxFrequencyHz;
    const int oldTx = (m_spinFt8TxFreq != nullptr) ? m_spinFt8TxFreq->value() : m_settings.ft8TxFrequencyHz;
    if (m_spinFt8RxFreq != nullptr) {
        const QSignalBlocker blockRx(m_spinFt8RxFreq);
        m_spinFt8RxFreq->setValue(boundedRx);
        m_settings.ft8RxFrequencyHz = boundedRx;
    }
    if (m_ft8RxDecoder != nullptr) {
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setRxMarkerHz", Qt::QueuedConnection, Q_ARG(int, boundedRx));
    }

    QString why;
    if (updateTx && m_spinFt8TxFreq != nullptr) {
        const int txHz = resolveFt8TxFrequencyForStrategy(boundedRx, &why);
        const QSignalBlocker blockTx(m_spinFt8TxFreq);
        m_spinFt8TxFreq->setValue(qBound(m_spinFt8TxFreq->minimum(), txHz, m_spinFt8TxFreq->maximum()));
        m_settings.ft8TxFrequencyHz = m_spinFt8TxFreq->value();
    }

    const bool important = source.contains(QStringLiteral("manual"), Qt::CaseInsensitive) ||
                           source.contains(QStringLiteral("AutoQSO"), Qt::CaseInsensitive) ||
                           source.contains(QStringLiteral("reclaim"), Qt::CaseInsensitive);
    if (important || qAbs(oldRx - m_settings.ft8RxFrequencyHz) >= 20 ||
        (updateTx && qAbs(oldTx - m_settings.ft8TxFrequencyHz) >= 20)) {
        appendLog(QString("FT frequency: RX focus %1 Hz, TX marker %2 Hz (%3) — %4.")
                      .arg(m_settings.ft8RxFrequencyHz)
                      .arg(m_settings.ft8TxFrequencyHz)
                      .arg(ft8TxFrequencyStrategyKey())
                      .arg(source.isEmpty() ? why : source + (why.isEmpty() ? QString() : QStringLiteral("; ") + why)));
    }
    updateWaterfallMarkers();
}

void MainWindow::refreshFt8StandardMessages()
{
    if (m_tableFt8TxMessages == nullptr) {
        return;
    }

    const QString myCall = stationCallsign();
    const QString myGrid = stationLocator();
    const QString dxCall = (m_editFt8DxCall != nullptr) ? m_editFt8DxCall->text().trimmed().toUpper() : QString();
    const QString dxGrid = (m_editFt8DxGrid != nullptr) ? m_editFt8DxGrid->text().trimmed().toUpper() : QString();

    if (myCall.isEmpty() || myGrid.isEmpty()) {
        m_ftStandardMessages = FtStandardMessageSet();
        const QString warning = uiText("station_identity_required_short", "Set My Call and My Locator in Settings -> User/QTH");
        for (int row = 0; row < FtStandardMessageSet::RowCount; ++row) {
            QTableWidgetItem *item = m_tableFt8TxMessages->item(row, 2);
            if (item == nullptr) {
                item = new QTableWidgetItem();
                m_tableFt8TxMessages->setItem(row, 2, item);
            }
            item->setText(row == 0 ? warning : QString());
        }
        updateFt8SequencerUi();
        return;
    }

    const int reportDb = m_ftSession.haveLastSnr ? m_ftSession.lastSnrDb : -10;
    QString report = formatFt8SignalReport(reportDb, false);
    QString rReport = formatFt8SignalReport(reportDb, true);

    // The QSO session owns the active reports once a QSO is underway.  The
    // standard-message table is rebuilt from the same object used by the
    // sequencer and FtTxPlan, so Tx3/Tx4 cannot silently drift apart from the
    // message actually armed for the next slot.
    const QString seqReport = m_ftSession.reportSent.trimmed().toUpper();
    if (!seqReport.isEmpty()) {
        if (seqReport.startsWith(QLatin1Char('R'))) {
            rReport = seqReport;
        } else {
            report = seqReport;
        }
    }

    FtStandardMessageSet::Inputs inputs;
    inputs.myCall = myCall;
    inputs.myGrid = myGrid;
    inputs.dxCall = dxCall;
    inputs.dxGrid = dxGrid;
    inputs.report = report;
    inputs.rReport = rReport;
    inputs.cqTarget = m_settings.ft8CqTarget;
    inputs.audioFrequencyHz = (m_spinFt8TxFreq != nullptr) ? m_spinFt8TxFreq->value() : m_settings.ft8TxFrequencyHz;
    m_ftStandardMessages.rebuild(inputs);

    for (int row = 0; row < FtStandardMessageSet::RowCount; ++row) {
        QTableWidgetItem *item = m_tableFt8TxMessages->item(row, 2);
        if (item == nullptr) {
            item = new QTableWidgetItem();
            m_tableFt8TxMessages->setItem(row, 2, item);
        }
        item->setText(m_ftStandardMessages.message(row));
    }
    updateFt8SkipLocatorRowStyle();
    updateFtCqTargetHint();
}

void MainWindow::commitFtCqTarget(const QString &text)
{
    if (m_cmbFtCqTarget == nullptr) return;
    const int current = m_cmbFtCqTarget->currentIndex();
    if (text == m_cmbFtCqTarget->itemText(current)) return;   // only left the field
    QString target = text.simplified().toUpper();
    if (target == QStringLiteral("CQ") || target == m_cmbFtCqTarget->itemText(0).simplified().toUpper()) target.clear();
    else if (target.startsWith(QStringLiteral("CQ "))) target = target.mid(3).trimmed();

    using Form = FtStandardMessageSet::CqForm;
    const Form form = FtStandardMessageSet::cqForm(target, stationCallsign());
    if (form == Form::Invalid || form == Form::TooLong) {
        m_cmbFtCqTarget->setEditText(m_cmbFtCqTarget->itemText(current));   // the previous destination stays
        const QString why = form == Form::Invalid
            ? uiText("ft_cq_target_invalid", "%1 cannot be a CQ destination: 1 to 4 letters, or letters with digits such as 9A.").arg(target.left(12))
            : uiText("ft_cq_target_too_long", "CQ %1 %2 does not fit: only 13 characters without a standard message.").arg(target, stationCallsign().trimmed().toUpper());
        appendLog(why);
        updateFtCqTargetHint(why);
        return;
    }
    int index = m_cmbFtCqTarget->findData(target);
    if (index < 0) {
        constexpr int kFixed = 12, kOwn = 10;   // General CQ and the eleven offered destinations; own ones after them
        while (m_cmbFtCqTarget->count() >= kFixed + kOwn) {
            const QSignalBlocker block(m_cmbFtCqTarget);
            m_cmbFtCqTarget->removeItem(kFixed);
        }
        m_cmbFtCqTarget->addItem(QStringLiteral("CQ %1").arg(target), target);
        index = m_cmbFtCqTarget->count() - 1;
        QStringList own;
        for (int i = kFixed; i < m_cmbFtCqTarget->count(); ++i) own << m_cmbFtCqTarget->itemData(i).toString();
        QSettings(AppSettings::settingsFilePath(), QSettings::IniFormat).setValue(QStringLiteral("FT8/cqTargetList"), own);
    }
    m_cmbFtCqTarget->setCurrentIndex(index);   // saves and rebuilds the messages if it changed
    m_cmbFtCqTarget->setEditText(m_cmbFtCqTarget->itemText(index));
    updateFtCqTargetHint();
}

QString MainWindow::ftCqTargetHint() const
{
    const QString target = m_settings.ft8CqTarget.trimmed().toUpper();
    if (target.isEmpty()) return QString();
    using Form = FtStandardMessageSet::CqForm;
    const Form form = FtStandardMessageSet::cqForm(target, stationCallsign());
    if (form == Form::Invalid || form == Form::TooLong)
        return uiText("ft_cq_target_too_long", "CQ %1 %2 does not fit: only 13 characters without a standard message.").arg(target, stationCallsign().trimmed().toUpper()) +
            QLatin1Char(' ') + uiText("ft_cq_target_general", "A general CQ is sent and nothing is filtered by the destination.");
    QStringList hints;
    if (form == Form::FreeText)
        hints << uiText("ft_cq_target_free_text", "CQ %1 goes out as free text without locator; other programs may not recognise it as a CQ.").arg(target);
    if (ftCqTargetFor(target).scope == FtCqDirective::Scope::Any)
        hints << uiText("ft_cq_target_unknown", "%1 is not assigned to a country: it is sent, but nothing is filtered by it.").arg(target);
    return hints.join(QLatin1Char(' '));
}

void MainWindow::updateFtCqTargetHint(const QString &refused)
{
    if (m_lblFtCqTargetHint == nullptr) return;
    const QString hint = refused.isEmpty() ? ftCqTargetHint() : refused;
    m_lblFtCqTargetHint->setText(hint);
    m_lblFtCqTargetHint->setVisible(!hint.isEmpty());
}

// Ctrl + left click on Tx2 switches it off/on: answers then start with the report (Tx3), as JTDX "Skip Tx1".
void MainWindow::toggleFt8SkipLocatorAnswer()
{
    m_settings.ft8SkipLocatorAnswer = !m_settings.ft8SkipLocatorAnswer;
    savePersistentSettings();
    updateFt8SkipLocatorRowStyle();
    appendLog(m_settings.ft8SkipLocatorAnswer
        ? uiText("ft_skip_tx2_on", "Tx1 skipped: answers start with the report (Tx2). Ctrl+click on Tx1 switches it on again.")
        : uiText("ft_skip_tx2_off", "Tx1 on again: answers start with the locator."));
}

void MainWindow::updateFt8SkipLocatorRowStyle()
{
    if (m_tableFt8TxMessages == nullptr || m_tableFt8TxMessages->rowCount() <= FtStandardMessageSet::Tx2Locator) return;
    const bool skip = m_settings.ft8SkipLocatorAnswer;
    const QColor grey = m_tableFt8TxMessages->palette().color(QPalette::Disabled, QPalette::Text);
    for (int col = 0; col < m_tableFt8TxMessages->columnCount(); ++col) {
        QTableWidgetItem *item = m_tableFt8TxMessages->item(FtStandardMessageSet::Tx2Locator, col);
        if (item == nullptr) continue;
        if (skip) item->setForeground(QBrush(grey)); else item->setData(Qt::ForegroundRole, QVariant());
        QFont font = item->font();
        font.setItalic(skip);
        item->setFont(font);
        item->setToolTip((skip ? uiText("ft_skip_tx2_tip", "Tx1 is skipped: answers start with the report (Tx2). Ctrl+click switches Tx1 on again.")
                              : uiText("ft_skip_tx2_tip_off", "Ctrl+click: skip Tx1 and answer directly with the report (Tx2).")) + QLatin1Char('\n') + uiText("ft_skip_nonstandard_tip", "Tx1 can only be skipped when both callsigns are standard."));
    }
}

// The first message of an answer to a station: Tx2 (locator), or Tx3 (report) when Tx2 is skipped.
int MainWindow::ft8AnswerStartRow(const QString &dxCall)
{
    if (!m_settings.ft8SkipLocatorAnswer) return FtStandardMessageSet::Tx2Locator;
    if (!FtStandardMessageSet::isStandardCall(stationCallsign()) ||
        !FtStandardMessageSet::isStandardCall(dxCall)) {
        appendLog(uiText("ft_skip_nonstandard", "Tx1 required: a non-standard callsign is in use."));
        return FtStandardMessageSet::Tx2Locator;
    }
    return FtStandardMessageSet::Tx3Report;
}

void MainWindow::updateFtUtcClockVisibility(const QString &modeName)
{
    const QString activeModeName = !modeName.isEmpty()
        ? modeName
        : ((ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QString());
    const bool showFtClock = Ft8Mode::isFamilyMode(activeModeName);
    // TX slot and STOP of FT4/FT8 in the transport bar (P-31): only in those modes.
    if (m_btnFt8TxPeriod != nullptr) m_btnFt8TxPeriod->setVisible(showFtClock);
    if (m_btnFt8Stop != nullptr) m_btnFt8Stop->setVisible(false);   // U-034: the transport Stop serves FT too
    const bool slotMode = showFtClock || Js8Mode::isMode(activeModeName) || Q65Mode::isFamilyMode(activeModeName) ||
                          Msk144Mode::isMode(activeModeName) || WsprMode::isMode(activeModeName);

    if (m_grpFt8UtcClock != nullptr) {
        m_grpFt8UtcClock->setVisible(slotMode);
        if (auto *box = qobject_cast<QGroupBox *>(m_grpFt8UtcClock)) box->setTitle(showFtClock ? uiText("ft_period_clock", "FT periods")
                                               : uiText("slot_period_clock", "%1 slots").arg(
                                                     Q65Mode::isFamilyMode(activeModeName) ? QStringLiteral("Q65") : activeModeName));
        if (!showFtClock) m_grpFt8UtcClock->setToolTip(QString());
    }
    // FT is driven by its slot scheduler; the other slot modes by this timer.
    if (slotMode && !showFtClock) {
        if (!m_slotClockTimer.isActive()) m_slotClockTimer.start();
        updateSlotModeClock();
    } else {
        m_slotClockTimer.stop();
    }
    updateRigReadout();
}

void MainWindow::updateSlotModeClock()
{
    if (m_ft8SlotClock == nullptr || ui == nullptr || ui->cmbMode == nullptr) return;
    const QString mode = ui->cmbMode->currentText();
    int periodS = 0;
    bool periodChoice = true;
    bool txFirst = true;
    QString label;
    if (Js8Mode::isMode(mode)) {
        periodS = Js8Mode::parameters(currentJs8Submode()).periodSeconds; periodChoice = false; label = QStringLiteral("JS8");
    } else if (WsprMode::isMode(mode)) {
        periodS = 120; periodChoice = false; label = QStringLiteral("WSPR");
    } else if (Q65Mode::isFamilyMode(mode)) {
        periodS = m_cmbQ65Period != nullptr ? m_cmbQ65Period->currentData().toInt() : 60;
        txFirst = m_chkQ65TxFirst == nullptr || m_chkQ65TxFirst->isChecked(); label = QStringLiteral("Q65");
    } else if (Msk144Mode::isMode(mode)) {
        periodS = m_cmbMsk144Period != nullptr ? m_cmbMsk144Period->currentData().toInt() : 15;
        txFirst = m_chkMsk144TxFirst == nullptr || m_chkMsk144TxFirst->isChecked(); label = QStringLiteral("MSK144");
    } else {
        m_slotClockTimer.stop();
        return;
    }
    periodS = qMax(1, periodS);
    const QDateTime now = QDateTime::currentDateTimeUtc();
    const QTime t = now.time();
    const qint64 msOfDay = qint64(t.msecsSinceStartOfDay());
    const qint64 cycleMs = 2LL * periodS * 1000;
    const qint64 cyclePosMs = msOfDay % cycleMs;
    const bool firstPeriodNow = cyclePosMs < periodS * 1000LL;
    // Periods with a first/second choice: TX window as selected; JS8/WSPR:
    // TX while actually transmitting.
    const bool txWindow = periodChoice ? (firstPeriodNow == txFirst) : (m_txRunning || m_lastRigPttOn);
    m_ft8SlotClock->setSlotState(double(cyclePosMs) / 1000.0, firstPeriodNow, txWindow,
                                 double(periodS), double(cycleMs) / 1000.0, label, periodChoice);
    if (m_lcdFt8UtcClock != nullptr) m_lcdFt8UtcClock->display(t.toString(QStringLiteral("HH:mm:ss")));
}

void MainWindow::updateFt8SlotStatus()
{
    const QString modeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);
    const int slotMs = qMax(1000, profile.slotMs);
    const int cycleMs = qMax(slotMs * 2, profile.cycleMs);

    const QDateTime now = QDateTime::currentDateTimeUtc();
    const QTime t = now.time();
    const int msOfDay = (((t.hour() * 60 + t.minute()) * 60) + t.second()) * 1000 + t.msec();

    // Use one shared UTC phase model for the dial, labels and scheduler:
    // FT8  = 30 s cycle split into 15 + 15 s periods.
    // FT4  = 15 s cycle split into 7.5 + 7.5 s periods.
    // The previous code was mathematically close, but it still let the clock
    // widget look FT8-centric and made FT4 half-second boundaries hard to see.
    const int cyclePosMs = msOfDay % cycleMs;
    const int slotIndexInCycle = qBound(0, cyclePosMs / slotMs, 1);
    const int slotElapsedMs = cyclePosMs - slotIndexInCycle * slotMs;
    const bool firstPeriodNow = (slotIndexInCycle == 0);
    const bool txFirst = (m_radioFt8TxFirst != nullptr) ? m_radioFt8TxFirst->isChecked() : true;
    const bool txWindow = (firstPeriodNow == txFirst);
    const int remainMs = qMax(0, slotMs - slotElapsedMs);
    const double remainExactSec = static_cast<double>(remainMs) / 1000.0;
    const double cycleSeconds = static_cast<double>(cyclePosMs) / 1000.0;

    const QString first = uiText("first_period", "first period");
    const QString second = uiText("second_period", "second period");
    const QString selectedPeriod = txFirst ? first : second;
    const QString window = txWindow ? uiText("ft8_tx_window", "TX window")
                                    : uiText("ft8_rx_window", "RX window");

    // Only FT owns the shared slot clock; JS8/Q65/MSK144/WSPR draw it in
    // updateSlotModeClock() (two writers made it flicker between RX and TX).
    const bool ftClock = Ft8Mode::isFamilyMode(modeName);
    if (m_ft8SlotClock != nullptr && ftClock) {
        m_ft8SlotClock->setSlotState(cycleSeconds,
                                      firstPeriodNow,
                                      txWindow,
                                      static_cast<double>(slotMs) / 1000.0,
                                      static_cast<double>(cycleMs) / 1000.0,
                                      profile.shortLabel);
    }
    if (m_lcdFt8UtcClock != nullptr && ftClock) {
        m_lcdFt8UtcClock->display(t.toString("HH:mm:ss"));
    }
    if (m_lblFt8WindowStatus != nullptr) {
        const QString currentPeriod = firstPeriodNow ? QStringLiteral("I") : QStringLiteral("II");
        const QString timingDetail = txWindow
            ? uiText("ft8_tx_window_ends_in", "TX window ends in %1 s")
                  .arg(QString::number(remainExactSec, 'f', 1))
            : uiText("ft8_next_tx_in", "next TX in %1 s")
                  .arg(QString::number(static_cast<double>(millisecondsToNextFt8TxPeriod()) / 1000.0, 'f', 1));
        // Keep the always-visible line scannable in the narrow side panel.
        // The natural-language explanation remains in the tooltip.
        m_lblFt8WindowStatus->setText(QStringLiteral("%1 · %2 · %3 s")
                                         .arg(currentPeriod,
                                              txWindow ? QStringLiteral("TX") : QStringLiteral("RX"),
                                              QString::number(remainExactSec, 'f', 1)));
        m_lblFt8WindowStatus->setToolTip(window + QStringLiteral(" · ") + timingDetail);
        m_lblFt8WindowStatus->setStyleSheet(QStringLiteral("font-weight: 500; font-size: 9pt;"));
        M3Ui::setSemanticRole(m_lblFt8WindowStatus,
                                    txWindow ? QStringLiteral("negative")
                                             : QStringLiteral("positive"));
    }
    updateFt8SequencerUi();
    updateFt8WaterfallOverlays();
    updateFt8DecodePerformanceUi();
}

void MainWindow::updateFt8SignalReportUi()
{
    if (m_lblFt8LastSnr == nullptr && m_lblFt8TxReport == nullptr) {
        return;
    }

    if (!m_ftSession.haveLastSnr) {
        if (m_lblFt8LastSnr != nullptr) {
            m_lblFt8LastSnr->setText(uiText("ft8_last_snr", "Last decoded SNR") + QStringLiteral(": -- dB"));
        }
        if (m_lblFt8TxReport != nullptr) {
            m_lblFt8TxReport->setText(uiText("ft8_tx_report", "TX report") + QStringLiteral(": --"));
        }
        return;
    }

    const QString baseReport = formatFt8SignalReport(m_ftSession.lastSnrDb, false);
    const QString acknowledgedReport = formatFt8SignalReport(m_ftSession.lastSnrDb, true);

    if (m_lblFt8LastSnr != nullptr) {
        QString text = uiText("ft8_last_snr", "Last decoded SNR") + QStringLiteral(": ") +
                       baseReport + QStringLiteral(" dB");
        if (!m_ftSession.lastSnrMessage.trimmed().isEmpty()) {
            text += QStringLiteral("  —  ") + m_ftSession.lastSnrMessage.trimmed().left(48);
        }
        m_lblFt8LastSnr->setText(text);
    }

    if (m_lblFt8TxReport != nullptr) {
        m_lblFt8TxReport->setText(uiText("ft8_tx_report", "TX report") +
                                  QStringLiteral(": ") + baseReport +
                                  QStringLiteral("  /  ") + acknowledgedReport);
        m_lblFt8TxReport->setToolTip(uiText("ft8_tx_report_tooltip",
                                            "FT8 reports are SNR in dB. Send the plain report first; send the R-prefixed report when acknowledging the correspondent's report."));
    }
}

void MainWindow::handleFt8DecodePerformance(const Ft8RxDecoder::PerfStats &stats)
{
    recordFtPerformance(stats,"gui.delivery");
    if (!stats.gpuSyncDiagnostic.isEmpty()) {
        appendLog(QStringLiteral("%1 GPU sync: %2; GPU total %3 ms, CPU grid %4 ms; used %5")
            .arg(stats.modeName).arg(stats.gpuSyncDiagnostic).arg(stats.gpuSyncMs,0,'f',2)
            .arg(stats.cpuSyncMs,0,'f',2).arg(stats.gpuSyncUsed?QStringLiteral("GPU"):QStringLiteral("CPU")));
    }
    if (stats.driftRecoveryMs > 0.0) {
        appendLog(QStringLiteral("%1 RX drift resources: RF %2 MHz, %3 CPU workers")
                      .arg(stats.modeName).arg(stats.driftRadioHz / 1e6, 0, 'f', 6).arg(stats.driftWorkers));
        appendLog(QStringLiteral("%1 RX drift recovery: %2 attempts, %3 recovered, %4 ms")
                      .arg(stats.modeName).arg(stats.driftAttempts).arg(stats.driftDecodes)
                      .arg(stats.driftRecoveryMs, 0, 'f', 1));
    }
    if (stats.replyArmDeadlineUtcMs > 0 && stats.coherentTailCandidates > 0) {
        appendLog(QStringLiteral("%1 RX coherent tail: %2 tried, %3 new, %4 ms; UI/sequencer delivered with %5 ms to full-frame arm cutoff")
                      .arg(stats.modeName).arg(stats.coherentTailCandidates).arg(stats.coherentTailDecodes)
                      .arg(stats.coherentTailMs, 0, 'f', 1)
                      .arg(stats.replyArmDeadlineUtcMs - QDateTime::currentMSecsSinceEpoch()));
    }
    if (!stats.offline) {
        appendLog(QStringLiteral("%1 RX prepared during capture: %2 FFT windows, %3 tone values reused; %4 rows ready, %5 ms background preparation")
                      .arg(stats.modeName).arg(stats.incrementalFftHits).arg(stats.incrementalToneHits)
                      .arg(stats.incrementalPreparedRows).arg(stats.incrementalPreparationMs, 0, 'f', 1));
    }
    m_lastFt8PerfStats = stats;
    m_haveFt8PerfStats = true;

    const QString statsModeName = stats.modeName.trimmed().isEmpty()
        ? ((ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText().trimmed().toUpper() : QStringLiteral("FT"))
        : stats.modeName.trimmed().toUpper();
    const QString statsModeLabel = Ft8Mode::profileForMode(statsModeName).shortLabel.trimmed().isEmpty()
        ? statsModeName
        : Ft8Mode::profileForMode(statsModeName).shortLabel;

    if (!stats.offline) {
        if (m_ft8RecentLiveDecodeModeName != statsModeName) {
            m_ft8RecentLiveDecodeMs.clear();
            m_ft8RecentLiveDecodeSlots.clear();
            m_ft8RecentLiveDecodeModeName = statsModeName;
        }
        const QString slotKey = statsModeName + QLatin1Char('|') +
                                (stats.slotUtc.trimmed().isEmpty() ? QStringLiteral("--") : stats.slotUtc.trimmed());
        int existingSlot = -1;
        for (int i = 0; i < m_ft8RecentLiveDecodeSlots.size(); ++i) {
            if (m_ft8RecentLiveDecodeSlots.at(i) == slotKey) {
                existingSlot = i;
                break;
            }
        }
        if (existingSlot >= 0) {
            // A live slot can have an early gate pass plus a boundary pass.
            // Store total CPU time for the slot, not one entry per pass.
            m_ft8RecentLiveDecodeMs[existingSlot] += stats.totalMs;
        } else {
            m_ft8RecentLiveDecodeSlots.append(slotKey);
            m_ft8RecentLiveDecodeMs.append(stats.totalMs);
        }
        while (m_ft8RecentLiveDecodeMs.size() > 10) {
            m_ft8RecentLiveDecodeMs.removeFirst();
            m_ft8RecentLiveDecodeSlots.removeFirst();
        }
    }

    double liveAvgMs = 0.0;
    double liveMaxMs = 0.0;
    for (double value : m_ft8RecentLiveDecodeMs) {
        liveAvgMs += value;
        liveMaxMs = qMax(liveMaxMs, value);
    }
    if (!m_ft8RecentLiveDecodeMs.isEmpty()) {
        liveAvgMs /= static_cast<double>(m_ft8RecentLiveDecodeMs.size());
    }

    const QString phase = stats.phase.trimmed().isEmpty()
        ? (stats.offline ? QStringLiteral("offline") : QStringLiteral("live"))
        : stats.phase.trimmed();

    // Keep the decode stopwatch in the runtime log and in the dedicated
    // FT decode tab.  The field log must always show per-slot latency because
    // multi-second FT8 decodes are a real QSO-timing regression.
    appendLog(QStringLiteral("%1 decode profiler: %2, slot %3, %4 pass(es), %5 candidate(s), %6 decode(s), total %7 ms [search %8 ms, LDPC %9 ms, subtract %10 ms, sync-gate %11, LDPC tried %12, workers %13/%14, SIMD %15]")
                  .arg(statsModeLabel)
                  .arg(phase)
                  .arg(stats.slotUtc.trimmed().isEmpty() ? QStringLiteral("--") : stats.slotUtc)
                  .arg(stats.passCount)
                  .arg(stats.candidateCount)
                  .arg(stats.decodeCount)
                  .arg(stats.totalMs, 0, 'f', 0)
                  .arg(stats.candidateSearchMs, 0, 'f', 0)
                  .arg(stats.candidateDecodeMs, 0, 'f', 0)
                  .arg(stats.subtractionMs, 0, 'f', 0)
                  .arg(stats.syncGateRejects)
                  .arg(stats.ldpcTried)
                  .arg(stats.workerCount)
                  .arg(stats.liveWorkerTarget)
                  .arg(stats.simdBackend.trimmed().isEmpty() ? QStringLiteral("portable") : stats.simdBackend), M3::LogLevel::Detail);

    if (!stats.offline) {
        appendLog(uiText("ft_audio_timeline_log", "%1 audio timeline: blocks %2, boundary splits %3, sequence gaps %4, UTC pre-pad %5, gap %6 samples, overlap %7 samples, max block age %8 ms")
                      .arg(statsModeLabel)
                      .arg(stats.audioBlocksReceived)
                      .arg(stats.audioBoundarySplits)
                      .arg(stats.audioSequenceGaps)
                      .arg(stats.initialUtcPadSamples)
                      .arg(stats.audioGapSamples)
                      .arg(stats.audioOverlapSamples)
                      .arg(stats.maxCaptureQueueLatencyMs, 0, 'f', 1) +
                  QStringLiteral("; generation %1, stale blocks %2, timestamp jumps %3, invalid slots %4")
                      .arg(stats.captureGeneration)
                      .arg(stats.staleCaptureBlocks)
                      .arg(stats.timestampJumps)
                      .arg(stats.invalidSlotsSkipped));
        appendLog(QStringLiteral("FT resources: CPU %1C/%2T, pool %3, targets gate/boundary/OSD %4/%5/%6, GUI latency %7 ms, waterfall %8 ms/q%9 (%10), system CPU %11%")
                      .arg(stats.physicalCores)
                      .arg(stats.logicalProcessors)
                      .arg(stats.poolCapacity)
                      .arg(stats.gateWorkerTarget)
                      .arg(stats.boundaryWorkerTarget)
                      .arg(stats.osdWorkerTarget)
                      .arg(stats.guiFrameMs, 0, 'f', 1)
                      .arg(stats.waterfallFrameMs, 0, 'f', 1)
                      .arg(stats.waterfallQueueRows, 0, 'f', 1)
                      .arg(stats.waterfallGpuBacked ? QStringLiteral("GPU") : QStringLiteral("CPU"))
                      .arg(stats.systemCpuLoadPercent, 0, 'f', 1));
        if (!stats.resourceAdjustment.trimmed().isEmpty() &&
            stats.resourceAdjustment != m_lastFtResourceAdjustment) {
            m_lastFtResourceAdjustment = stats.resourceAdjustment;
            appendLog(QStringLiteral("FT resource policy: ") + stats.resourceAdjustment);
        }
    }

    QString displayDiagUtc = stats.slotUtc.trimmed();
    const int fractionalPos = displayDiagUtc.indexOf(QLatin1Char('.'));
    if (fractionalPos >= 0) {
        displayDiagUtc.truncate(fractionalPos);
    }
    displayDiagUtc.remove(QLatin1Char(':'));
    const QString displayDiagSlotKey = statsModeName + QLatin1Char('|') + displayDiagUtc;
    if (m_ftDisplayDiagSlotKey == displayDiagSlotKey) {
        appendLog(QStringLiteral("%1 display diagnostic: slot %2, decoder decodes %3, decodeReady signals %4, rows inserted %5, duplicate/update %6, blacklisted %7, table rows %8→%9")
                      .arg(statsModeLabel)
                      .arg(stats.slotUtc.trimmed().isEmpty() ? QStringLiteral("--") : stats.slotUtc.trimmed())
                      .arg(stats.decodeCount)
                      .arg(m_ftDisplayDiagDecodeSignals)
                      .arg(m_ftDisplayDiagRowsInserted)
                      .arg(m_ftDisplayDiagRowsUpdated)
                      .arg(m_ftDisplayDiagBlacklisted)
                      .arg(m_ftDisplayDiagRowsBefore)
                      .arg(m_ftDisplayDiagRowsAfter), M3::LogLevel::Detail);
        if (stats.decodeCount > 0 &&
            m_ftDisplayDiagDecodeSignals > 0 &&
            (m_ftDisplayDiagRowsInserted + m_ftDisplayDiagRowsUpdated) <= 0) {
            appendLog(QStringLiteral("WARNING: %1 decoder produced valid messages but no visible decode table row/action was registered for this slot; check UI filters, table rendering and row-height/font settings.")
                          .arg(statsModeLabel));
        }
    }

    if (statsModeLabel == QStringLiteral("FT4") && !stats.offline && stats.totalMs > 800.0) {
        appendLog(QStringLiteral("WARNING: FT4 live decode took %1 ms; target is <800 ms on this path. Check CPU load and live decode depth.")
                      .arg(stats.totalMs, 0, 'f', 0));
    }

    if (stats.osdGf2Tried > 0 || stats.osdGf2Recovered > 0) {
        appendLog(QStringLiteral("FT OSD GF2 lab: tried %1, recovered %2, rank-fail %3, pivot-skip %4, order0/1/2 %5/%6/%7, post-CRC reject %8, budget-skip %9, %10 ms")
                      .arg(stats.osdGf2Tried)
                      .arg(stats.osdGf2Recovered)
                      .arg(stats.osdGf2RankFails)
                      .arg(stats.osdGf2PivotSkips)
                      .arg(stats.osdGf2Order0Hits)
                      .arg(stats.osdGf2Order1Hits)
                      .arg(stats.osdGf2Order2Hits)
                      .arg(stats.osdGf2PostCrcRejects)
                      .arg(stats.osdGf2BudgetSkips)
                      .arg(stats.osdGf2TotalMs, 0, 'f', 1));
    }

    if (stats.sumProductAttempts > 0 || stats.coherentMetricAttempts > 0 ||
        stats.bucketRescueCandidates > 0) {
        appendLog(uiText("ft_wideband_recovery",
                         "FT wideband recovery: SPA recovered/attempted %1/%2, coherent recovered/attempted %3/%4, bucket rescue decoded/candidates %5/%6")
                      .arg(stats.sumProductDecodes)
                      .arg(stats.sumProductAttempts)
                      .arg(stats.coherentMetricDecodes)
                      .arg(stats.coherentMetricAttempts)
                      .arg(stats.bucketRescueDecodes)
                      .arg(stats.bucketRescueCandidates));
    }

    if (!stats.offline && !m_ft8RecentLiveDecodeMs.isEmpty()) {
        appendLog(QStringLiteral("%1 live decode rolling: last %2 slot(s), avg %3 ms, max %4 ms")
                      .arg(statsModeLabel)
                      .arg(m_ft8RecentLiveDecodeMs.size())
                      .arg(liveAvgMs, 0, 'f', 0)
                      .arg(liveMaxMs, 0, 'f', 0));
    }

    // A live decode of 1-2 s is normal on a busy band.  Warn only when it
    // takes a fifth of the period (FT8 3 s, FT4 1.5 s): then a reply in the
    // next period may start late.  At most once in ten minutes.
    const double slowLimitMs = qMax(1500.0, Ft8Mode::profileForMode(statsModeName).slotMs / 5.0);
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    if (!stats.offline && stats.totalMs > slowLimitMs &&
        (m_ftSlowDecodeWarnedMs == 0 || nowMs - m_ftSlowDecodeWarnedMs >= 10 * 60 * 1000)) {
        m_ftSlowDecodeWarnedMs = nowMs;
        appendLog(uiText("ft_decode_warning_reply_risk",
                         "WARNING: the FT live decode took %1 ms, so a reply in the next period may start late. Check the CPU load (shown at most every 10 minutes).")
                      .arg(stats.totalMs, 0, 'f', 0));
    }

    if (stats.timeBudgetHit && !stats.earlyStopReason.trimmed().isEmpty()) {
        appendLog(QStringLiteral("FT decode profiler: ") + stats.earlyStopReason.trimmed());
    }

    updateFt8DecodePerformanceUi();
}

void MainWindow::handleFt8NtpStatus(bool synced, const QString &statusText)
{
    m_ft8NtpSynced = synced;
    m_ft8NtpStatusText = statusText;
    if (m_ntpClient != nullptr) {
        m_ft8NtpServers = m_ntpClient->lastServerCount();
        m_ft8NtpRttMs = m_ntpClient->lastRttMs();
        m_ft8NtpLastSyncUtc = m_ntpClient->lastSyncUtc();
    }
    updateFt8DecodePerformanceUi();
}

void MainWindow::handleFt8NtpOffset(double offsetMs)
{
    m_ft8NtpOffsetMs = offsetMs;
    if (m_ntpClient != nullptr) {
        m_ft8NtpSynced = m_ntpClient->isSynced();
        m_ft8NtpStatusText = m_ntpClient->lastStatusText();
        m_ft8NtpServers = m_ntpClient->lastServerCount();
        m_ft8NtpRttMs = m_ntpClient->lastRttMs();
        m_ft8NtpLastSyncUtc = m_ntpClient->lastSyncUtc();
    }
    updateFt8DecodePerformanceUi();
}

void MainWindow::updateFt8DecodePerformanceUi()
{
    if (m_grpFt8DecodePerformance != nullptr) {
        m_grpFt8DecodePerformance->setTitle(QString());
    }
    if (m_lblFt8DecodePerformance == nullptr) {
        return;
    }

    // NtpClient is asynchronous.  Never invoke timedatectl/ntpq/w32tm from
    // this GUI/audio status path: their process timeout previously stalled
    // live capture for up to 1.8 seconds.
    const QString systemClockState = m_ft8NtpSynced
        ? QStringLiteral("synced")
        : QStringLiteral("unknown");
    QString ntpState = m_ft8NtpStatusText.trimmed().isEmpty()
        ? systemClockState
        : m_ft8NtpStatusText.trimmed();
    bool effectiveTimeOk = m_ft8NtpSynced;
    if (!m_ft8NtpSynced && systemClockState == QStringLiteral("synced")) {
        effectiveTimeOk = true;
        if (ntpState.contains(QStringLiteral("no UDP response"), Qt::CaseInsensitive) ||
            ntpState.contains(QStringLiteral("no response"), Qt::CaseInsensitive) ||
            ntpState.contains(QStringLiteral("no reply"), Qt::CaseInsensitive) ||
            ntpState.contains(QStringLiteral("trying next"), Qt::CaseInsensitive)) {
            ntpState = uiText("ft8_diag_ntp_udp_blocked_system_ok", "System clock synced; UDP NTP still retrying");
        }
    }
    const double rxPpm = m_settings.audioRxClockPpm;

    double avgDt = 0.0;
    for (double dt : m_ft8RecentDtSeconds) {
        avgDt += dt;
    }
    if (!m_ft8RecentDtSeconds.isEmpty()) {
        avgDt /= static_cast<double>(m_ft8RecentDtSeconds.size());
    }
    const double dtCorrectionMs = -avgDt * 1000.0;

    QStringList lastDt;
    const int firstDt = qMax(0, m_ft8RecentDtSeconds.size() - 6);
    for (int i = firstDt; i < m_ft8RecentDtSeconds.size(); ++i) {
        lastDt << QString::number(m_ft8RecentDtSeconds.at(i), 'f', 2);
    }

    QString convergence = uiText("ft8_diag_waiting", "WAITING");
    if (m_ft8RecentDtSeconds.size() >= 5 && qAbs(avgDt) <= 0.35) {
        convergence = uiText("ft8_diag_locked", "LOCKED");
    } else if (m_ft8RecentDtSeconds.size() >= 3) {
        convergence = uiText("ft8_diag_tracking", "TRACKING");
    }

    double liveAvgForWarningMs = 0.0;
    for (double value : m_ft8RecentLiveDecodeMs) {
        liveAvgForWarningMs += value;
    }
    if (!m_ft8RecentLiveDecodeMs.isEmpty()) {
        liveAvgForWarningMs /= static_cast<double>(m_ft8RecentLiveDecodeMs.size());
    }

    QString warning = uiText("ft8_diag_none", "None");
    if (!effectiveTimeOk && systemClockState == QStringLiteral("not synced")) {
        warning = uiText("ft8_diag_warning_clock", "System clock is not NTP-synchronized");
    } else if (!effectiveTimeOk && systemClockState == QStringLiteral("unknown")) {
        warning = uiText("ft8_diag_warning_ntp_unknown", "NTP status unknown; verify PC clock before FT8");
    } else if (!m_ft8RecentLiveDecodeMs.isEmpty() && liveAvgForWarningMs > 1000.0) {
        warning = uiText("ft8_diag_warning_live_slow", "Unified live decode average is above 1 s; check CPU load on slow PCs");
    } else if (m_haveFt8PerfStats && m_lastFt8PerfStats.totalMs > 9000.0) {
        warning = uiText("ft8_diag_warning_slow", "Decode is close to the next FT8 slot");
    } else if (qAbs(avgDt) > 1.0 && m_ft8RecentDtSeconds.size() >= 3) {
        warning = uiText("ft8_diag_warning_dt", "Average DT is large; check PC clock or audio timing");
    }

    const QString latencyText = m_haveFt8PerfStats
        ? QStringLiteral("%1 ms").arg(m_lastFt8PerfStats.totalMs, 0, 'f', 0)
        : QStringLiteral("--");
    const QString accentColour = M3Ui::themeColor(M3Ui::ThemeColorRole::Accent).name();
    const QString latencyColour = (m_haveFt8PerfStats && m_lastFt8PerfStats.totalMs > 3000.0)
        ? M3Ui::themeColor(M3Ui::ThemeColorRole::Negative).name()
        : accentColour;

    double liveAvgMs = 0.0;
    double liveMaxMs = 0.0;
    for (double value : m_ft8RecentLiveDecodeMs) {
        liveAvgMs += value;
        liveMaxMs = qMax(liveMaxMs, value);
    }
    if (!m_ft8RecentLiveDecodeMs.isEmpty()) {
        liveAvgMs /= static_cast<double>(m_ft8RecentLiveDecodeMs.size());
    }
    const QString liveAvgText = m_ft8RecentLiveDecodeMs.isEmpty()
        ? QStringLiteral("--")
        : QStringLiteral("%1 ms").arg(liveAvgMs, 0, 'f', 0);
    const QString liveMaxText = m_ft8RecentLiveDecodeMs.isEmpty()
        ? QStringLiteral("--")
        : QStringLiteral("%1 ms").arg(liveMaxMs, 0, 'f', 0);
    const QString phaseText = (m_haveFt8PerfStats && !m_lastFt8PerfStats.phase.trimmed().isEmpty())
        ? m_lastFt8PerfStats.phase.trimmed()
        : QStringLiteral("--");

    QString html;
    QTextStream out(&html);
    auto row = [&out](const QString &label, const QString &value) {
        out << "<tr><td>" << htmlEscaped(label) << ":</td><td>" << value << "</td></tr>";
    };

    out << "<div style='font-family:monospace;'>";
    out << "<table width='100%' cellspacing='3' cellpadding='1'>";

    out << "<tr><td colspan='2'><b>" << htmlEscaped(uiText("ft8_diag_decode_timing", "Decode timing")) << "</b></td></tr>";
    row(uiText("ft8_diag_avg_dt", "Avg DT"),
        QStringLiteral("<span style='color:%1;'>%2 s</span>").arg(accentColour).arg(avgDt, 0, 'f', 3));
    row(uiText("ft8_diag_dt_correction", "DT correction"),
        htmlEscaped(QStringLiteral("%1 ms").arg(dtCorrectionMs, 0, 'f', 1)));
    row(uiText("ft8_decode_perf_decodes", "Decodes used"),
        htmlEscaped(QString::number(m_ft8RecentDtSeconds.size())));
    row(uiText("ft8_decode_perf_total", "Decode latency"),
        QStringLiteral("<span style='color:%1;'>%2</span>").arg(latencyColour, htmlEscaped(latencyText)));
    row(uiText("ft8_decode_perf_phase", "Last phase"),
        htmlEscaped(phaseText));
    row(uiText("ft8_decode_perf_live_avg", "Live avg 10"),
        htmlEscaped(liveAvgText));
    row(uiText("ft8_decode_perf_live_max", "Live max 10"),
        htmlEscaped(liveMaxText));
    row(uiText("ft8_diag_last_dts", "Last DTs"),
        htmlEscaped(lastDt.isEmpty() ? QStringLiteral("--") : lastDt.join(QStringLiteral(", "))));
    row(uiText("ft8_diag_convergence", "Convergence"),
        QStringLiteral("<span style='color:%1; font-weight:bold;'>%2</span>").arg(accentColour, htmlEscaped(convergence)));
    row(uiText("ft8_diag_sc_drift_comp", "SC drift comp"),
        htmlEscaped(QStringLiteral("%1 ppm").arg(rxPpm, 0, 'f', 1)));

    row(uiText("ft8_diag_warning", "Warning"),
        QStringLiteral("<span style='color:%1;'>%2</span>").arg(ft8StatusColour(warning), htmlEscaped(warning)));
    out << "</table></div>";

    m_lblFt8DecodePerformance->setText(html);
}

void MainWindow::updateFt8TxPeriodButton()
{
    if (m_btnFt8TxPeriod == nullptr || m_radioFt8TxSecond == nullptr) return;
    // Name the slot and when it starts, so the button reads as a slot switch:
    // FT8 slot 1 at :00/:30, slot 2 at :15/:45; FT4 even/odd 7.5-s periods.
    const bool second = m_radioFt8TxSecond->isChecked();
    const bool ft4 = ui != nullptr && ui->cmbMode != nullptr &&
                     Ft8Mode::profileForMode(ui->cmbMode->currentText()).slotMs < 15000;
    const QString when = ft4 ? (second ? uiText("ft_slot_odd", "odd") : uiText("ft_slot_even", "even"))
                             : (second ? QStringLiteral(":15/:45") : QStringLiteral(":00/:30"));
    // Short label in the transport bar (P-31); slot number and start times in the tooltip.
    m_btnFt8TxPeriod->setText(second ? uiText("ft_tx_second_short", "TX II") : uiText("ft_tx_first_short", "TX I"));
    m_btnFt8TxPeriod->setToolTip(uiText("ft_tx_slot_button", "TX slot %1 · %2").arg(second ? 2 : 1).arg(when) + QStringLiteral("\n") +
        uiText("ft_tx_slot_tooltip",
        "Selects the slot you transmit in. FT8: slot 1 starts at :00 and :30, slot 2 at :15 and :45. FT4: slot 1 is the even, slot 2 the odd 7.5-s period. Click to switch. When you answer a station, MM switches to the slot opposite to it."));
}

// Enable state of the FT controls.  It depends on the armed TX as well as
// on RX/TX, so the sequencer refreshes it too: otherwise controls disabled
// while a CQ was armed (band, TX slot, frequencies) stayed disabled after
// the operator stopped CQ retry until the next RX/TX change.
void MainWindow::updateFt8ControlStates()
{
    if (m_spinFt8RxFreq == nullptr) return;
    const bool configurable = !m_txRunning && !m_offlineAnalysisActive;
    {
        const bool ft8Pending = m_ft8PendingTxArmed;
        const bool ft8TuneActive = m_pendingFt8TxPlan.tune ||
                                   (m_ftSession.lastTxPlan.tune && (m_txRunning || m_ftTxWorkerRunning)) ||
                                   (m_pendingFt8PttKeyed && !m_txRunning && !m_ftTxWorkerRunning);
        m_spinFt8RxFreq->setEnabled(configurable && !ft8Pending);
        m_spinFt8TxFreq->setEnabled(configurable && !ft8Pending);
        if (m_editFt8DxCall != nullptr) m_editFt8DxCall->setEnabled(!m_offlineAnalysisActive && !ft8Pending);
        if (m_editFt8DxGrid != nullptr) m_editFt8DxGrid->setEnabled(!m_offlineAnalysisActive && !ft8Pending);
        if (m_cmbFt8Band != nullptr) m_cmbFt8Band->setEnabled(!m_offlineAnalysisActive && !ft8Pending);
        if (m_chkFt8HoldTxFreq != nullptr) m_chkFt8HoldTxFreq->setEnabled(!m_offlineAnalysisActive && !ft8Pending);
        if (m_cmbFt8TxStrategy != nullptr) m_cmbFt8TxStrategy->setEnabled(!m_offlineAnalysisActive && !ft8Pending);
        if (m_radioFt8TxFirst != nullptr) m_radioFt8TxFirst->setEnabled(!m_txRunning && !m_offlineAnalysisActive && !ft8Pending);
        if (m_radioFt8TxSecond != nullptr) m_radioFt8TxSecond->setEnabled(!m_txRunning && !m_offlineAnalysisActive && !ft8Pending);
        if (m_btnFt8TxPeriod != nullptr) m_btnFt8TxPeriod->setEnabled(!m_txRunning && !m_offlineAnalysisActive && !ft8Pending);
        if (m_btnFt8ClearDx != nullptr) m_btnFt8ClearDx->setEnabled(!m_offlineAnalysisActive);
        if (m_btnFt8GenerateStd != nullptr) m_btnFt8GenerateStd->setEnabled(!m_offlineAnalysisActive && !ft8Pending);
        if (m_cmbFtCqTarget != nullptr) m_cmbFtCqTarget->setEnabled(!m_offlineAnalysisActive && !ft8Pending && !m_txRunning);
        if (m_btnFt8Rx != nullptr) m_btnFt8Rx->setEnabled(!m_txRunning && !m_offlineAnalysisActive && !ft8Pending);
        if (m_btnFt8Tx != nullptr) m_btnFt8Tx->setEnabled(!m_txRunning && !m_offlineAnalysisActive && !ft8Pending);
        // P-31: the visible TX button is the transport bar's; refresh it with the FT state (armed message, TX).
        if (ui != nullptr && ui->btnTxTone != nullptr) ui->btnTxTone->setEnabled(true);   // Stop: always usable
        if (m_btnFt8Stop != nullptr) m_btnFt8Stop->setEnabled((m_rxRunning || m_txRunning || ft8Pending || ft8TuneActive || m_ftSession.cqRepeatActive || m_ftSession.qsoActive) && !m_offlineAnalysisActive);
        updateTuneButton();   // the Tune button beside the frequency display
        if (m_chkFt8AutoSeq != nullptr) m_chkFt8AutoSeq->setEnabled(!m_offlineAnalysisActive);
        if (m_chkFt8CqRepeat != nullptr) m_chkFt8CqRepeat->setEnabled(!m_offlineAnalysisActive);
        if (m_chkFt8AutoLog != nullptr) m_chkFt8AutoLog->setEnabled(!m_offlineAnalysisActive);
        if (m_chkFt8FullAutoQso != nullptr) m_chkFt8FullAutoQso->setEnabled(!m_offlineAnalysisActive && m_ft8AutoModeEnabled);
        if (m_btnFt8AutoQso != nullptr) m_btnFt8AutoQso->setEnabled(!m_offlineAnalysisActive && m_ft8AutoModeEnabled);
        if (m_spinFt8CqTimeoutMin != nullptr) m_spinFt8CqTimeoutMin->setEnabled(!m_offlineAnalysisActive);
        if (m_spinFt8NoResponseLimit != nullptr) m_spinFt8NoResponseLimit->setEnabled(!m_offlineAnalysisActive);
        if (m_btnFt8AnalyzeWav != nullptr) m_btnFt8AnalyzeWav->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
        if (m_btnFtDecodeAnalyzeWav != nullptr) m_btnFtDecodeAnalyzeWav->setEnabled(!m_txRunning && !m_offlineAnalysisActive);
    }
}

void MainWindow::startFt8RxShell()
{
    applyFt8Settings();
    const QString modeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    const Ft8Mode::Profile profile = Ft8Mode::profileForMode(modeName);

    // Load the DXCC/prefix database before opening the timed FT capture. Its
    // first lazy construction can take close to one second on Windows and used
    // to consume the only manual-selection interval before the opposite slot.
    (void) CtyCountryFile::instance().isLoaded();

    if (!profile.interoperableCoreAvailable) {
        appendLog(QString("%1 RX not started: %2").arg(profile.shortLabel, profile.note));
        QMessageBox::information(this,
                                 profile.shortLabel + QStringLiteral(" RX"),
                                 profile.note + QStringLiteral("\n\nOnly FT8 and FT4 have active interoperable cores in this build."));
        return;
    }

    if (m_ft8RxDecoder != nullptr) {
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setModeName", Qt::QueuedConnection, Q_ARG(QString, profile.modeName));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "reset", Qt::QueuedConnection);
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setRxMarkerHz", Qt::QueuedConnection, Q_ARG(int, m_spinFt8RxFreq != nullptr ? m_spinFt8RxFreq->value() : m_settings.ft8RxFrequencyHz));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setMyCall", Qt::QueuedConnection, Q_ARG(QString, stationCallsign()));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setDxCall", Qt::QueuedConnection, Q_ARG(QString, m_editFt8DxCall != nullptr ? m_editFt8DxCall->text() : m_settings.ft8DxCallsign));
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setQsoDeadlineActive", Qt::QueuedConnection, Q_ARG(bool, m_ftSession.qsoActive));
    }
    appendLog(QString("%1 RX decoder started: whole-passband multi-decode, UTC %2 s slots, Costas candidates, LDPC/CRC decoding, CQ/reply waterfall callouts.")
                  .arg(profile.shortLabel)
                  .arg(static_cast<double>(profile.slotMs) / 1000.0, 0, 'f', profile.slotMs % 1000 == 0 ? 0 : 2));
    if (!m_rxRunning) {
        startRx();
    }
}

void MainWindow::openFtWavFile()
{
    if (!Ft8Mode::isFamilyMode(ui->cmbMode->currentText())) {
        QMessageBox::information(this,
                                 uiText("ft_wav_analysis", "FT WAV analysis"),
                                 uiText("ft_wav_select_ft_mode", "Select FT8 or FT4 before analyzing an FT WAV file."));
        return;
    }

    if (!prepareForOfflineAnalysis(uiText("ft_wav_analysis", "FT WAV analysis"))) {
        return;
    }

    const QString fileName = QFileDialog::getOpenFileName(
        this,
        uiText("ft_open_wav", "Open FT8/FT4 WAV test file"),
        QDir::homePath(),
        uiText("wav_audio_filter", "WAV audio (*.wav *.wave);;All files (*)")
        );

    if (fileName.isEmpty()) {
        m_offlineAnalysisActive = false;
        setReceiverRunning(false);
        return;
    }

    clearFt8DecodeList();
    resetDspEngine();
    if (m_waterfallWidget != nullptr) {
        m_waterfallWidget->clear();
    }
    m_waterfallHistoryMode.clear();   // WAV content: the next live RX starts empty

    applyFt8Settings();
    ui->lblAudioLevelDb->setText(QStringLiteral("WAV"));
    ui->lblEstimatedFrequency->setText(uiText("frequency_idle", "Freq: -- Hz"));
    ui->lblAppStatus->setText(uiText("ft_wav_analysis", "FT WAV analysis"));
    const Ft8Mode::Profile wavProfile = Ft8Mode::profileForMode(ui->cmbMode->currentText());
    QString wavDecodeMode = QStringLiteral("Unified adaptive");
    m_settings.ft8LiveDecodeDepth = QStringLiteral("adaptive");
    m_settings.ft8DeepDecode = true;
    m_settings.ft8DspPlusDecode = true;
    Q_UNUSED(wavProfile);
    appendLog(QStringLiteral("FT WAV analysis: %1 (%2, %3 decode)")
                  .arg(fileName)
                  .arg(ui->cmbMode->currentText())
                  .arg(wavDecodeMode));
    appendLog(QStringLiteral("FT WAV analysis is RX-only: PTT, slot scheduler and TX worker are not armed."));

    // No global WAV/audio fingerprint priming is used.
    if (m_ft8RxDecoder != nullptr) {
        QMetaObject::invokeMethod(m_ft8RxDecoder,
                                  "analyzeAudioFile",
                                  Qt::QueuedConnection,
                                  Q_ARG(QString, fileName));
    } else {
        m_offlineAnalysisActive = false;
        setReceiverRunning(false);
    }
}

void MainWindow::handleFtOfflineAnalysisFinished(const QString &filePath, bool ok, int decodeCount, const QString &message)
{
    Q_UNUSED(decodeCount)
    m_offlineAnalysisActive = false;
    setReceiverRunning(false);
    ui->lblAppStatus->setText(ok ? uiText("ready", "Ready") : uiText("ft_wav_failed", "FT WAV failed"));

    if (ok) {
        appendLog(QStringLiteral("FT WAV analysis completed: %1 — %2").arg(filePath, message));
    } else {
        appendLog(QStringLiteral("FT WAV analysis failed: %1 — %2").arg(filePath, message));
        QMessageBox::warning(this,
                             uiText("ft_wav_failed", "FT WAV analysis failed"),
                             message);
    }
}
