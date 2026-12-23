#pragma once
#include <QEvent>
#include <QMenu>
#include <QResizeEvent>
#include <QToolButton>
#include <QVector>
#include <QWidget>

/**
 * Row with buttons at the left and at the right edge (P-57: preferred modes and bands under the menu bar).
 *
 * The row never makes the window wider: buttons that do not fit go into the menu of a ">>" button at the right edge.
 * The bands give way first, from the last one on, then the modes; a checked button (the current one) stays visible.
 */
class QuickButtonBar final : public QWidget
{
public:
    explicit QuickButtonBar(QWidget *parent = nullptr) : QWidget(parent), m_more(new QToolButton(this)), m_menu(new QMenu(this))
    {
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        m_more->setObjectName(QStringLiteral("quickMore"));
        m_more->setText(QStringLiteral("\u00bb"));
        m_more->setPopupMode(QToolButton::InstantPopup);
        m_more->setStyleSheet(QStringLiteral("QToolButton { padding: 2px 6px; } QToolButton::menu-indicator { image: none; }"));
        m_more->setMenu(m_menu);
        m_more->hide();
        connect(m_menu, &QMenu::aboutToShow, this, [this]() {
            m_menu->clear();
            for (const auto *side : {&m_left, &m_right}) {
                if (side == &m_right && !m_menu->isEmpty()) m_menu->addSeparator();
                for (QToolButton *b : *side) {
                    if (!b->isHidden()) continue;
                    QAction *a = m_menu->addAction(b->text(), b, &QToolButton::click);
                    a->setCheckable(b->isCheckable());
                    a->setChecked(b->isChecked());
                    a->setEnabled(b->isEnabled());
                    a->setToolTip(b->toolTip());
                }
            }
        });
    }
    void setLeft(const QVector<QToolButton *> &buttons) { replace(m_left, buttons); }
    void setRight(const QVector<QToolButton *> &buttons) { replace(m_right, buttons); }
    bool isEmpty() const { return m_left.isEmpty() && m_right.isEmpty(); }
    QToolButton *moreButton() const { return m_more; }
    /// The free space and the band buttons belong to the bands (Ctrl + wheel), the mode buttons do not.
    bool isLeftArea(const QPoint &pos) const
    {
        for (const QToolButton *b : m_left)
            if (!b->isHidden() && pos.x() <= b->geometry().right()) return true;
        return false;
    }
    QSize sizeHint() const override
    {
        int h = 0;
        for (const auto *side : {&m_left, &m_right})
            for (const QToolButton *b : *side) h = qMax(h, b->sizeHint().height());
        return {200, h};
    }
    QSize minimumSizeHint() const override { return {120, sizeHint().height()}; }
    void relayout()
    {
        const QVector<QToolButton *> all = m_left + m_right;
        QVector<int> widths;
        int total = 0;
        for (const QToolButton *b : all) { widths << b->sizeHint().width(); total += widths.last() + kGap; }
        if (!m_left.isEmpty() && !m_right.isEmpty()) total += kSideGap;
        QVector<bool> shown(all.size(), true);
        const bool overflow = total - kGap > width();
        if (overflow) {
            const int room = width() - m_more->sizeHint().width();
            for (int pass = 0; pass < 2; ++pass)   // the current ones only when nothing else is left
                for (int i = all.size() - 1; i >= 0 && total > room; --i)
                    if (shown[i] && (pass == 1 || !all[i]->isChecked())) { shown[i] = false; total -= widths[i] + kGap; }
        }
        int x = 0;
        for (int i = 0; i < m_left.size(); ++i) x = place(all[i], shown[i], x, widths[i]);
        int right = width() - (overflow ? m_more->sizeHint().width() + kGap : 0);
        for (int i = all.size() - 1; i >= m_left.size(); --i) {
            if (shown[i]) right -= widths[i];
            place(all[i], shown[i], right, widths[i]);
            if (shown[i]) right -= kGap;
        }
        if (m_more->isHidden() == overflow) m_more->setVisible(overflow);
        if (overflow) m_more->setGeometry(width() - m_more->sizeHint().width(), 0, m_more->sizeHint().width(), height());
    }

protected:
    void resizeEvent(QResizeEvent *event) override { QWidget::resizeEvent(event); relayout(); }
    bool event(QEvent *event) override
    {
        if (event->type() == QEvent::LayoutRequest) {   // a button changed its text or font
            updateGeometry();
            relayout();
        }
        return QWidget::event(event);
    }

private:
    static constexpr int kGap = 3;
    static constexpr int kSideGap = 16;
    int place(QToolButton *b, bool show, int x, int w)
    {
        if (b->isHidden() == show) b->setVisible(show);
        if (!show) return x;
        b->setGeometry(x, 0, w, height());
        return x + w + kGap;
    }
    void replace(QVector<QToolButton *> &side, const QVector<QToolButton *> &buttons)
    {
        for (QToolButton *b : std::as_const(side)) { b->hide(); b->deleteLater(); }
        side = buttons;
        for (QToolButton *b : std::as_const(side)) b->setParent(this);
        updateGeometry();
        relayout();
    }
    QVector<QToolButton *> m_left, m_right;
    QToolButton *m_more;
    QMenu *m_menu;
};
