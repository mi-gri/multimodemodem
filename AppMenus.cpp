// Menus and dialogs of MainWindow: menu bar, help, About, runtime log.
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
#include "widgets/QuickButtonBar.h"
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
#include <QScopedPointer>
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
#include <QMenuBar>
#include <QResizeEvent>
#include <QLayout>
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

// ---------------------------------------------------------------------------
// Menu bar: File | Mode | Station | Operation | Filter | Decode | View | Tools | Help,
// plus an always visible Auto mode switch in the corner.  The pages of the
// unified Settings window are reachable directly from the menus (F2 still opens
// the whole window).
namespace {
// The menu bar sizes its corner widget only when it is resized itself: a longer content (pause reason, bold stage) was
// cut off at the right window edge. This one follows every change of its content.
class MenuBarCorner : public QWidget
{
public:
    explicit MenuBarCorner(QMenuBar *bar) : QWidget(bar), m_bar(bar) {}

protected:
    bool event(QEvent *event) override
    {
        const bool handled = QWidget::event(event);
        if (event->type() == QEvent::LayoutRequest && layout() != nullptr && m_bar->isVisible() && size().width() != sizeHint().width()) {
            QResizeEvent resized(m_bar->size(), m_bar->size());
            QCoreApplication::sendEvent(m_bar, &resized);
        }
        if ((event->type() == QEvent::LayoutRequest || event->type() == QEvent::Resize) && layout() != nullptr)
            layout()->setGeometry(rect());
        return handled;
    }

private:
    QMenuBar *m_bar;
};
} // namespace

void MainWindow::rebuildMenuBar()
{
    if (m_menuStation != nullptr || ui == nullptr || ui->menubar == nullptr) return;
    QMenuBar *bar = ui->menubar;
    const auto newMenu = [this]() {
        auto *menu = new QMenu(this);
        hardenPopupMenuForFullscreen(menu);
        menu->setToolTipsVisible(true);
        return menu;
    };
    m_menuStation = newMenu();
    m_menuOperation = newMenu();
    m_menuView = newMenu();
    m_menuTools = newMenu();
    using Page = AppSettingsDialog::InitialPage;
    const auto addPage = [this](QMenu *menu, const QString &id, Page page) {
        QAction *action = menu->addAction(QString());
        m_menuActions.insert(id, action);
        connect(action, &QAction::triggered, this, [this, page]() { showAppSettingsDialogPage(page); });
    };
    addPage(m_menuStation, QStringLiteral("user_qth"), Page::UserQthMacros);
    addPage(m_menuStation, QStringLiteral("audio_cat"), Page::AudioPtt);
    addPage(m_menuStation, QStringLiteral("rotator"), Page::Rotator);
    addPage(m_menuStation, QStringLiteral("calibration"), Page::SoundCardCalibration);
    addPage(m_menuStation, QStringLiteral("logbook"), Page::Logbook);
    m_menuStation->addSeparator();
    if (m_actionAppSettings != nullptr) {
        bar->removeAction(m_actionAppSettings);
        m_menuStation->addAction(m_actionAppSettings);   // F2: the whole Settings window
    }
    addPage(m_menuOperation, QStringLiteral("bands"), Page::Bands);
    addPage(m_menuOperation, QStringLiteral("frequencies"), Page::Frequencies);
    addPage(m_menuOperation, QStringLiteral("scheduler"), Page::Scheduler);
    if (M3Profile::isEmcomm()) m_menuActions.value(QStringLiteral("scheduler"))->setVisible(false);
    m_menuOperation->addSeparator();
    m_actAutoMode = m_menuOperation->addAction(QString());
    m_actAutoMode->setCheckable(true);
    connect(m_actAutoMode, &QAction::triggered, this, [this](bool on) { setAutoTxAllowedFromUi(on); });
    if (m_menuDecode != nullptr) {
        m_menuDecode->addSeparator();
        addPage(m_menuDecode, QStringLiteral("ft_decoder"), Page::FtDecoder);
    }
    addPage(m_menuView, QStringLiteral("display"), Page::Display);
    // P-31: compact layout, the same areas with less space (smaller font, lower displays and buttons).
    m_actCompactLayout = m_menuView->addAction(QString());
    m_actCompactLayout->setCheckable(true);
    m_actCompactLayout->setChecked(QSettings(AppSettings::settingsFilePath(), QSettings::IniFormat)
                                       .value(QStringLiteral("UI/compactLayout"), false).toBool());
    connect(m_actCompactLayout, &QAction::toggled, this, [this](bool on) {
        QSettings(AppSettings::settingsFilePath(), QSettings::IniFormat).setValue(QStringLiteral("UI/compactLayout"), on);
        applyCompactLayout(on);
    });
    if (m_actCompactLayout->isChecked()) applyCompactLayout(true);
    if (m_menuLanguage != nullptr) {
        bar->removeAction(m_menuLanguage->menuAction());
        m_menuView->addMenu(m_menuLanguage);
    }
    addPage(m_menuTools, QStringLiteral("diagnostics"), Page::Diagnostics);
    // Runtime log and country-file update belong to the tools, not to Help.
    for (QAction *action : {m_actionRuntimeLog, m_actionCtyUpdate}) {
        if (action == nullptr) continue;
        if (ui->menuHelp != nullptr) ui->menuHelp->removeAction(action);
        m_menuTools->addAction(action);
    }

    m_menuAutomodes = newMenu();
    buildAutomodesMenu();   // Auto mode + stage choice; the dialog follows below
    // New order.
    const QList<QAction *> old = bar->actions();
    for (QAction *action : old) bar->removeAction(action);
    for (QMenu *menu : {ui->menuFile, m_menuMode, m_menuStation, m_menuOperation, m_menuAutomodes, m_menuFilter, m_menuDecode,
                        m_menuView, m_menuTools, ui->menuHelp}) {
        if (menu != nullptr) bar->addMenu(menu);
    }
    if (M3Profile::isEmcomm() && m_menuAutomodes != nullptr) {   // P-51: no Automodes; its shortcuts (Ctrl+1 ...) are off too
        for (QAction *action : m_menuAutomodes->actions()) { action->setEnabled(false); action->setVisible(false); }
        m_menuAutomodes->menuAction()->setVisible(false);
    }

    // TX design 16.12.: the TX stage selector (Manual TX / Auto 1 ...) replaces the Auto button; shown only with Auto TX
    // allowed in Settings. An Auto stage: orange background, readable in light and dark themes.
    m_txStageCorner = new MenuBarCorner(bar);
    m_txStageCorner->setObjectName(QStringLiteral("txStageCorner"));
    auto *cornerLayout = new QHBoxLayout(m_txStageCorner);
    cornerLayout->setContentsMargins(0, 0, 4, 0);
    cornerLayout->setSpacing(6);
    m_lblTxStageReason = new QLabel(m_txStageCorner);
    m_lblTxStageReason->setObjectName(QStringLiteral("txStageReason"));
    M3Ui::setSemanticRole(m_lblTxStageReason, QStringLiteral("muted"));
    m_lblTxStageReason->setMaximumWidth(260);
    m_cmbTxStage = new QComboBox(m_txStageCorner);
    m_cmbTxStage->setObjectName(QStringLiteral("txStage"));
    m_cmbTxStage->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    // B 20.12.: with an Auto stage the open list took over the field's dark text and bold font (unreadable on a dark
    // theme), and the list opened centred on the current entry at the top of the screen (cut off, scroll arrows).
    // The list now drops below the field (combobox-popup: 0) in the normal colours.
    m_cmbTxStage->setStyleSheet(QStringLiteral(
        "QComboBox#txStage { padding: 2px 8px; border-radius: 4px; combobox-popup: 0; }"
        "QComboBox#txStage[autoActive=\"true\"] { background-color: #F28C00; color: #1A1A1A; font-weight: bold; }"));
    m_cmbTxStage->setMaxVisibleItems(8);
    // The list draws with its own delegate, palette and font (the combo's delegate took the field's colours).
    m_cmbTxStage->setItemDelegate(new QStyledItemDelegate(m_cmbTxStage));
    m_cmbTxStage->view()->setStyleSheet(QStringLiteral(
        "QAbstractItemView { background-color: palette(base); color: palette(text); font-weight: normal;"
        " selection-background-color: palette(highlight); selection-color: palette(highlighted-text); }"));
    if (QWidget *frame = m_cmbTxStage->view()->parentWidget())
        frame->setStyleSheet(QStringLiteral("background-color: palette(base); border: 1px solid palette(mid);"));
    // activated: only an operator choice selects a stage (programmatic index changes never do).
    connect(m_cmbTxStage, QOverload<int>::of(&QComboBox::activated), this,
            [this](int idx) { applyTxStageFromUser(m_cmbTxStage->itemData(idx).toInt()); });
    if (!M3Profile::isStandard()) {
        auto *profile = new QLabel(M3Profile::isEmcomm() ? QStringLiteral("EMCOMM-Mode") : QStringLiteral("CB"), m_txStageCorner);
        profile->setObjectName(QStringLiteral("profileLabel"));
        profile->setStyleSheet(M3Profile::isEmcomm()
            ? QStringLiteral("QLabel { background-color: #ff9800; color: #000000; font-weight: bold; padding: 2px 12px; border-radius: 3px; }")
            : QStringLiteral("QLabel { background-color: #1565c0; color: #ffffff; font-weight: bold; padding: 2px 10px; border-radius: 3px; }"));
        cornerLayout->addWidget(profile);
    }
    cornerLayout->addWidget(m_lblTxStageReason);
    cornerLayout->addWidget(m_cmbTxStage);
    bar->setCornerWidget(m_txStageCorner, Qt::TopRightCorner);
    m_txStageComboKey.clear();
    syncTxStageUi();
    retranslateMenuBar();
    syncAutoModeUi();
    buildAutomodesDialog();
    // Selection fields (band, frequency, mode ...) never change on the mouse
    // wheel: scrolling over them moved the rig (accidental QSY).
    for (QComboBox *combo : findChildren<QComboBox *>()) combo->installEventFilter(this);
    if (m_quickBandRow != nullptr) m_quickBandRow->installEventFilter(this);
}

void MainWindow::retranslateMenuBar()
{
    if (m_menuStation == nullptr) return;
    m_menuStation->setTitle(uiText("menu_station", "Station"));
    m_menuOperation->setTitle(uiText("menu_operation", "Operation"));
    m_menuView->setTitle(uiText("menu_view", "View"));
    m_menuTools->setTitle(uiText("menu_tools", "Tools"));
    if (m_menuDecode != nullptr) m_menuDecode->setTitle(uiText("menu_decode", "Decode"));
    if (m_menuFilter != nullptr) m_menuFilter->setTitle(uiText("ft_filter", "Filter"));
    const auto set = [this](const char *id, const QString &text) {
        if (QAction *action = m_menuActions.value(QString::fromLatin1(id))) action->setText(text);
    };
    set("user_qth", uiText("mi_user_qth", "User / QTH / Macros …"));
    set("audio_cat", uiText("mi_audio_cat", "Audio / PTT / CAT …"));
    set("rotator", uiText("mi_rotator", "Rotator …"));
    set("calibration", uiText("mi_calibration", "Soundcard calibration …"));
    set("logbook", uiText("mi_logbook", "Logbook …"));
    set("bands", uiText("mi_bands", "Bands …"));
    set("frequencies", uiText("mi_frequencies", "Frequencies …"));
    set("scheduler", uiText("mi_scheduler", "Scheduler (QSY plan) …"));
    set("ft_decoder", uiText("mi_ft_decoder", "FT8 / FT4 decoder options …"));
    set("display", uiText("mi_display", "Display / FT colours …"));
    if (m_actCompactLayout != nullptr) {
        m_actCompactLayout->setText(uiText("mi_compact_layout", "Compact layout"));
        m_actCompactLayout->setToolTip(uiText("mi_compact_layout_tooltip", "Same areas and controls with less space: smaller text, lower displays and buttons, frequency details folded."));
    }
    set("diagnostics", uiText("mi_diagnostics", "Diagnostics …"));
    if (m_actAutoMode != nullptr) m_actAutoMode->setText(uiText("mi_auto_tx_allowed", "Allow Auto TX"));
    refreshAutomodesDialog();
    if (m_actionAppSettings != nullptr) m_actionAppSettings->setText(uiText("mi_all_settings", "All settings …"));
    m_txStageComboKey.clear();   // item texts in the new language
    syncTxStageUi();
}

void MainWindow::enterWhatsThisMode()
{
    QWhatsThis::enterWhatsThisMode();
}

void MainWindow::showOnlineHelp()
{
    HelpDialog dialog(this);
    applyUiLanguageToObjectTree(&dialog);
    dialog.exec();
}

void MainWindow::showAboutM3()
{
    QDialog dialog(this);
    dialog.setWindowTitle(uiText("action.about", "About MM"));
    dialog.resize(580, 400);
    dialog.setMinimumSize(520, 320);

    QVBoxLayout *outer = new QVBoxLayout(&dialog);
    outer->setContentsMargins(18, 18, 18, 18);
    outer->setSpacing(12);

    QHBoxLayout *header = new QHBoxLayout();
    header->setSpacing(14);

    QLabel *icon = new QLabel(&dialog);
    icon->setPixmap(M3AppIcon::icon().pixmap(48, 48));
    icon->setFixedSize(54, 54);
    header->addWidget(icon, 0, Qt::AlignTop);

    const auto line = [](const QString &label, const QString &text) {
        return QStringLiteral("<b>%1</b> %2").arg(label.toHtmlEscaped(), text.toHtmlEscaped());
    };
    QLabel *title = new QLabel(QStringLiteral("<b>%1 (%2) %3</b><br>%4<br>%5")
        .arg(ProductName::longName(), ProductName::shortName(), QStringLiteral(M3_VERSION_STRING),
             uiText("about_subtitle", "Amateur radio digital modem and station hub.").toHtmlEscaped(),
             uiText("about_based_on", "Based on %1 %2.").arg(ProductName::upstreamName(), QStringLiteral("0.6.5")).toHtmlEscaped()), &dialog);
    title->setTextFormat(Qt::RichText);
    title->setWordWrap(true);
    header->addWidget(title, 1);
    outer->addLayout(header);

    QLabel *body = new QLabel(&dialog);
    body->setTextFormat(Qt::RichText);
    body->setWordWrap(true);
    body->setOpenExternalLinks(true);
    const QString bodyHtml =
        QStringLiteral("<p>") +
        line(uiText("about_fork_label", "MultiModeModem:"),
             uiText("about_fork_text", "fork of %1 maintained by Michael Grigutsch, DO3BOX, github.com/mi-gri/MultiModeModem.").arg(ProductName::upstreamName())) +
        QStringLiteral("<br><b>%1</b> "
                       "<a href=\"https://github.com/mi-gri/multimodemodem\">github.com/mi-gri/MultiModeModem</a> · "
                       "<a href=\"https://git.darc.de/DO3BOX/m3\">git.darc.de/DO3BOX/m3</a>")
            .arg(uiText("about_sources_label", "Source code:").toHtmlEscaped()) +
        QStringLiteral("<br>") +
        line(ProductName::upstreamName() + QLatin1Char(':'),
             uiText("about_madmodem_text", "Papadopol Lucian-Ioan, IZ6NNH, www.madexp.it")) +
        QStringLiteral("<br>") +
        line(uiText("about_license_label", "License:"), QStringLiteral("GNU GPL 3.0 or later")) +
        QStringLiteral("</p><p>") +
        line(uiText("about_credits_label", "Thanks to:"),
             uiText("about_credits_text", "WSJT-X authors (FT8/FT4, MSK144, Q65), JTDX team (decode display, PSK Reporter client), JS8Call (JS8), principal %1 tester IK7IMK Nick.").arg(ProductName::upstreamName())) +
        QStringLiteral("</p><p>") +
        line(uiText("about_modes_label", "Modes:"),
             QStringLiteral("FT8/FT4, JS8, MSK144, Q65, CW, RTTY, BPSK/QPSK, MFSK, JTTY, SSTV, WEFAX, Feld Hell / FSK-105")) +
        QStringLiteral("</p><p>") +
        line(uiText("about_includes_label", "Includes:"),
             uiText("about_includes_text", "CAT/PTT via Hamlib/HRD, rotator control, radio telescope, ADIF logbook, QSO map, PSK Reporter and Wavelog.")) +
        QStringLiteral("</p><p>") +
        uiText("about_legal", "Full legal notices: LICENSE.md and THIRD_PARTY_NOTICES.md.").toHtmlEscaped() +
        QStringLiteral("</p>");
    body->setText(bodyHtml);
    outer->addWidget(body, 1);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    outer->addWidget(buttons);

    dialog.exec();
}

void MainWindow::showRuntimeLogDialog()
{
    if (m_runtimeLogDialog == nullptr) {
        m_runtimeLogDialog = new QDialog(this, Qt::Window);
        m_runtimeLogDialog->setModal(false);
        m_runtimeLogDialog->setAttribute(Qt::WA_QuitOnClose, false);
        m_runtimeLogDialog->setWindowTitle(uiText("runtime_log", "Runtime log"));
        m_runtimeLogDialog->resize(980, 520);
        QVBoxLayout *layout = new QVBoxLayout(m_runtimeLogDialog);
        layout->setContentsMargins(8, 8, 8, 8);
        layout->setSpacing(6);
        m_runtimeLogText = new QPlainTextEdit(m_runtimeLogDialog);
        m_runtimeLogText->setReadOnly(true);
        setupProgramLogMenu(m_runtimeLogText);
        m_runtimeLogText->setMaximumBlockCount(5000);
        m_runtimeLogText->setLineWrapMode(QPlainTextEdit::NoWrap);
        layout->addWidget(m_runtimeLogText, 1);
        QHBoxLayout *buttons = new QHBoxLayout();
        QPushButton *clear = new QPushButton(uiText("clear", "Clear"), m_runtimeLogDialog);
        QPushButton *close = new QPushButton(uiText("close", "Close"), m_runtimeLogDialog);
        buttons->addWidget(clear);
        buttons->addStretch(1);
        buttons->addWidget(close);
        layout->addLayout(buttons);
        connect(clear, &QPushButton::clicked, this, [this]() {
            m_runtimeLogBuffer.clear();
            if (m_runtimeLogText != nullptr) m_runtimeLogText->clear();
        });
        connect(close, &QPushButton::clicked, this, [this]() {
            if (m_runtimeLogDialog != nullptr) m_runtimeLogDialog->hide();
        });
        connect(m_runtimeLogDialog, &QDialog::finished, this, [this](int) {
        });
        if (!m_runtimeLogBuffer.isEmpty())
            m_runtimeLogText->setPlainText(m_runtimeLogBuffer.join(QLatin1Char('\n')));
    }
    m_runtimeLogDialog->show();
    m_runtimeLogDialog->raise();
    m_runtimeLogDialog->activateWindow();
}

void MainWindow::setupProgramLogMenu(QPlainTextEdit *logView)
{
    logView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(logView, &QPlainTextEdit::customContextMenuRequested, this, [this, logView](const QPoint &point) {
        QScopedPointer<QMenu> menu(logView->createStandardContextMenu(point));
        auto *levels = menu->addMenu(uiTextFromSource("text", QStringLiteral("Program log")));
        const QStringList sources{"Off", "Errors", "Info", "Detail", "Debug"};
        for (int i = 0; i < sources.size(); ++i) {
            const auto level = static_cast<M3::LogLevel>(i);
            auto *action = levels->addAction(uiTextFromSource("text", sources.at(i)));
            action->setCheckable(true);
            action->setChecked(level == m_settings.programLogLevel);
            connect(action, &QAction::triggered, this, [this, level] {
                m_settings.programLogLevel = level;
                m_settings.save();
            });
        }
        menu->exec(logView->viewport()->mapToGlobal(point));
    });
}

void MainWindow::appendRuntimeLogLine(const QString &line, M3::LogLevel level)
{
    SessionDiagnostics::instance().record("runtime.log", {{"message", line}, {"level", int(level)}});
    if (!M3::logsAt(m_settings.programLogLevel, level)) return;
    m_runtimeLogBuffer.append(line);
    constexpr int kMaximumRuntimeLogLines = 5000;
    constexpr int kRuntimeLogRetainedAfterTrim = 4500;
    if (m_runtimeLogBuffer.size() > kMaximumRuntimeLogLines) {
        m_runtimeLogBuffer = m_runtimeLogBuffer.mid(m_runtimeLogBuffer.size() - kRuntimeLogRetainedAfterTrim);
    }
    if (m_runtimeLogText != nullptr)
        m_runtimeLogText->appendPlainText(line);
}

void MainWindow::appendLog(const QString &message, M3::LogLevel level)
{
    auto &diagnostics = SessionDiagnostics::instance();
    const auto runLevel = level == M3::LogLevel::Safety ? M3::LogLevel::Error : level;
    const bool show = M3::logsAt(m_settings.programLogLevel, level);
    if (!show && !diagnostics.recordsAt(runLevel)) return;
    const QString localized = localizedRuntimeText(QStringLiteral("log"), message);
    const QString timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    const QString line = QString("[%1] %2").arg(timestamp, localized);
    if (show) ui->txtLog->appendPlainText(line);
    appendRuntimeLogLine(line, level);
}

void MainWindow::applyCompactLayout(bool on)
{
    // Every control keeps its area and group (P-31); only sizes change.
    if (m_compactLayout == on) return;
    if (!m_compactLayout) m_regularFont = font();
    m_compactLayout = on;
    QFont f = m_regularFont;
    if (on) {
        if (f.pointSizeF() > 0) f.setPointSizeF(qMax(7.0, f.pointSizeF() - 1.0));
        else if (f.pixelSize() > 0) f.setPixelSize(qMax(9, f.pixelSize() - 1));
    }
    setFont(f);
    const int lcd = on ? 26 : 40;
    for (QLCDNumber *display : {m_lcdRigReadoutFrequency, m_lcdFt8UtcClock}) {
        if (display == nullptr) continue;
        display->setMinimumHeight(lcd);
        display->setMaximumHeight(on ? lcd : QWIDGETSIZE_MAX);
    }
    if (m_sideTransportBar != nullptr) {
        for (QWidget *w : m_sideTransportBar->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly)) {
            if (qobject_cast<QAbstractButton *>(w) == nullptr && qobject_cast<QAbstractSpinBox *>(w) == nullptr) continue;
            w->setMinimumHeight(on ? 24 : 30);
            w->setMaximumHeight(on ? 26 : 34);
        }
        if (QLayout *l = m_sideTransportBar->layout()) l->setContentsMargins(on ? 2 : 4, on ? 2 : 4, on ? 2 : 4, on ? 2 : 4);
    }
    if (m_grpFrequencyHeader != nullptr && m_grpFrequencyHeader->layout() != nullptr) {
        m_grpFrequencyHeader->layout()->setContentsMargins(8, on ? 2 : 6, 8, on ? 2 : 6);
        m_grpFrequencyHeader->layout()->setSpacing(on ? 2 : 4);
    }
    setFrequencyDetailsShown(on ? false
                                : QSettings(AppSettings::settingsFilePath(), QSettings::IniFormat)
                                      .value(QStringLiteral("UI/frequencyDetails"), false).toBool());
    if (m_tableFt8TxMessages != nullptr) QTimer::singleShot(0, this, [this]() { fitFt8TxTableHeight(); });
}
