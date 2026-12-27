// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef M3_PTTMARKER_H
#define M3_PTTMARKER_H

#include "InstallationPaths.h"

#include <QCoreApplication>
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
    // The settings file itself, not the --config argument: a name, a path and a link to the same configuration share the
    // marker, so do NAME.mad and the NAME.m3cfg it becomes, and --emcomm with its private copy.
    QString configuration = M3Installation::existingSettingsFile(QCoreApplication::applicationDirPath(), M3Installation::configDirectory(),
                                                                 M3Installation::activeConfig());
    if (configuration.isEmpty()) configuration = QDir(M3Installation::configDirectory()).filePath(QStringLiteral("settings") + M3Installation::configExtension());
    const QString canonical = QFileInfo(configuration).canonicalFilePath();
    configuration = canonical.isEmpty() ? QFileInfo(configuration).absoluteFilePath() : canonical;
    for (const QString &extension : {M3Installation::configExtension(), M3Installation::legacyConfigExtension()})
        if (configuration.endsWith(extension, Qt::CaseInsensitive)) { configuration.chop(extension.size()); break; }
#if defined(Q_OS_WIN) || defined(Q_OS_MACOS)
    configuration = configuration.toLower();
#endif
    return QDir(folder).filePath(QStringLiteral("ptt-open-%1")
        .arg(QString::fromLatin1(QCryptographicHash::hash(configuration.toUtf8(), QCryptographicHash::Sha256).toHex().left(16))));
}

inline bool isSet(const QString &path) { return !path.isEmpty() && QFileInfo::exists(path); }

/// False if the file cannot be made: the caller must not key then.
/// Not flushed to the disk: a crash of m³ keeps the file, and PTT ON must not wait for the disk.
inline bool set(const QString &path)
{
    if (path.isEmpty()) return false;
    if (QFileInfo(path).isFile()) return true;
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
