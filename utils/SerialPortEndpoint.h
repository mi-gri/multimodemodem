#pragma once
#include <QString>
#include <QDir>
#include <QFileInfo>
#include <QList>
#include <QRegularExpression>
namespace M3Serial {
// Compare the same local endpoint across COM/\\.\COM names and POSIX aliases.
inline QString endpoint(QString value) {
    value = value.trimmed();
    if (value.startsWith(QStringLiteral("\\\\.\\"))) value.remove(0,4);
    if (QRegularExpression("^COM[0-9]+:?$",QRegularExpression::CaseInsensitiveOption).match(value).hasMatch()) {
        if(value.endsWith(':')) value.chop(1); return value.toUpper();
    }
    if (!value.startsWith('/') && QFileInfo::exists("/dev/"+value)) value="/dev/"+value;
    const auto canonical = QFileInfo(value).canonicalFilePath();
    return canonical.isEmpty() ? value : canonical;
}
inline bool sameEndpoint(const QString& a,const QString& b) {
    return !a.trimmed().isEmpty() && !b.trimmed().isEmpty() && endpoint(a)==endpoint(b);
}
// Same port by name (case ignored, as before) or by the resolved device (/dev/serial/by-id/... = /dev/ttyUSB0).
inline bool samePort(const QString& a,const QString& b) {
    const QString ta=a.trimmed(), tb=b.trimmed();
    return !ta.isEmpty() && !tb.isEmpty() && (ta.compare(tb,Qt::CaseInsensitive)==0 || sameEndpoint(ta,tb));
}
// U-025: stable Linux names of USB serial ports (they survive a USB re-enumeration, unlike ttyUSBn).
struct ByIdPort { QString path; QString target; QString label() const {
    return QFileInfo(path).fileName()+QStringLiteral(" \u2192 ")+QFileInfo(target).fileName(); } };
inline QList<ByIdPort> byIdPorts() {
    QList<ByIdPort> result;
#ifdef Q_OS_LINUX
    const QDir dir(QStringLiteral("/dev/serial/by-id"));
    for (const QFileInfo& info : dir.entryInfoList(QDir::AllEntries|QDir::System|QDir::NoDotAndDotDot,QDir::Name)) {
        const QString target=info.canonicalFilePath();
        if (!target.isEmpty()) result.append({info.absoluteFilePath(),target});
    }
#endif
    return result;
}
}
