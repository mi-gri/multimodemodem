#pragma once
// One-line label that shortens its text with "…" to the width it gets (the full text is its tooltip). Used where a
// status line must not make a narrow row taller (U-034: FT queue row).
#include <QLabel>
#include <QPainter>
#include <QStyle>

class ElidedLabel : public QLabel
{
public:
    using QLabel::QLabel;
    QSize minimumSizeHint() const override { return {fontMetrics().averageCharWidth() * 6, QLabel::minimumSizeHint().height()}; }
    QSize sizeHint() const override { return {fontMetrics().horizontalAdvance(text()) + 4, QLabel::sizeHint().height()}; }
protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        const QRect r = contentsRect();
        const QString shown = fontMetrics().elidedText(text(), Qt::ElideRight, r.width());
        if (toolTip() != (shown == text() ? QString() : text())) setToolTip(shown == text() ? QString() : text());
        style()->drawItemText(&p, r, int(alignment()), palette(), isEnabled(), shown, foregroundRole());
    }
};
