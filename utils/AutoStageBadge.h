// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// The number mark of an FT Auto stage: the digit on a small square in the orange of the stage selector's frame, so the
// number reads as a stage number, not as a count (operator wish P-2026-12-02-16).
#include <QColor>
#include <QFont>
#include <QGuiApplication>
#include <QIcon>
#include <QPainter>
#include <QPixmap>

namespace M3AutoStage {

inline QIcon badge(int stage, int side = 18)
{
    const qreal ratio = qApp != nullptr ? qApp->devicePixelRatio() : 1.0;
    QPixmap pixmap(QSize(side, side) * ratio);
    pixmap.setDevicePixelRatio(ratio);
    pixmap.fill(Qt::transparent);
    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0xF2, 0x8C, 0x00));   // the frame colour of the stage selector
    p.drawRoundedRect(QRectF(0.5, 0.5, side - 1.0, side - 1.0), 3.0, 3.0);
    QFont font = QGuiApplication::font();
    font.setBold(true);
    font.setPixelSize(qMax(9, side - 5));
    p.setFont(font);
    p.setPen(Qt::black);                    // contrast 8:1 on this orange
    p.drawText(QRectF(0, 0, side, side), Qt::AlignCenter, QString::number(stage));
    return QIcon(pixmap);
}

} // namespace M3AutoStage
