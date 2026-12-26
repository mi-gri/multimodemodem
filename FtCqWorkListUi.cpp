#include <algorithm>
#include <QStyle>
// SPDX-License-Identifier: GPL-3.0-or-later
// The one FT queue: stations that called me, CQs of Auto mode and CQs the operator added.
// (File name kept from the former manual CQ list.)
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "modems/ft8/FtDecodedText.h"
#include "utils/RuntimeI18n.h"
#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QPushButton>
#include <QLabel>
#include <QTableWidget>
#include <QItemSelectionModel>
#include <QCheckBox>
#include <QInputDialog>
#include <QShortcut>
#include <QRegularExpression>
#include "modems/ft8/FtWaitList.h"
#include <QSignalBlocker>
#include <QBrush>
#include <QPalette>
#include <algorithm>
namespace {
constexpr int kFtDecodeRole=Qt::UserRole+430;
constexpr int kFtPresentationOnlyRole=Qt::UserRole+429;
constexpr int kSortRole=Qt::UserRole+431;
QString uiText(const char *key,const char *fallback){return M3I18n::translate(QString::fromUtf8(key),QString::fromUtf8(fallback));}
// Sorts by a number where the cell has one (position, SNR, km, age), otherwise by text.
class QueueCell : public QTableWidgetItem
{
public:
    using QTableWidgetItem::QTableWidgetItem;
    bool operator<(const QTableWidgetItem &other) const override
    {
        const QVariant a=data(kSortRole), b=other.data(kSortRole);
        if(a.isValid()&&b.isValid())return a.toDouble()<b.toDouble();
        return QTableWidgetItem::operator<(other);
    }
};
QString sourceText(M3::QueueSource source)
{
    switch(source){
    case M3::QueueSource::Caller:return uiText("ft_queue_source_caller","Caller");
    case M3::QueueSource::Manual:return uiText("ft_queue_source_manual","Operator");
    // (a station only on the waiting list has no queue source: see refreshFtCqWorkListUi)
    default:return uiText("ft_queue_source_auto","Auto CQ");
    }
}
}
bool MainWindow::addFtDecodeToCqWorkList(QTableWidgetItem *selected, bool cqOnly)
{
    if(!selected || !m_tableFt8Rx || !Ft8Mode::isFamilyMode(ui->cmbMode->currentText()))return false;
    auto *item=m_tableFt8Rx->item(strongestFt8CopyRow(selected->row()),4);
    if(!item || item->data(kFtOtherBandRole).isValid())return false;
    const auto decode=item->data(kFtDecodeRole).value<Ft8RxDecoder::Decode>();
    if(decode.message.isEmpty())return false; // TX/history rows are never queued.
    const auto parsed=FtDecodedText::parse(decode.message,stationCallsign());
    const auto call=(parsed.cq?FtDecodedText::cqersCall(decode.message):parsed.senderCall).trimmed().toUpper();
    if((cqOnly&&!parsed.cq)||call.isEmpty()||!FtDecodedText::isCallsign(call)||isFtCallBlacklisted(call)||FtDecodedText::callMatches(call,stationCallsign()))return false;
    if(m_ftSession.qsoActive&&FtDecodedText::callMatches(call,m_ftSession.dxCall))return false;
    M3::FtQueueEntry entry;
    entry.source=M3::QueueSource::Manual;
    entry.valid=true;entry.call=call;entry.grid=parsed.grid;entry.decode=decode;entry.cq=parsed.cq;
    entry.mode=currentAdifMode().trimmed().toUpper();
    entry.band=m_cmbFt8Band?m_cmbFt8Band->currentText().trimmed().toLower():m_settings.ft8Band;
    entry.queuedUtc=QDateTime::currentDateTimeUtc();
    entry.priorityText=uiText("ft_queue_manual_text","added by the operator");
    if(item->data(kFtPresentationOnlyRole).toBool())entry.cq=false;   // not a live decode: wait for a fresh CQ
    if(m_workQueue.contains(call)&&m_workQueue.entries.at(m_workQueue.indexOf(call)).source==M3::QueueSource::Caller)return false;   // he is a caller already
    releaseFtOperatorBlock(call);   // added by the operator
    if(!m_workQueue.upsert(entry,QDateTime::currentDateTimeUtc()))return false;
    queueFtLogbookQueriesForDecode(decode,true);   // ranking follows as soon as the logbook answers
    leaveAutoCqPhaseForTarget(call,true);           // the operator's pick ends a CQ phase of stage 3/4
    return true;
}
void MainWindow::addSelectedFtCqsToWorkList()
{
    if(!m_tableFt8Rx)return;
    auto selected=m_tableFt8Rx->selectionModel()->selectedRows();
    std::sort(selected.begin(),selected.end(),[](const auto&a,const auto&b){return a.row()<b.row();});
    int added=0;
    // Any sending station, whatever its line says: it is called as soon as it calls CQ or ends a QSO (RR73/73).
    for(const auto &index:selected)if(addFtDecodeToCqWorkList(m_tableFt8Rx->item(index.row(),4),false))++added;
    if(selected.isEmpty()){
        // Nothing selected in the decode table: a station not heard yet goes on the waiting list.
        bool ok=false;
        const QString text=QInputDialog::getText(m_ftCqDialog?static_cast<QWidget*>(m_ftCqDialog):this,uiText("ft_queue_add_call","Add call"),
            uiText("ft_queue_add_wait_prompt","Wanted callsigns (not heard yet), separated by commas:"),QLineEdit::Normal,QString(),&ok);
        if(!ok)return;
        QStringList calls=m_settings.ftWaitStations;QStringList rejected;
        for(const QString &part:text.split(QRegularExpression(QStringLiteral("[\\s,;]+")),Qt::SkipEmptyParts)){
            const QString c=part.trimmed().toUpper();
            if(!M3::isWaitListCall(c))rejected<<c;else if(!calls.contains(c)){calls<<c;++added;}
        }
        if(!rejected.isEmpty())appendLog(uiText("ft_wait_rejected_log","Not a callsign, ignored in the wanted list: %1").arg(rejected.join(QStringLiteral(", "))));
        setFtWaitStations(calls);
        showFtCqWorkList();
        return;
    }
    appendLog(uiText("ft_queue_added_calls_log","FT queue: %1 station(s) added; %2 entries. Adding does not start TX.").arg(added).arg(m_workQueue.size()));
    refreshFtCqWorkListUi();showFtCqWorkList();
}
void MainWindow::toggleFtCqWorkList()
{
    if(m_ftCqDialog && m_ftCqDialog->isVisible() && !m_ftCqDialog->isMinimized()) m_ftCqDialog->hide();
    else showFtCqWorkList();
}
void MainWindow::showFtCqWorkList()
{
    if(!m_ftCqDialog){
        m_ftCqDialog=new QDialog(this);m_ftCqDialog->setObjectName(QStringLiteral("ftCqWorkListDialog"));m_ftCqDialog->setModal(false);
        m_ftCqDialog->setWindowTitle(uiText("ft_queue_title","FT queue"));m_ftCqDialog->resize(980,460);
        auto *layout=new QVBoxLayout(m_ftCqDialog);
        auto *help=new QLabel(uiText("ft_queue_help","Stations that called me, CQs of Auto mode and stations you added share this queue. Manual TX: the queue collects the stations calling you and the ones you add; nothing is sent by itself - double-click a line to answer at once. Auto: entries are worked by the policy: your \"Next\" mark first, then callers (first come first served), then the most valuable CQ; stations that gave no reply wait at the end (grey). Click a column header to sort the view; the order used by Auto does not change. Entries without a new decode expire after 5 minutes."),m_ftCqDialog);
        help->setObjectName(QStringLiteral("ftCqHelp"));help->setWordWrap(true);layout->addWidget(help);
        m_ftCqTable=new QTableWidget(0,10,m_ftCqDialog);m_ftCqTable->setObjectName(QStringLiteral("ftCqWorkListTable"));
        m_ftCqTable->setEditTriggers(QAbstractItemView::NoEditTriggers);m_ftCqTable->setSelectionBehavior(QAbstractItemView::SelectRows);m_ftCqTable->setSelectionMode(QAbstractItemView::ExtendedSelection);
        m_ftCqTable->verticalHeader()->hide();m_ftCqTable->horizontalHeader()->setStretchLastSection(true);
        m_ftCqTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        m_ftCqTable->horizontalHeader()->setSortIndicatorShown(true);
        layout->addWidget(m_ftCqTable);
        auto *buttons=new QHBoxLayout;
        auto *next=new QPushButton(uiText("ft_queue_next","Next"),m_ftCqDialog);next->setObjectName(QStringLiteral("ftQueueNext"));
        next->setToolTip(uiText("ft_queue_next_tip","Marks the selected station as the next one to work (again: removes the mark)."));
        auto *keep=new QPushButton(uiText("ft_queue_keep","Keep"),m_ftCqDialog);keep->setObjectName(QStringLiteral("ftQueueKeep"));
        keep->setToolTip(uiText("ft_queue_keep_tip","Keeps the selected stations in the queue (again: removes the mark): they do not expire and stay after a QSO attempt without reply. A worked kept station stays visible until you remove it. Keeping does not start TX."));
        auto *wait=new QPushButton(uiText("ft_queue_wait","Wanted"),m_ftCqDialog);wait->setObjectName(QStringLiteral("ftQueueWait"));
        wait->setToolTip(uiText("ft_queue_wait_tip","Marks the selected stations as wanted (again: removes the mark). Stage 1 answers them first; a station loses the mark when the QSO with it is complete."));
        auto *remove=new QPushButton(uiText("ft_cq_list_remove","Remove selected"),m_ftCqDialog);remove->setObjectName(QStringLiteral("ftCqRemove"));
        auto *clear=new QPushButton(uiText("ft_cq_list_clear","Clear list"),m_ftCqDialog);clear->setObjectName(QStringLiteral("ftCqClear"));
        auto *add=new QPushButton(uiText("ft_queue_add_call","Add call"),m_ftCqDialog);add->setObjectName(QStringLiteral("ftQueueAdd"));
        add->setToolTip(uiText("ft_queue_add_call_tip","Adds the sending stations of the lines selected in the decode table, whatever they sent; a station is called as soon as it calls CQ or ends a QSO. Ctrl + right click on a line adds its station directly."));
        auto *close=new QPushButton(uiText("automodes_close","Close"),m_ftCqDialog);
        m_ftQueueWaitOnly=new QCheckBox(uiText("ft_queue_wait_only","Stage 1: answer only wanted stations"),m_ftCqDialog);
        m_ftQueueWaitOnly->setObjectName(QStringLiteral("ftQueueWaitOnly"));
        m_ftQueueWaitOnly->setToolTip(uiText("ft_queue_wait_only_tip","Rule for stage 1: only stations marked \"Wanted\" are answered, nobody else. Without a wanted station Auto waits (pause) until you add one or switch this off."));
        m_ftQueueWaitOnly->setChecked(m_settings.ftWaitOnlyThese);
        connect(m_ftQueueWaitOnly,&QCheckBox::toggled,this,[this](bool on){setFtWaitOnlyThese(on);});
        layout->addWidget(m_ftQueueWaitOnly);
        auto *wantedStatus = new QLabel(m_ftCqDialog);
        wantedStatus->setObjectName(QStringLiteral("ftQueueWantedStatus"));
        wantedStatus->setWordWrap(true);
        layout->addWidget(wantedStatus);
        connect(m_ftCqTable, &QTableWidget::itemSelectionChanged, this, &MainWindow::updateFtQueueWantedUi);
        buttons->addWidget(next);buttons->addWidget(keep);buttons->addWidget(wait);buttons->addWidget(remove);buttons->addWidget(clear);buttons->addWidget(add);buttons->addStretch();buttons->addWidget(close);layout->addLayout(buttons);
        connect(close,&QPushButton::clicked,m_ftCqDialog,&QDialog::hide);
        auto *closeKey=new QShortcut(QKeySequence(Qt::Key_F3),m_ftCqDialog);closeKey->setAutoRepeat(false);
        connect(closeKey,&QShortcut::activated,m_ftCqDialog,&QDialog::hide);
        connect(add,&QPushButton::clicked,this,&MainWindow::addSelectedFtCqsToWorkList);
        connect(next,&QPushButton::clicked,this,[this]{
            const auto rows=m_ftCqTable->selectionModel()->selectedRows();
            if(rows.isEmpty())return;
            auto *cell=m_ftCqTable->item(rows.first().row(),2);if(!cell)return;
            const QString call=cell->text();
            if(m_workQueue.indexOf(call)<0)return;   // only on the waiting list: not heard yet
            m_workQueue.togglePinned(call);
            const int idx=m_workQueue.indexOf(call);
            const bool pinned=idx>=0&&m_workQueue.entries.at(idx).pinned;
            if(pinned){releaseFtOperatorBlock(call);leaveAutoCqPhaseForTarget(call,true);}
            appendLog(pinned?uiText("ft_queue_next_log","FT queue: %1 is the next station to work.").arg(call):uiText("ft_queue_next_off_log","FT queue: %1 is no longer marked as next.").arg(call));
            refreshFtCqWorkListUi();processWorkQueue();
        });
        connect(keep,&QPushButton::clicked,this,[this]{
            QSet<QString> calls;
            for(const auto &i:m_ftCqTable->selectionModel()->selectedRows())if(auto *cell=m_ftCqTable->item(i.row(),2))calls.insert(cell->text());
            for(const auto &call:std::as_const(calls)){
                if(m_workQueue.indexOf(call)<0){
                    // Waited for, not heard yet: a queue line of its own that keeps the mark until a decode fills it.
                    if(!isWaitedStation(call))continue;
                    M3::FtQueueEntry e;e.call=call.trimmed().toUpper();e.valid=true;e.cq=false;e.source=M3::QueueSource::Manual;
                    e.band=m_cmbFt8Band?m_cmbFt8Band->currentText().trimmed().toLower():m_settings.ft8Band.trimmed().toLower();
                    e.mode=currentAdifMode().trimmed().toUpper();e.priorityText=uiText("ft_queue_kept_text","kept by the operator");
                    if(!m_workQueue.upsert(e,QDateTime::currentDateTimeUtc()))continue;
                }
                const bool kept=m_workQueue.toggleKept(call);
                appendLog(kept?uiText("ft_queue_keep_log","FT queue: %1 is kept.").arg(call):uiText("ft_queue_keep_off_log","FT queue: %1 is no longer kept.").arg(call));
            }
            persistFtQueueKeeps();refreshFtCqWorkListUi();
        });
        connect(wait,&QPushButton::clicked,this,[this]{
            QStringList list=m_settings.ftWaitStations;
            for(const auto &i:m_ftCqTable->selectionModel()->selectedRows()){
                auto *cell=m_ftCqTable->item(i.row(),2);if(!cell)continue;
                const QString call=cell->text().trimmed().toUpper();
                if (isWaitedStation(call)) {
                    list.erase(std::remove_if(list.begin(), list.end(), [&call](const QString &wanted) {
                        return FtDecodedText::callMatches(call, wanted);
                    }), list.end());
                    appendLog(uiText("ft_queue_wanted_removed", "Wanted: %1 removed.").arg(call));
                } else if (M3::isWaitListCall(call) && !list.contains(call)) {
                    list.append(call);
                    appendLog(uiText("ft_queue_wanted_added", "Wanted: %1 added.").arg(call));
                } else if (!M3::isWaitListCall(call)) {
                    appendLog(uiText("ft_wait_rejected_log", "Not a callsign, ignored in the wanted list: %1").arg(call));
                }
            }
            if (list != m_settings.ftWaitStations) setFtWaitStations(list);
            updateFtQueueWantedUi();
        });
        connect(remove,&QPushButton::clicked,this,[this]{
            QSet<QString> calls;
            for(const auto &i:m_ftCqTable->selectionModel()->selectedRows())if(auto *cell=m_ftCqTable->item(i.row(),2))calls.insert(cell->text());
            QStringList waited=m_settings.ftWaitStations;
            for(const auto &call:std::as_const(calls)){
                m_workQueue.removeCall(call);
                for(int k=waited.size()-1;k>=0;--k)if(FtDecodedText::callMatches(call,waited.at(k)))waited.removeAt(k);   // removed by the operator
            }
            if(waited!=m_settings.ftWaitStations)setFtWaitStations(waited);
            persistFtQueueKeeps();updateFt8SessionQueueUi();refreshFtCqWorkListUi();
        });
        connect(clear,&QPushButton::clicked,this,[this]{m_workQueue.clear();m_ft8AutoCqBusySlots.clear();persistFtQueueKeeps();
            if(!m_settings.ftWaitStations.isEmpty())setFtWaitStations({});   // the whole list, the stations waited for too
            updateFt8SessionQueueUi();refreshFtCqWorkListUi();});
        // Double-click: switch to this station at once, like a double-click on his line in the decode table.
        connect(m_ftCqTable,&QTableWidget::cellDoubleClicked,this,[this](int row,int){
            auto *cell=m_ftCqTable->item(row,2);if(!cell||!m_tableFt8Rx)return;
            const int idx=m_workQueue.indexOf(cell->text());if(idx<0)return;
            const auto entry=m_workQueue.entries.at(idx);
            for(int r=m_tableFt8Rx->rowCount()-1;r>=0;--r){
                auto *msg=m_tableFt8Rx->item(r,4);
                if(!msg || msg->data(kFtOtherBandRole).isValid())continue;
                const auto decode=msg->data(kFtDecodeRole).value<Ft8RxDecoder::Decode>();
                if(decode.message==entry.decode.message&&decode.slotStartUtcMs==entry.decode.slotStartUtcMs){
                    m_tableFt8Rx->selectRow(r);
                    handleFt8DecodeDoubleClicked(msg);
                    refreshFtCqWorkListUi();
                    return;
                }
            }
            appendLog(uiText("ft_queue_switch_gone_log","FT queue: the line of %1 is no longer in the decode table; select his next line there.").arg(entry.call));
        });
    }
    refreshFtCqWorkListUi();m_ftCqDialog->show();m_ftCqDialog->raise();m_ftCqDialog->activateWindow();
}
void MainWindow::updateFtQueueWantedUi()
{
    if (!m_ftCqDialog || !m_ftCqTable) return;
    auto *button = m_ftCqDialog->findChild<QPushButton *>("ftQueueWait");
    auto *status = m_ftCqDialog->findChild<QLabel *>("ftQueueWantedStatus");
    const auto rows = m_ftCqTable->selectionModel()->selectedRows();
    const bool allWanted = !rows.isEmpty() && std::all_of(rows.cbegin(), rows.cend(), [this](const QModelIndex &row) {
        auto *cell = m_ftCqTable->item(row.row(), 2);
        return cell && isWaitedStation(cell->text());
    });
    button->setText(allWanted ? uiText("ft_queue_unwant", "Remove Wanted mark") : uiText("ft_queue_wait", "Wanted"));
    button->setEnabled(!rows.isEmpty());
    status->setText(m_settings.ftWaitStations.isEmpty()
        ? uiText("ft_queue_wanted_empty", "Select a station and click Wanted to mark it.")
        : uiText("ft_queue_wanted_summary", "Wanted: %1").arg(m_settings.ftWaitStations.join(QStringLiteral(", "))));
}

void MainWindow::refreshFtCqWorkListUi()
{
    if(m_btnFt8CallerList)m_btnFt8CallerList->setText(uiText("ft_queue_button","Queue (%1)").arg(m_workQueue.size()));
    if(m_btnFtCqAdd)m_btnFtCqAdd->setText(uiText("ft_queue_add_call","Add call"));
    if(!m_ftCqTable)return;
    const QStringList headers{QStringLiteral("#"),uiText("ft_queue_col_source","Source"),uiText("callsign","Callsign"),uiText("locator","Locator"),QStringLiteral("Hz"),QStringLiteral("dB"),QStringLiteral("km"),uiText("ft_queue_col_why","Why"),uiText("ft_queue_col_age","Age"),uiText("status","Status")};
    m_ftCqTable->setHorizontalHeaderLabels(headers);
    const auto header=m_ftCqTable->horizontalHeader();
    const int sortColumn=header->sortIndicatorSection();const Qt::SortOrder sortOrder=header->sortIndicatorOrder();
    const bool sorted=m_ftCqTable->isSortingEnabled();
    m_ftCqTable->setSortingEnabled(false);
    // ResizeToContents measures every row again on each setItem once the window is laid out:
    // a refresh of 40 rows took over a second and cost TX slots (P-33). Fill without it, size once.
    m_ftCqTable->setUpdatesEnabled(false);
    header->setSectionResizeMode(QHeaderView::Interactive);
    // Preserve the selected calls across the refresh.
    QSet<QString> selectedCalls;
    for(const auto &i:m_ftCqTable->selectionModel()->selectedRows())if(auto *cell=m_ftCqTable->item(i.row(),2))selectedCalls.insert(cell->text());
    const QSignalBlocker blocker(m_ftCqTable);
    const QDateTime now=QDateTime::currentDateTimeUtc();const qint64 nowMs=QDateTime::currentMSecsSinceEpoch();
    const int slotMs=Ft8Mode::profileForMode(ui->cmbMode->currentText()).slotMs;
    const QVector<int> order=m_workQueue.order(now);
    // One line per station: the queue, then the stations waited for that are not in it (not heard yet).
    QStringList waitedOnly;
    for(const QString &call:m_settings.ftWaitStations)if(m_workQueue.indexOf(call)<0)waitedOnly<<call;
    m_ftCqTable->setRowCount(order.size()+waitedOnly.size());
    for(int pos=0;pos<order.size()+waitedOnly.size();++pos){
        M3::FtQueueEntry e;
        const bool queued=pos<order.size();
        if(queued)e=m_workQueue.entries.at(order.at(pos));else e.call=waitedOnly.at(pos-order.size());
        const bool grey=queued&&(e.noReply(now)||e.worked()||(e.source!=M3::QueueSource::Caller&&m_workQueue.manualOnly(e,now)));
        const bool fresh=e.decode.slotStartUtcMs>0&&nowMs-e.decode.slotStartUtcMs<=2*slotMs+1000;
        QString state;
        if(!queued)state=uiText("ft_queue_state_not_heard","Not heard yet");
        else if(e.worked())state=uiText("ft_queue_state_worked","Worked %1, kept until you remove it").arg(e.workedUtc.toLocalTime().toString(QStringLiteral("HH:mm")));
        else if(e.noReply(now))state=uiText("ft_queue_state_noreply","No reply until %1").arg(e.noReplyUntilUtc.toLocalTime().toString(QStringLiteral("HH:mm")));
        else if(e.source!=M3::QueueSource::Caller&&m_workQueue.manualOnly(e,now))state=uiText("ft_queue_state_manual_only","Manual only (%1 attempts without reply)").arg(M3::FtWorkQueue::MaxAutoAttempts);
        else if(e.source==M3::QueueSource::Caller)state=uiText("ft_queue_state_caller","Called me, waiting");
        else if(!e.cq||e.busyOther)state=uiText("ft_cq_list_busy","Working another station");
        else if(!fresh)state=uiText("ft_cq_list_wait","Waiting for new CQ");
        else state=uiText("ft_cq_list_heard","CQ heard");
        QStringList marks;
        if(e.pinned)marks<<uiText("ft_queue_state_next","Next");
        if(isWaitedStation(e.call))marks<<uiText("ft_queue_wait","Wanted");
        if(e.kept)marks<<uiText("ft_queue_state_kept","Kept");
        else if(e.autoKept)marks<<uiText("ft_queue_state_valuable","Valuable, kept %1 min").arg(m_settings.ftQueueValuableKeepMinutes);
        if(!marks.isEmpty())state=marks.join(QStringLiteral(", "))+QStringLiteral(" - ")+state;
        if(!queued)e.source=M3::QueueSource::Manual;
        const qint64 age=e.lastSeenUtc.isValid()?e.lastSeenUtc.secsTo(now):0;
        struct Cell{QString text;QVariant sort;};
        const QVector<Cell> cells=queued
            ?QVector<Cell>{{QString::number(pos+1),pos+1},{sourceText(e.source),{}},{e.call,{}},{e.grid,{}},{QString::number(e.decode.frequencyHz),e.decode.frequencyHz},
              {QString::number(e.decode.snrDb),e.decode.snrDb},{e.distanceKm>=0?QString::number(qRound(e.distanceKm)):QString(),e.distanceKm},{e.priorityText,{}},
              {QStringLiteral("%1:%2").arg(age/60).arg(age%60,2,10,QLatin1Char('0')),age},{state,{}}}
            :QVector<Cell>{{QString::number(pos+1),pos+1},{uiText("ft_queue_wait","Wanted"),{}},{e.call,{}},{QString(),{}},{QString(),-1},{QString(),-99},{QString(),-1},
              {QString(),{}},{QString(),-1},{state,{}}};
        for(int col=0;col<cells.size();++col){
            auto *item=new QueueCell(cells[col].text);
            if(cells[col].sort.isValid())item->setData(kSortRole,cells[col].sort);
            if(grey)item->setForeground(m_ftCqTable->palette().brush(QPalette::Disabled,QPalette::Text));
            const bool wantedCall = col == 2 && isWaitedStation(e.call);
            if (wantedCall) item->setIcon(m_ftCqTable->style()->standardIcon(QStyle::SP_DialogApplyButton));
            if(e.pinned || wantedCall){QFont f=item->font();f.setBold(true);item->setFont(f);}
            m_ftCqTable->setItem(pos,col,item);
            if(selectedCalls.contains(e.call))item->setSelected(true);
        }
    }
    m_ftCqTable->setSortingEnabled(true);
    if(sorted&&sortColumn>0)m_ftCqTable->sortByColumn(sortColumn,sortOrder);
    else m_ftCqTable->sortByColumn(0,Qt::AscendingOrder);
    header->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_ftCqTable->setUpdatesEnabled(true);
    updateFtQueueWantedUi();
}
