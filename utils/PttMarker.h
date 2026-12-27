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
#include <QStringList>

/// "CAT PTT may be on" (P-62): a small file, there from before every PTT ON until the radio confirmed PTT OFF. It survives
/// a crash and an unconfirmed release at the end; the next start then sends PTT OFF first. One per configuration, in the
/// data folder: --emcomm (private copy of the settings) uses that of the configuration it was started with.
namespace M3PttMarker {

// The settings file the --config argument stands for, not the argument itself: a name, a path and a link to the same
// configuration share the marker, so do NAME.mad and the NAME.m3cfg it becomes, and --emcomm with the file it copied. The
// same before and after the file is first written: only what exists is resolved, the rest is the place it will have.
inline QString configurationKey()
{
    QString config = M3Installation::activeConfig();
    const QDir folder(M3Installation::configDirectory());
    if (M3Profile::isEmcomm()) {
        // --emcomm runs with a copy, and for a name that does not exist that is one of the default configuration: the
        // marker is that of the file really copied, because its radio is the one that may still be keyed.
        const QString program = QCoreApplication::applicationDirPath();
        const QString source = !M3Installation::sessionSettingsSource().isEmpty() ? M3Installation::sessionSettingsSource()
                               : M3Installation::existingSettingsFile(program, folder.path(), config);
        const QString besideProgram = QDir(program).filePath(QStringLiteral("settings") + M3Installation::legacyConfigExtension());
        // Old settings next to the program are those of the default configuration.
        config = QFileInfo(source).absoluteFilePath() == QFileInfo(besideProgram).absoluteFilePath() ? QString() : source;
    }
    QString name = config.isEmpty() ? folder.filePath(QStringLiteral("settings"))
                 : M3Installation::isConfigFileArgument(config) ? config : folder.filePath(QStringLiteral("configs/") + config);
    const QStringList extensions{M3Installation::configExtension(), M3Installation::legacyConfigExtension()};
    const auto withoutExtension = [&extensions](QString file) {
        for (const QString &extension : extensions)
            if (file.endsWith(extension, Qt::CaseInsensitive)) { file.chop(extension.size()); break; }
        return file;
    };
    name = withoutExtension(QFileInfo(name).absoluteFilePath());
    for (const QString &extension : extensions) {
        const QString file = QFileInfo(name + extension).canonicalFilePath();   // empty if there is none
        if (!file.isEmpty()) return withoutExtension(file);
    }
    // Not written yet: resolve the folders that exist, the missing ones will be created as plain folders.
    QString missing = QFileInfo(name).fileName(), parent = QFileInfo(name).absolutePath();
    while (QFileInfo(parent).canonicalFilePath().isEmpty() && parent != QFileInfo(parent).absolutePath()) {
        missing.prepend(QFileInfo(parent).fileName() + QLatin1Char('/'));
        parent = QFileInfo(parent).absolutePath();
    }
    const QString resolved = QFileInfo(parent).canonicalFilePath();
    return QDir::cleanPath(QDir(resolved.isEmpty() ? parent : resolved).filePath(missing));
}

inline QString defaultPath()
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (folder.isEmpty()) return QString();
    QString configuration = configurationKey();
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
