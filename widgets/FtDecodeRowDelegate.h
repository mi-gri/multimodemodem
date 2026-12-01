#pragma once
// Item delegate of the FT8/FT4 decode table (period separator lines, row outline). Moved unchanged out of
// mainwindow.cpp. Uses the table roles of MainWindowDetail.h.

#include "MainWindowDetail.h"

#include <QAbstractItemModel>
#include <QPainter>
#include <QStyledItemDelegate>

namespace m3mw {

class FtDecodeRowDelegate final : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        QStyledItemDelegate::paint(painter, option, index);
        if (startsNewTimeGroup(index)) {
            // A clear line between the decode periods (the grid line alone is too faint).
            painter->save();
            QColor lineColour = option.palette.color(QPalette::Text);
            lineColour.setAlpha(170);
            painter->setPen(QPen(lineColour, 2));
            const int y = option.rect.top() + 1;
            painter->drawLine(option.rect.left(), y, option.rect.right(), y);
            painter->restore();
        }
        if (!index.data(kFtRowRedOutlineRole).toBool()) {
            return;
        }
        painter->save();
        QPen pen(QColor(220, 0, 0), 2);
        pen.setStyle(Qt::DashLine);
        painter->setPen(pen);
        QRect r = option.rect.adjusted(1, 1, -1, -1);
        painter->drawLine(r.topLeft(), r.topRight());
        painter->drawLine(r.bottomLeft(), r.bottomRight());
        const QAbstractItemModel *model = index.model();
        if (model != nullptr) {
            if (index.column() == 0) {
                painter->drawLine(r.topLeft(), r.bottomLeft());
            }
            if (index.column() == model->columnCount(index.parent()) - 1) {
                painter->drawLine(r.topRight(), r.bottomRight());
            }
        }
        painter->restore();
    }

private:
    static bool isSeparator(const QAbstractItemModel *model, int row)
    {
        return model->index(row, 0).data(kFtSlotSeparatorRole).toBool();
    }

    // True for the first visible row of a new UTC period: a separator row, or
    // a row whose time differs from the visible row above it (rows hidden by
    // the decode filter are skipped).
    bool startsNewTimeGroup(const QModelIndex &index) const
    {
        const QAbstractItemModel *model = index.model();
        if (model == nullptr || index.row() == 0) {
            return false;
        }
        const auto *view = qobject_cast<const QTableView *>(parent());
        int previous = index.row() - 1;
        for (int guard = 0; previous >= 0 && view != nullptr && view->isRowHidden(previous) && guard < 2000; ++guard) {
            --previous;
        }
        if (previous < 0) {
            return false;
        }
        if (isSeparator(model, index.row())) {
            return true;
        }
        if (isSeparator(model, previous)) {
            return false;   // the separator above already draws the line
        }
        const QString time = model->index(index.row(), 0).data(Qt::DisplayRole).toString();
        const QString previousTime = model->index(previous, 0).data(Qt::DisplayRole).toString();
        return !time.isEmpty() && !previousTime.isEmpty() && time != previousTime;
    }
};

} // namespace m3mw
