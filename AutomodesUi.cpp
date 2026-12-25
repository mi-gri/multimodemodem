// Automodes: menu and dialog that gather every setting of the automatic transmissions.
#include "mainwindow.h"
#include "modems/ft8/FtWaitList.h"
#include "utils/AutoStageBadge.h"
#include "ui_mainwindow.h"
#include "settings/AppSettings.h"
#include "modems/ft8/Ft8Mode.h"

#include <QActionGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QFormLayout>
#include <QTimer>
#include <QSignalBlocker>
#include <QGroupBox>
#include <QKeySequence>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPlainTextEdit>
#include <QRegularExpression>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>

void MainWindow::buildAutomodesMenu()
{
    if (m_menuAutomodes == nullptr || m_automodesStageGroup != nullptr) return;   // the menu object is made by rebuildMenuBar()
    if (m_actAutoMode != nullptr) {
        if (m_menuOperation != nullptr) m_menuOperation->removeAction(m_actAutoMode);
        m_menuAutomodes->addAction(m_actAutoMode);
    }
    m_menuAutomodes->addSeparator();
    m_automodesStageGroup = new QActionGroup(this);
    m_automodesStageGroup->setExclusive(true);
    for (int stage = 0; stage <= 4; ++stage) {
        QAction *action = m_menuAutomodes->addAction(QString());
        action->setCheckable(true);
        action->setData(stage);
        // Ctrl+0 ... Ctrl+4 select the stage like the menu entry (main window only; a held key does not repeat).
        action->setShortcut(QKeySequence(int(Qt::CTRL) | int(Qt::Key_0 + stage)));
        action->setShortcutContext(Qt::WindowShortcut);
        action->setAutoRepeat(false);
        m_automodesStageGroup->addAction(action);
        connect(action, &QAction::triggered, this, [this, stage]() {
            // Ctrl+0 = Manual TX, Ctrl+1 ... = Auto stage of the current mode (operator action).
            applyTxStageFromUser(stage);
            refreshAutomodesDialog();
        });
    }
    m_menuAutomodes->addSeparator();
    QAction *queue = m_menuAutomodes->addAction(QString());
    queue->setObjectName(QStringLiteral("automodesQueue"));
    connect(queue, &QAction::triggered, this, &MainWindow::showFtCqWorkList);
    // P-54: F3 opens and closes the queue. An own action on the main window, so that the menu entry still only opens
    // it and the key also works where the menu is hidden. The queue window has the same key (showFtCqWorkList).
    auto *queueKey = new QAction(this);
    queueKey->setObjectName(QStringLiteral("ftQueueToggleKey"));
    queueKey->setShortcut(QKeySequence(Qt::Key_F3));
    queueKey->setShortcutContext(Qt::WindowShortcut);
    queueKey->setAutoRepeat(false);
    addAction(queueKey);
    connect(queueKey, &QAction::triggered, this, &MainWindow::toggleFtCqWorkList);
    QAction *open = m_menuAutomodes->addAction(QString());
    open->setObjectName(QStringLiteral("automodesOpen"));
    connect(open, &QAction::triggered, this, &MainWindow::showAutomodesDialog);
}

void MainWindow::noteRecentTxOrigin(const QString &origin, const QString &message)
{
    m_recentTxOrigins.prepend(QStringLiteral("%1Z  %2  ->  %3")
                                  .arg(QDateTime::currentDateTimeUtc().toString(QStringLiteral("HH:mm:ss")), origin, message));
    while (m_recentTxOrigins.size() > 10) m_recentTxOrigins.removeLast();
    if (m_automodesDialog != nullptr && m_automodesDialog->isVisible()) refreshAutomodesDialog();
}

void MainWindow::buildAutomodesDialog()
{
    if (m_automodesDialog != nullptr) return;
    auto *dialog = new QDialog(this);
    m_automodesDialog = dialog;
    dialog->setObjectName(QStringLiteral("automodesDialog"));
    dialog->setWindowTitle(uiText("automodes_title", "Automodes"));
    dialog->setModal(false);
    dialog->resize(640, 560);
    auto *root = new QVBoxLayout(dialog);
    auto *tabs = new QTabWidget(dialog);
    root->addWidget(tabs);

    // ---- Overview
    auto *overview = new QWidget(tabs);
    auto *ov = new QVBoxLayout(overview);
    m_automodesAutoCheck = new QCheckBox(uiText("mi_auto_tx_allowed", "Allow Auto TX"), overview);
    connect(m_automodesAutoCheck, &QCheckBox::clicked, this, [this](bool on) { setAutoTxAllowedFromUi(on); refreshAutomodesDialog(); });
    ov->addWidget(m_automodesAutoCheck);
    m_automodesStatus = new QLabel(overview);
    m_automodesStatus->setWordWrap(true);
    ov->addWidget(m_automodesStatus);
    auto *gates = new QLabel(uiText("automodes_gates", "These rules always apply: after a program start and after every pause (STOP, mode or band change, CAT loss, idle) the TX stage top right stands on Manual TX until you choose an Auto stage again; Manual TX completes a running QSO but starts nothing new; no automatic transmission without a known frequency on a band with TX permission; blocked stations, excluded countries/continents, a-priori (AP) decodes and implausible callsigns are never answered; the SWR protection stops a transmission."), overview);
    gates->setWordWrap(true);
    ov->addWidget(gates);
    auto *queueButton = new QPushButton(uiText("automodes_queue", "FT queue ..."), overview);
    connect(queueButton, &QPushButton::clicked, this, &MainWindow::showFtCqWorkList);
    ov->addWidget(queueButton, 0, Qt::AlignLeft);
    auto *recentBox = new QGroupBox(uiText("automodes_recent", "Last transmissions and why they happened"), overview);
    auto *rb = new QVBoxLayout(recentBox);
    m_automodesRecent = new QListWidget(recentBox);
    m_automodesRecent->setSelectionMode(QAbstractItemView::NoSelection);
    rb->addWidget(m_automodesRecent);
    ov->addWidget(recentBox, 1);
    tabs->addTab(overview, uiText("automodes_tab_overview", "Overview"));

    // ---- FT8 / FT4: the controls move here from the FT panel
    auto *ft = new QWidget(tabs);
    auto *ftl = new QVBoxLayout(ft);
    auto *stageBox = new QGroupBox(uiText("automodes_ft_stage_box", "Stage"), ft);
    auto *sf = new QFormLayout(stageBox);
    m_automodesStageCombo = new QComboBox(stageBox);
    for (int i = 0; i < (m_cmbAutoStage ? m_cmbAutoStage->count() : 0); ++i)
    {
        m_automodesStageCombo->addItem(m_cmbAutoStage->itemIcon(i), m_cmbAutoStage->itemText(i), m_cmbAutoStage->itemData(i));
        m_automodesStageCombo->setItemData(i, m_cmbAutoStage->itemData(i, Qt::AccessibleTextRole), Qt::AccessibleTextRole);
    }
    m_automodesStageCombo->setIconSize(QSize(18, 18));
    m_automodesStageCombo->setAccessibleName(m_automodesStageCombo->currentData(Qt::AccessibleTextRole).toString());
    connect(m_automodesStageCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), m_automodesStageCombo, [this](int) {
        m_automodesStageCombo->setAccessibleName(m_automodesStageCombo->currentData(Qt::AccessibleTextRole).toString());
        m_automodesStageCombo->setAccessibleDescription(m_automodesStageCombo->currentData(Qt::AccessibleTextRole).toString());
    });
    m_automodesStageCombo->setToolTip(m_cmbAutoStage ? m_cmbAutoStage->toolTip() : QString());
    connect(m_automodesStageCombo, QOverload<int>::of(&QComboBox::activated), this, [this](int idx) {
        if (ui == nullptr || ui->cmbMode == nullptr || !Ft8Mode::isFamilyMode(ui->cmbMode->currentText())) { refreshAutomodesDialog(); return; }
        applyTxStageFromUser(m_automodesStageCombo->itemData(idx).toInt());
    });
    sf->addRow(uiText("automodes_ft_stage", "Auto stage"), m_automodesStageCombo);
    const auto moveRow = [](QFormLayout *form, QLabel *label, const QString &text, QWidget *field) {
        if (field == nullptr) return;
        QLabel *l = label != nullptr ? label : new QLabel(text);
        l->setText(text);
        form->addRow(l, field);
        if (label != nullptr) label->show();
        field->show();
    };
    moveRow(sf, nullptr, uiText("ft_auto_alternate", "Switch after"), m_spinAutoAlternate);
    moveRow(sf, nullptr, uiText("ft_auto_no_target", "CQ after"), m_spinAutoNoTarget);
    ftl->addWidget(stageBox);
    auto *cqBox = new QGroupBox(uiText("automodes_ft_cq_box", "CQ series and QSO limits"), ft);
    auto *cf = new QFormLayout(cqBox);
    moveRow(cf, m_lblFt8CqTimeout, uiText("ft8_cq_series_count", "CQs per series"), m_spinFt8CqTimeoutMin);
    moveRow(cf, nullptr, uiText("ft8_cq_resume_wait", "Wait slots before CQ"), m_spinFt8CqResumeWait);
    moveRow(cf, m_lblFt8NoResponseLimit, uiText("ft8_no_response_limit", "No-response limit"), m_spinFt8NoResponseLimit);
    ftl->addWidget(cqBox);
    auto *callBox = new QGroupBox(uiText("automodes_ft_callers_box", "Callers and logging"), ft);
    auto *cl = new QVBoxLayout(callBox);
    if (m_chkFt8CallerQueue != nullptr) { cl->addWidget(m_chkFt8CallerQueue); m_chkFt8CallerQueue->show(); }
    auto *unsolicited = new QCheckBox(uiText("filter_answer_calls", "Answer calls without own CQ"), callBox);
    unsolicited->setToolTip(m_actFilterAnswerCalls != nullptr ? m_actFilterAnswerCalls->toolTip() : QString());
    if (m_actFilterAnswerCalls != nullptr) {
        unsolicited->setChecked(m_actFilterAnswerCalls->isChecked());
        connect(unsolicited, &QCheckBox::toggled, m_actFilterAnswerCalls, &QAction::setChecked);
        connect(m_actFilterAnswerCalls, &QAction::toggled, unsolicited, [unsolicited](bool on) {
            const QSignalBlocker block(unsolicited);
            unsolicited->setChecked(on);
        });
        if (m_menuFilter != nullptr) m_menuFilter->removeAction(m_actFilterAnswerCalls);   // lives here now
    }
    cl->addWidget(unsolicited);
    auto *doubleMessage = new QCheckBox(uiText("automodes_double", "Allow double messages (RR73 to one station and the report for a waiting caller in one transmission)"), callBox);
    doubleMessage->setToolTip(uiText("automodes_double_tip", "FT8 only. When RR73 goes to a station and a regular caller who called in the same kind of slot is waiting, one transmission \"A RR73; B <my call> -nn\" finishes the first QSO and answers the second. Works with and without Auto mode, because it only adds the caller to a transmission that happens anyway. The caller must pass the same checks as any queued caller; both stations need software that decodes this message type (WSJT-X does)."));
    doubleMessage->setChecked(m_settings.ftDoubleMessage);
    connect(doubleMessage, &QCheckBox::toggled, this, [this](bool on) { m_settings.ftDoubleMessage = on; m_settings.save(); });
    cl->addWidget(doubleMessage);
    if (m_chkFt8AutoLog != nullptr) { cl->addWidget(m_chkFt8AutoLog); m_chkFt8AutoLog->show(); }
    ftl->addWidget(callBox);
    auto *idleBox = new QGroupBox(uiText("automodes_idle_box", "Pause and waiting"), ft);
    auto *iform = new QFormLayout(idleBox);
    m_automodesIdleSpin = new QSpinBox(idleBox);
    m_automodesIdleSpin->setRange(0, 240);
    m_automodesIdleSpin->setSuffix(QStringLiteral(" min"));
    m_automodesIdleSpin->setSpecialValueText(uiText("automodes_idle_never", "never"));
    m_automodesIdleSpin->setValue(m_settings.ftAutoIdleMinutes);
    m_automodesIdleSpin->setKeyboardTracking(false);
    m_automodesIdleSpin->setToolTip(uiText("automodes_idle_tip", "Auto mode pauses itself when no QSO was completed for this long, so a quiet band or a station that does not hear you can not keep the transmitter calling for hours. A running QSO is finished first; only a completed QSO or an action of yours restarts the time. While Auto is paused no caller is answered automatically. Select the stage again to continue. 0 = never."));
    // Wheel/arrow steps apply at once; the settings file is written once the value rests for a second.
    auto *idleSaveTimer = new QTimer(m_automodesIdleSpin);
    idleSaveTimer->setSingleShot(true);
    idleSaveTimer->setInterval(1000);
    connect(idleSaveTimer, &QTimer::timeout, this, [this]() { m_settings.save(); });
    connect(m_automodesIdleSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this, idleSaveTimer](int v) {
        m_settings.ftAutoIdleMinutes = v; restartAutoIdle(); updateAutoStageStatus(); idleSaveTimer->start();
    });
    iform->addRow(uiText("automodes_idle", "Pause Auto after"), m_automodesIdleSpin);
    // The stations waited for are edited in the FT queue (one line per station); here they are only shown.
    m_automodesWaitEdit = new QLineEdit(idleBox);
    m_automodesWaitEdit->setReadOnly(true);
    m_automodesWaitEdit->setText(m_settings.ftWaitStations.join(QStringLiteral(", ")));
    m_automodesWaitEdit->setPlaceholderText(uiText("automodes_wait_none", "none - add stations in the FT queue"));
    m_automodesWaitEdit->setToolTip(uiText("automodes_wait_tip", "Stage 1: wanted stations. Their CQs and calls come first in the queue. With \"Answer only these stations\" the idle pause is suspended while one of them is not worked yet. A station leaves the list when the QSO with it is complete."));
    auto *waitRow = new QWidget(idleBox);
    auto *waitLayout = new QHBoxLayout(waitRow);
    waitLayout->setContentsMargins(0, 0, 0, 0);
    waitLayout->addWidget(m_automodesWaitEdit, 1);
    auto *openQueue = new QPushButton(uiText("automodes_open_queue", "Edit in queue"), waitRow);
    openQueue->setObjectName(QStringLiteral("automodesOpenQueue"));
    connect(openQueue, &QPushButton::clicked, this, [this]() { showFtCqWorkList(); });
    waitLayout->addWidget(openQueue);
    iform->addRow(uiText("automodes_wait", "Wanted stations (stage 1)"), waitRow);
    m_automodesWaitOnly = new QCheckBox(uiText("automodes_wait_only", "Answer only these stations"), idleBox);
    m_automodesWaitOnly->setChecked(m_settings.ftWaitOnlyThese);
    m_automodesWaitOnly->setToolTip(uiText("automodes_wait_only_tip", "Stage 1 with a station list: only the listed stations are answered, nobody else."));
    connect(m_automodesWaitOnly, &QCheckBox::toggled, this, [this](bool on) { setFtWaitOnlyThese(on); });
    iform->addRow(QString(), m_automodesWaitOnly);
    auto *valuableSpin = new QSpinBox(idleBox);
    valuableSpin->setObjectName(QStringLiteral("automodesValuableKeep"));
    valuableSpin->setRange(5, 240);
    valuableSpin->setSuffix(QStringLiteral(" min"));
    valuableSpin->setValue(m_settings.ftQueueValuableKeepMinutes);
    valuableSpin->setKeyboardTracking(false);
    valuableSpin->setToolTip(uiText("automodes_valuable_tip", "A CQ of a new DXCC, or of a DXCC new on this band, stays in the FT queue this long after it was last heard (other CQs: 5 minutes). Calling it still needs a fresh CQ."));
    connect(valuableSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this, idleSaveTimer](int v) {
        m_settings.ftQueueValuableKeepMinutes = v; m_workQueue.valuableKeepSecs = qint64(v) * 60; refreshFtCqWorkListUi(); idleSaveTimer->start();
    });
    iform->addRow(uiText("automodes_valuable", "Keep valuable CQs"), valuableSpin);
    ftl->addWidget(idleBox);
    ftl->addStretch(1);
    tabs->addTab(ft, uiText("automodes_tab_ft", "FT8 / FT4"));

    // ---- Targets: whom may Auto call or answer?
    auto *targets = new QWidget(tabs);
    auto *tl = new QVBoxLayout(targets);
    auto *blackBox = new QGroupBox(uiText("automodes_black_box", "Blacklist"), targets);
    auto *bl = new QVBoxLayout(blackBox);
    auto *blackEdit = new QPlainTextEdit(blackBox);
    blackEdit->setPlaceholderText(uiText("automodes_black_hint", "one callsign per line; hidden from FT traffic and never answered by Auto"));
    blackEdit->setPlainText(m_settings.ftBlacklistCalls.join(QLatin1Char('\n')));
    blackEdit->setMaximumHeight(110);
    // The decode table shows blacklisted stations in their own colour: recolour it once typing pauses.
    auto *restyle = new QTimer(blackEdit);
    restyle->setSingleShot(true);
    restyle->setInterval(400);
    connect(restyle, &QTimer::timeout, this, &MainWindow::refreshFt8DecodeWorkedHighlights);
    connect(blackEdit, &QPlainTextEdit::textChanged, this, [this, blackEdit, restyle]() {
        QStringList calls;
        for (const QString &line : blackEdit->toPlainText().split(QRegularExpression(QStringLiteral("[\\s,;]+")), Qt::SkipEmptyParts))
            calls << line.trimmed().toUpper();
        calls.removeDuplicates();
        m_settings.ftBlacklistCalls = calls;
        m_settings.save();
        restyle->start();
    });
    bl->addWidget(blackEdit);
    tl->addWidget(blackBox);
    auto *ruleBox = new QGroupBox(uiText("automodes_rules_box", "Which CQs does Auto answer?"), targets);
    auto *rl = new QVBoxLayout(ruleBox);
    auto *directed = new QCheckBox(uiText("automodes_directed", "Answer directed CQs only if my station fits"), ruleBox);
    directed->setToolTip(uiText("automodes_directed_tip", "Auto skips CQ NA, CQ EU, CQ JA, CQ USA and similar calls when your station is outside that area."));
    directed->setChecked(m_settings.ftAutoQsoRespectCqDirective);
    connect(directed, &QCheckBox::toggled, this, [this](bool on) { m_settings.ftAutoQsoRespectCqDirective = on; m_settings.save(); });
    rl->addWidget(directed);
    auto *dxRow = new QFormLayout();
    auto *dxRule = new QComboBox(ruleBox);
    dxRule->addItem(uiText("automodes_dx_continent", "my continent"), QStringLiteral("continent"));
    dxRule->addItem(uiText("automodes_dx_country", "my country (DXCC)"), QStringLiteral("country"));
    const int dxIdx = dxRule->findData(m_settings.ftAutoQsoCqDxRule);
    dxRule->setCurrentIndex(dxIdx >= 0 ? dxIdx : 0);
    connect(dxRule, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, dxRule](int) {
        m_settings.ftAutoQsoCqDxRule = dxRule->currentData().toString(); m_settings.save();
    });
    dxRow->addRow(uiText("automodes_dx_rule", "Do not answer CQ DX from"), dxRule);
    rl->addLayout(dxRow);
    auto *onlyTarget = new QCheckBox(uiText("automodes_only_target", "Work only stations in my CQ destination"), ruleBox);
    onlyTarget->setToolTip(uiText("automodes_only_target_tip", "With a CQ destination such as CQ USA selected, Auto answers only CQs from that area and the sequencer ignores callers from outside it."));
    onlyTarget->setChecked(m_settings.ftAutoQsoOnlyCqTarget);
    connect(onlyTarget, &QCheckBox::toggled, this, [this](bool on) { m_settings.ftAutoQsoOnlyCqTarget = on; m_settings.save(); });
    rl->addWidget(onlyTarget);
    tl->addWidget(ruleBox);
    auto *noteTargets = new QLabel(uiText("automodes_targets_note", "Excluded countries and continents are set in the Filter menu; the watch list and the colours stay in Settings -> Display."), targets);
    noteTargets->setWordWrap(true);
    tl->addWidget(noteTargets);
    tl->addStretch(1);
    tabs->addTab(targets, uiText("automodes_tab_targets", "Targets"));

    // ---- JS8: the automatic-operation group moves here
    auto *js8 = new QWidget(tabs);
    auto *jl = new QVBoxLayout(js8);
    if (m_grpJs8Auto != nullptr) { m_grpJs8Auto->setParent(js8); jl->addWidget(m_grpJs8Auto); m_grpJs8Auto->show(); }
    else jl->addWidget(new QLabel(uiText("automodes_js8_missing", "JS8 automatic operation is not available."), js8));
    jl->addStretch(1);
    tabs->addTab(js8, QStringLiteral("JS8"));

    // ---- WSPR and safety: pointers to the places that own those settings
    auto *other = new QWidget(tabs);
    auto *ol = new QVBoxLayout(other);
    auto *wsprInfo = new QLabel(uiText("automodes_wspr_info", "WSPR beacon: switch it on in the WSPR page (\\, TX share). It needs Auto mode and is paused by the QSY plan unless the plan entry allows it."), other);
    wsprInfo->setWordWrap(true);
    ol->addWidget(wsprInfo);
    auto *safetyInfo = new QLabel(uiText("automodes_safety_info", "TX bands, SWR protection and the Tune length are set in Settings (Bands and Audio / PTT / CAT)."), other);
    safetyInfo->setWordWrap(true);
    ol->addWidget(safetyInfo);
    auto *settingsButton = new QPushButton(uiText("automodes_open_settings", "Open settings ..."), other);
    connect(settingsButton, &QPushButton::clicked, this, [this]() { showAppSettingsDialogPage(AppSettingsDialog::InitialPage::Bands); });
    ol->addWidget(settingsButton, 0, Qt::AlignLeft);
    ol->addStretch(1);
    tabs->addTab(other, uiText("automodes_tab_wspr_safety", "WSPR / Safety"));

    auto *close = new QPushButton(uiText("automodes_close", "Close"), dialog);
    connect(close, &QPushButton::clicked, dialog, &QDialog::hide);
    root->addWidget(close, 0, Qt::AlignRight);
    updateFt8AutoModeVisibility();   // the moved widgets are visible now
    refreshAutomodesDialog();
}

void MainWindow::showAutomodesDialog()
{
    buildAutomodesDialog();
    refreshAutomodesDialog();
    m_automodesDialog->show();
    m_automodesDialog->raise();
    m_automodesDialog->activateWindow();
}

// The menu offers the stages of the current mode, as the selector top right (P-59: it showed the FT stages in every
// mode), with the number mark in front instead of "Auto 2:" (B 25.12.). A stage the mode does not have is hidden; that
// switches its shortcut off as well.
void MainWindow::syncAutomodesMenuStages()
{
    // Whole menu hidden (--emcomm): its actions stay hidden and off.
    if (m_menuAutomodes == nullptr || m_automodesStageGroup == nullptr || !m_menuAutomodes->menuAction()->isVisible() ||
        ui == nullptr || ui->cmbMode == nullptr) return;
    const QString mode = ui->cmbMode->currentText();
    const QVector<int> stages = txStagesForMode(mode);
    const int shown = displayedTxStage();
    for (QAction *action : m_automodesStageGroup->actions()) {
        const int stage = action->data().toInt();
        const bool offered = stages.contains(stage);
        action->setVisible(offered);
        action->setEnabled(offered);
        const QString text = txStageText(mode, stage, false);
        if (action->icon().isNull()) action->setIcon(M3AutoStage::badge(stage));
        // Where menus show no icons the number goes in front as text: "[4] text".
        const bool icons = !action->icon().isNull() && !QCoreApplication::testAttribute(Qt::AA_DontShowIconsInMenus) &&
                           action->isIconVisibleInMenu();
        action->setText(icons ? text : QStringLiteral("[%1] %2").arg(stage).arg(text));
        const QSignalBlocker block(action);
        action->setChecked(shown == stage);   // TX design 16.12.: 0 = Manual TX
    }
}

void MainWindow::refreshAutomodesDialog()
{
    if (m_menuAutomodes != nullptr) {
        m_menuAutomodes->setTitle(uiText("menu_automodes", "Automodes"));
        for (QAction *action : m_menuAutomodes->actions()) {
            if (action->objectName() == QLatin1String("automodesQueue")) {
                action->setText(uiText("automodes_queue", "FT queue ...") + QLatin1Char('\t') +
                                QKeySequence(Qt::Key_F3).toString(QKeySequence::NativeText));
                continue;
            }
            if (action->objectName() == QLatin1String("automodesOpen")) {
                action->setText(uiText("automodes_open", "Automodes settings ..."));
                continue;
            }
        }
        syncAutomodesMenuStages();
    }
    if (m_automodesAutoCheck != nullptr) {
        const QSignalBlocker block(m_automodesAutoCheck);
        m_automodesAutoCheck->setChecked(m_settings.autoTxAllowed);
    }
    if (m_automodesStageCombo != nullptr) {
        const QSignalBlocker block(m_automodesStageCombo);
        const int idx = m_automodesStageCombo->findData(m_autoPlanner.stage());
        if (idx >= 0) m_automodesStageCombo->setCurrentIndex(idx);
    }
    if (m_automodesStatus != nullptr && m_lblAutoStageStatus != nullptr) m_automodesStatus->setText(m_lblAutoStageStatus->text());
    if (m_automodesRecent != nullptr) {
        m_automodesRecent->clear();
        if (m_recentTxOrigins.isEmpty())
            m_automodesRecent->addItem(uiText("automodes_recent_none", "(no FT transmission since the start)"));
        else
            m_automodesRecent->addItems(m_recentTxOrigins);
    }
}
