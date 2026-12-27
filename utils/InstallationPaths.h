#pragma once
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QSettings>
#include "OperatingProfile.h"

namespace M3Installation {
inline bool isManaged(const QString &executableDir = QCoreApplication::applicationDirPath())
{
    return QFileInfo::exists(QDir(executableDir).filePath(QStringLiteral("managed-install.flag")));
}

// Never replace an existing user file or remove the original portable data.
// If migration fails, retain access to the original rather than silently loading
// defaults/an empty log. The existing save-error handling reports write failures.
inline QString userFile(const QString &executableDir, const QString &userDir, const QString &name,
                        QString installerBackupRoot = QString())
{
    const QString target = QDir(userDir).filePath(name);
    QString legacy = QDir(executableDir).filePath(name);
#ifdef Q_OS_MACOS
    if (installerBackupRoot.isEmpty())
        installerBackupRoot = QStringLiteral("/Library/Application Support/MultiModeModem/Portable Backups");
#endif
    // macOS replaces the signed bundle atomically. The installer preserves
    // portable data outside it, so migration must also look in that snapshot.
    if (!QFileInfo::exists(legacy) && isManaged(executableDir) && !installerBackupRoot.isEmpty()) {
        const QDir backups(installerBackupRoot);
        const QStringList snapshots = backups.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::Reversed);
        if (!snapshots.isEmpty()) {
            const QString saved = backups.filePath(snapshots.first() + QLatin1Char('/') + name);
            if (QFileInfo::exists(saved)) legacy = saved;
        }
    }
    if (userDir.isEmpty()) return legacy;
    if (!QFileInfo::exists(target) && QFileInfo::exists(legacy)) {
        if (!QDir().mkpath(userDir) || !QFile::copy(legacy, target)) {
            if (!QFileInfo::exists(target)) return legacy;
        }
    }
    QDir().mkpath(userDir);
    return target;
}
// m³ runs under its own application name, so Qt's user folders differ from
// MadModem's.  The default ADIF logbook is copied once from MadModem's folder
// (never overwritten, never deleted; ADIF is a standard format).  Settings are
// NOT imported: m³ has its own configuration files (*.m3cfg) so that changes
// of MadModem's format never reach it.  Diagnostics are not copied.
// Settings files hold account secrets; keep them readable by the owner only.
inline void restrictToOwner(const QString &file)
{
#ifndef Q_OS_WIN
    QFile::setPermissions(file, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
#else
    Q_UNUSED(file);
#endif
}

// Folder of the settings files. M3_CONFIG_DIR overrides it (the tests use
// this so they never touch the operator's settings).
inline QString baseConfigDirectory()
{
    const QString overrideDir = qEnvironmentVariable("M3_CONFIG_DIR");
    if (!overrideDir.isEmpty()) return overrideDir;
    return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
}

// --cb: the CB configurations live in their own subfolder, so the start menu and --config NAME only ever see the
// configurations of the profile the program was started with.
inline QString cbConfigDirectory() { return QDir(baseConfigDirectory()).filePath(QStringLiteral("cb")); }
inline QString configDirectory() { return M3Profile::isCb() ? cbConfigDirectory() : baseConfigDirectory(); }

// --emcomm: the private working copy of the configuration (deleted at the end); empty otherwise.
inline QString &sessionSettingsFile()
{
    static QString file;
    return file;
}

// --emcomm: the file that copy was made from (empty: there was none, or not --emcomm).
inline QString &sessionSettingsSource()
{
    static QString file;
    return file;
}

// A CB configuration is marked in the file itself, so one given as a path is recognised too.
inline bool isCbConfigFile(const QString &file)
{
    return QFileInfo::exists(file) &&
           QSettings(file, QSettings::IniFormat).value(QStringLiteral("Profile/kind")).toString() == QLatin1String("cb");
}
inline void markCbConfigFile(const QString &file)
{
    QDir().mkpath(QFileInfo(file).absolutePath());
    QSettings(file, QSettings::IniFormat).setValue(QStringLiteral("Profile/kind"), QStringLiteral("cb"));
}

// The configuration chosen with --config; empty = the default configuration.
inline QString &activeConfig()
{
    static QString config;
    return config;
}

// Set by --startupmenu: the configuration the operator picked in the start dialog
// (empty name = default).  Only used to write one line into the runtime log.
inline QString &startupMenuChoice()
{
    static QString choice;
    return choice;
}
inline bool &startupMenuUsed()
{
    static bool used = false;
    return used;
}

// Configuration files are *.m3cfg; *.mad (MadModem's name) is still read and
// converted to *.m3cfg when the program starts.
inline QString configExtension() { return QStringLiteral(".m3cfg"); }
inline QString legacyConfigExtension() { return QStringLiteral(".mad"); }

// --config takes a name (letters, digits, '.', '_', '-') or a path to a .m3cfg (or old .mad) file.
inline bool isConfigFileArgument(const QString &config)
{
    return config.contains(QLatin1Char('/')) || config.contains(QLatin1Char('\\')) ||
           config.endsWith(configExtension(), Qt::CaseInsensitive) ||
           config.endsWith(legacyConfigExtension(), Qt::CaseInsensitive);
}

inline bool isValidConfigArgument(const QString &config)
{
    if (config.isEmpty()) return false;
    if (isConfigFileArgument(config)) return true;
    static const QRegularExpression name(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$"));
    return name.match(config).hasMatch();
}

// Short name for the title bar: the name itself or the file's base name.
inline QString configLabel(const QString &config)
{
    return isConfigFileArgument(config) ? QFileInfo(config).completeBaseName() : config;
}

// An instance lock of the old name (NAME.mad.instance) that a crashed or
// killed instance left behind would stay forever: nobody asks for that name any
// more.  QLockFile removes it if its process is gone; a lock held by a running
// (older) instance is left alone.
inline void cleanLegacyInstanceLock(const QString &newFile)
{
    if (!newFile.endsWith(configExtension(), Qt::CaseInsensitive)) return;
    const QString lockPath = newFile.left(newFile.size() - configExtension().size()) + legacyConfigExtension() + QStringLiteral(".instance");
    if (!QFileInfo::exists(lockPath)) return;
    QLockFile oldLock(lockPath);
    if (oldLock.tryLock(0)) oldLock.unlock();
}

// An old NAME.mad becomes NAME.m3cfg (a rename; an existing NAME.m3cfg is never
// replaced and the old file is then left alone).  Returns true if @p newFile exists afterwards.
inline bool migrateLegacyConfig(const QString &newFile)
{
    cleanLegacyInstanceLock(newFile);
    if (QFileInfo::exists(newFile)) return true;
    if (!newFile.endsWith(configExtension(), Qt::CaseInsensitive)) return false;
    const QString legacy = newFile.left(newFile.size() - configExtension().size()) + legacyConfigExtension();
    if (!QFileInfo::exists(legacy)) return false;
    if (!QFile::rename(legacy, newFile)) {
        // Rename impossible (e.g. read-only folder): copy, keep the original.
        if (!QFile::copy(legacy, newFile)) return false;
    }
    restrictToOwner(newFile);
    cleanLegacyInstanceLock(newFile);
    return QFileInfo::exists(newFile);
}

// The default configuration: configDir/settings.m3cfg.  An old settings.mad in
// the config folder is converted; one next to the program (portable builds,
// older versions) or in an installer snapshot is copied there once (as before)
// and converted, the original stays.
inline QString defaultSettingsFile(const QString &executableDir, const QString &configDir)
{
    const QString target = QDir(configDir).filePath(QStringLiteral("settings") + configExtension());
    if (QFileInfo::exists(target)) { cleanLegacyInstanceLock(target); return target; }
    if (migrateLegacyConfig(target)) return target;
    if (M3Profile::isCb()) return target;   // a CB configuration never starts from amateur settings
    const QString legacy = userFile(executableDir, configDir, QStringLiteral("settings") + legacyConfigExtension());
    if (QFileInfo(legacy).absoluteFilePath() == QFileInfo(QDir(configDir).filePath(QStringLiteral("settings") + legacyConfigExtension())).absoluteFilePath()
        && migrateLegacyConfig(target))
        return target;
    if (QFileInfo::exists(legacy)) return legacy;   // copying was impossible: keep reading the original
    return target;
}

/**
 * @brief Settings file of a configuration.
 *
 * The default configuration lives in @p configDir/settings.m3cfg.  A named
 * configuration is configDir/configs/NAME.m3cfg, a path is used as given
 * (*.m3cfg or the old *.mad).  Old NAME.mad files are converted at start.  A
 * configuration that does not exist yet starts as a copy of the default settings.
 */
inline QString settingsFileFor(const QString &executableDir, const QString &configDir, const QString &config)
{
    const QString defaultFile = defaultSettingsFile(executableDir, configDir);
    if (config.isEmpty()) return defaultFile;
    QString file = isConfigFileArgument(config)
        ? QFileInfo(config).absoluteFilePath()
        : QDir(configDir).filePath(QStringLiteral("configs/") + config + configExtension());
    // A path to an old *.mad is converted too (it continues as *.m3cfg beside it).
    if (file.endsWith(legacyConfigExtension(), Qt::CaseInsensitive)) {
        const QString converted = file.left(file.size() - legacyConfigExtension().size()) + configExtension();
        file = migrateLegacyConfig(converted) || !QFileInfo::exists(file) ? converted : file;
    } else {
        migrateLegacyConfig(file);
    }
    if (!QFileInfo::exists(file)) {
        QDir().mkpath(QFileInfo(file).absolutePath());
        if (QFileInfo::exists(defaultFile) && QFile::copy(defaultFile, file))
            restrictToOwner(file);
    }
    return file;
}

// --emcomm: the existing file whose contents the private copy starts from, found in the same order as settingsFileFor()
// but strictly read-only: nothing is created, renamed, converted or unlocked. Empty = there is none yet (defaults).
inline QString existingSettingsFile(const QString &executableDir, const QString &configDir, const QString &config)
{
    const auto withLegacy = [](const QString &file) {
        if (QFileInfo::exists(file)) return file;
        if (!file.endsWith(configExtension(), Qt::CaseInsensitive)) return QString();
        const QString legacy = file.left(file.size() - configExtension().size()) + legacyConfigExtension();
        return QFileInfo::exists(legacy) ? legacy : QString();
    };
    QString found;
    if (!config.isEmpty()) {
        QString file = isConfigFileArgument(config) ? QFileInfo(config).absoluteFilePath()
                                                    : QDir(configDir).filePath(QStringLiteral("configs/") + config + configExtension());
        // A path to an old *.mad continues as *.m3cfg beside it once that exists.
        if (file.endsWith(legacyConfigExtension(), Qt::CaseInsensitive))
            file = file.left(file.size() - legacyConfigExtension().size()) + configExtension();
        found = withLegacy(file);
        if (!found.isEmpty()) return found;
    }
    found = withLegacy(QDir(configDir).filePath(QStringLiteral("settings") + configExtension()));
    if (!found.isEmpty()) return found;
    const QString besideProgram = QDir(executableDir).filePath(QStringLiteral("settings") + legacyConfigExtension());
    return QFileInfo::exists(besideProgram) ? besideProgram : QString();
}

enum class ConfigConflict { None, NeedsCb, NotCb };

// --config and --cb must match: a CB configuration only starts with --cb and an amateur one only without it.
// Checked before settingsFileFor(), which creates a missing configuration.
inline ConfigConflict configConflict(const QString &config)
{
    if (config.isEmpty()) return ConfigConflict::None;
    if (isConfigFileArgument(config)) {
        const QString file = QFileInfo(config).absoluteFilePath();
        if (!QFileInfo::exists(file)) return ConfigConflict::None;
        const bool cb = isCbConfigFile(file);
        if (cb == M3Profile::isCb()) return ConfigConflict::None;
        return cb ? ConfigConflict::NeedsCb : ConfigConflict::NotCb;
    }
    const QString name = QStringLiteral("configs/") + config;
    const auto exists = [&name](const QString &dir) {
        return QFileInfo::exists(QDir(dir).filePath(name + configExtension())) || QFileInfo::exists(QDir(dir).filePath(name + legacyConfigExtension()));
    };
    if (exists(configDirectory())) return ConfigConflict::None;
    if (M3Profile::isCb()) return exists(baseConfigDirectory()) ? ConfigConflict::NotCb : ConfigConflict::None;
    return exists(cbConfigDirectory()) ? ConfigConflict::NeedsCb : ConfigConflict::None;
}

inline void adoptUpstreamUserData()
{
    // m³'s own settings next to the program (portable builds, older versions)
    // move to the config folder; MadModem's settings are not read.
    if (!qEnvironmentVariableIsSet("M3_CONFIG_DIR"))
        defaultSettingsFile(QCoreApplication::applicationDirPath(), configDirectory());
    const QString target = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (target.isEmpty()) return;
    QDir upstreamDir(target);
    if (upstreamDir.dirName() == QStringLiteral("MadModem")) return;
    upstreamDir.cdUp();
    const QString source = upstreamDir.filePath(QStringLiteral("MadModem/logbook.adi"));
    const QString destination = QDir(target).filePath(QStringLiteral("logbook.adi"));
    if (QFileInfo::exists(destination) || !QFileInfo::exists(source)) return;
    QDir().mkpath(target);
    QFile::copy(source, destination);
}

// Settings always live in the platform's config folder (Linux:
// ~/.config/MultiModeModem), for installed and portable builds alike.
inline QString settingsFilePath()
{
    if (!sessionSettingsFile().isEmpty()) return sessionSettingsFile();
    return settingsFileFor(QCoreApplication::applicationDirPath(), configDirectory(), activeConfig());
}
}
