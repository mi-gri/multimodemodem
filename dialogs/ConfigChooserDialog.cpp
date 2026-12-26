// SPDX-License-Identifier: GPL-3.0-or-later
#include "ConfigChooserDialog.h"
#include "../utils/SaveFileCommit.h"

#include "../utils/InstallationPaths.h"
#include "../utils/InstanceLock.h"
#include "../utils/RuntimeI18n.h"
#include "../utils/ApplicationIdentity.h"

#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QHBoxLayout>
#include <QPixmap>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSaveFile>
#include <QSettings>
#include <QVBoxLayout>

#include <algorithm>
#include <memory>

namespace M3ConfigChooser {
namespace {

QString tr(const char *key, const char *fallback)
{
    return M3I18n::translate(QString::fromLatin1(key), QString::fromUtf8(fallback));
}

// The default configuration for the menu; with --emcomm only looked up, never created or converted.
QString defaultConfigFile()
{
    const QString program = QCoreApplication::applicationDirPath();
    return M3Profile::isEmcomm() ? M3Installation::existingSettingsFile(program, M3Installation::configDirectory(), QString())
                                 : M3Installation::defaultSettingsFile(program, M3Installation::configDirectory());
}

QString lastChoiceFile()
{
    return QDir(M3Installation::configDirectory()).filePath(QStringLiteral(".last-config"));
}

QString showAtStartFile()
{
    return QDir(M3Installation::configDirectory()).filePath(QStringLiteral(".startup-menu"));
}

bool lockedByAnotherInstance(const QString &settingsFile)
{
    if (M3Profile::isEmcomm()) return false;   // works on a private copy; the probe would create a lock file
    std::unique_ptr<QLockFile> probe;
    const auto result = M3InstanceLock::acquire(settingsFile, probe);
    return result == M3InstanceLock::Result::AlreadyRunning;   // the probe lock is released on return
}

} // namespace

QVector<Entry> entries()
{
    const QString configDir = M3Installation::configDirectory();
    QVector<Entry> list;
    Entry standard;
    standard.settingsFile = defaultConfigFile();
    standard.label = tr("cfgchooser_default", "Default configuration");
    standard.running = lockedByAnotherInstance(standard.settingsFile);
    list.append(standard);

    QStringList names;
    const QDir configs(QDir(configDir).filePath(QStringLiteral("configs")));
    for (const QFileInfo &info : configs.entryInfoList(QStringList{QStringLiteral("*") + M3Installation::configExtension(),
                                                                    QStringLiteral("*") + M3Installation::legacyConfigExtension()},
                                                       QDir::Files, QDir::Name | QDir::IgnoreCase)) {
        const QString name = info.completeBaseName();
        if (M3Installation::isValidConfigArgument(name) && !names.contains(name)) names << name;   // .mad converts to .m3cfg at start
    }
    std::sort(names.begin(), names.end(), [](const QString &a, const QString &b) { return a.compare(b, Qt::CaseInsensitive) < 0; });
    for (const QString &name : names) {
        Entry entry;
        entry.name = name;
        entry.label = name;
        entry.settingsFile = configs.filePath(name + M3Installation::configExtension());
        entry.running = lockedByAnotherInstance(entry.settingsFile);
        list.append(entry);
    }
    return list;
}

bool choose(QString *config)
{
    // The language comes from the default configuration (the menu opens before any settings are read).
    const QString defaultFile = defaultConfigFile();
    M3I18n::setLanguageCode(QSettings(defaultFile, QSettings::IniFormat).value(QStringLiteral("UI/language"), QStringLiteral("en")).toString());

    const QVector<Entry> list = entries();
    QString last;
    {
        QFile file(lastChoiceFile());
        if (file.open(QIODevice::ReadOnly)) last = QString::fromUtf8(file.readAll()).trimmed();
    }

    QDialog dialog;
    dialog.setObjectName(QStringLiteral("configChooserDialog"));
    dialog.setWindowTitle(tr("cfgchooser_title", "Select configuration") + QStringLiteral(" — %1 " M3_VERSION_STRING).arg(ProductName::shortName()));
    // Larger text than the program's default: the menu is read at a glance before anything else starts.
    QFont font = dialog.font();
    if (font.pointSizeF() > 0) font.setPointSizeF(font.pointSizeF() * 1.35);
    else font.setPixelSize(qRound(font.pixelSize() * 1.35));
    dialog.setFont(font);
    auto *layout = new QVBoxLayout(&dialog);
    // Which program and version starts: version and build, as in the main window's title bar.
    // The m³ logo (full artwork, from 128 px up) left of version and build.
    auto *header = new QHBoxLayout;
    auto *logo = new QLabel(&dialog);
    logo->setObjectName(QStringLiteral("configChooserLogo"));
    {
        const int side = 96;
        const qreal ratio = dialog.devicePixelRatioF();
        QPixmap pixmap(QStringLiteral(":/icons/multimodemodem_256.png"));
        pixmap = pixmap.scaled(QSize(side, side) * ratio, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        pixmap.setDevicePixelRatio(ratio);
        logo->setPixmap(pixmap);
        logo->setFixedSize(side, side);
    }
    header->addWidget(logo, 0, Qt::AlignTop);
    auto *version = new QLabel(QStringLiteral("%1 " M3_VERSION_STRING "\n%2").arg(ProductName::longName(), M3Identity::buildLabel()), &dialog);
    version->setObjectName(QStringLiteral("configChooserVersion"));
    QFont bold = font;
    bold.setBold(true);
    version->setFont(bold);
    version->setTextInteractionFlags(Qt::TextSelectableByMouse);
    header->addWidget(version, 1, Qt::AlignVCenter);
    layout->addLayout(header);
    layout->addWidget(new QLabel(tr("cfgchooser_text", "Which configuration should MultiModeModem start with?"), &dialog));
    auto *listWidget = new QListWidget(&dialog);
    listWidget->setObjectName(QStringLiteral("configChooserList"));
    int preselect = -1;
    for (int i = 0; i < list.size(); ++i) {
        const Entry &entry = list.at(i);
        auto *item = new QListWidgetItem(entry.running ? entry.label + QStringLiteral("  ") + tr("cfgchooser_running", "(already running)") : entry.label, listWidget);
        item->setData(Qt::UserRole, entry.name);
        if (entry.running) item->setFlags(item->flags() & ~(Qt::ItemIsSelectable | Qt::ItemIsEnabled));
        if (!entry.running && entry.name == last && preselect < 0) preselect = i;
    }
    if (preselect < 0) {
        for (int i = 0; i < list.size(); ++i) if (!list.at(i).running) { preselect = i; break; }
    }
    if (preselect >= 0) listWidget->setCurrentRow(preselect);
    listWidget->setMinimumSize(480, 280);
    layout->addWidget(listWidget, 1);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, &dialog);
    QPushButton *start = buttons->addButton(tr("cfgchooser_start", "Start"), QDialogButtonBox::AcceptRole);
    start->setObjectName(QStringLiteral("configChooserStart"));
    start->setDefault(true);
    start->setEnabled(preselect >= 0);
    QObject::connect(listWidget, &QListWidget::currentItemChanged, &dialog, [start](QListWidgetItem *current) {
        start->setEnabled(current != nullptr && (current->flags() & Qt::ItemIsEnabled));
    });
    QObject::connect(listWidget, &QListWidget::itemDoubleClicked, &dialog, [&dialog](QListWidgetItem *item) {
        if (item->flags() & Qt::ItemIsEnabled) dialog.accept();
    });
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted || listWidget->currentItem() == nullptr) return false;
    const QString chosen = listWidget->currentItem()->data(Qt::UserRole).toString();
    if (!M3Profile::isEmcomm()) {
        QFile file(lastChoiceFile());
        QDir().mkpath(QFileInfo(file).absolutePath());
        if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) file.write(chosen.toUtf8());
    }
    if (config != nullptr) *config = chosen;
    return true;
}

bool showAtStart()
{
    QFile file(showAtStartFile());
    if (!file.open(QIODevice::ReadOnly)) return true;
    return QString::fromUtf8(file.read(16)).trimmed() != QLatin1String("off");
}

bool setShowAtStart(bool on)
{
    QDir().mkpath(QFileInfo(showAtStartFile()).absolutePath());
    // Written whole or not at all: the old switch stays until the new one is complete on disk.
    QSaveFile file(showAtStartFile());
    if (!file.open(QIODevice::WriteOnly)) return false;
    const QByteArray value = on ? QByteArrayLiteral("on\n") : QByteArrayLiteral("off\n");
    if (file.write(value) != value.size()) { file.cancelWriting(); return false; }
    return m3CommitSaveFile(file);
}

} // namespace M3ConfigChooser
