// SPDX-License-Identifier: GPL-3.0-or-later
// JS8 pages of the main window: band activity, heard stations, conversation,
// message entry and the RX/TX settings.  Protocol work lives in modems/js8.
#include "mainwindow.h"
#include "utils/PlainLabel.h"
#include "utils/QsoReport.h"
#include "ui_mainwindow.h"

#include "audio/AudioEngine.h"
#include "audio/BoundedAudioDispatcher.h"
#include "dxcc/CtyCountryFile.h"
#include "runtime/SessionDiagnostics.h"
#include "settings/AppSettings.h"
#include "utils/CockpitTheme.h"
#include "utils/RuntimeI18n.h"
#include "utils/StandardFrequencies.h"
#include "widgets/WaterfallWidget.h"

#include <QMenu>
#include <QTimeZone>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextDocument>
#include <QToolButton>
#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QComboBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QSettings>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QSplitter>
#include <QTableWidget>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QThread>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace {
constexpr int kJs8MaxActivityRows = 80;
constexpr int kJs8MaxHeard = 200;
constexpr int kJs8MaxTextChars = 400;
constexpr int kJs8MaxMessageChars = 4000;               // one running message; longer ones lose their middle
constexpr int kJs8MaxQueue = 6;
constexpr qint64 kJs8AllCallReplyMs = 15 * 60 * 1000;   // one @ALLCALL/HB answer per station
constexpr qint64 kJs8DirectedReplyWindowMs = 10 * 60 * 1000;   // automatic directed answers per station ...
constexpr int kJs8DirectedReplyLimit = 4;                       // ... at most this many per window
// P-62 no. 4: all automatic JS8 transmissions together (answers, heartbeats, CQ), whoever caused them. The limit is also
// the longest single one: 12 frames in Normal speed.
constexpr qint64 kJs8AutoRetryMs = 60 * 1000;            // after a start that failed
constexpr qint64 kJs8AutoTxWindowMs = 10 * 60 * 1000;
constexpr qint64 kJs8AutoTxLimitMs = 3 * 60 * 1000;
constexpr qint64 kJs8HeardAgingMs = 60 * 60 * 1000;     // HEARING?/QUERY CALL look back one hour

QSettings js8Settings() { return QSettings(AppSettings::settingsFilePath(), QSettings::IniFormat); }

QString js8InboxPath()
{
    return QFileInfo(AppSettings::settingsFilePath()).absolutePath() + QStringLiteral("/js8_inbox.json");
}

void fillIntervalCombo(QComboBox *combo, const QList<int> &minutes, const QString &offText)
{
    for (int m : minutes)
        combo->addItem(m == 0 ? offText : QStringLiteral("%1 min").arg(m), m);
}

QTableWidget *makeTable(QWidget *parent, const QStringList &headers)
{
    auto *t = new QTableWidget(0, headers.size(), parent);
    t->setHorizontalHeaderLabels(headers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->verticalHeader()->setVisible(false);
    t->horizontalHeader()->setStretchLastSection(true);
    return t;
}
} // namespace

Js8Mode::Submode MainWindow::currentJs8Submode() const
{
    return Js8Mode::submodeFromInt(m_cmbJs8Submode != nullptr ? m_cmbJs8Submode->currentData().toInt() : 0);
}

void MainWindow::setupJs8DisplayPage()
{
    m_js8DisplayPage = new QWidget(m_mainDisplayStack);
    auto *layout = new QVBoxLayout(m_js8DisplayPage);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(5);

    auto *vertical = new QSplitter(Qt::Vertical, m_js8DisplayPage);
    auto *horizontal = new QSplitter(Qt::Horizontal, vertical);

    auto *bandBox = new QWidget(horizontal);
    auto *bandLayout = new QVBoxLayout(bandBox);
    bandLayout->setContentsMargins(0, 0, 0, 0);
    auto *bandCaption = new QLabel(uiText("js8_band_activity", "Band activity"), bandBox);
    bandCaption->setStyleSheet(QStringLiteral("font-weight: 600;"));
    m_tableJs8Band = makeTable(bandBox, {QStringLiteral("Offset"), QStringLiteral("UTC"), QStringLiteral("dB"),
                                         uiText("js8_speed_column", "Sp."), uiText("js8_text_column", "Text")});
    m_tableJs8Band->setColumnWidth(0, 56);
    m_tableJs8Band->setColumnWidth(1, 70);
    m_tableJs8Band->setColumnWidth(2, 40);
    m_tableJs8Band->setColumnWidth(3, 30);
    m_tableJs8Band->horizontalHeaderItem(3)->setToolTip(uiText("js8_speed_column_tooltip", "Speed: A Normal, B Fast, C Turbo, E Slow"));
    m_tableJs8Band->setWordWrap(false);
    // B 20.12.: the text of an offset runs on (frame after frame); the newest part is at the end. Cut at the left, so
    // the new frames are seen at once (they were cut off at the right and only visible in the tooltip).
    m_tableJs8Band->setTextElideMode(Qt::ElideLeft);
    applyDecodeTableVisualSettings(m_tableJs8Band);
    bandLayout->addWidget(bandCaption);
    bandLayout->addWidget(m_tableJs8Band, 1);

    auto *callBox = new QWidget(horizontal);
    auto *callLayout = new QVBoxLayout(callBox);
    callLayout->setContentsMargins(0, 0, 0, 0);
    auto *callCaption = new QLabel(uiText("js8_call_activity", "Heard stations"), callBox);
    callCaption->setStyleSheet(QStringLiteral("font-weight: 600;"));
    m_tableJs8Calls = makeTable(callBox, {uiText("js8_call_column", "Call"), QStringLiteral("dB"),
                                          uiText("js8_grid_column", "Grid"), QStringLiteral("UTC"), QStringLiteral("Offset")});
    m_tableJs8Calls->setColumnWidth(0, 86);
    m_tableJs8Calls->setColumnWidth(1, 40);
    m_tableJs8Calls->setColumnWidth(2, 64);
    m_tableJs8Calls->setColumnWidth(3, 70);
    applyDecodeTableVisualSettings(m_tableJs8Calls);
    callLayout->addWidget(callCaption);
    callLayout->addWidget(m_tableJs8Calls, 1);
    horizontal->addWidget(bandBox);
    horizontal->addWidget(callBox);
    horizontal->setStretchFactor(0, 3);
    horizontal->setStretchFactor(1, 2);

    auto *rxBox = new QWidget(vertical);
    auto *rxLayout = new QVBoxLayout(rxBox);
    rxLayout->setContentsMargins(0, 0, 0, 0);
    auto *rxCaption = new QLabel(uiText("js8_conversation", "Messages (RX offset, to me, @ALLCALL)"), rxBox);
    rxCaption->setStyleSheet(QStringLiteral("font-weight: 600;"));
    m_txtJs8Rx = new QPlainTextEdit(rxBox);
    m_txtJs8Rx->setReadOnly(true);
    m_txtJs8Rx->setMaximumBlockCount(2000);
    rxLayout->addWidget(rxCaption);
    rxLayout->addWidget(m_txtJs8Rx, 1);

    vertical->addWidget(horizontal);
    vertical->addWidget(rxBox);
    vertical->setStretchFactor(0, 3);
    vertical->setStretchFactor(1, 2);

    auto *txRow = new QHBoxLayout();
    txRow->setSpacing(4);
    auto *toLabel = new QLabel(uiText("js8_to", "To:"), m_js8DisplayPage);
    m_editJs8To = new QLineEdit(m_js8DisplayPage);
    m_editJs8To->setPlaceholderText(uiText("js8_to_placeholder", "call or @GROUP"));
    m_editJs8To->setMaximumWidth(130);
    m_editJs8To->setText(QStringLiteral("@ALLCALL"));
    m_editJs8To->setToolTip(uiText("js8_to_tooltip", "Target of your text: a callsign or an @group (default @ALLCALL, e.g. @EMCOMM). Nothing is sent without a target. The text is sent directed to it unless it already starts with a call, @group, CQ or HEARTBEAT."));
    m_btnJs8ToMenu = new QToolButton(m_js8DisplayPage);
    m_btnJs8ToMenu->setText(QStringLiteral("\u25be"));
    m_btnJs8ToMenu->setPopupMode(QToolButton::InstantPopup);
    m_btnJs8ToMenu->setToolTip(uiText("js8_to_menu_tip", "Remembered @groups: choose one as the target."));
    m_menuJs8To = new QMenu(m_btnJs8ToMenu);
    m_btnJs8ToMenu->setMenu(m_menuJs8To);
    m_btnJs8ClearTo = new QPushButton(QStringLiteral("\u00d7"), m_js8DisplayPage);
    // Narrow, but wide enough for the style padding around the × glyph.
    m_btnJs8ClearTo->setMaximumWidth(qMax(26, m_btnJs8ClearTo->minimumSizeHint().width()));
    m_btnJs8ClearTo->setToolTip(uiText("js8_clear_to", "Back to @ALLCALL (deselect the station)"));
    m_editJs8Tx = new QLineEdit(m_js8DisplayPage);
    m_editJs8Tx->setPlaceholderText(uiText("js8_tx_placeholder", "Message, e.g. HW CPY? or free text"));
    m_btnJs8Send = new QPushButton(uiText("js8_send", "Send"), m_js8DisplayPage);
    m_btnJs8Send->setToolTip(uiText("js8_send_tooltip", "Transmit the message from the next period on (one frame per period)."));
    m_btnJs8Cq = new QPushButton(QStringLiteral("CQ"), m_js8DisplayPage);
    m_btnJs8Hb = new QPushButton(QStringLiteral("HB"), m_js8DisplayPage);
    m_btnJs8Hb->setToolTip(uiText("js8_hb_tooltip", "Send a heartbeat with your grid."));
    m_btnJs8Snr = new QPushButton(QStringLiteral("SNR?"), m_js8DisplayPage);
    m_btnJs8Snr->setToolTip(uiText("js8_snr_tooltip", "Ask the selected station for a signal report."));
    m_btnJs8Cmd = new QToolButton(m_js8DisplayPage);
    m_btnJs8Cmd->setText(QStringLiteral("CMD \u25be"));
    m_btnJs8Cmd->setPopupMode(QToolButton::InstantPopup);
    m_btnJs8Cmd->setToolTip(uiText("js8_cmd_menu_tip", "Directed queries to the station in To (not possible to groups or @ALLCALL)."));
    auto *cmdMenu = new QMenu(m_btnJs8Cmd);
    // B 20.12.: "SNR=" here sends the report (SNR -04) to the station in To; the query SNR? has its own button.
    // The entries are JS8 protocol words: never translated (German showed "snr=" for SNR?, "Locator" for GRID?).
    QAction *snrReport = cmdMenu->addAction(QStringLiteral("SNR="));   // B 20.12.: "=" sends the value, "?" asks
    snrReport->setProperty("i18nSkipSelf", true);
    connect(snrReport, &QAction::triggered, this, [this]() {
        const QString report = js8ExpandMacro(QStringLiteral("SNR {RST}"));
        if (report.isEmpty()) {
            if (m_lblJs8TxStatus != nullptr)
                setPlainLabel(m_lblJs8TxStatus, uiText("js8_no_report", "No SNR report for the station in To yet: select a heard station or enter the report in the QSO form."));
            return;
        }
        js8SendStationCommand(report);
    });
    for (const char *cmd : {"GRID?", "INFO?", "STATUS?", "HEARING?", "QUERY MSGS", "AGN?", "HW CPY?"}) {
        const QString c = QString::fromLatin1(cmd);
        QAction *action = cmdMenu->addAction(c);
        action->setProperty("i18nSkipSelf", true);
        connect(action, &QAction::triggered, this, [this, c]() { js8SendStationCommand(c); });
    }
    m_btnJs8Cmd->setMenu(cmdMenu);
    m_btnJs8Inbox = new QPushButton(uiText("js8_inbox", "Inbox"), m_js8DisplayPage);
    m_btnJs8Inbox->setToolTip(uiText("js8_inbox_tooltip", "Messages received with MSG and messages kept for other stations (MSG TO:)."));
    txRow->addWidget(toLabel);
    txRow->addWidget(m_editJs8To);
    txRow->addWidget(m_btnJs8ToMenu);
    txRow->addWidget(m_btnJs8ClearTo);
    txRow->addWidget(m_editJs8Tx, 1);
    txRow->addWidget(m_btnJs8Send);
    txRow->addWidget(m_btnJs8Cq);
    txRow->addWidget(m_btnJs8Hb);
    txRow->addWidget(m_btnJs8Snr);
    txRow->addWidget(m_btnJs8Cmd);
    txRow->addWidget(m_btnJs8Inbox);

    // Macro bar (Settings -> User / QTH / Macros, JS8).
    auto *macroRow = new QHBoxLayout();
    macroRow->setSpacing(4);
    m_js8MacroButtons.clear();
    for (int i = 0; i < 9; ++i) {
        auto *button = new QPushButton(m_js8DisplayPage);
        button->setProperty("i18nSkipSelf", true);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        button->setMinimumWidth(40);
        connect(button, &QPushButton::clicked, this, [this, i]() {
            js8RunMacro(i, (QApplication::keyboardModifiers() & Qt::ShiftModifier) != 0);
        });
        macroRow->addWidget(button);
        m_js8MacroButtons << button;
    }
    js8RefreshMacroButtons();

    m_lblJs8TxStatus = new QLabel(m_js8DisplayPage);
    m_lblJs8TxStatus->setWordWrap(true);

    layout->addWidget(vertical, 1);
    layout->addLayout(txRow);
    layout->addLayout(macroRow);
    layout->addWidget(m_lblJs8TxStatus);

    // Header and button texts are already localised or are protocol words.
    for (QObject *fixed : std::initializer_list<QObject *>{m_tableJs8Band, m_tableJs8Calls, m_btnJs8ClearTo, m_btnJs8Cq,
                                                           m_btnJs8Hb, m_btnJs8Snr, m_btnJs8Cmd})
        fixed->setProperty("i18nSkipSelf", true);

    connect(m_btnJs8Inbox, &QPushButton::clicked, this, &MainWindow::showJs8Inbox);
    connect(m_btnJs8Send, &QPushButton::clicked, this, &MainWindow::js8SendFromEditor);
    connect(m_editJs8Tx, &QLineEdit::returnPressed, this, &MainWindow::js8SendFromEditor);
    js8LoadGroups();
    connect(m_btnJs8ClearTo, &QPushButton::clicked, this, [this]() { m_editJs8To->setText(QStringLiteral("@ALLCALL")); js8OperatorActivity(); });
    // Leaving the field: empty falls back to @ALLCALL; a valid @group is remembered.
    connect(m_editJs8To, &QLineEdit::editingFinished, this, [this]() {
        const QString text = m_editJs8To->text().trimmed().toUpper();
        if (text.isEmpty()) { m_editJs8To->setText(QStringLiteral("@ALLCALL")); return; }
        if (text != m_editJs8To->text()) m_editJs8To->setText(text);
        if (js8SendTarget(false).startsWith(QLatin1Char('@'))) js8RememberGroup(text);
    });
    // Whatever sets the station in To (heard list, inbox reply, typing): the
    // QSO form - and with it the QRZ tab - follows; @groups are no station.
    connect(m_editJs8To, &QLineEdit::textChanged, this, [this](const QString &text) {
        const QString call = text.trimmed().toUpper();
        if (m_js8QsoForm == nullptr || m_js8QsoForm->callsign == nullptr) return;
        if (call.isEmpty() || call.startsWith(QLatin1Char('@')) || !Js8Message::isAcceptedCall(call)) return;
        if (m_js8QsoForm->callsign->text().trimmed().compare(call, Qt::CaseInsensitive) != 0) {
            m_js8QsoForm->callsign->setText(call);
            const auto heard = m_js8Heard.constFind(call);
            if (heard != m_js8Heard.constEnd()) {
                if (m_js8QsoForm->grid != nullptr && !heard->grid.isEmpty()) m_js8QsoForm->grid->setText(heard->grid);
            }
        }
        refreshQrzStationPanel();
    });
    connect(m_editJs8Tx, &QLineEdit::textEdited, this, [this]() { js8OperatorActivity(); });
    connect(m_btnJs8Cq, &QPushButton::clicked, this, [this]() {
        m_editJs8To->setText(QStringLiteral("@ALLCALL"));
        js8Send(Js8Message::cqText(stationLocator()), QString());
    });
    connect(m_btnJs8Hb, &QPushButton::clicked, this, [this]() {
        js8Send(stationCallsign() + QStringLiteral(": ") + Js8Message::heartbeatText(stationLocator()), QString());
    });
    connect(m_btnJs8Snr, &QPushButton::clicked, this, [this]() { js8SendStationCommand(QStringLiteral("SNR?")); });
    auto selectCall = [this](const QString &call) {
        if (call.isEmpty()) return;
        js8OperatorActivity();
        m_editJs8To->setText(call);
        if (m_js8QsoForm != nullptr) {
            if (m_js8QsoForm->callsign != nullptr) m_js8QsoForm->callsign->setText(call);
            js8FillReports(false);
            const auto heard = m_js8Heard.constFind(call);
            if (heard != m_js8Heard.constEnd()) {
                if (m_js8QsoForm->grid != nullptr && !heard->grid.isEmpty()) m_js8QsoForm->grid->setText(heard->grid);
            }
        }
    };
    connect(m_tableJs8Calls, &QTableWidget::cellClicked, this, [this, selectCall](int row, int) {
        auto *item = m_tableJs8Calls->item(row, 0);
        if (item != nullptr) selectCall(item->text());
    });
    connect(m_tableJs8Calls, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
        auto *item = m_tableJs8Calls->item(row, 4);
        if (item != nullptr) js8SetOffset(item->text().toInt(), true, true);
    });
    connect(m_tableJs8Band, &QTableWidget::cellClicked, this, [this, selectCall](int row, int) {
        auto *from = m_tableJs8Band->item(row, 4);
        const QString call = from != nullptr ? from->data(Qt::UserRole).toString() : QString();
        if (!call.isEmpty() && call != stationCallsign()) selectCall(call);
    });
    connect(m_tableJs8Band, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
        auto *item = m_tableJs8Band->item(row, 0);
        if (item == nullptr) return;
        // A double-click on another speed's signal also selects that speed.
        auto *speed = m_tableJs8Band->item(row, 3);
        if (speed != nullptr && m_cmbJs8Submode != nullptr) {
            const int idx = m_cmbJs8Submode->findData(speed->data(Qt::UserRole).toInt());
            if (idx >= 0 && idx != m_cmbJs8Submode->currentIndex()) m_cmbJs8Submode->setCurrentIndex(idx);
        }
        js8SetOffset(item->text().toInt(), true, true);
    });

    m_js8DisplayPage = wrapTextDisplayPageWithMap(m_js8DisplayPage, QStringLiteral("JS8"), QStringLiteral("JS8"));
    m_mainDisplayStack->addWidget(m_js8DisplayPage);
}

void MainWindow::setupJs8Page()
{
    Js8Message::setDxccPrefixLookup([](const QString &prefix) {
        return !CtyCountryFile::instance().primaryPrefixForFilterToken(prefix).isEmpty();
    });
    if (ui == nullptr || ui->stkModeSettings == nullptr) return;
    QSettings settings = js8Settings();

    m_pageJs8Settings = new QWidget(ui->stkModeSettings);
    auto *outer = new QVBoxLayout(m_pageJs8Settings);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(8);

    auto *group = new QGroupBox(uiText("js8_rx_tx_settings", "JS8 RX/TX settings"), m_pageJs8Settings);
    // Decoder options set once go to the Parameters tab with the automation.
    auto *setupGroup = new QGroupBox(uiText("js8_decoder_group", "JS8 decoder"), m_pageJs8Settings);
    setupGroup->setProperty("modeSetup", true);
    auto *setupGrid = new QGridLayout(setupGroup);
    setupGrid->setContentsMargins(8, 8, 8, 8);
    int srow = 0;
    auto *grid = new QGridLayout(group);
    grid->setContentsMargins(8, 8, 8, 8);
    int row = 0;

    {
        // Band, stored JS8 frequencies, free entry and band status: Frequency
        // area above the side tabs (with the CAT readout).
        QWidget *page = frequencyTabPage(QStringLiteral("JS8"));
        auto *pane = new QWidget(page);
        auto *pgrid = new QGridLayout(pane);
        pgrid->setContentsMargins(0, 0, 0, 0);
        pgrid->setVerticalSpacing(4);
        m_cmbJs8Band = new QComboBox(pane);
        m_cmbJs8Band->addItems(M3StandardFrequencies::bands(QStringLiteral("JS8")));
        m_cmbJs8Band->setCurrentIndex(qMax(0, m_cmbJs8Band->findText(settings.value(QStringLiteral("JS8/band"), QStringLiteral("20m")).toString())));
        m_cmbJs8Band->setToolTip(uiText("js8_band_tooltip", "Select a band to QSY the CAT-connected rig to the JS8 standard frequency (JS8Call list)."));
        pgrid->addWidget(new QLabel(uiText("band", "Band"), pane), 0, 0);
        pgrid->addWidget(m_cmbJs8Band, 0, 1);
        const int prow = addFrequencyPickerRows(pgrid, 1, pane, []() { return QStringLiteral("JS8"); },
                               [this]() { return m_cmbJs8Band != nullptr ? m_cmbJs8Band->currentText() : QString(); });
        m_lblJs8BandStatus = new QLabel(pane);
        m_lblJs8BandStatus->setWordWrap(true);
        pgrid->addWidget(m_lblJs8BandStatus, prow, 0, 1, 2);
        pgrid->setColumnStretch(1, 1);
        static_cast<QVBoxLayout *>(page->layout())->insertWidget(0, pane);
        connect(m_cmbJs8Band, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() { refreshFrequencyPickers(); });
    }

    m_cmbJs8Submode = new QComboBox(group);
    for (Js8Mode::Submode s : Js8Mode::allSubmodes()) {
        const Js8Mode::Parameters p = Js8Mode::parameters(s);
        m_cmbJs8Submode->addItem(QStringLiteral("%1 (%2 s, %3 Hz)").arg(Js8Mode::submodeName(s)).arg(p.periodSeconds)
                                     .arg(qRound(p.bandwidthHz())), int(s));
    }
    m_cmbJs8Submode->setCurrentIndex(qMax(0, m_cmbJs8Submode->findData(settings.value(QStringLiteral("JS8/submode"), 0).toInt())));
    grid->addWidget(new QLabel(uiText("js8_speed", "Speed"), group), row, 0);
    grid->addWidget(m_cmbJs8Submode, row++, 1, 1, 3);

    m_chkJs8MultiDecode = new QCheckBox(uiText("js8_multi_decode", "Decode all speeds"), group);
    m_chkJs8MultiDecode->setToolTip(uiText("js8_multi_decode_tooltip", "Also decode the other JS8 speeds (Normal, Fast, Turbo, Slow) at the same time. Needs more CPU. Transmission uses the selected speed."));
    m_chkJs8MultiDecode->setChecked(settings.value(QStringLiteral("JS8/multiDecode"), false).toBool());
    setupGrid->addWidget(m_chkJs8MultiDecode, srow++, 0, 1, 4);

    m_cmbJs8Depth = new QComboBox(group);
    m_cmbJs8Depth->addItem(QStringLiteral("Fast"), 1);
    m_cmbJs8Depth->addItem(QStringLiteral("Normal"), 2);
    m_cmbJs8Depth->addItem(QStringLiteral("Deep"), 3);
    m_cmbJs8Depth->setCurrentIndex(qMax(0, m_cmbJs8Depth->findData(settings.value(QStringLiteral("JS8/decodeDepth"), 3).toInt())));
    m_cmbJs8Depth->setToolTip(uiText("js8_depth_tooltip", "Fast: one pass. Normal: subtracts decoded signals and decodes again. Deep: also ordered-statistics decoding (more CPU)."));
    setupGrid->addWidget(new QLabel(uiText("decode_depth", "Decode depth"), setupGroup), srow, 0);
    setupGrid->addWidget(m_cmbJs8Depth, srow++, 1, 1, 3);

    m_spinJs8RxFreq = new QSpinBox(group);
    m_spinJs8RxFreq->setRange(Js8Mode::minimumFrequencyHz(), 2900);
    m_spinJs8RxFreq->setSuffix(QStringLiteral(" Hz"));
    m_spinJs8RxFreq->setValue(settings.value(QStringLiteral("JS8/rxFrequency"), Js8Mode::defaultRxFrequencyHz()).toInt());
    m_spinJs8TxFreq = new QSpinBox(group);
    m_spinJs8TxFreq->setRange(Js8Mode::minimumFrequencyHz(), 2900);
    m_spinJs8TxFreq->setSuffix(QStringLiteral(" Hz"));
    m_spinJs8TxFreq->setValue(settings.value(QStringLiteral("JS8/txFrequency"), Js8Mode::defaultTxFrequencyHz()).toInt());
    grid->addWidget(new QLabel(QStringLiteral("RX"), group), row, 0);
    grid->addWidget(m_spinJs8RxFreq, row, 1);
    grid->addWidget(new QLabel(QStringLiteral("TX"), group), row, 2);
    grid->addWidget(m_spinJs8TxFreq, row++, 3);

    m_chkJs8TxFollowsRx = new QCheckBox(uiText("js8_tx_follows_rx", "TX offset follows RX offset"), group);
    m_chkJs8TxFollowsRx->setChecked(settings.value(QStringLiteral("JS8/txFollowsRx"), true).toBool());
    setupGrid->addWidget(m_chkJs8TxFollowsRx, srow++, 0, 1, 4);

    // U-034 / B 18.12.: one Stop for all modes. The transport "■ Stop" ends JS8's running, armed and queued
    // transmissions; RX is the RX button's job. The page button stays hidden (MSK144/Q65 alike).
    m_btnJs8Stop = new QPushButton(QStringLiteral("STOP"), group);
    m_btnJs8Stop->hide();
    auto *clear = new QPushButton(uiText("clear_messages", "Clear messages"), group);
    grid->addWidget(clear, row++, 0, 1, 4);

    m_lblJs8Status = new QLabel(group);
    m_lblJs8Status->setWordWrap(true);
    grid->addWidget(m_lblJs8Status, row++, 0, 1, 4);
    if (!Js8Message::dictionaryAvailable())
        setPlainLabel(m_lblJs8Status, uiText("js8_no_dictionary", "JS8 word tables missing: free text cannot be compressed or read."));
    grid->setColumnStretch(1, 1);
    grid->setColumnStretch(3, 1);

    // Automatic operation: replies, heartbeat/CQ repeats, relay.
    auto *autoGroup = new QGroupBox(uiText("js8_auto_group", "JS8 automatic operation"), m_pageJs8Settings);
    m_grpJs8Auto = autoGroup;
    auto *autoGrid = new QGridLayout(autoGroup);
    autoGrid->setContentsMargins(8, 8, 8, 8);
    int arow = 0;
    // Replies, heartbeat/CQ timers and relays only with Auto mode (Settings).
    m_lblJs8AutoModeOff = new QLabel(uiText("js8_auto_tx_not_allowed", "Automatic JS8 transmissions need \"Allow Auto TX\" in Settings; then choose Auto 1-3 top right."), autoGroup);
    m_lblJs8AutoModeOff->setWordWrap(true);
    M3Ui::setSemanticRole(m_lblJs8AutoModeOff, QStringLiteral("negative"));
    autoGrid->addWidget(m_lblJs8AutoModeOff, arow++, 0, 1, 4);
    m_chkJs8Auto = new QCheckBox(uiText("js8_auto_short", "AUTO: answer queries"), autoGroup);
    m_chkJs8Auto->setToolTip(uiText("js8_auto_tooltip", "Answers SNR?, GRID?, INFO?, STATUS?, HEARING?, AGN?, QUERY MSGS and acknowledges MSG without asking, as JS8Call's AUTO. Off: a reply is only prepared in the message field."));
    // B 20.12.: the TX stage alone decides (Auto 2: heartbeats acknowledged, Auto 3: queries answered); the two
    // boxes were a second switch for the same thing. Kept as objects, always on and not shown.
    m_chkJs8Auto->setChecked(true);
    m_chkJs8Auto->hide();
    m_chkJs8HbAck = new QCheckBox(uiText("js8_hb_ack_short", "Acknowledge heartbeats"), autoGroup);
    m_chkJs8HbAck->setChecked(true);
    m_chkJs8HbAck->hide();
    m_chkJs8HbAck->setToolTip(uiText("js8_hb_ack_tooltip", "With AUTO, answer heartbeats with HEARTBEAT SNR (at most once per station in 15 minutes)."));
    m_chkJs8Relay = new QCheckBox(uiText("js8_relay_short", "Relay and store messages"), autoGroup);
    m_chkJs8Relay->setChecked(settings.value(QStringLiteral("JS8/relay"), false).toBool());
    m_chkJs8Relay->setToolTip(uiText("js8_relay_tooltip", "Forward relay messages (CALL>CALL text) and keep MSG TO: messages for other stations until they fetch them."));
    autoGrid->addWidget(m_chkJs8Relay, arow++, 0, 1, 4);

    m_cmbJs8HbInterval = new QComboBox(autoGroup);
    // B 20.12.: no "Off" - Auto 1 is the heartbeat beacon; no beacon = Manual TX. An old "Off" becomes 15 min.
    fillIntervalCombo(m_cmbJs8HbInterval, {5, 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60}, uiText("js8_off", "Off"));
    {
        const int saved = settings.value(QStringLiteral("JS8/heartbeatMinutes"), 15).toInt();
        const int idx = m_cmbJs8HbInterval->findData(saved > 0 ? saved : 15);
        m_cmbJs8HbInterval->setCurrentIndex(idx >= 0 ? idx : m_cmbJs8HbInterval->findData(15));
    }
    m_cmbJs8HbInterval->setToolTip(uiText("js8_hb_interval_tooltip", "Repeats a heartbeat on a free offset between 500 and 1000 Hz. Paused while a station is selected."));
    m_cmbJs8CqInterval = new QComboBox(autoGroup);
    fillIntervalCombo(m_cmbJs8CqInterval, {0, 5, 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60}, uiText("js8_off", "Off"));
    m_cmbJs8CqInterval->setCurrentIndex(qMax(0, m_cmbJs8CqInterval->findData(settings.value(QStringLiteral("JS8/cqMinutes"), 0).toInt())));
    m_cmbJs8CqInterval->setToolTip(uiText("js8_cq_interval_tooltip", "Repeats CQ on the TX offset. Paused while a station is selected."));
    autoGrid->addWidget(new QLabel(uiText("js8_hb_every", "Heartbeat interval"), autoGroup), arow, 0);
    autoGrid->addWidget(m_cmbJs8HbInterval, arow++, 1, 1, 3);
    autoGrid->addWidget(new QLabel(uiText("js8_cq_every", "CQ interval"), autoGroup), arow, 0);
    autoGrid->addWidget(m_cmbJs8CqInterval, arow++, 1, 1, 3);

    m_spinJs8Watchdog = new QSpinBox(autoGroup);
    m_spinJs8Watchdog->setRange(0, 600);
    m_spinJs8Watchdog->setSuffix(QStringLiteral(" min"));
    m_spinJs8Watchdog->setSpecialValueText(uiText("js8_off", "Off"));
    m_spinJs8Watchdog->setValue(settings.value(QStringLiteral("JS8/watchdogMinutes"), 60).toInt());
    m_spinJs8Watchdog->setToolTip(uiText("js8_watchdog_tooltip", "Stops automatic transmissions (replies, heartbeat, CQ) after this time without operator action."));
    autoGrid->addWidget(new QLabel(uiText("js8_watchdog", "Idle watchdog"), autoGroup), arow, 0);
    autoGrid->addWidget(m_spinJs8Watchdog, arow++, 1, 1, 3);

    m_editJs8Info = new QLineEdit(autoGroup);
    m_editJs8Info->setText(settings.value(QStringLiteral("JS8/info")).toString());
    m_editJs8Info->setPlaceholderText(uiText("js8_info_placeholder", "e.g. IC-7300 50W DIPOLE"));
    m_editJs8StatusText = new QLineEdit(autoGroup);
    m_editJs8StatusText->setText(settings.value(QStringLiteral("JS8/status")).toString());
    m_editJs8StatusText->setPlaceholderText(uiText("js8_status_placeholder", "e.g. IDLE, QRV"));
    autoGrid->addWidget(new QLabel(QStringLiteral("INFO"), autoGroup), arow, 0);
    autoGrid->addWidget(m_editJs8Info, arow++, 1, 1, 3);
    autoGrid->addWidget(new QLabel(QStringLiteral("STATUS"), autoGroup), arow, 0);
    autoGrid->addWidget(m_editJs8StatusText, arow++, 1, 1, 3);
    autoGrid->setColumnStretch(1, 1);
    autoGrid->setColumnStretch(3, 1);

    QWidget *qsoPanel = createQsoFormPanel(m_pageJs8Settings, QStringLiteral("JS8"), &m_js8QsoForm);
    connect(m_js8QsoForm->callsign, &QLineEdit::textChanged, this, [this]() { js8FillReports(true); });

    setupGrid->setColumnStretch(1, 1);
    autoGroup->setProperty("modeSetup", true);   // -> Parameters tab
    outer->addWidget(group);
    outer->addWidget(qsoPanel);
    outer->addWidget(setupGroup);
    outer->addWidget(autoGroup);
    outer->addStretch(1);
    ui->stkModeSettings->addWidget(m_pageJs8Settings);

    m_js8Inbox.setPath(js8InboxPath());
    if (!m_js8Inbox.load()) appendLog(QStringLiteral("JS8 inbox could not be read: %1").arg(m_js8Inbox.path()));
    js8UpdateInboxButton();

    connect(m_cmbJs8Band, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() {
        js8Settings().setValue(QStringLiteral("JS8/band"), m_cmbJs8Band->currentText());
        js8OperatorActivity();
        m_js8Activity.clear();
        m_js8Commands.clear();
        js8RefreshActivity();
        js8QsyToSelectedBand();
        js8UpdateBandUi();
    });
    connect(m_cmbJs8Submode, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() {
        js8Settings().setValue(QStringLiteral("JS8/submode"), int(currentJs8Submode()));
        if (m_nativeWeakSignalTxPending) cancelNativeWeakSignalPeriodTx(QStringLiteral("JS8 speed changed"));
        if (m_chkJs8MultiDecode == nullptr || !m_chkJs8MultiDecode->isChecked()) {
            m_js8Activity.clear();
            js8RefreshActivity();
        }
        applyJs8Settings();
        if (m_waterfallWidget != nullptr && ui != nullptr && Js8Mode::isMode(ui->cmbMode->currentText()))
            m_waterfallWidget->setPeriodMs(js8WaterfallPeriodMs());
    });
    connect(m_chkJs8MultiDecode, &QCheckBox::toggled, this, [this](bool on) {
        js8Settings().setValue(QStringLiteral("JS8/multiDecode"), on);
        applyJs8Settings();
    });
    connect(m_cmbJs8Depth, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() {
        js8Settings().setValue(QStringLiteral("JS8/decodeDepth"), m_cmbJs8Depth->currentData().toInt());
        applyJs8Settings();
    });
    connect(m_spinJs8RxFreq, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int hz) {
        js8Settings().setValue(QStringLiteral("JS8/rxFrequency"), hz);
        if (m_chkJs8TxFollowsRx->isChecked() && m_spinJs8TxFreq->value() != hz) m_spinJs8TxFreq->setValue(hz);
        applyJs8Settings();
    });
    connect(m_spinJs8TxFreq, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int hz) {
        js8Settings().setValue(QStringLiteral("JS8/txFrequency"), hz);
        applyJs8Settings();
    });
    connect(m_chkJs8TxFollowsRx, &QCheckBox::toggled, this, [this](bool on) {
        js8Settings().setValue(QStringLiteral("JS8/txFollowsRx"), on);
        if (on) m_spinJs8TxFreq->setValue(m_spinJs8RxFreq->value());
    });
    connect(m_chkJs8Auto, &QCheckBox::toggled, this, [this](bool on) {
        js8OperatorActivity();
        if (!on) m_js8TxQueue.clear();
    });
    connect(m_chkJs8Relay, &QCheckBox::toggled, this, [](bool on) { js8Settings().setValue(QStringLiteral("JS8/relay"), on); });
    connect(m_cmbJs8HbInterval, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() {
        js8Settings().setValue(QStringLiteral("JS8/heartbeatMinutes"), m_cmbJs8HbInterval->currentData().toInt());
        js8OperatorActivity();
        js8ScheduleRepeats();
    });
    connect(m_cmbJs8CqInterval, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() {
        js8Settings().setValue(QStringLiteral("JS8/cqMinutes"), m_cmbJs8CqInterval->currentData().toInt());
        js8OperatorActivity();
        js8ScheduleRepeats();
    });
    connect(m_spinJs8Watchdog, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int minutes) {
        js8Settings().setValue(QStringLiteral("JS8/watchdogMinutes"), minutes);
        js8OperatorActivity();
    });
    connect(m_editJs8Info, &QLineEdit::editingFinished, this, [this]() {
        js8Settings().setValue(QStringLiteral("JS8/info"), Js8Message::normalizeText(m_editJs8Info->text()));
    });
    connect(m_editJs8StatusText, &QLineEdit::editingFinished, this, [this]() {
        js8Settings().setValue(QStringLiteral("JS8/status"), Js8Message::normalizeText(m_editJs8StatusText->text()));
    });
    connect(m_btnJs8Stop, &QPushButton::clicked, this, &MainWindow::stopJs8Shell);
    connect(clear, &QPushButton::clicked, this, &MainWindow::clearJs8Activity);

    m_js8Timer = new QTimer(this);
    m_js8Timer->setInterval(1000);
    connect(m_js8Timer, &QTimer::timeout, this, &MainWindow::js8Tick);
    m_js8Timer->start();
    m_js8LastOperatorMs = QDateTime::currentMSecsSinceEpoch();
    js8ScheduleRepeats();
    js8UpdateBandUi();

    if (m_js8Decoder == nullptr) {
        m_js8Decoder = new Js8Decoder();
        connect(m_js8Decoder, &Js8Decoder::statusChanged, m_js8Decoder, [](const QString &text) {
            SessionDiagnostics::instance().record("rx.status", {{"mode", "JS8"}, {"message", text}});
        }, Qt::DirectConnection);
        m_js8Thread = new QThread(this);
        m_js8Decoder->moveToThread(m_js8Thread);
        auto *queue = new BoundedAudioDispatcher(64);
        queue->moveToThread(m_js8Thread);
        connect(m_js8Thread, &QThread::finished, queue, &QObject::deleteLater);
        connect(m_audioEngine, &AudioEngine::audioBlockReady, queue,
                [queue, decoder = m_js8Decoder](const AudioBlock &block) {
                    if (decoder->liveInputEnabled()) queue->enqueue(block);
                }, Qt::DirectConnection);
        connect(queue, &BoundedAudioDispatcher::blocksAvailable, m_js8Decoder,
                [queue, decoder = m_js8Decoder]() {
                    int dropped = 0;
                    const auto blocks = queue->takePending(4, &dropped);
                    if (!decoder->liveInputEnabled()) return;
                    if (dropped) {
                        decoder->reset();
                        emit decoder->statusChanged(QStringLiteral("JS8 audio queue overflow: %1 block(s) lost; period reset.").arg(dropped));
                    }
                    for (const auto &block : blocks) decoder->processAudioBlock(block);
                }, Qt::QueuedConnection);
        connect(m_js8Thread, &QThread::finished, m_js8Decoder, &QObject::deleteLater);
        connect(m_js8Decoder, &Js8Decoder::decoded, this, &MainWindow::handleJs8Decode, Qt::QueuedConnection);
        connect(m_js8Decoder, &Js8Decoder::statusChanged, this, [this](const QString &s) {
            if (m_lblJs8Status != nullptr) setPlainLabel(m_lblJs8Status, s);
            if (s.contains(QStringLiteral("overflow")) || s.contains(QStringLiteral("backlog")) || s.contains(QStringLiteral("failed")))
                appendLog(s);
        }, Qt::QueuedConnection);
        connect(m_js8Decoder, &Js8Decoder::periodDecoded, this, [this](int count, int submode) {
            // One line per decoded slot in the runtime log (as FT and WSPR),
            // so a quiet band and a decoder that never ran can be told apart.
            const auto sub = static_cast<Js8Mode::Submode>(submode);
            const int periodS = Js8Mode::parameters(sub).periodSeconds;
            const qint64 nowS = QDateTime::currentSecsSinceEpoch();
            const QDateTime slot = QDateTime::fromSecsSinceEpoch((nowS - periodS) / periodS * periodS, QTimeZone::utc());
            appendLog(QStringLiteral("JS8 %1 %2 UTC: %3 frame(s)").arg(Js8Mode::submodeName(sub), slot.toString(QStringLiteral("HH:mm:ss"))).arg(count));
            SessionDiagnostics::instance().record("rx.status", {{"mode", "JS8"}, {"message", QStringLiteral("period decoded")},
                                                                {"submode", Js8Mode::submodeName(sub)}, {"frames", count}});
            if (m_lblJs8Status != nullptr && submode == int(currentJs8Submode()))
                setPlainLabel(m_lblJs8Status, M3I18n::text(QStringLiteral("JS8 %1: %2 frame(s) in the last period"))
                                            .arg(Js8Mode::submodeName(currentJs8Submode()))
                                            .arg(count));
        }, Qt::QueuedConnection);
        m_js8Thread->start();
    }
}

void MainWindow::applyJs8Settings()
{
    if (m_js8Decoder == nullptr) return;
    const Js8Mode::Submode submode = currentJs8Submode();
    const int depth = m_cmbJs8Depth != nullptr ? m_cmbJs8Depth->currentData().toInt() : 3;
    const int rx = m_spinJs8RxFreq != nullptr ? m_spinJs8RxFreq->value() : 1500;
    const int tx = m_spinJs8TxFreq != nullptr ? m_spinJs8TxFreq->value() : 1500;
    const bool multi = m_chkJs8MultiDecode != nullptr && m_chkJs8MultiDecode->isChecked();
    const int maxTx = Js8Mode::maximumFrequencyHz(submode);
    if (m_spinJs8TxFreq != nullptr) m_spinJs8TxFreq->setMaximum(maxTx);
    QMetaObject::invokeMethod(m_js8Decoder, [decoder = m_js8Decoder, submode, depth, rx, tx, multi]() {
        decoder->setMultiDecode(multi);
        decoder->setSubmode(submode);
        decoder->setDecodeDepth(depth);
        decoder->setRxFrequencyHz(rx);
        decoder->setTxFrequencyHz(tx);
    }, Qt::QueuedConnection);
    updateWaterfallMarkers();
}

void MainWindow::stopJs8Shell()
{
    js8OperatorActivity();
    if (!m_js8TxQueue.isEmpty()) {
        m_js8TxQueue.clear();
        js8ScheduleRepeats();
    }
    if (m_nativeWeakSignalTxPending) {
        cancelNativeWeakSignalPeriodTx(QStringLiteral("operator STOP"));
        m_js8PendingFrames.clear();
        m_js8PendingTxHz = 0;
        if (m_lblJs8TxStatus != nullptr) setPlainLabel(m_lblJs8TxStatus, uiText("js8_tx_cancelled", "Transmission cancelled."));
        return;
    }
    if (m_txRunning || m_txPreparationPending) { stopImageTx(); return; }
    if (m_rxRunning || m_rxStartPending) stopRx();
}

void MainWindow::js8SetOffset(int hz, bool rx, bool tx)
{
    if (rx && m_spinJs8RxFreq != nullptr) m_spinJs8RxFreq->setValue(qBound(m_spinJs8RxFreq->minimum(), hz, m_spinJs8RxFreq->maximum()));
    if (tx && m_spinJs8TxFreq != nullptr) m_spinJs8TxFreq->setValue(qBound(m_spinJs8TxFreq->minimum(), hz, m_spinJs8TxFreq->maximum()));
}

void MainWindow::updateJs8WaterfallMarkers()
{
    if (m_waterfallWidget == nullptr) return;
    const double bw = Js8Mode::parameters(currentJs8Submode()).bandwidthHz();
    QVector<FrequencyMarker> markers;
    FrequencyMarker rx;
    rx.frequencyHz = m_spinJs8RxFreq != nullptr ? m_spinJs8RxFreq->value() : 1500.0;
    rx.bandwidthHz = bw;
    rx.label = QStringLiteral("RX");
    rx.color = QColor(80, 255, 120);
    rx.width = 2;
    rx.dashed = false;
    markers.append(rx);
    FrequencyMarker tx;
    tx.frequencyHz = m_spinJs8TxFreq != nullptr ? m_spinJs8TxFreq->value() : 1500.0;
    tx.bandwidthHz = bw;
    tx.label = QStringLiteral("TX");
    tx.color = QColor(255, 80, 80);
    tx.width = 2;
    tx.dashed = true;
    markers.append(tx);
    // P-48 (B 20.12.): the heartbeat range 500..1000 Hz as a bracket (dashed edges, joined, "HB" on the join), muted;
    // heartbeats run inside it as in JS8Call.
    FrequencyMarker hb;
    hb.frequencyHz = Js8Mode::kHeartbeatLowHz;
    hb.bandwidthHz = Js8Mode::kHeartbeatHighHz - Js8Mode::kHeartbeatLowHz;
    hb.bracket = true;
    hb.label = QStringLiteral("HB");
    hb.color = QColor(170, 180, 190);
    hb.width = 1;
    hb.dashed = true;
    markers.append(hb);
    m_waterfallWidget->setMarkers(markers);
    m_waterfallWidget->setTextOverlays({});
}

// One RX-window line per running message: replaced as frames come in (found by its block user state, so the line
// limit of the window cannot make it point at another line); a new line when the message starts or was finished.
void MainWindow::js8ShowRxLine(Js8Activity &activity, const QString &line, const QColor &colour, bool finished)
{
    if (m_txtJs8Rx == nullptr) return;
    QTextDocument *doc = m_txtJs8Rx->document();
    QTextBlock block;
    if (activity.rxLineId > 0) {
        int scanned = 0;
        for (QTextBlock b = doc->lastBlock(); b.isValid() && scanned < 200; b = b.previous(), ++scanned)
            if (b.userState() == activity.rxLineId) { block = b; break; }
    }
    QTextCharFormat format;
    if (colour.isValid()) format.setForeground(colour);
    if (block.isValid()) {
        QTextCursor cursor(doc);
        cursor.setPosition(block.position());
        cursor.setPosition(block.position() + block.length() - 1, QTextCursor::KeepAnchor);
        cursor.insertText(line, format);
    } else {
        js8AppendRx(line, colour);
        activity.rxLineId = ++m_js8RxLineSerial;
        doc->lastBlock().setUserState(activity.rxLineId);
    }
    if (finished) activity.rxLineId = 0;
    m_txtJs8Rx->verticalScrollBar()->setValue(m_txtJs8Rx->verticalScrollBar()->maximum());
}

void MainWindow::js8AppendRx(const QString &line, const QColor &colour)
{
    if (m_txtJs8Rx == nullptr) return;
    QTextCursor cursor(m_txtJs8Rx->document());
    cursor.movePosition(QTextCursor::End);
    QTextCharFormat format;
    if (colour.isValid()) format.setForeground(colour);
    if (!m_txtJs8Rx->document()->isEmpty()) cursor.insertBlock();
    cursor.insertText(line, format);
    m_txtJs8Rx->verticalScrollBar()->setValue(m_txtJs8Rx->verticalScrollBar()->maximum());
}

// Received text for windows and lists: a line break or another control character must not look like a line of its own.
static QString js8OneLine(QString text)
{
    for (QChar &c : text)
        if (c.category() == QChar::Other_Control || c == QChar::LineSeparator || c == QChar::ParagraphSeparator) c = QLatin1Char(' ');
    return text;
}

void MainWindow::handleJs8Decode(const Js8Decode &received)
{
    Js8Decode decode = received;
    decode.text = js8OneLine(decode.text);
    // False decodes from noise near the threshold unpack into callsign-like
    // garbage ("7ZWEZV/2RH: @HB HEARTBEAT QF89" at -28 dB, 2026-11-16).
    // Frames naming a station that cannot be an amateur callsign are dropped.
    const auto implausible = [](const QString &call) {
        const QString c = call.trimmed();
        return !c.isEmpty() && !c.startsWith(QLatin1Char('@')) && !c.contains(QStringLiteral("....")) &&
               !Js8Message::isAcceptedCall(c);
    };
    // B 22.12. (P-50): on 11 m CB callsigns (19ZL101) are no amateur callsigns either; there such frames are shown.
    // Outside the amateur bands nothing is sent automatically (autoTxPermitted), whoever is heard.
    if (!Js8Message::isCbFrequency(m_lastRxDialHz) && (implausible(decode.from) || implausible(decode.to))) {
        appendLog(QStringLiteral("JS8 frame dropped (no valid callsign): %1 dB Freq %2 Hz: %3")
                      .arg(decode.snrDb).arg(qRound(decode.frequencyHz)).arg(decode.text.trimmed()));
        SessionDiagnostics::instance().record("js8.decode.dropped", {{"text", decode.text}, {"from", decode.from},
                                                                    {"to", decode.to}, {"snr", decode.snrDb}});
        return;
    }
    // A lone text frame with no message start heard on its offset, far out of
    // time (|DT| >= 1.8 s) or at the edge of the passband, is noise too
    // ("A76EYEZ S IS I", DT 2.1 s at 270 Hz).  Frames that continue a message
    // already heard on that offset are kept whatever their DT.
    if (decode.from.trimmed().isEmpty() && decode.to.trimmed().isEmpty()) {
        const double tol = Js8Mode::parameters(decode.submode).bandwidthHz() / 2.0;
        const qint64 periodMs = qint64(Js8Mode::parameters(decode.submode).periodSeconds) * 1000;
        bool continues = false;
        for (const Js8Activity &act : std::as_const(m_js8Activity)) {
            if (act.submode == decode.submode && std::fabs(act.offsetHz - decode.frequencyHz) <= tol &&
                act.utc.isValid() && decode.utc.isValid() &&
                act.utc.msecsTo(decode.utc) <= 4 * periodMs && !act.from.isEmpty()) {
                continues = true;
                break;
            }
        }
        const bool offTime = std::fabs(decode.dtSeconds) >= 1.8;
        const bool offBand = decode.frequencyHz < 400.0 || decode.frequencyHz > 2900.0;
        if (!continues && (offTime || offBand)) {
            appendLog(QStringLiteral("JS8 frame dropped (lone text frame, DT %1 s, %2 Hz): %3")
                          .arg(decode.dtSeconds, 0, 'f', 1).arg(qRound(decode.frequencyHz)).arg(decode.text.trimmed()));
            SessionDiagnostics::instance().record("js8.decode.dropped", {{"text", decode.text}, {"dt", decode.dtSeconds},
                                                                        {"frequency", decode.frequencyHz}, {"snr", decode.snrDb}});
            return;
        }
    }
    SessionDiagnostics::instance().record("rx.message.delivery", {{"mode", "JS8"}, {"message", decode.text},
                                                                  {"snr", decode.snrDb}, {"frequency", decode.frequencyHz}});
    appendLog(QStringLiteral("JS8 decode: %1 dB DT %2 Freq %3 Hz: %4")
                  .arg(decode.snrDb).arg(decode.dtSeconds, 0, 'f', 1).arg(qRound(decode.frequencyHz)).arg(decode.text.trimmed()));
    const bool multi = m_chkJs8MultiDecode != nullptr && m_chkJs8MultiDecode->isChecked();
    if (!multi && decode.submode != currentJs8Submode()) return;
    const double tolerance = Js8Mode::parameters(decode.submode).bandwidthHz() / 2.0;
    const QString myCall = stationCallsign().trimmed().toUpper();
    const auto knownCall = [](const QString &call) {
        return !call.isEmpty() && !call.startsWith(QLatin1Char('@')) && !call.contains(QStringLiteral("...."));
    };

    // Band activity: one running text per offset and speed.
    int index = -1;
    for (int i = 0; i < m_js8Activity.size(); ++i)
        if (m_js8Activity.at(i).submode == decode.submode && std::fabs(m_js8Activity.at(i).offsetHz - decode.frequencyHz) <= tolerance) {
            index = i;
            break;
        }
    if (index < 0) {
        m_js8Activity.append(Js8Activity());
        index = m_js8Activity.size() - 1;
    }
    Js8Activity &a = m_js8Activity[index];
    // B 20.12.: a frame missed inside a message (more than one slot since the last frame on this offset) is marked
    // " […] "; a message joined without its start frame begins with "[…] ".
    const qint64 framePeriodMs = qint64(Js8Mode::parameters(decode.submode).periodSeconds) * 1000;
    const bool continuing = !(a.complete || decode.first) && !a.current.isEmpty();
    QString gapMark;
    if (continuing && a.utc.isValid() && decode.utc.isValid() && a.utc.msecsTo(decode.utc) > framePeriodMs * 3 / 2)
        gapMark = QStringLiteral(" [\u2026] ");
    else if (!decode.first && (a.complete || a.current.isEmpty()))
        gapMark = QStringLiteral("[\u2026] ");
    if (a.complete || decode.first) {
        if (!a.text.isEmpty() && !a.text.endsWith(QLatin1Char(' '))) a.text += QLatin1Char(' ');
        a.from.clear();
        a.current.clear();
        a.rxLineId = 0;   // a new message: a new RX-window line
    }
    // The sender of an earlier message on this offset is not the one of a frame that comes much later.
    const bool senderKnown = a.utc.isValid() && decode.utc.isValid() && a.utc.msecsTo(decode.utc) <= framePeriodMs * 5 / 2;
    a.offsetHz = decode.frequencyHz;
    a.utc = decode.utc;
    a.snrDb = decode.snrDb;
    a.submode = decode.submode;
    if (!gapMark.isEmpty()) {
        if (gapMark.startsWith(QLatin1Char(' '))) {   // no double space before the mark
            while (a.text.endsWith(QLatin1Char(' '))) a.text.chop(1);
            while (a.current.endsWith(QLatin1Char(' '))) a.current.chop(1);
        } else if (!a.text.isEmpty() && !a.text.endsWith(QLatin1Char(' '))) a.text += QLatin1Char(' ');
        a.text += gapMark;
        a.current += gapMark;
    }
    a.text += decode.text;
    a.current += decode.text;
    if (a.text.size() > kJs8MaxTextChars) a.text = a.text.right(kJs8MaxTextChars);
    if (a.current.size() > kJs8MaxMessageChars)   // the start names the stations, the end is the newest
        a.current = a.current.left(200) + QStringLiteral(" [\u2026] ") + a.current.right(kJs8MaxMessageChars / 2);
    if (knownCall(decode.from)) a.from = decode.from;
    a.complete = decode.last;
    while (m_js8Activity.size() > kJs8MaxActivityRows) m_js8Activity.removeFirst();

    // Heard stations.
    QString from = decode.from;
    if (!knownCall(from) && senderKnown && (decode.directed || decode.compound)) from = a.from;
    if (knownCall(from) && from != myCall) {
        Js8Heard &h = m_js8Heard[from];
        h.call = from;
        if (!decode.grid.isEmpty()) h.grid = decode.grid.left(6);
        h.snrDb = decode.snrDb;
        h.utc = decode.utc;
        h.offsetHz = decode.frequencyHz;
        js8FillReports(false);
        // PSK Reporter, as JS8Call: every station heard, with its grid when known.
        reportPskSpot(from, h.grid, decode.frequencyHz, QStringLiteral("JS8"), decode.snrDb, true, false);
        if (m_js8Heard.size() > kJs8MaxHeard) {
            auto oldest = m_js8Heard.begin();
            for (auto it = m_js8Heard.begin(); it != m_js8Heard.end(); ++it)
                if (it->utc < oldest->utc) oldest = it;
            m_js8Heard.erase(oldest);
        }
    }

    // Conversation window: my RX offset, messages to me, @ALLCALL and CQ.
    const int rxHz = m_spinJs8RxFreq != nullptr ? m_spinJs8RxFreq->value() : 1500;
    const bool atRx = decode.submode == currentJs8Submode() && std::fabs(decode.frequencyHz - rxHz) <= tolerance;
    // The whole message counts: a directed header names the target, the
    // data frames that follow do not.
    const bool toMe = !myCall.isEmpty() && (decode.to == myCall || a.current.contains(myCall));
    const bool allCall = a.current.contains(QStringLiteral("@ALLCALL"));
    // B 20.12.: frames of my QSO partner (the station in To) count too, also when the header frame was missed; and
    // every frame shows at once in the RX window (one line per message, updated frame by frame, ✓ when complete) -
    // before, a message to me appeared only after its last frame, or never when a frame was missed.
    const QString partner = m_editJs8To != nullptr ? m_editJs8To->text().trimmed().toUpper() : QString();
    bool partnerOffset = false;
    if (!partner.isEmpty() && !partner.startsWith(QLatin1Char('@'))) {
        const auto heard = m_js8Heard.constFind(partner);
        partnerOffset = (heard != m_js8Heard.constEnd() && std::fabs(heard->offsetHz - decode.frequencyHz) <= tolerance &&
                         heard->utc.isValid() && decode.utc.isValid() && std::llabs(heard->utc.msecsTo(decode.utc)) <= 10 * 60000) ||
                        a.from == partner;
    }
    if (decode.first) a.rxRelevant = false;
    a.rxRelevant = a.rxRelevant || atRx || toMe || allCall || partnerOffset;
    if (a.rxRelevant) {
        const QString line = QStringLiteral("%1  %2 dB  %3 Hz  %4")
                                 .arg(decode.utc.toUTC().time().toString(QStringLiteral("HH:mm:ss")))
                                 .arg(decode.snrDb)
                                 .arg(qRound(decode.frequencyHz))
                                 .arg(a.current.trimmed() + (decode.last ? QStringLiteral(" \u2713") : QString()));
        js8ShowRxLine(a, line, toMe || partnerOffset ? QColor(255, 120, 60) : QColor(), decode.last);
        if (decode.last && (toMe || partnerOffset)) {
            appendLog(QStringLiteral("JS8 to %1: %2").arg(myCall, a.current.trimmed()));
            QApplication::alert(this);
        }
    }
    if (decode.last) a.rxRelevant = false;

    for (const Js8Command &command : m_js8Commands.add(received)) js8ProcessCommand(command);   // checksums need the text as received

    js8RefreshActivity();
    js8RefreshCalls();
}

QStringList MainWindow::js8RecentCalls() const
{
    QVector<Js8Heard> rows;
    const QDateTime now = QDateTime::currentDateTimeUtc();
    for (const Js8Heard &h : m_js8Heard)
        if (h.utc.isValid() && h.utc.msecsTo(now) <= kJs8HeardAgingMs) rows << h;
    std::sort(rows.begin(), rows.end(), [](const Js8Heard &l, const Js8Heard &r) { return l.utc > r.utc; });
    QStringList calls;
    // For the automatic HEARING answer: CB callsigns heard on 11 m are not sent (the list survives a band change).
    for (const Js8Heard &h : rows)
        if (Js8Message::isAcceptedCall(h.call)) calls << h.call;
    return calls;
}

static bool js8DoubtfulDecode(const QString &call, int snrDb);   // the grey display below

// The SNR of the station in the QSO form as I hear it, and the SNR it reported to me; both no older than an hour.
void MainWindow::js8FillReports(bool newStation)
{
    if (m_js8QsoForm == nullptr) return;
    QString sent, received;
    const auto heard = m_js8Heard.constFind(m_js8QsoForm->callsign->text().trimmed().toUpper());
    if (heard != m_js8Heard.constEnd()) {
        const QDateTime now = QDateTime::currentDateTimeUtc();
        if (heard->utc.isValid() && heard->utc.msecsTo(now) <= kJs8HeardAgingMs) sent = M3QsoReport::format(heard->snrDb);
        if (heard->reportUtc.isValid() && heard->reportUtc.msecsTo(now) <= kJs8HeardAgingMs) received = heard->reportToMe;
    }
    const auto fill = newStation ? &M3QsoReport::reset : &M3QsoReport::offer;
    fill(m_js8QsoForm->rstSent, sent);
    fill(m_js8QsoForm->rstReceived, received);
}

void MainWindow::js8ProcessCommand(const Js8Command &receivedCommand)
{
    Js8Command command = receivedCommand;
    command.text = js8OneLine(command.text);
    // "DO3BOX SNR -05" and the answer to my heartbeat: how the station hears me.
    if (!command.from.isEmpty() && command.to.trimmed().toUpper() == stationCallsign().trimmed().toUpper() &&
        (command.command == QStringLiteral(" SNR") || command.command == QStringLiteral(" HEARTBEAT SNR"))) {
        const QString report = M3QsoReport::inText(command.extra);
        if (const auto heard = m_js8Heard.find(command.from); heard != m_js8Heard.end() && !report.isEmpty()) {
            heard->reportToMe = report;
            heard->reportUtc = command.utc.isValid() ? command.utc : QDateTime::currentDateTimeUtc();
            js8FillReports(false);
        }
    }
    SessionDiagnostics::instance().record("rx.js8.command", {{"from", command.from}, {"to", command.to},
                                                             {"command", command.command}, {"text", command.text}});
    // Grids from heartbeats, CQs and " GRID" messages go to the heard list.
    if (!command.from.isEmpty() && m_js8Heard.contains(command.from)) {
        QString grid = command.grid;
        if (grid.isEmpty() && command.command == QStringLiteral(" GRID")) grid = command.text.section(QLatin1Char(' '), 0, 0);
        if (grid.size() >= 4 && grid.size() <= 8) m_js8Heard[command.from].grid = grid.left(6);
    }

    Js8ReplyContext ctx;
    ctx.myCall = stationCallsign().trimmed().toUpper();
    ctx.myGrid = stationLocator().trimmed().toUpper();
    ctx.info = m_editJs8Info != nullptr ? Js8Message::normalizeText(m_editJs8Info->text()) : QString();
    ctx.status = m_editJs8StatusText != nullptr ? Js8Message::normalizeText(m_editJs8StatusText->text()) : QString();
    // TX design 16.12. (P U-P015 point 1): stage 2 answers heartbeats, stage 3 also directed queries, relay, ACK, CQ.
    const int js8Stage = js8AutoStage();
    ctx.autoReply = js8Stage >= 3 && m_chkJs8Auto != nullptr && m_chkJs8Auto->isChecked() && !m_js8WatchdogTripped;
    ctx.heartbeatAck = js8Stage >= 2 && m_chkJs8HbAck != nullptr && m_chkJs8HbAck->isChecked() && !m_js8WatchdogTripped;
    if ((ctx.autoReply || ctx.heartbeatAck) && !Js8Message::isAcceptedCall(command.from)) {
        // P-50: never an automatic transmission to a sender that is no valid callsign (false decode, "<....>").
        ctx.autoReply = false;
        ctx.heartbeatAck = false;
        appendLog(QStringLiteral("JS8: no automatic reply to %1 (no valid callsign).").arg(command.from));
    }
    bool senderBlocked = false;
    // B 22.12. (P-50, KWY/A9803E): a sender shown grey is never answered automatically. The lists show the SNR of the
    // last frame, a command carries that of its first one: the weaker of both counts.
    int weakestSnr = command.snrDb;
    if (const auto heard = m_js8Heard.constFind(command.from); heard != m_js8Heard.constEnd()) weakestSnr = qMin(weakestSnr, heard->snrDb);
    if ((ctx.autoReply || ctx.heartbeatAck) && js8DoubtfulDecode(command.from, weakestSnr)) {
        senderBlocked = true;
        ctx.autoReply = false;
        ctx.heartbeatAck = false;
        appendLog(QStringLiteral("JS8: no automatic reply to %1 (weak frame with an unusual callsign).").arg(command.from));
    }
    if ((ctx.autoReply || ctx.heartbeatAck) && !command.from.isEmpty()) {
        // Central block list (Filter menu): no automatic reply to blocked countries/continents.
        // ... whoever is behind the sender of a relayed message, or the next station on its way, counts too.
        QString blockReason;
        for (const QString &call : Js8AutoReply::parseRelayPath(command.from, command.text) + QStringList{Js8AutoReply::relayTarget(command)}) {
            if (blockReason.isEmpty() && !call.isEmpty()) blockReason = ftAutoQsoFilterReason(Js8Message::baseCallsign(call));
        }
        if (!blockReason.isEmpty()) {
            senderBlocked = true;
            ctx.autoReply = false;
            ctx.heartbeatAck = false;
            static QString lastBlocked;
            if (lastBlocked != command.from) {
                lastBlocked = command.from;
                appendLog(QStringLiteral("JS8: no automatic reply to %1 (%2).").arg(command.from, blockReason));
            }
        }
    }
    ctx.relay = m_chkJs8Relay != nullptr && m_chkJs8Relay->isChecked();
    ctx.heardRecentFirst = js8RecentCalls();
    ctx.heardReport = [this](const QString &call) -> QString {
        const QDateTime now = QDateTime::currentDateTimeUtc();
        for (const Js8Heard &h : m_js8Heard) {
            if ((h.call == call || Js8Message::baseCallsign(h.call) == call) && h.utc.msecsTo(now) <= kJs8HeardAgingMs)
                return QStringLiteral("%1 (%2)").arg(Js8Message::formatSnr(h.snrDb), Js8AutoReply::since(h.utc, now)).trimmed();
        }
        return QString();
    };
    // AGN? repeats a message only to the station it was for, or one that was for everybody.
    if (m_js8LastTextTo.isEmpty() || m_js8LastTextTo.startsWith(QLatin1Char('@')) ||
        Js8Message::baseCallsign(m_js8LastTextTo) == Js8Message::baseCallsign(command.from)) ctx.lastTx = m_js8LastTxText;
    ctx.inbox = &m_js8Inbox;
    ctx.dialHz = m_lastRigFrequencyHz;
    // No answer to "QUERY MSG id" either, not even a prepared one.
    if (senderBlocked && command.command == QStringLiteral(" QUERY")) return;
    const Js8ReplyAction action = Js8AutoReply::process(command, ctx);

    if (!action.note.isEmpty()) appendLog(action.note);
    if (action.inboxId > 0) {
        js8AppendRx(QStringLiteral("%1  %2").arg(QDateTime::currentDateTimeUtc().time().toString(QStringLiteral("HH:mm:ss")),
                                                 M3I18n::text(QStringLiteral("JS8 inbox: new message from %1")).arg(command.from)),
                    QColor(255, 120, 60));
        js8UpdateInboxButton();
        QApplication::alert(this);
    }
    if (action.storedId > 0) js8UpdateInboxButton();
    if (action.reply.isEmpty()) return;

    const bool hbReply = action.lowPriority;   // heartbeat acknowledgement / broadcast answer
    const bool automatic = hbReply ? js8Stage >= 2 : (js8Stage >= 3 && m_chkJs8Auto != nullptr && m_chkJs8Auto->isChecked());
    if (automatic && !m_js8WatchdogTripped) {
        // P-50, B 22.12.: directed commands (SNR?, INFO?, MSG ...) of a blocked station or of a sender without an
        // amateur callsign get no automatic answer either (the checks above only cover heartbeats and @ALLCALL).
        if (senderBlocked || !Js8Message::isAcceptedCall(command.from)) return;
        // Asked again while this stored message is on its way (JS8Call repeats a query): once is enough.
        if (action.deliverId > 0 && action.deliverId == m_js8PendingDeliverId && (m_nativeWeakSignalTxPending || m_txRunning || m_txPreparationPending)) return;
        const bool broadcast = action.allCall || action.lowPriority;
        const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
        if (broadcast) {
            const qint64 last = m_js8AllCallReplyMs.value(command.from, 0);
            if (last > 0 && nowMs - last < kJs8AllCallReplyMs) return;
            m_js8AllCallReplyMs.insert(command.from, nowMs);
        } else {
            // Callsigns are unauthenticated: a station repeating directed
            // queries or relays must not key this transmitter without limit.
            auto &budget = m_js8DirectedReplyBudget[command.from];
            if (budget.first == 0 || nowMs - budget.first >= kJs8DirectedReplyWindowMs) budget = {nowMs, 0};
            if (budget.second >= kJs8DirectedReplyLimit) {
                appendLog(QStringLiteral("JS8 automatic reply to %1 suppressed (rate limit)").arg(command.from));
                return;
            }
            ++budget.second;
        }
        // Heartbeat acknowledgements go to a free offset of the HB sub-band;
        // answers to directed queries to the TX offset.
        js8Enqueue(action.reply, action.lowPriority,
                   QStringLiteral("reply to %1%2").arg(command.from, command.command),
                   action.lowPriority ? js8FreeHeartbeatOffset() : 0, hbReply ? 2 : 3, action.deliverId);
    } else if (action.toMe && !action.allCall && m_editJs8Tx != nullptr && m_editJs8Tx->text().trimmed().isEmpty()) {
        m_editJs8Tx->setText(action.reply);
        m_js8PreparedDeliverId = action.deliverId;
        m_js8PreparedDeliverText = Js8Message::normalizeText(action.reply);
        if (m_lblJs8TxStatus != nullptr)
            setPlainLabel(m_lblJs8TxStatus, uiText("js8_reply_prepared", "Reply prepared in the message field; press Send to transmit it (AUTO is off)."));
    }
}

// B 21.12. (P-50): a weak frame whose sender passes the callsign check but looks unusual - three or more digits in
// the call ("YY773U") or a prefix/suffix that is neither a digit, one or two letters, a prefix with a digit (VK2, KH6)
// nor a common suffix ("/FSV") - is probably a false decode. It stays in the lists, shown grey, and is never answered automatically (B 22.12.).
static bool js8DoubtfulDecode(const QString &call, int snrDb)
{
    if (snrDb >= -24 || call.isEmpty() || call.startsWith(QLatin1Char('@')) || call.contains(QStringLiteral("....")))
        return false;
    if (M3Profile::isCb() && Js8Message::isCbCallsign(call)) return false;   // CB callsigns often have three digits
    static const QRegularExpression manyDigits(QStringLiteral("[0-9]{3,}"));
    static const QRegularExpression shortPart(QStringLiteral("^(?:[0-9]|[A-Z]{1,2}|[A-Z0-9]*[0-9][A-Z0-9]*|QRP|QRPP)$"));
    const QStringList parts = call.trimmed().toUpper().split(QLatin1Char('/'));
    // The callsign is the longest part; every other part is a prefix or suffix.
    int callIndex = 0;
    for (int i = 1; i < parts.size(); ++i)
        if (parts.at(i).size() > parts.at(callIndex).size()) callIndex = i;
    for (int i = 0; i < parts.size(); ++i) {
        if (i == callIndex) {
            if (manyDigits.match(parts.at(i)).hasMatch()) return true;
        } else if (!shortPart.match(parts.at(i)).hasMatch()) {
            return true;
        }
    }
    return false;
}

void MainWindow::js8RefreshActivity()
{
    if (m_tableJs8Band == nullptr) return;
    QVector<Js8Activity> rows = m_js8Activity;
    std::sort(rows.begin(), rows.end(), [](const Js8Activity &l, const Js8Activity &r) { return l.offsetHz < r.offsetHz; });
    const QString myCall = stationCallsign().trimmed().toUpper();
    m_tableJs8Band->setRowCount(rows.size());
    for (int r = 0; r < rows.size(); ++r) {
        const Js8Activity &a = rows.at(r);
        auto *offset = new QTableWidgetItem(QString::number(qRound(a.offsetHz)));
        auto *utc = new QTableWidgetItem(a.utc.toUTC().time().toString(QStringLiteral("HH:mm:ss")));
        auto *snr = new QTableWidgetItem(QString::number(a.snrDb));
        auto *speed = new QTableWidgetItem(QString(QLatin1Char(Js8Mode::parameters(a.submode).letter)));
        speed->setData(Qt::UserRole, int(a.submode));
        speed->setToolTip(Js8Mode::submodeName(a.submode));
        auto *text = new QTableWidgetItem(a.text.trimmed() + (a.complete ? QStringLiteral(" ✓") : QString()));
        text->setData(Qt::UserRole, a.from);
        // Received text: never let Qt detect it as rich text (HTML tags, images).
        text->setToolTip(Qt::convertFromPlainText(a.text.trimmed()));
        const bool otherSpeed = a.submode != currentJs8Submode();
        if (!myCall.isEmpty() && a.text.contains(myCall)) {
            for (auto *item : {offset, utc, snr, speed, text}) item->setForeground(QColor(255, 120, 60));
        } else if (otherSpeed) {
            for (auto *item : {offset, utc, snr, speed, text}) item->setForeground(QColor(140, 140, 140));
        } else if (js8DoubtfulDecode(a.from, a.snrDb)) {
            for (auto *item : {offset, utc, snr, speed, text}) {
                item->setForeground(QColor(140, 140, 140));
                item->setToolTip(uiText("js8_doubtful_decode", "Weak frame with an unusual callsign: probably a false decode."));
            }
        }
        m_tableJs8Band->setItem(r, 0, offset);
        m_tableJs8Band->setItem(r, 1, utc);
        m_tableJs8Band->setItem(r, 2, snr);
        m_tableJs8Band->setItem(r, 3, speed);
        m_tableJs8Band->setItem(r, 4, text);
    }
}

void MainWindow::js8RefreshCalls()
{
    if (m_tableJs8Calls == nullptr) return;
    QVector<Js8Heard> rows;
    for (const Js8Heard &h : m_js8Heard) rows << h;
    std::sort(rows.begin(), rows.end(), [](const Js8Heard &l, const Js8Heard &r) { return l.utc > r.utc; });
    m_tableJs8Calls->setRowCount(rows.size());
    for (int r = 0; r < rows.size(); ++r) {
        const Js8Heard &h = rows.at(r);
        const QList<QTableWidgetItem *> items{new QTableWidgetItem(h.call), new QTableWidgetItem(QString::number(h.snrDb)),
                                              new QTableWidgetItem(h.grid),
                                              new QTableWidgetItem(h.utc.toUTC().time().toString(QStringLiteral("HH:mm:ss"))),
                                              new QTableWidgetItem(QString::number(qRound(h.offsetHz)))};
        const bool doubtful = js8DoubtfulDecode(h.call, h.snrDb);
        for (int c = 0; c < items.size(); ++c) {
            if (doubtful) {
                items.at(c)->setForeground(QColor(140, 140, 140));
                items.at(c)->setToolTip(uiText("js8_doubtful_decode", "Weak frame with an unusual callsign: probably a false decode."));
            }
            m_tableJs8Calls->setItem(r, c, items.at(c));
        }
    }
}

void MainWindow::clearJs8Activity()
{
    m_js8Activity.clear();
    m_js8Heard.clear();
    m_js8Commands.clear();
    if (m_txtJs8Rx != nullptr) m_txtJs8Rx->clear();
    js8RefreshActivity();
    js8RefreshCalls();
}

// Frame k of n is on air from start + k*period.  The status line shows the slot
// and the message with the sent part grey, the frame on air highlighted and
// the rest unchanged.
void MainWindow::js8BeginTxProgress(qint64 startUtcMs)
{
    const Js8Mode::Submode submode = currentJs8Submode();
    m_js8TxFrameTexts.clear();
    for (const Js8Message::Frame &f : std::as_const(m_js8PendingFrames))
        m_js8TxFrameTexts << Js8Message::unpack(f.frame, f.bits, submode).text;
    const Js8Mode::Parameters parameters = Js8Mode::parameters(submode);
    m_js8TxPeriodMs = parameters.periodSeconds * 1000;
    m_js8TxSignalMs = parameters.startDelayMs + qint64(79) * parameters.nsps * 1000 / 12000;   // 79 symbols at 12 kHz
    if (m_js8PendingAutoClass > 0)
        m_js8AutoTx.append({startUtcMs, qint64(m_js8TxPeriodMs) * qMax(1, int(m_js8PendingFrames.size()))});
    m_js8TxStartUtcMs = startUtcMs;
    m_js8TxEnd = Js8TxEnd::OnAir;
    m_js8TxEndElapsedMs = -1;
    m_js8TxClockOffsetMs = QDateTime::currentMSecsSinceEpoch() - startUtcMs;
    m_js8TxClock.start();
    if (!m_js8TxProgressTimer.isActive()) {
        m_js8TxProgressTimer.setInterval(250);
        connect(&m_js8TxProgressTimer, &QTimer::timeout, this, &MainWindow::updateJs8TxProgress, Qt::UniqueConnection);
        m_js8TxProgressTimer.start();
    }
    updateJs8TxProgress();
}

void MainWindow::updateJs8TxProgress()
{
    const int n = m_js8TxFrameTexts.size();
    if (n == 0 || m_js8TxPeriodMs <= 0 || m_lblJs8TxStatus == nullptr) {
        m_js8TxProgressTimer.stop();
        return;
    }
    const qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - m_js8TxStartUtcMs;
    const qint64 total = qint64(n) * m_js8TxPeriodMs;
    const bool onAir = (m_txRunning || m_txPreparationPending) && m_js8TxEnd == Js8TxEnd::OnAir;
    const int current = int(qBound<qint64>(qint64{0}, elapsed / m_js8TxPeriodMs, qint64(n - 1)));
    const auto mmss = [](qint64 ms) {
        const qint64 s = qMax<qint64>(qint64{0}, ms / 1000);
        return QStringLiteral("%1:%2").arg(s / 60).arg(s % 60, 2, 10, QLatin1Char('0'));
    };
    QString html;
    bool finished = false;
    // The end is what the audio path reported: the audio ran out (complete; a frame ends before its slot), it was
    // stopped, or it failed. Without such a report (ended before audio started) it counts as stopped.
    const bool complete = !onAir && m_js8TxEnd == Js8TxEnd::Complete;
    // Stopped or failed: the frames whose signal had ended by then went out (a stop in the gap after a frame keeps it).
    const qint64 endedAt = m_js8TxEndElapsedMs >= 0 ? m_js8TxEndElapsedMs : elapsed;
    int sentFrames = 0;
    while (sentFrames < n && endedAt >= qint64(sentFrames) * m_js8TxPeriodMs + m_js8TxSignalMs) ++sentFrames;
    if (!onAir && (elapsed >= 0 || m_js8TxEnd != Js8TxEnd::OnAir)) {
        finished = true;
        if (complete) html = uiText("js8_tx_done", "JS8 TX done: %1 slot(s)").arg(n).toHtmlEscaped();
        else if (m_js8TxEnd == Js8TxEnd::Failed)
            html = uiText("js8_tx_failed_at", "JS8 TX failed in slot %1 of %2").arg(current + 1).arg(n).toHtmlEscaped();
        else html = uiText("js8_tx_stopped_at", "JS8 TX stopped in slot %1 of %2").arg(current + 1).arg(n).toHtmlEscaped();
    } else {
        html = uiText("js8_tx_progress", "JS8 TX: slot %1 of %2 · %3 / %4")
                   .arg(current + 1).arg(n).arg(mmss(elapsed), mmss(total)).toHtmlEscaped();
    }
    html += QStringLiteral(" &nbsp;—&nbsp; ");   // one line: the status field is single-line
    for (int i = 0; i < n; ++i) {
        const QString part = m_js8TxFrameTexts.at(i).toHtmlEscaped();
        // Complete: every frame went out. Stopped or failed: the frame on air at that moment did not go out whole.
        const bool sent = complete ? true : (finished ? i < sentFrames : i < current);
        if (sent) html += QStringLiteral("<span style=\"color:#2e9b57;text-decoration:line-through\">%1</span>").arg(part);
        else if (i == current && !finished)
            html += QStringLiteral("<span style=\"background:#c03030;color:#ffffff;font-weight:bold\">%1</span>").arg(part);
        else html += QStringLiteral("<span style=\"font-weight:600\">%1</span>").arg(part);
    }
    m_lblJs8TxStatus->setTextFormat(Qt::RichText);
    m_lblJs8TxStatus->setText(html);
    if (finished) m_js8TxProgressTimer.stop();
}

void MainWindow::js8SendFromEditor()
{
    if (m_editJs8Tx == nullptr) return;
    const QString text = m_editJs8Tx->text();
    if (text.trimmed().isEmpty()) return;
    const QString to = js8SendTarget();
    if (to.isEmpty()) return;   // invalid target: message shown, nothing sent
    // B 20.12.: while the operator's message waits or is on air, Send updates it (frames not yet sent).
    if (js8UpdatePendingMessage(text, to)) return;
    js8Send(text, to);
    if (!m_js8PendingFrames.isEmpty() && (m_nativeWeakSignalTxPending || m_txRunning || m_txPreparationPending)) {
        // The text stays in the editor to be corrected or extended until it is sent.
        m_js8EditorSentText = text;
        m_js8PendingSendTo = to;
        if (to.startsWith(QLatin1Char('@'))) js8RememberGroup(to);
    }
    js8SyncSendButton();
}

void MainWindow::js8SyncSendButton()
{
    if (m_btnJs8Send == nullptr) return;
    const bool editable = !m_js8EditorSentText.isEmpty() && m_js8PendingAutoClass == 0 &&
                          (m_nativeWeakSignalTxPending || m_txRunning || m_txPreparationPending);
    const QString label = editable ? uiText("js8_send_update", "Update") : uiText("js8_send", "Send");
    if (m_btnJs8Send->text() != label) {
        m_btnJs8Send->setText(label);
        m_btnJs8Send->setToolTip(editable
            ? uiText("js8_send_update_tooltip", "The message is waiting or on air: correct or extend the text and press Update. Frames already sent stay; the rest is sent as edited.")
            : uiText("js8_send_tooltip", "Transmit the message from the next period on (one frame per period)."));
    }
}

// The addressee actually used: an @group typed at the start of the text overrides the To field.
static void js8SplitTarget(const QString &text, const QString &to, QString *target, QString *body)
{
    *target = to.trimmed().toUpper();
    *body = text.trimmed().toUpper();
    if (body->startsWith(QLatin1Char('@'))) {
        const int sp = body->indexOf(QLatin1Char(' '));
        *target = body->left(sp < 0 ? body->size() : sp);
        *body = sp < 0 ? QString() : body->mid(sp + 1).trimmed();
    }
}

// The operator sends the prepared answer with a stored message, complete (text may follow it).
bool MainWindow::js8CarriesPreparedMessage(const QString &text) const
{
    return m_js8PreparedDeliverId > 0 && !m_js8PreparedDeliverText.isEmpty() && Js8Message::normalizeText(text).startsWith(m_js8PreparedDeliverText);
}

bool MainWindow::js8UpdatePendingMessage(const QString &text, const QString &to)
{
    const bool pending = m_nativeWeakSignalTxPending || m_txRunning || m_txPreparationPending;
    if (!pending || m_js8EditorSentText.isEmpty() || m_js8PendingAutoClass != 0) return false;
    if (to != m_js8PendingSendTo) {
        setPlainLabel(m_lblJs8TxStatus, uiText("js8_update_other_to", "The message on air goes to %1; stop it first to send to another station.").arg(m_js8PendingSendTo));
        return true;
    }
    if (text == m_js8EditorSentText) return true;   // nothing changed
    {   // P 20.12. (U-P019): the same group check as for the first Send; on refusal the waiting message stays as it is.
        QString target, body;
        js8SplitTarget(text, to, &target, &body);
        if (target.startsWith(QLatin1Char('@')) && js8IsStationOnlyCommand(body)) {
            setPlainLabel(m_lblJs8TxStatus, uiText("js8_group_command_refused", "This command can only be sent to one station, not to a group or @ALLCALL: select a station first."));
            return true;
        }
    }
    const QString myCall = stationCallsign().trimmed().toUpper();
    const Js8Mode::Submode submode = currentJs8Submode();
    const auto frames = Js8Message::buildFrames(myCall, stationLocator(), to, text, submode, true);
    if (frames.isEmpty()) {
        setPlainLabel(m_lblJs8TxStatus, uiText("js8_cannot_encode", "This text cannot be sent in JS8."));
        return true;
    }
    if (!m_js8Live) {
        // Still being prepared (armed, no waveform yet): prepare the edited message instead.
        if (m_txRunning) return true;
        cancelNativeWeakSignalPeriodTx(QStringLiteral("operator update"));
        js8Transmit(text, to, false);
        m_js8EditorSentText = text;
        js8SyncSendButton();
        return true;
    }
    // Frames that start within 1.5 s (or have started) are fixed. While armed, the slot start counts from now.
    const int rate = m_js8Live->sampleRate;
    qint64 leadMs = 1500;
    if (m_nativeWeakSignalTxPending && !m_txRunning && m_nativeWeakSignalTxBoundaryUtcMs > 0)
        leadMs -= qMax(qint64{0}, m_nativeWeakSignalTxBoundaryUtcMs - QDateTime::currentMSecsSinceEpoch());
    QString why;
    if (!m_js8Live->replaceFrames(frames, int(leadMs * rate / 1000), &why)) {
        setPlainLabel(m_lblJs8TxStatus, why == QStringLiteral("late")
            ? uiText("js8_update_late", "Too late for the next frame; press Update again.")
            : uiText("js8_update_sent", "The part already sent cannot be changed; only the text not sent yet can be corrected or extended."));
        return true;
    }
    m_js8PendingFrames = frames;
    m_js8PendingText = Js8Message::preview(frames, submode).trimmed();
    m_js8PendingTo.clear();
    for (const Js8Message::Frame &f : frames) {
        const Js8Message::Unpacked u = Js8Message::unpack(f.frame, f.bits, submode);
        if (u.directed && !u.to.trimmed().isEmpty()) { m_js8PendingTo = u.to.trimmed().toUpper(); break; }
    }
    if (m_txRunning) {
        m_js8TxFrameTexts.clear();
        for (const Js8Message::Frame &f : std::as_const(frames)) m_js8TxFrameTexts << Js8Message::unpack(f.frame, f.bits, submode).text;
    }
    m_js8EditorSentText = text;
    if (!js8CarriesPreparedMessage(text)) m_js8PendingDeliverId = -1;
    SessionDiagnostics::instance().record("js8.tx.update", {{"frames", int(frames.size())}, {"on_air", m_txRunning}});
    const QString done = uiText("js8_update_done", "JS8 message updated: %1 frame(s).").arg(frames.size());
    appendLog(done);
    if (!m_txRunning) setPlainLabel(m_lblJs8TxStatus, done + QStringLiteral(" \u2013 ") + m_js8PendingText);
    return true;
}

// The target of free text: a callsign or an @group; an empty field means the
// default @ALLCALL, anything else is refused (JS8 text never goes out without
// a valid target).
void MainWindow::js8SendStationCommand(const QString &command)
{
    const QString to = m_editJs8To != nullptr ? m_editJs8To->text().trimmed().toUpper() : QString();
    if (to.isEmpty() || to.startsWith(QLatin1Char('@')) || !Js8Message::isAcceptedCall(to)) {
        setPlainLabel(m_lblJs8TxStatus, uiText("js8_select_station", "Select a station first (click it in the heard list)."));
        return;
    }
    js8Send(command, to);
}

bool MainWindow::js8IsStationOnlyCommand(const QString &text)
{
    static const QRegularExpression re(QStringLiteral(
        "^(?:SNR\\?|HEARING\\?|GRID\\?|STATUS\\?|INFO\\?|AGN\\?|QUERY(?:\\s|$)|MSG(?:\\s|$))"));
    return re.match(text.trimmed().toUpper()).hasMatch();
}

QString MainWindow::js8SendTarget(bool report)
{
    QString to = m_editJs8To != nullptr ? m_editJs8To->text().trimmed().toUpper() : QString();
    if (to.isEmpty()) to = QStringLiteral("@ALLCALL");
    static const QRegularExpression group(QStringLiteral("^@[A-Z0-9]{2,12}$"));
    const bool valid = to.startsWith(QLatin1Char('@'))
        ? (group.match(to).hasMatch() && to != QLatin1String("@APRSIS") && to != QLatin1String("@JS8NET"))
        : Js8Message::isAcceptedCall(to);
    if (!valid) {
        if (report && m_lblJs8TxStatus != nullptr)
            setPlainLabel(m_lblJs8TxStatus, uiText("js8_target_invalid", "The target must be a callsign or an @group (e.g. @ALLCALL, @EMCOMM)."));
        return QString();
    }
    return to;
}

void MainWindow::js8LoadGroups()
{
    m_js8Groups = js8Settings().value(QStringLiteral("JS8/groups")).toStringList();
    for (QString &g : m_js8Groups) g = g.trimmed().toUpper();
    m_js8Groups.removeAll(QString());
    m_js8Groups.removeAll(QStringLiteral("@ALLCALL"));
    m_js8Groups.removeDuplicates();
    m_js8Groups.prepend(QStringLiteral("@ALLCALL"));
    js8RebuildTargetMenu();
}

void MainWindow::js8RememberGroup(const QString &groupIn)
{
    const QString group = groupIn.trimmed().toUpper();
    if (!group.startsWith(QLatin1Char('@')) || m_js8Groups.contains(group)) return;
    m_js8Groups.append(group);
    while (m_js8Groups.size() > 31) m_js8Groups.removeAt(1);   // keep @ALLCALL
    QStringList saved = m_js8Groups;
    saved.removeFirst();
    js8Settings().setValue(QStringLiteral("JS8/groups"), saved);
    js8RebuildTargetMenu();
}

void MainWindow::js8ForgetGroup(const QString &group)
{
    if (group == QLatin1String("@ALLCALL") || !m_js8Groups.removeAll(group)) return;
    QStringList saved = m_js8Groups;
    saved.removeFirst();
    js8Settings().setValue(QStringLiteral("JS8/groups"), saved);
    js8RebuildTargetMenu();
}

void MainWindow::js8RebuildTargetMenu()
{
    if (m_menuJs8To == nullptr) return;
    m_menuJs8To->clear();
    for (const QString &g : std::as_const(m_js8Groups)) {
        QAction *a = m_menuJs8To->addAction(g);
        connect(a, &QAction::triggered, this, [this, g]() {
            m_editJs8To->setText(g);
            js8OperatorActivity();
        });
    }
    if (m_js8Groups.size() > 1) {
        m_menuJs8To->addSeparator();
        QMenu *forget = m_menuJs8To->addMenu(uiText("js8_to_forget", "Forget group"));
        for (const QString &g : std::as_const(m_js8Groups)) {
            if (g == QLatin1String("@ALLCALL")) continue;
            connect(forget->addAction(g), &QAction::triggered, this, [this, g]() { js8ForgetGroup(g); });
        }
    }
}

void MainWindow::js8Send(const QString &text, const QString &to)
{
    js8OperatorActivity();
    js8Transmit(text, to, false);
}

bool MainWindow::js8Transmit(const QString &text, const QString &to, bool automatic, int txHz, int autoClass,
                             bool needsAutoReply)
{
    if (ui != nullptr && ui->cmbMode != nullptr && !Js8Mode::isMode(ui->cmbMode->currentText())) {
        if (automatic) return false;
        ui->cmbMode->setCurrentText(Js8Mode::familyName());
    }
    const QString myCall = stationCallsign().trimmed().toUpper();
    if (myCall.isEmpty()) {
        setPlainLabel(m_lblJs8TxStatus, uiText("js8_need_call", "Enter your callsign in the settings first."));
        return false;
    }
    if (m_txRunning || m_nativeWeakSignalTxPending || m_txPreparationPending) {
        if (!automatic)
            setPlainLabel(m_lblJs8TxStatus, uiText("js8_tx_busy", "A transmission is already running or armed; press STOP to cancel it."));
        return false;
    }
    if (!automatic) {
        // Queries answered automatically (INFO? GRID? ...) go to one station,
        // never to a group or @ALLCALL (the whole band would answer).
        QString target, body;
        js8SplitTarget(text, to, &target, &body);
        if (target.startsWith(QLatin1Char('@')) && js8IsStationOnlyCommand(body)) {
            setPlainLabel(m_lblJs8TxStatus, uiText("js8_group_command_refused", "This command can only be sent to one station, not to a group or @ALLCALL: select a station first."));
            return false;
        }
    }
    const Js8Mode::Submode submode = currentJs8Submode();
    const auto frames = Js8Message::buildFrames(myCall, stationLocator(), to, text, submode, true);
    if (frames.isEmpty()) {
        setPlainLabel(m_lblJs8TxStatus, uiText("js8_cannot_encode", "This text cannot be sent in JS8."));
        return false;
    }
    m_js8PendingFrames = frames;
    m_js8PendingText = Js8Message::preview(frames, submode).trimmed();
    m_js8PendingDeliverId = !automatic && js8CarriesPreparedMessage(text) ? m_js8PreparedDeliverId : -1;   // automatic: js8Tick()
    m_js8PendingAutoClass = automatic ? qBound(1, autoClass, 3) : 0;
    // P re-check 36ceced: the addressee that is actually encoded (a target typed into the text, "DL1ABC ..." or
    // "@ALLCALL ...", overrides the To field); no directed frame = no single addressee.
    m_js8PendingTo.clear();
    for (const Js8Message::Frame &f : frames) {
        const Js8Message::Unpacked u = Js8Message::unpack(f.frame, f.bits, submode);
        if (u.directed && !u.to.trimmed().isEmpty()) { m_js8PendingTo = u.to.trimmed().toUpper(); break; }
    }
    m_js8PendingNeedsAutoReply = automatic && needsAutoReply;
    m_js8TxProgressTimer.stop();
    m_js8PendingTxHz = txHz;
    m_js8LastTxText = Js8Message::normalizeText(text);
    m_js8LastTextTo = m_js8PendingTo;
    const int hz = txHz > 0 ? txHz : (m_spinJs8TxFreq != nullptr ? m_spinJs8TxFreq->value() : 1500);
    const Js8Mode::Parameters p = Js8Mode::parameters(submode);
    setPlainLabel(m_lblJs8TxStatus, M3I18n::text(QStringLiteral("JS8 TX: %1 frame(s), %2 s: %3"))
                                  .arg(frames.size())
                                  .arg(frames.size() * p.periodSeconds)
                                  .arg(m_js8PendingText));
    js8AppendRx(QStringLiteral("%1  %2  %3 Hz  %4")
                    .arg(QDateTime::currentDateTimeUtc().time().toString(QStringLiteral("HH:mm:ss")),
                         automatic ? QStringLiteral("AUTO") : QStringLiteral("TX"))
                    .arg(hz)
                    .arg(m_js8PendingText),
                QColor(255, 80, 80));
    startImageTx();
    const bool started = m_nativeWeakSignalTxPending || m_txRunning || m_txPreparationPending;
    if (!started && automatic) {
        m_js8PendingFrames.clear();
        m_js8PendingTxHz = 0;
    }
    return started;
}

// B 17.12.2026: a QSY plan entry waits for a running JS8 QSO also between its messages: one station (not a @group) in To
// and the last exchange with it (heard from it or own transmission end) at most 3 minutes ago. Without that limit a
// forgotten To field would hold the plan for ever.
bool MainWindow::js8QsoRunning(qint64 nowUtcMs) const
{
    if (ui == nullptr || ui->cmbMode == nullptr || !Js8Mode::isMode(ui->cmbMode->currentText()) || m_editJs8To == nullptr)
        return false;
    const QString partner = m_editJs8To->text().trimmed().toUpper();
    if (partner.isEmpty() || partner.startsWith(QLatin1Char('@'))) return false;
    constexpr qint64 kQsoGapMs = 3 * 60 * 1000;
    qint64 last = 0;
    const auto heard = m_js8Heard.constFind(partner);
    if (heard != m_js8Heard.constEnd() && heard->utc.isValid()) last = heard->utc.toMSecsSinceEpoch();
    // Own transmission: its real end, and only if it went to this station (P re-check 19.12.).
    if (m_js8LastTxEndUtcMs > 0 && m_js8LastTxTo == partner) last = qMax(last, m_js8LastTxEndUtcMs);
    return last > 0 && nowUtcMs - last <= kQsoGapMs;
}

// R-U-P016: the same rule as js8Tick() applies when the slot of an automatic message starts and whenever the stage
// changes (stage menu, Auto off, QSY plan start or entry) while it is armed.
bool MainWindow::js8PendingAutoTxPermitted() const
{
    if (m_js8PendingAutoClass <= 0) return true;   // the operator's own send
    if (m_js8WatchdogTripped) return false;
    const int stage = js8AutoStage();
    const bool autoReply = stage >= 3 && m_chkJs8Auto != nullptr && m_chkJs8Auto->isChecked();
    return stage >= m_js8PendingAutoClass && !(m_js8PendingNeedsAutoReply && !autoReply);
}

void MainWindow::dropJs8PendingAutoTxIfNotPermitted(const QString &reason)
{
    if (m_js8PendingAutoClass <= 0 || !m_nativeWeakSignalTxPending || !Js8Mode::isMode(m_nativeWeakSignalTxMode)) return;
    if (js8PendingAutoTxPermitted()) return;
    SessionDiagnostics::instance().record("js8.auto_tx_dropped", {{"reason", reason}, {"class", m_js8PendingAutoClass},
                                                                   {"stage", js8AutoStage()}});
    cancelNativeWeakSignalPeriodTx(reason);
    m_js8PendingFrames.clear();
    m_js8PendingTxHz = 0;
    m_js8PendingAutoClass = 0;
    m_js8PendingNeedsAutoReply = false;
    const QString text = uiText("js8_auto_tx_dropped", "Automatic JS8 transmission not sent: the TX stage no longer allows it.");
    if (m_lblJs8TxStatus != nullptr) setPlainLabel(m_lblJs8TxStatus, text);
    appendLog(text);
}

int MainWindow::js8AutoStage() const
{
    if (ui == nullptr || ui->cmbMode == nullptr || !Js8Mode::isMode(ui->cmbMode->currentText()) || !autoTxPermitted()) return 0;
    return currentTxStage();
}

void MainWindow::js8Enqueue(const QString &text, bool lowPriority, const QString &reason, int txHz, int autoClass, int deliverId)
{
    const QString clean = Js8Message::normalizeText(text);
    if (clean.isEmpty()) return;
    for (const Js8QueuedTx &q : m_js8TxQueue)
        if (q.text == clean) return;
    if (m_js8TxQueue.size() >= kJs8MaxQueue) {
        appendLog(QStringLiteral("JS8 TX queue full; dropped: %1").arg(clean));
        return;
    }
    Js8QueuedTx item;
    item.text = clean;
    item.lowPriority = lowPriority;
    item.reason = reason;
    item.txHz = txHz;
    item.queuedMs = QDateTime::currentMSecsSinceEpoch();
    item.autoClass = qBound(1, autoClass, 3);
    item.deliverId = deliverId;
    // Replies go before heartbeats, CQs and acknowledgements.
    int pos = m_js8TxQueue.size();
    if (!lowPriority) {
        pos = 0;
        while (pos < m_js8TxQueue.size() && !m_js8TxQueue.at(pos).lowPriority) ++pos;
    }
    m_js8TxQueue.insert(pos, item);
    appendLog(QStringLiteral("JS8 queued (%1): %2").arg(reason, clean));
}

void MainWindow::js8OperatorActivity()
{
    m_js8LastOperatorMs = QDateTime::currentMSecsSinceEpoch();
    if (m_js8WatchdogTripped) {
        m_js8WatchdogTripped = false;
        m_js8HeldBySwr = false;
        js8ScheduleRepeats();
        if (m_lblJs8TxStatus != nullptr) m_lblJs8TxStatus->clear();
    }
}

void MainWindow::js8ScheduleRepeats()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const int hb = m_cmbJs8HbInterval != nullptr ? m_cmbJs8HbInterval->currentData().toInt() : 0;
    const int cq = m_cmbJs8CqInterval != nullptr ? m_cmbJs8CqInterval->currentData().toInt() : 0;
    // The first repeat goes out soon after enabling, then every interval.
    m_js8NextHeartbeatMs = hb > 0 ? now + 5000 : 0;
    m_js8NextCqMs = cq > 0 ? now + 5000 : 0;
}

// The next repeats go out after a full interval (JS8 entered, held automation started again by the stage).
void MainWindow::js8ScheduleFullInterval()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const int hb = m_cmbJs8HbInterval != nullptr ? m_cmbJs8HbInterval->currentData().toInt() : 0;
    const int cq = m_cmbJs8CqInterval != nullptr ? m_cmbJs8CqInterval->currentData().toInt() : 0;
    m_js8NextHeartbeatMs = hb > 0 ? now + qint64(hb) * 60000 : 0;
    m_js8NextCqMs = cq > 0 ? now + qint64(cq) * 60000 : 0;
    m_js8SkipLogged.clear();
}

// P-56 (B 23.12.): the operator selecting an Auto stage in JS8 starts a held automation (SWR protection, idle watchdog)
// again, as it lifts the stop latch in FT8/FT4 and WSPR. Before, the stage showed Auto but nothing was sent.
void MainWindow::js8ResumeByStage()
{
    m_js8LastOperatorMs = QDateTime::currentMSecsSinceEpoch();
    m_js8SkipLogged.clear();
    if (!m_js8WatchdogTripped) return;
    SessionDiagnostics::instance().record("js8.auto_resumed", {{"held_by", m_js8HeldBySwr ? "swr" : "watchdog"}, {"stage", currentTxStage()}});
    m_js8WatchdogTripped = false;
    m_js8HeldBySwr = false;
    js8ScheduleFullInterval();
    if (m_lblJs8TxStatus != nullptr) m_lblJs8TxStatus->clear();
}

// An HB or CQ that is due and not sent is never silent: once per reason, not every second.
void MainWindow::js8NoteSkipped(const QString &what, const QString &key, const QString &reason)
{
    const QString id = what + QLatin1Char('|') + key;
    if (m_js8SkipLogged.contains(id)) return;
    m_js8SkipLogged.insert(id);
    appendLog(uiText("js8_auto_skipped_log", "JS8: %1 was due and is not sent: %2.").arg(what, reason));
    SessionDiagnostics::instance().record("js8.auto_skipped", {{"what", what}, {"reason", key}, {"stage", currentTxStage()}});
}

int MainWindow::js8FreeHeartbeatOffset() const
{
    // JS8Call sends heartbeats in 500..1000 Hz on an offset without recent
    // activity (findFreeFreqOffset(500, 1000, 50)).
    const Js8Mode::Submode submode = currentJs8Submode();
    const double bw = Js8Mode::parameters(submode).bandwidthHz();
    const QDateTime now = QDateTime::currentDateTimeUtc();
    for (int f = Js8Mode::kHeartbeatLowHz; f + bw <= double(Js8Mode::kHeartbeatHighHz); f += Js8Mode::kHeartbeatStepHz) {
        bool busy = false;
        for (const Js8Activity &a : m_js8Activity) {
            if (!a.utc.isValid() || a.utc.secsTo(now) > 120) continue;
            const double abw = Js8Mode::parameters(a.submode).bandwidthHz();
            if (a.offsetHz < f + bw + 10.0 && a.offsetHz + abw > f - 10.0) { busy = true; break; }
        }
        if (!busy) return f;
    }
    return m_spinJs8TxFreq != nullptr ? m_spinJs8TxFreq->value() : 1500;
}

int MainWindow::js8WaterfallPeriodMs() const
{
    return Js8Mode::parameters(currentJs8Submode()).periodSeconds * 1000;
}

// May an automatic transmission of this length start now? After every own transmission one whole period is for listening.
MainWindow::Js8AutoGate MainWindow::js8AutoGate(int periodSeconds, int frames, qint64 nowMs)
{
    const qint64 periodMs = qint64(qMax(1, periodSeconds)) * 1000;
    const qint64 needMs = periodMs * qMax(1, frames);
    if (needMs > kJs8AutoTxLimitMs) return Js8AutoGate::TooLong;
    // Armed now, it goes out at the next boundary: the period running now must have begun after the last transmission.
    if (m_js8LastTxEndUtcMs > 0 && m_js8LastTxEndUtcMs <= nowMs && nowMs / periodMs == m_js8LastTxEndUtcMs / periodMs)
        return Js8AutoGate::Wait;
    qint64 usedMs = 0;
    for (int i = m_js8AutoTx.size() - 1; i >= 0; --i) {
        // An entry from the future: the clock was set back; it would count for too long.
        if (nowMs - m_js8AutoTx.at(i).first > kJs8AutoTxWindowMs || m_js8AutoTx.at(i).first > nowMs + kJs8AutoTxLimitMs) m_js8AutoTx.removeAt(i);
        else usedMs += m_js8AutoTx.at(i).second;
    }
    if (usedMs + needMs <= kJs8AutoTxLimitMs) {
        m_js8AutoLimitLogged = false;
        return Js8AutoGate::Send;
    }
    if (!m_js8AutoLimitLogged) {
        m_js8AutoLimitLogged = true;
        appendLog(uiText("js8_auto_limit_log", "JS8: automatic transmissions paused, at most %1 min within %2 min.")
                      .arg(kJs8AutoTxLimitMs / 60000).arg(kJs8AutoTxWindowMs / 60000));
        SessionDiagnostics::instance().record("js8.auto_limit", {{"used_ms", usedMs}, {"need_ms", needMs}, {"queued", int(m_js8TxQueue.size())}});
    }
    return Js8AutoGate::Wait;
}

void MainWindow::js8Tick()
{
    const QDateTime nowUtc = QDateTime::currentDateTimeUtc();
    for (const Js8Command &command : m_js8Commands.expire(nowUtc)) js8ProcessCommand(command);
    if (ui == nullptr || ui->cmbMode == nullptr || !Js8Mode::isMode(ui->cmbMode->currentText())) return;

    const qint64 now = nowUtc.toMSecsSinceEpoch();
    // Without Auto mode (Settings), and while the QSY plan runs, no automatic
    // JS8 transmission at all (a plan switch to JS8 sent an overdue heartbeat).
    // TX design 16.12.: stage 1 HB beacon, stage 2 + replies to HB, stage 3 + all other automatic transmissions (CQ ...).
    const int js8Stage = js8AutoStage();
    const int hbMinutes = js8Stage >= 1 && m_cmbJs8HbInterval != nullptr ? m_cmbJs8HbInterval->currentData().toInt() : 0;
    const int cqMinutes = js8Stage >= 3 && m_cmbJs8CqInterval != nullptr ? m_cmbJs8CqInterval->currentData().toInt() : 0;
    const bool autoReply = js8Stage >= 3 && m_chkJs8Auto != nullptr && m_chkJs8Auto->isChecked();

    // Idle watchdog: no unattended transmissions for ever.
    const int watchdogMin = m_spinJs8Watchdog != nullptr ? m_spinJs8Watchdog->value() : 0;
    if (!m_js8WatchdogTripped && watchdogMin > 0 && (autoReply || hbMinutes > 0 || cqMinutes > 0) &&
        now - m_js8LastOperatorMs > qint64(watchdogMin) * 60000) {
        m_js8WatchdogTripped = true;
        m_js8TxQueue.clear();
        const QString text = uiText("js8_watchdog_tripped", "Automatic JS8 transmissions stopped by the idle watchdog. Any operator action resumes them.");
        if (m_lblJs8TxStatus != nullptr) setPlainLabel(m_lblJs8TxStatus, text);
        appendLog(text);
    }
    // What the selected stage would send now, also where automatic TX is not permitted (js8Stage is 0 then).
    const int chosenStage = currentTxStage();
    const bool hbDue = chosenStage >= 1 && m_js8NextHeartbeatMs > 0 && now >= m_js8NextHeartbeatMs;
    const bool cqDue = chosenStage >= 3 && m_js8NextCqMs > 0 && now >= m_js8NextCqMs;
    const QString dueName = hbDue ? QStringLiteral("HB") : QStringLiteral("CQ");
    if ((hbDue || cqDue) && !m_txRunning) {
        if (m_js8WatchdogTripped && m_js8HeldBySwr)
            js8NoteSkipped(dueName, QStringLiteral("swr"), uiText("js8_skip_swr", "stopped by the SWR protection; select the Auto stage again to start"));
        else if (m_js8WatchdogTripped)
            js8NoteSkipped(dueName, QStringLiteral("watchdog"), uiText("js8_skip_watchdog", "stopped by the idle watchdog; select the Auto stage again to start"));
        else if (!m_rxRunning && now - (hbDue ? m_js8NextHeartbeatMs : m_js8NextCqMs) >= 10000)   // not while RX restarts
            js8NoteSkipped(dueName, QStringLiteral("rx"), uiText("js8_skip_rx", "RX is off"));
        else if (m_rxRunning && js8Stage < 1)
            js8NoteSkipped(dueName, QStringLiteral("not_permitted"), uiText("js8_skip_not_permitted", "automatic TX is not permitted here (band, frequency or QSY plan)"));
    }
    if (m_js8WatchdogTripped || !m_rxRunning) return;

    // Heartbeat and CQ repeats pause while a station is selected (QSO).
    // Only a station in To (not the default @ALLCALL or another @group) counts as a QSO.
    const bool inQso = m_editJs8To != nullptr && !m_editJs8To->text().trimmed().isEmpty() &&
                       !m_editJs8To->text().trimmed().startsWith(QLatin1Char('@'));
    if (hbMinutes > 0 && m_js8NextHeartbeatMs > 0 && now >= m_js8NextHeartbeatMs) {
        m_js8NextHeartbeatMs = now + qint64(hbMinutes) * 60000;
        if (inQso)
            js8NoteSkipped(QStringLiteral("HB"), QStringLiteral("qso"), uiText("js8_skip_qso", "the station %1 is selected").arg(m_editJs8To->text().trimmed().toUpper()));
        else
            js8Enqueue(stationCallsign() + QStringLiteral(": ") + Js8Message::heartbeatText(stationLocator()), true,
                       QStringLiteral("heartbeat"), js8FreeHeartbeatOffset(), 1);
    }
    if (cqMinutes > 0 && m_js8NextCqMs > 0 && now >= m_js8NextCqMs) {
        m_js8NextCqMs = now + qint64(cqMinutes) * 60000;
        if (inQso)
            js8NoteSkipped(QStringLiteral("CQ"), QStringLiteral("qso"), uiText("js8_skip_qso", "the station %1 is selected").arg(m_editJs8To->text().trimmed().toUpper()));
        else js8Enqueue(Js8Message::cqText(stationLocator()), true, QStringLiteral("CQ"), 0, 3);
    }

    // Drop stale queued items (older than five minutes), then send the next.
    for (int i = m_js8TxQueue.size() - 1; i >= 0; --i)
        if (now - m_js8TxQueue.at(i).queuedMs > 5 * 60000) {
            if (m_js8TxQueue.at(i).lowPriority)
                js8NoteSkipped(m_js8TxQueue.at(i).reason == QLatin1String("heartbeat") ? QStringLiteral("HB") : m_js8TxQueue.at(i).reason, QStringLiteral("stale"), uiText("js8_skip_stale", "it could not be started within 5 minutes"));
            m_js8TxQueue.removeAt(i);
        }
    if (m_js8TxQueue.isEmpty() || m_txRunning || m_nativeWeakSignalTxPending || m_txPreparationPending) return;
    if (now < m_js8AutoRetryMs && m_js8AutoRetryMs - now <= kJs8AutoRetryMs) return;
    const Js8QueuedTx next = m_js8TxQueue.first();
    // Nobody has to be asked every second: without callsign or locator the start would open a warning each time.
    QString identity;
    if (!stationIdentityReady(&identity)) {
        js8NoteSkipped(next.reason == QLatin1String("heartbeat") ? QStringLiteral("HB") : next.reason, QStringLiteral("identity"), identity);
        m_js8TxQueue.removeFirst();
        return;
    }
    // Checked again right before TX: the stage may have dropped since the item was queued.
    if (js8Stage < next.autoClass || (next.autoClass >= 3 && !next.lowPriority && !autoReply)) {
        js8NoteSkipped(next.reason == QLatin1String("heartbeat") ? QStringLiteral("HB") : next.reason, QStringLiteral("stage"), uiText("js8_skip_stage", "the TX stage no longer allows it"));
        m_js8TxQueue.removeFirst();
        return;
    }
    const Js8Mode::Submode submode = currentJs8Submode();
    const int frames = int(Js8Message::buildFrames(stationCallsign().trimmed().toUpper(), stationLocator(), QString(), next.text, submode, true).size());
    switch (js8AutoGate(Js8Mode::parameters(submode).periodSeconds, frames, now)) {
    case Js8AutoGate::Wait: return;   // stays queued, at most five minutes (above)
    case Js8AutoGate::TooLong:
        appendLog(uiText("js8_auto_too_long", "JS8: automatic transmission dropped, %1 frames are too long: %2").arg(frames).arg(next.text.left(60)), M3::LogLevel::Safety);
        SessionDiagnostics::instance().record("js8.auto_too_long", {{"frames", frames}, {"reason", next.reason}});
        m_js8TxQueue.removeFirst();
        return;
    case Js8AutoGate::Send: break;
    }
    if (js8Transmit(next.text, QString(), true, next.txHz, next.autoClass, next.autoClass >= 3 && !next.lowPriority)) {
        m_js8PendingDeliverId = next.deliverId;
        m_js8TxQueue.removeFirst();
        m_js8SkipLogged.clear();
    } else {
        m_js8AutoRetryMs = now + kJs8AutoRetryMs;   // the start may have opened a warning (PTT, CAT)
    }
}

void MainWindow::js8UpdateBandUi()
{
    if (m_cmbJs8Band == nullptr || m_lblJs8BandStatus == nullptr) return;
    const double standard = M3StandardFrequencies::dialHz(QStringLiteral("JS8"), m_cmbJs8Band->currentText());
    const bool haveCat = m_lastRigFrequencyHz > 0.0;
    // JS8 signals sit up to ~3 kHz above the dial; within 1 kHz counts as on the standard.
    const bool onSlot = haveCat && standard > 0.0 && qAbs(m_lastRigFrequencyHz - standard) <= 1000.0;
    QString text = uiText("js8_standard_frequency", "Standard JS8 frequency") + QStringLiteral(": ") +
                   (standard > 0.0 ? formatRigFrequency(standard) : QStringLiteral("--"));
    if (haveCat && !onSlot) text += QStringLiteral(" — ") + uiText("js8_off_standard", "off the JS8 standard frequency");
    m_lblJs8BandStatus->setText(text);
    M3Ui::setSemanticRole(m_lblJs8BandStatus, onSlot || !haveCat ? QStringLiteral("positive") : QStringLiteral("negative"));
}

void MainWindow::js8RefreshBandList()
{
    if (m_cmbJs8Band == nullptr) return;
    const QString current = m_cmbJs8Band->currentText();
    const QStringList bands = M3StandardFrequencies::bands(QStringLiteral("JS8"));
    {
        const QSignalBlocker block(m_cmbJs8Band);
        m_cmbJs8Band->clear();
        m_cmbJs8Band->addItems(bands);
        const int idx = m_cmbJs8Band->findText(current);
        m_cmbJs8Band->setCurrentIndex(idx >= 0 ? idx : qMax(0, m_cmbJs8Band->findText(QStringLiteral("20m"))));
    }
    applyPreferredBandOrder();
    js8UpdateBandUi();
}

void MainWindow::js8QsyToSelectedBand(bool modeChange)
{
    if (m_cmbJs8Band == nullptr) return;
    const double target = M3StandardFrequencies::dialHz(QStringLiteral("JS8"), m_cmbJs8Band->currentText());
    if (target <= 0.0) return;
    if (!m_settings.hamlibCatEnabled) {
        // Without CAT the displayed dial frequency follows (as in WSJT-X); the operator tunes the rig.
        if (modeChange && m_manualDialHz <= 0.0) return;   // no dial frequency entered yet
        if (m_manualDialHz > 0.0 && qAbs(m_manualDialHz - target) < 1.0) return;
        setManualDialFrequency(target, QStringLiteral("JS8 ") + m_cmbJs8Band->currentText());
        js8Settings().setValue(QStringLiteral("JS8/band"), m_cmbJs8Band->currentText());
        return;
    }
    if (m_lastRigFrequencyHz > 0.0 && qAbs(m_lastRigFrequencyHz - target) < 1.0) return;   // already there
    tuneRigTo(target, QStringLiteral("JS8 ") + m_cmbJs8Band->currentText());
    js8Settings().setValue(QStringLiteral("JS8/band"), m_cmbJs8Band->currentText());
}

void MainWindow::updateJs8BandFromCat(double frequencyHz)
{
    if (m_cmbJs8Band == nullptr || frequencyHz <= 0.0) return;
    const QString band = bandFromFrequencyHz(frequencyHz);
    const int idx = band.isEmpty() ? -1 : m_cmbJs8Band->findText(band);
    if (idx >= 0 && idx != m_cmbJs8Band->currentIndex()) {
        const QSignalBlocker block(m_cmbJs8Band);
        m_cmbJs8Band->setCurrentIndex(idx);
        js8Settings().setValue(QStringLiteral("JS8/band"), band);
    }
    js8UpdateBandUi();
}

void MainWindow::js8UpdateInboxButton()
{
    if (m_btnJs8Inbox == nullptr) return;
    const int unread = m_js8Inbox.unreadCount();
    m_btnJs8Inbox->setText(unread > 0 ? QStringLiteral("%1 (%2)").arg(uiText("js8_inbox", "Inbox")).arg(unread)
                                      : uiText("js8_inbox", "Inbox"));
    M3Ui::setSemanticRole(m_btnJs8Inbox, unread > 0 ? QStringLiteral("warning") : QString());
}

void MainWindow::showJs8Inbox()
{
    js8OperatorActivity();
    QDialog dialog(this);
    dialog.setWindowTitle(uiText("js8_inbox_title", "JS8 inbox"));
    dialog.resize(760, 420);
    auto *layout = new QVBoxLayout(&dialog);
    auto *table = makeTable(&dialog, {QStringLiteral("UTC"), uiText("js8_inbox_from", "From"), uiText("js8_inbox_to", "To"),
                                      uiText("js8_inbox_state", "State"), uiText("js8_text_column", "Text")});
    table->setColumnWidth(0, 130);
    table->setColumnWidth(1, 90);
    table->setColumnWidth(2, 90);
    table->setColumnWidth(3, 90);
    layout->addWidget(table, 1);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    auto *reply = buttons->addButton(uiText("js8_inbox_reply", "Reply"), QDialogButtonBox::ActionRole);
    auto *remove = buttons->addButton(uiText("js8_inbox_delete", "Delete"), QDialogButtonBox::ActionRole);
    layout->addWidget(buttons);

    auto stateText = [this](Js8StoredMessage::Type type) {
        switch (type) {
        case Js8StoredMessage::Type::Unread: return uiText("js8_inbox_unread", "new");
        case Js8StoredMessage::Type::Read: return uiText("js8_inbox_read", "read");
        case Js8StoredMessage::Type::Store: return uiText("js8_inbox_stored", "kept for station");
        case Js8StoredMessage::Type::Delivered: return uiText("js8_inbox_delivered", "delivered");
        }
        return QString();
    };
    auto fill = [this, table, stateText]() {
        QVector<Js8StoredMessage> list = m_js8Inbox.messages();
        std::sort(list.begin(), list.end(), [](const Js8StoredMessage &l, const Js8StoredMessage &r) { return l.id > r.id; });
        table->setRowCount(list.size());
        for (int r = 0; r < list.size(); ++r) {
            const Js8StoredMessage &m = list.at(r);
            auto *utc = new QTableWidgetItem(m.utc.toUTC().toString(QStringLiteral("yyyy-MM-dd HH:mm")));
            utc->setData(Qt::UserRole, m.id);
            auto *from = new QTableWidgetItem(m.path.contains(QLatin1Char('>')) ? m.path : m.from);
            auto *to = new QTableWidgetItem(m.to);
            auto *state = new QTableWidgetItem(stateText(m.type));
            auto *text = new QTableWidgetItem(m.text);
            text->setToolTip(Qt::convertFromPlainText(m.text));
            if (m.type == Js8StoredMessage::Type::Unread)
                for (auto *item : {utc, from, to, state, text}) item->setForeground(QColor(255, 120, 60));
            table->setItem(r, 0, utc);
            table->setItem(r, 1, from);
            table->setItem(r, 2, to);
            table->setItem(r, 3, state);
            table->setItem(r, 4, text);
        }
    };
    fill();
    // Opening the inbox reads the new messages.
    for (const Js8StoredMessage &m : m_js8Inbox.messages())
        if (m.type == Js8StoredMessage::Type::Unread) m_js8Inbox.setType(m.id, Js8StoredMessage::Type::Read);
    js8UpdateInboxButton();

    auto selectedId = [table]() {
        const int row = table->currentRow();
        auto *item = row >= 0 ? table->item(row, 0) : nullptr;
        return item != nullptr ? item->data(Qt::UserRole).toInt() : -1;
    };
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(remove, &QPushButton::clicked, &dialog, [this, selectedId, fill]() {
        const int id = selectedId();
        if (id > 0) {
            m_js8Inbox.remove(id);
            fill();
        }
    });
    connect(reply, &QPushButton::clicked, &dialog, [this, selectedId, &dialog]() {
        const Js8StoredMessage *m = m_js8Inbox.find(selectedId());
        if (m == nullptr || m_editJs8To == nullptr) return;
        m_editJs8To->setText(m->from);
        if (m_editJs8Tx != nullptr) {
            m_editJs8Tx->setText(QStringLiteral("MSG "));
            m_editJs8Tx->setFocus();
        }
        dialog.accept();
    });
    dialog.exec();
    js8UpdateInboxButton();
}

QString MainWindow::js8ExpandMacro(const QString &source) const
{
    QString text = source;
    QString to = m_editJs8To != nullptr ? m_editJs8To->text().trimmed().toUpper() : QString();
    if (to.isEmpty()) to = QStringLiteral("@ALLCALL");
    text.replace(QStringLiteral("{CALL}"), to, Qt::CaseInsensitive);
    // JS8 reports are SNR values ("SNR +05"), not RST: "SNR 599" went out as
    // "SNR +05" plus a stray "99".  The report is the last SNR heard from the
    // station in To, or the RST-sent field of the QSO form when it holds one.
    if (text.contains(QStringLiteral("{RST}"), Qt::CaseInsensitive)) {
        QString report;
        static const QRegularExpression snrShape(QStringLiteral("^[+-]\\d{1,2}$"));
        const QString formRst = m_js8QsoForm != nullptr && m_js8QsoForm->rstSent != nullptr ? m_js8QsoForm->rstSent->text().trimmed() : QString();
        if (snrShape.match(formRst).hasMatch()) report = QString::asprintf("%+03d", formRst.toInt());
        else if (const auto heard = m_js8Heard.constFind(to); heard != m_js8Heard.constEnd()) report = QString::asprintf("%+03d", heard->snrDb);
        if (report.isEmpty()) return QString();   // unknown: send nothing rather than a wrong report
        text.replace(QStringLiteral("{RST}"), report, Qt::CaseInsensitive);
    }
    text.replace(QStringLiteral("{MYGRID}"), stationLocator().trimmed().left(4).toUpper(), Qt::CaseInsensitive);
    text = expandTextTemplate(text);
    text.replace(QLatin1Char('\n'), QLatin1Char(' '));
    return Js8Message::normalizeText(text).simplified();
}

void MainWindow::js8RefreshMacroButtons()
{
    for (int i = 0; i < m_js8MacroButtons.size(); ++i) {
        QPushButton *button = m_js8MacroButtons.at(i);
        const QString label = m_settings.js8MacroLabels.value(i, AppSettings::defaultJs8MacroLabels().value(i));
        const QString text = m_settings.js8MacroTexts.value(i);
        button->setText(label);
        button->setEnabled(!text.trimmed().isEmpty());
        button->setToolTip(text + QStringLiteral("\n\n") +
                           uiText("js8_macro_click_hint", "Click: send to the station in To. Shift+click: put into the message field."));
    }
}

void MainWindow::js8RunMacro(int index, bool editOnly)
{
    const QString source = m_settings.js8MacroTexts.value(index).trimmed();
    if (source.isEmpty()) return;
    const QString text = js8ExpandMacro(source);
    if (text.isEmpty()) {
        if (source.contains(QStringLiteral("{RST}"), Qt::CaseInsensitive) && m_lblJs8TxStatus != nullptr)
            setPlainLabel(m_lblJs8TxStatus, uiText("js8_no_report", "No SNR report for the station in To yet: select a heard station or enter the report in the QSO form."));
        return;
    }
    if (editOnly) {
        if (m_editJs8Tx != nullptr) {
            m_editJs8Tx->setText(text);
            m_editJs8Tx->setFocus();
        }
        js8OperatorActivity();
        return;
    }
    const QString to = js8SendTarget();
    if (to.isEmpty()) return;
    js8Send(text, to);
    if (to.startsWith(QLatin1Char('@'))) js8RememberGroup(to);
}
