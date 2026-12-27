// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef M3_PLAINLABEL_H
#define M3_PLAINLABEL_H

#include <QLabel>
#include <QString>

/// Text that may hold something received: never read as HTML (QLabel guesses otherwise).
inline void setPlainLabel(QLabel *label, const QString &text)
{
    if (label == nullptr) return;
    label->setTextFormat(Qt::PlainText);
    label->setText(text);
}

#endif // M3_PLAINLABEL_H
