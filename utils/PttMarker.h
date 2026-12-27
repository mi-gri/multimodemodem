// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef M3_PTTMARKER_H
#define M3_PTTMARKER_H

#include "InstallationPaths.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QString>

/// "CAT PTT may be on" (P-62): a small file, there from before every PTT ON until the radio confirmed PTT OFF. It survives
/// a crash and an unconfirmed release at the end; the next start then sends PTT OFF first. One per configuration, in the
/// data folder: --emcomm (private copy of the settings) uses that of the configuration it was started with.
namespace M3PttMarker {

inline QString defaultPath()
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (folder.isEmpty()) return QString();
    const QString configuration = M3Installation::configDirectory() + QLatin1Char('|') + M3Installation::activeConfig();
    return QDir(folder).filePath(QStringLiteral("ptt-open-%1")
        .arg(QString::fromLatin1(QCryptographicHash::hash(configuration.toUtf8(), QCryptographicHash::Sha256).toHex().left(16))));
}

inline bool isSet(const QString &path) { return !path.isEmpty() && QFileInfo::exists(path); }

/// Not flushed to the disk: a crash of m³ keeps the file, and PTT ON must not wait for the disk.
inline bool set(const QString &path)
{
    if (path.isEmpty()) return false;
    if (QFileInfo::exists(path)) return true;
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    return file.open(QIODevice::WriteOnly);
}

inline void clear(const QString &path)
{
    if (!path.isEmpty()) QFile::remove(path);
}

} // namespace M3PttMarker

#endif // M3_PTTMARKER_H
