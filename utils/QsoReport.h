// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef M3_QSOREPORT_H
#define M3_QSOREPORT_H

#include <QLineEdit>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

/// SNR reports m³ enters into the QSO form by itself. A value typed by the operator and a report already sent stay.
namespace M3QsoReport {

inline QString format(int snrDb) { return QString::asprintf("%+03d", snrDb); }

/// The report in a text of the other station: "UR SNR -05", "R-05", "SNR +3"; empty without one.
inline QString inText(const QString &text)
{
    static const QRegularExpression report(QStringLiteral("(?<![A-Z0-9+-])R?([+-]\\d{1,2})(?![A-Z0-9])"));
    const QRegularExpressionMatch match = report.match(text.toUpper());
    return match.hasMatch() ? format(match.captured(1).toInt()) : QString();
}

/// Sender and addressee of a standard message (MSK144, Q65): "DO3BOX K1XYZ R-05", "<DO3BOX K1XYZ> R+03", "CQ DX K1XYZ JO31".
struct Parties { QString from; QString to; };
inline Parties parties(const QString &message)
{
    static const QRegularExpression callShape(QStringLiteral("^(?=[A-Z0-9/]*[0-9])(?=[A-Z0-9/]*[A-Z])[A-Z0-9/]{3,}$"));
    static const QRegularExpression noCall(QStringLiteral("^(?:[A-R]{2}[0-9]{2}|RR73|R[0-9]+|A[0-9])$"));
    QString text = message.toUpper();
    text.remove(QLatin1Char('<')).remove(QLatin1Char('>'));
    const QStringList words = text.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    QStringList calls;
    for (const QString &word : words)
        if (callShape.match(word).hasMatch() && !noCall.match(word).hasMatch()) calls << word;
    if (calls.isEmpty()) return {};
    if (words.first() == QLatin1String("CQ") || calls.size() == 1) return {calls.first(), QString()};
    return {calls.at(1), calls.first()};
}

/// The report steps of the MSK144 short messages, as in WSJT-X.
inline int shortMessageStep(int snrDb)
{
    return snrDb <= -2 ? -3 : snrDb <= 1 ? 0 : snrDb <= 4 ? 3 : snrDb <= 7 ? 6 : snrDb <= 11 ? 10 : snrDb <= 14 ? 13 : 16;
}

/// Another station: whatever was in the field belongs to the last one.
inline void reset(QLineEdit *edit, const QString &value)
{
    if (edit == nullptr) return;
    edit->setText(value);
    edit->setProperty("m3AutoReport", value);
}

/// A newer value for the same station; only an empty field or a value entered by m³ is replaced.
inline void offer(QLineEdit *edit, const QString &value)
{
    if (edit == nullptr || value.isEmpty()) return;
    const QString current = edit->text().trimmed();
    if (!current.isEmpty() && current != edit->property("m3AutoReport").toString()) return;
    reset(edit, value);
}

/// This report has been sent: it is the one for the log, later measurements do not change it.
inline void keep(QLineEdit *edit, const QString &value)
{
    if (edit == nullptr || value.isEmpty()) return;
    edit->setText(value);
    edit->setProperty("m3AutoReport", QString());
}

} // namespace M3QsoReport

#endif // M3_QSOREPORT_H
