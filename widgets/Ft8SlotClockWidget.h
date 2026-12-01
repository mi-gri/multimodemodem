#pragma once
// FT8/FT4 slot clock of the MainWindow Mode tab. Moved unchanged out of mainwindow.cpp.

#include <QColor>
#include <QFont>
#include <QPaintEvent>
#include <QPainter>
#include <QSizePolicy>
#include <QString>
#include <QWidget>
#include <QtGlobal>
#include <cmath>

// Compact UTC period bars, using the scheduler FT8/FT4 slot state.
class Ft8SlotClockWidget : public QWidget
{
public:
    explicit Ft8SlotClockWidget(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setMinimumSize(150, 48);
        setMaximumHeight(48);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    QSize sizeHint() const override
    {
        return QSize(190, 48);
    }

    void setSlotState(double cycleSeconds,
                      bool firstPeriodNow,
                      bool txWindow,
                      double slotLengthSeconds = 15.0,
                      double cycleLengthSeconds = 30.0,
                      const QString &modeLabel = QStringLiteral("FT8"),
                      bool periodChoice = true)
    {
        // periodChoice false (JS8, WSPR): no first/second TX period, so one
        // bar for the running period, coloured TX while transmitting.
        m_periodChoice = periodChoice;
        m_slotLengthSeconds = qMax(0.25, slotLengthSeconds);
        m_cycleLengthSeconds = qMax(m_slotLengthSeconds * 2.0, cycleLengthSeconds);
        double normalized = std::fmod(cycleSeconds, m_cycleLengthSeconds);
        if (normalized < 0.0) {
            normalized += m_cycleLengthSeconds;
        }
        m_cycleSeconds = normalized;
        m_firstPeriodNow = firstPeriodNow;
        m_txWindow = txWindow;
        m_modeLabel = modeLabel.trimmed().isEmpty() ? QStringLiteral("FT") : modeLabel.trimmed().toUpper();
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const double progress = qBound(0.0,
            std::fmod(m_cycleSeconds, m_slotLengthSeconds) / m_slotLengthSeconds, 1.0);
        QFont labelFont = font(); labelFont.setBold(true); painter.setFont(labelFont);
        if (!m_periodChoice) {
            const QRectF bar(2, 2 + (height() - 4.0) / 4.0, width() - 4, (height() - 4.0) / 2.0);
            const QColor colour = m_txWindow ? QColor(194, 66, 66) : QColor(32, 150, 85);
            painter.setPen(QPen(colour, 2));
            painter.setBrush(palette().color(QPalette::Base));
            painter.drawRoundedRect(bar, 3, 3);
            if (progress > 0.0)
                painter.fillRect(QRectF(bar.left()+1, bar.top()+1, (bar.width()-2)*progress, bar.height()-2), colour);
            painter.setPen(palette().color(QPalette::Text));
            painter.drawText(bar.adjusted(6,0,-4,0), Qt::AlignVCenter | Qt::AlignLeft,
                QStringLiteral("%1  %2 / %3 s").arg(m_txWindow ? QStringLiteral("TX") : QStringLiteral("RX"))
                    .arg(m_slotLengthSeconds * progress, 0, 'f', m_slotLengthSeconds >= 60.0 ? 0 : 1)
                    .arg(m_slotLengthSeconds, 0, 'f', 0));
            return;
        }
        const int active = m_firstPeriodNow ? 0 : 1;
        const qreal rowHeight = (height() - 8.0) / 2.0;
        for (int row = 0; row < 2; ++row) {
            const QRectF bar(2, 2 + row * (rowHeight + 4), width() - 4, rowHeight);
            const bool txPeriod = row == (m_txWindow ? active : 1-active);
            const QColor colour = txPeriod ? QColor(194, 66, 66) : QColor(32, 150, 85);
            painter.setPen(QPen(colour, row == active ? 2 : 1));
            painter.setBrush(palette().color(QPalette::Base));
            painter.drawRoundedRect(bar, 3, 3);
            if (row == active && progress > 0.0)
                painter.fillRect(QRectF(bar.left()+1, bar.top()+1,
                    (bar.width()-2)*progress, bar.height()-2), colour);
            painter.setPen(palette().color(QPalette::Text));
            const QString label = (row == 0 ? QStringLiteral("I") : QStringLiteral("II"))
                + (row == active ? QStringLiteral("  >  %1  %2 s")
                    .arg(m_txWindow ? QStringLiteral("TX") : QStringLiteral("RX"))
                    .arg(m_slotLengthSeconds * progress, 0, 'f', 1) : QString());
            painter.drawText(bar.adjusted(6,0,-4,0), Qt::AlignVCenter | Qt::AlignLeft, label);
        }
    }

private:
    double m_cycleSeconds = 0.0;
    double m_slotLengthSeconds = 15.0;
    double m_cycleLengthSeconds = 30.0;
    bool m_firstPeriodNow = true;
    bool m_txWindow = false;
    bool m_periodChoice = true;
    QString m_modeLabel = QStringLiteral("FT8");
};
