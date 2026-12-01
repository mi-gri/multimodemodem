#pragma once
// LED level meter of the MainWindow side panel. Moved unchanged out of mainwindow.cpp.

#include <QColor>
#include <QLinearGradient>
#include <QPaintEvent>
#include <QPainter>
#include <QSizePolicy>
#include <QString>
#include <QWidget>
#include <QtGlobal>
#include <cmath>

class LedVuMeterWidget final : public QWidget
{
public:
    explicit LedVuMeterWidget(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setMinimumWidth(58);
        setMaximumWidth(66);
        setMinimumHeight(170);
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    }

    void setLevelPercent(int percent)
    {
        const int clamped = qBound(0, percent, 100);
        if (m_percent == clamped) {
            return;
        }
        m_percent = clamped;
        update();
    }

    void setDbText(const QString &text)
    {
        if (m_dbText == text) {
            return;
        }
        m_dbText = text;
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event)

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const QRect outer = rect().adjusted(0, 0, -1, -1);
        painter.setPen(QPen(QColor(70, 70, 70), 1));
        painter.setBrush(QColor(12, 12, 12));
        painter.drawRoundedRect(outer, 4, 4);

        QFont dbFont = painter.font();
        dbFont.setPointSizeF(qMax(7.0, dbFont.pointSizeF() - 1.0));
        painter.setFont(dbFont);
        painter.setPen(QColor(225, 225, 225));
        const QRect dbRect = outer.adjusted(3, 3, -3, 0);
        painter.drawText(dbRect, Qt::AlignHCenter | Qt::AlignTop, m_dbText);

        const int labelHeight = qMax(18, QFontMetrics(dbFont).height() + 5);
        const QRect ledArea = outer.adjusted(7, labelHeight + 3, -7, -5);
        constexpr int kSegments = 32;
        constexpr int kGap = 2;
        const int totalGap = (kSegments - 1) * kGap;
        const int segmentHeight = qMax(2, (ledArea.height() - totalGap) / kSegments);
        const int usedHeight = segmentHeight * kSegments + totalGap;
        const int top = ledArea.bottom() - usedHeight + 1;
        const int litSegments = qBound(0, qRound((m_percent / 100.0) * kSegments), kSegments);

        for (int i = 0; i < kSegments; ++i) {
            const bool lit = i < litSegments;
            const int y = top + (kSegments - 1 - i) * (segmentHeight + kGap);
            const QRect seg(ledArea.left(), y, ledArea.width(), segmentHeight);

            QColor color;
            if (i >= 23) {
                color = lit ? QColor(240, 30, 30) : QColor(45, 14, 14);
            } else if (i >= 18) {
                color = lit ? QColor(255, 185, 30) : QColor(48, 35, 10);
            } else {
                color = lit ? QColor(20, 230, 60) : QColor(10, 42, 18);
            }

            painter.setPen(Qt::NoPen);
            painter.setBrush(color);
            painter.drawRoundedRect(seg, 1.5, 1.5);
        }
    }

private:
    int m_percent = 0;
    QString m_dbText = QStringLiteral("-inf dB");
};
