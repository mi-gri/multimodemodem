// Language of the MainWindow user interface: language menu, translation files, runtime texts, translation of the widget tree.
// Split off mainwindow.cpp unchanged (refactoring of mainwindow.cpp, see tools/mainwindow_split.py).

#include <chrono>
#include <QScopedValueRollback>
#include "utils/ButtonFeedback.h"
#include "utils/AppIcon.h"
#include "utils/ApplicationIdentity.h"
#include "runtime/SessionDiagnostics.h"
#include "modems/ft8/FtDiagnostics.h"
#include "widgets/CqSpots.h"
#include "modems/ft8/FtDecodeFilter.h"
#include "modems/ft8/FtDecodeColours.h"
#include "widgets/DecodeTableClipboard.h"
#include "widgets/RxNoiseBlankerMenu.h"
#include "callsign/QrzLookupPanel.h"
#include "updates/UpdateController.h"
#include "logbook/AsyncLogbook.h"
#include "runtime/WeakSignalTxPreparer.h"
#include "logbook/CqWwRtty.h"
#include "mainwindow.h"
#include <QScopedValueRollback>
#include "dialogs/AutoModeNoticeDialog.h"
#include "utils/BandPolicy.h"
#include "audio/AudioDeviceCache.h"
#include "utils/StartupTrace.h"
#include "runtime/SstvImageArchive.h"
#include "audio/RadioBandPower.h"
#include "M3BuildInfo.h"
#include "M3Version.h"
#include "ui_mainwindow.h"
#include "dialogs/HelpDialog.h"
#include "dialogs/LogbookDialog.h"
#include "dialogs/SstvImageEditorDialog.h"
#include "modems/sstv/SstvModeDefinition.h"
#include "modems/ft8/Ft8Mode.h"
#include "modems/ft8/FtTimingPolicy.h"
#include "modems/ft8/Ft8RxDecoder.h"
#include "modems/ft8/FtCqDirective.h"
#include "modems/ft8/FtDecodedText.h"
#include "modems/ft8/FtQsoSequencer.h"
#include "modems/ft8/FtStandardMessageSet.h"
#include "modems/sstv/tx/SstvTransmitter.h"
#include "modems/rtty/tx/RttyTransmitter.h"
#include "modems/bpsk31/tx/Bpsk31Transmitter.h"
#include "modems/cw/tx/CwTransmitter.h"
#include "modems/cw/tx/CwSerialTransmitter.h"
#include "modems/mfsk/tx/MfskTransmitter.h"
#include "modems/hell/tx/HellschreiberTransmitter.h"
#include "core/tx/TuneModulator.h"
#include "modems/ft8/tx/Ft8Transmitter.h"
#include "modems/radiotelescope/RadioTelescopeMode.h"
#include "rotator/RotatorPeakSearch.h"
#include "modems/msk144/Msk144Mode.h"
#include "modems/msk144/tx/Msk144Transmitter.h"
#include "modems/js8/Js8Mode.h"
#include "utils/StandardFrequencies.h"
#include "modems/q65/tx/Q65Transmitter.h"
#include "modems/wspr/WsprMode.h"
#include "utils/UiScale.h"
#include "utils/RuntimeI18n.h"
#include "utils/CockpitTheme.h"
#include "utils/SystemResourceManager.h"
#include "modems/weatherfax/tx/WeatherFaxTransmitter.h"
#include "widgets/RttyScopeWidget.h"
#include "dxcc/CtyCountryFile.h"
#include "dxcc/CtyUpdater.h"
#include "network/WavelogPendingLog.h"
#include "utils/ProductName.h"
#include "network/PskReporter.h"
#include "rig/HamlibController.h"
#include "dsp/cpu/CpuFeatures.h"
#include "third_party/decodium_gpl/port/NtpClient.hpp"
#include "audio/WavFileReader.h"
#include "audio/TxLevel.h"
#include "network/QsoUdpBroadcaster.h"
#include "network/WavelogClient.h"
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QMetaType>
#include <QTabWidget>
#include <QTabBar>
#include <QTableView>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QRadioButton>
#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractItemModel>
#include <QAbstractSpinBox>
#include <algorithm>
#include <complex>
#include <vector>
#include <utility>
#include <QByteArray>
#include <QBrush>
#include <QCheckBox>
#include <QCoreApplication>
#include <QDebug>
#include <QIcon>
#include <QColor>
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QDesktopServices>
#include <QUrl>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QFont>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <memory>
#include <limits>
#include <QProgressBar>
#include <QPlainTextEdit>
#include <QLabel>
#include <QLCDNumber>
#include <QImageReader>
#include <QInputDialog>
#include <QGroupBox>
#include <QToolButton>
#include <QIODevice>
#include <QLineEdit>
#include <QRegularExpressionValidator>
#include <QLocale>
#include <QList>
#include <QMessageBox>
#include <QMetaObject>
#include <QMenu>
#include <QMouseEvent>
#include <QWheelEvent>
#include <cmath>
#include <QEvent>
#include <QProgressDialog>
#include <QPixmap>
#include <QPointer>
#include <QThreadPool>
#include <QPainter>
#include <QPair>
#include <QPen>
#include <QPushButton>
#include <QScrollArea>
#include "widgets/CurrentPageStack.h"
#include <QScrollBar>
#include <QScreen>
#include <QSerialPortInfo>
#include <QScopedValueRollback>
#include <QSemaphore>
#include <QSettings>
#include <QStandardPaths>
#include <QStyle>
#include <cmath>
#include <QSignalBlocker>
#include <QUuid>
#include <QSize>
#include <QSizePolicy>
#include <QSlider>
#include <QSpinBox>
#include <QWidgetAction>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextCharFormat>
#include <QTextEdit>
#include <QTextStream>
#include <QRegularExpression>
#include <QJsonArray>
#include <QJsonValue>
#include <QSet>
#include <functional>
#include <QRandomGenerator>
#include <QStringList>
#include <QSplitter>
#include <QSpacerItem>
#include <QStyledItemDelegate>
#include <QThread>
#include <QTemporaryDir>
#include <QTimer>
#include <QVBoxLayout>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QTextBrowser>
#include <QWhatsThis>
#include <QKeySequence>
#include <QtMath>
#include <cstring>
#include <QAudioDevice>
#include <QMediaDevices>
#include "widgets/LedVuMeterWidget.h"
#include "widgets/Ft8SlotClockWidget.h"
#include "MainWindowDetail.h"   // after all includes: its helpers use them

using namespace m3mw;

void MainWindow::setupLanguageMenu()
{
    if (ui->menubar == nullptr || m_menuLanguage != nullptr) {
        return;
    }

    m_menuLanguage = new QMenu("Language", this);
    hardenPopupMenuForFullscreen(m_menuLanguage);
    m_languageActionGroup = new QActionGroup(this);
    m_languageActionGroup->setExclusive(true);

    struct LanguageEntry { QString code; QString label; QString iconPath; };
    const QList<LanguageEntry> languages = {
        {QStringLiteral("en"), QStringLiteral("English"), QStringLiteral(":/icons/flag_en.png")},
        {QStringLiteral("it"), QStringLiteral("Italiano"), QStringLiteral(":/icons/flag_it.png")},
        {QStringLiteral("fr"), QStringLiteral("Français"), QStringLiteral(":/icons/flag_fr.png")},
        {QStringLiteral("de"), QStringLiteral("Deutsch"), QStringLiteral(":/icons/flag_de.png")},
        {QStringLiteral("no"), QStringLiteral("Norsk"), QStringLiteral(":/icons/flag_no.png")},
        {QStringLiteral("cs"), QStringLiteral("Čeština"), QStringLiteral(":/icons/flag_cs.png")}
    };

    for (const LanguageEntry &entry : languages) {
        QAction *action = new QAction(QIcon(entry.iconPath), entry.label, this);
        action->setCheckable(true);
        action->setData(entry.code);
        m_languageActionGroup->addAction(action);
        m_menuLanguage->addAction(action);
    }

    connect(m_languageActionGroup, &QActionGroup::triggered,
            this, &MainWindow::setUiLanguageFromAction);

    ui->menubar->insertMenu(ui->menuHelp->menuAction(), m_menuLanguage);
}

void MainWindow::loadUiLanguageSetting()
{
    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    m_uiLanguageCode = settings.value(QStringLiteral("UI/language"), QStringLiteral("en")).toString();
    if (m_uiLanguageCode.trimmed().isEmpty()) {
        m_uiLanguageCode = QStringLiteral("en");
    }
}

void MainWindow::saveUiLanguageSetting() const
{
    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QStringLiteral("UI/language"), m_uiLanguageCode);
}

void MainWindow::loadUiTranslationFile(const QString &languageCode)
{
    M3I18n::setLanguageCode(languageCode);
    m_uiTranslations.clear();

    const QString resourcePath = QStringLiteral(":/translations/ui_%1.ini").arg(languageCode);
    QFile file(resourcePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    QTextStream stream(&file);
    while (!stream.atEnd()) {
        QString line = stream.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#') || line.startsWith('[')) {
            continue;
        }
        const int eq = line.indexOf('=');
        if (eq <= 0) {
            continue;
        }
        const QString key = line.left(eq).trimmed();
        QString value = line.mid(eq + 1).trimmed();
        value.replace(QStringLiteral("\\n"), QStringLiteral("\n"));
        m_uiTranslations.insert(key, ProductName::brand(value));
    }
}

QString MainWindow::uiText(const QString &key, const QString &fallback) const
{
    const auto it = m_uiTranslations.constFind(key);
    return it != m_uiTranslations.constEnd() ? it.value() : ProductName::brand(fallback);
}

QString MainWindow::uiTextFromSource(const QString &prefix, const QString &source) const
{
    // Symbols only ("-", "+", "→"): nothing to translate.  Their normalized
    // key would be "empty", whose catalogue value is "...".
    if (std::none_of(source.cbegin(), source.cend(), [](QChar c) { return c.isLetterOrNumber(); }))
        return source;
    QString normalized;
    normalized.reserve(source.size());

    for (const QChar ch : source) {
        if (ch.isLetterOrNumber()) {
            normalized.append(ch.toLower());
        } else {
            if (!normalized.endsWith(QLatin1Char('_'))) {
                normalized.append(QLatin1Char('_'));
            }
        }
    }

    while (normalized.startsWith(QLatin1Char('_'))) normalized.remove(0, 1);
    while (normalized.endsWith(QLatin1Char('_'))) normalized.chop(1);
    if (normalized.isEmpty()) normalized = QStringLiteral("empty");
    if (normalized.size() > 90) normalized = normalized.left(90);

    // Some widgets are created from explicit uiText("key", "fallback") calls and
    // are then visited by the generic object-tree translator.  Older generated
    // dictionaries contained entries such as text.reset_view=reset_view, which
    // made visible labels regress to marker names.  Resolve direct keys first and
    // refuse marker-like generated values.
    const QString trimmed = source.trimmed();
    if (m_uiTranslations.contains(trimmed)) {
        return m_uiTranslations.value(trimmed);
    }
    const QString generatedKey = prefix + QStringLiteral(".") + normalized;
    // "Period" of the logbook is not the key "period" (Slot): a key counts only for its own English text.
    const bool otherText = M3I18n::englishValue(normalized) != trimmed && M3I18n::englishValue(generatedKey) == trimmed;
    if (!otherText && M3I18n::englishValue(normalized) != trimmed) {   // "Export..." is not "Export"
        const QString exact = M3I18n::fromEnglish(trimmed);
        if (exact != trimmed) return exact;
    }
    if (!otherText && m_uiTranslations.contains(normalized)) {
        return m_uiTranslations.value(normalized);
    }

    const QString translated = m_uiTranslations.value(generatedKey, QString());
    if (!translated.isEmpty()) {
        const QString t = translated.trimmed();
        const bool looksLikeMarker =
            (t == normalized) ||
            (t == trimmed && t.contains(QLatin1Char('_'))) ||
            (t.contains(QLatin1Char('_')) && !t.contains(QLatin1Char(' ')) && t.toLower() == t);
        const bool looksLikeSourceFile =
            t.endsWith(QStringLiteral(".h"), Qt::CaseInsensitive) ||
            t.endsWith(QStringLiteral(".cpp"), Qt::CaseInsensitive) ||
            t.endsWith(QStringLiteral(".moc"), Qt::CaseInsensitive) ||
            t.contains(QStringLiteral("../")) ||
            t.contains(QStringLiteral("/"));
        if (!looksLikeMarker && !looksLikeSourceFile) {
            return translated;
        }
    }

    // Captions set with uiText("key", "English") have no text.* entry; their
    // English source leads to the key's translation.
    return ProductName::brand(M3I18n::fromEnglish(source));
}

QString MainWindow::localizedRuntimeText(const QString &prefix, const QString &message) const
{
    const QString source = message.trimmed();
    if (source.isEmpty()) {
        return message;
    }

    // 1) Exact message match. This covers static appendLog()/QMessageBox text
    //    without forcing every call site to be rewritten immediately.
    QString translated = uiTextFromSource(prefix, source);
    // A filled-in line ("...: 1 CQ transmission(s).") can normalize to the key
    // of its own template ("...: %1 ..."); that match would show "%1".
    static const QRegularExpression placeholder(QStringLiteral("%[1-9]"));
    if (translated != source && (source.contains(QLatin1Char('%')) || !translated.contains(placeholder))) {
        return translated;
    }

    // 2) Common runtime log pattern: "Caption: value".  Translate only the
    //    caption and preserve the dynamic value verbatim (device names, paths,
    //    callsigns, frequencies, error strings).
    const int colon = source.indexOf(QLatin1Char(':'));
    if (colon > 0 && colon <= 64) {
        const QString caption = source.left(colon).trimmed();
        const QString translatedCaption = uiTextFromSource(QStringLiteral("text"), caption);
        if (translatedCaption != caption) {
            QString out = message;
            const int start = message.indexOf(caption);
            if (start >= 0) {
                out.replace(start, caption.size(), translatedCaption);
                return out;
            }
        }
    }

    // 3) Common runtime log pattern: "Prefix — details".  Translate only the
    //    stable prefix and keep the details/path intact.
    const int dash = source.indexOf(QStringLiteral(" — "));
    if (dash > 0 && dash <= 96) {
        const QString caption = source.left(dash).trimmed();
        const QString translatedCaption = uiTextFromSource(prefix, caption);
        if (translatedCaption != caption) {
            QString out = message;
            const int start = message.indexOf(caption);
            if (start >= 0) {
                out.replace(start, caption.size(), translatedCaption);
                return out;
            }
        }
    }

    return message;
}

void MainWindow::translateObjectTree(QObject *object)
{
    if (object == nullptr) {
        return;
    }

    // Fixed protocol labels (dB, SNR?, CQ ...) keep their text; children
    // are still translated.
    if (object->property("i18nSkipSelf").toBool()) {
        // The caption is protocol text, but its tooltip is ordinary UI copy.
        if (QWidget *widget = qobject_cast<QWidget *>(object)) {
            const QString helpSource = widget->property("i18nHelpSource").toString();
            if (!helpSource.isEmpty()) {
                const QString translated = M3I18n::text(helpSource);
                widget->setToolTip(compactHelpHint(translated));
                widget->setStatusTip(compactHelpHint(translated));
                widget->setWhatsThis(translated);
            } else {
                const QString toolSource = widget->property("i18nSourceToolTip").toString().isEmpty()
                                              ? M3I18n::sourceText(widget->toolTip())
                                              : widget->property("i18nSourceToolTip").toString();
                if (!toolSource.trimmed().isEmpty()) {
                    widget->setProperty("i18nSourceToolTip", toolSource);
                    widget->setToolTip(uiTextFromSource("text", toolSource));
                }
            }
        }
        const QList<QObject *> children = object->children();
        for (QObject *child : children) translateObjectTree(child);
        return;
    }

    if (QAction *action = qobject_cast<QAction *>(object)) {
        const QString source = action->property("i18nSourceText").toString().isEmpty()
                                   ? M3I18n::sourceText(action->text())
                                   : action->property("i18nSourceText").toString();
        if (!source.trimmed().isEmpty()) {
            action->setProperty("i18nSourceText", source);
            action->setText(uiTextFromSource("text", source));
        }

        const QString toolSource = action->property("i18nSourceToolTip").toString().isEmpty()
                                      ? M3I18n::sourceText(action->toolTip())
                                      : action->property("i18nSourceToolTip").toString();
        if (!toolSource.trimmed().isEmpty()) {
            action->setProperty("i18nSourceToolTip", toolSource);
            action->setToolTip(uiTextFromSource("text", toolSource));
        }

        const QString statusSource = action->property("i18nSourceStatusTip").toString().isEmpty()
                                        ? M3I18n::sourceText(action->statusTip())
                                        : action->property("i18nSourceStatusTip").toString();
        if (!statusSource.trimmed().isEmpty()) {
            action->setProperty("i18nSourceStatusTip", statusSource);
            action->setStatusTip(uiTextFromSource("text", statusSource));
        }
    }

    if (QWidget *widget = qobject_cast<QWidget *>(object)) {
        // The main application title is the product/version identifier, not UI copy.
        // It must never be harvested or translated; otherwise language switching can
        // corrupt or duplicate it in localized builds.  Dialog window titles are
        // still translated below.
        if (widget != this) {
            const QString source = widget->property("i18nSourceWindowTitle").toString().isEmpty()
                                       ? M3I18n::sourceText(widget->windowTitle())
                                       : widget->property("i18nSourceWindowTitle").toString();
            if (!source.trimmed().isEmpty()) {
                widget->setProperty("i18nSourceWindowTitle", source);
                widget->setWindowTitle(uiTextFromSource("text", source));
            }
        }

        const QString helpSource = widget->property("i18nHelpSource").toString();
        if (!helpSource.isEmpty()) {
            // setHelpText(): tooltip and status are the shortened help.
            const QString translated = M3I18n::text(helpSource);
            widget->setToolTip(compactHelpHint(translated));
            widget->setStatusTip(compactHelpHint(translated));
            widget->setWhatsThis(translated);
        } else {
        const QString toolSource = widget->property("i18nSourceToolTip").toString().isEmpty()
                                      ? M3I18n::sourceText(widget->toolTip())
                                      : widget->property("i18nSourceToolTip").toString();
        if (!toolSource.trimmed().isEmpty()) {
            widget->setProperty("i18nSourceToolTip", toolSource);
            widget->setToolTip(uiTextFromSource("text", toolSource));
        }

        const QString statusSource = widget->property("i18nSourceStatusTip").toString().isEmpty()
                                        ? M3I18n::sourceText(widget->statusTip())
                                        : widget->property("i18nSourceStatusTip").toString();
        if (!statusSource.trimmed().isEmpty()) {
            widget->setProperty("i18nSourceStatusTip", statusSource);
            widget->setStatusTip(uiTextFromSource("text", statusSource));
        }
        }
    }

    if (QMenu *menu = qobject_cast<QMenu *>(object)) {
        const QString source = menu->property("i18nSourceTitle").toString().isEmpty()
                                   ? M3I18n::sourceText(menu->title())
                                   : menu->property("i18nSourceTitle").toString();
        if (!source.trimmed().isEmpty()) {
            menu->setProperty("i18nSourceTitle", source);
            menu->setTitle(uiTextFromSource("text", source));
        }
    } else if (QGroupBox *group = qobject_cast<QGroupBox *>(object)) {
        const QString source = group->property("i18nSourceTitle").toString().isEmpty()
                                   ? M3I18n::sourceText(group->title())
                                   : group->property("i18nSourceTitle").toString();
        if (!source.trimmed().isEmpty()) {
            group->setProperty("i18nSourceTitle", source);
            group->setTitle(uiTextFromSource("text", source));
        }
    } else if (QLabel *label = qobject_cast<QLabel *>(object)) {
        const QString source = label->property("i18nSourceText").toString().isEmpty()
                                   ? M3I18n::sourceText(label->text())
                                   : label->property("i18nSourceText").toString();
        if (!source.trimmed().isEmpty() && !source.startsWith("<")) {
            label->setProperty("i18nSourceText", source);
            label->setText(uiTextFromSource("text", source));
        }
    } else if (QAbstractButton *button = qobject_cast<QAbstractButton *>(object)) {
        const QString source = button->property("i18nSourceText").toString().isEmpty()
                                   ? M3I18n::sourceText(button->text())
                                   : button->property("i18nSourceText").toString();
        if (!source.trimmed().isEmpty()) {
            button->setProperty("i18nSourceText", source);
            button->setText(uiTextFromSource("text", source));
        }
    } else if (QLineEdit *edit = qobject_cast<QLineEdit *>(object)) {
        const QString source = edit->property("i18nSourcePlaceholder").toString().isEmpty()
                                   ? M3I18n::sourceText(edit->placeholderText())
                                   : edit->property("i18nSourcePlaceholder").toString();
        if (!source.trimmed().isEmpty()) {
            edit->setProperty("i18nSourcePlaceholder", source);
            edit->setPlaceholderText(uiTextFromSource("placeholder", source));
        }
    } else if (QPlainTextEdit *edit = qobject_cast<QPlainTextEdit *>(object)) {
        const QString source = edit->property("i18nSourcePlaceholder").toString().isEmpty()
                                   ? M3I18n::sourceText(edit->placeholderText())
                                   : edit->property("i18nSourcePlaceholder").toString();
        if (!source.trimmed().isEmpty()) {
            edit->setProperty("i18nSourcePlaceholder", source);
            edit->setPlaceholderText(uiTextFromSource("placeholder", source));
        }
    }

    if (QTabWidget *tabs = qobject_cast<QTabWidget *>(object)) {
        for (int i = 0; i < tabs->count(); ++i) {
            const QString propertyName = QStringLiteral("i18nTab%1").arg(i);
            const QString source = tabs->property(propertyName.toUtf8().constData()).toString().isEmpty()
                                       ? M3I18n::sourceText(tabs->tabText(i))
                                       : tabs->property(propertyName.toUtf8().constData()).toString();
            if (!source.trimmed().isEmpty()) {
                tabs->setProperty(propertyName.toUtf8().constData(), source);
                tabs->setTabText(i, uiTextFromSource("text", source));
            }
        }
    }

    if (QComboBox *combo = qobject_cast<QComboBox *>(object)) {
        if (combo->property("i18nSkipComboItems").toBool()) {
            return;
        }
        constexpr int SourceTextRole = Qt::UserRole + 913;
        for (int i = 0; i < combo->count(); ++i) {
            const QString source = combo->itemData(i, SourceTextRole).toString().isEmpty()
                                       ? M3I18n::sourceText(combo->itemText(i))
                                       : combo->itemData(i, SourceTextRole).toString();
            if (!source.trimmed().isEmpty()) {
                combo->setItemData(i, source, SourceTextRole);
                combo->setItemText(i, uiTextFromSource("text", source));
            }
        }
    }

    if (QTableWidget *table = qobject_cast<QTableWidget *>(object)) {
        constexpr int SourceTextRole = Qt::UserRole + 914;
        for (int c = 0; c < table->columnCount(); ++c) {
            if (QTableWidgetItem *item = table->horizontalHeaderItem(c)) {
                const QString source = item->data(SourceTextRole).toString().isEmpty()
                                           ? M3I18n::sourceText(item->text())
                                           : item->data(SourceTextRole).toString();
                if (!source.trimmed().isEmpty()) {
                    item->setData(SourceTextRole, source);
                    item->setText(uiTextFromSource("text", source));
                }
            }
        }
        for (int r = 0; r < table->rowCount(); ++r) {
            if (QTableWidgetItem *item = table->verticalHeaderItem(r)) {
                const QString source = item->data(SourceTextRole).toString().isEmpty()
                                           ? M3I18n::sourceText(item->text())
                                           : item->data(SourceTextRole).toString();
                if (!source.trimmed().isEmpty()) {
                    item->setData(SourceTextRole, source);
                    item->setText(uiTextFromSource("text", source));
                }
            }
        }
    }

    const QList<QObject *> children = object->children();
    for (QObject *child : children) {
        translateObjectTree(child);
    }
}

void MainWindow::applyUiLanguageToObjectTree(QObject *root)
{
    translateObjectTree(root);
}

void MainWindow::applyUiLanguage()
{
    if (m_languageActionGroup != nullptr) {
        for (QAction *action : m_languageActionGroup->actions()) {
            action->setChecked(action->data().toString() == m_uiLanguageCode);
        }
    }

    // First update the generic object tree using the canonical source text
    // captured on the first pass.  Explicitly managed menus/actions/tabs are
    // updated below afterwards.  In v1.69 this call ran at the end: when the
    // user changed language, the generic translator could capture/restore the
    // previous translated caption as if it were the source text, so menu and tab
    // labels appeared to change only after restarting the application.
    applyUiLanguageToObjectTree(this);
    setWindowTitle(M3Identity::windowTitle());
    if (ui->spinFaxImageLines != nullptr) ui->spinFaxImageLines->setSuffix(QLatin1Char(' ') + uiTextFromSource("text", "lines"));
    if (m_spinHellColumnRate != nullptr) m_spinHellColumnRate->setSuffix(QLatin1Char(' ') + uiTextFromSource("text", "col/s"));

    if (ui->menuFile != nullptr) ui->menuFile->setTitle(uiText("menu.file", "File"));
    if (ui->menuSettings != nullptr) ui->menuSettings->setTitle(uiText("menu.settings", "Settings"));
    if (ui->menuHelp != nullptr) ui->menuHelp->setTitle(uiText("menu.help", "Help"));
    if (m_menuLanguage != nullptr) m_menuLanguage->setTitle(uiText("menu.language", "Language"));
    retranslateMenuBar();
    // Startup motto removed in v2.42: keep the menu bar clean.

    if (ui->actionExit != nullptr) {
        ui->actionExit->setText(uiText("action.exit", "Exit"));
        ui->actionExit->setToolTip(uiText("action.exit.safe", "Safely close MultiModeModem."));
        ui->actionExit->setStatusTip(ui->actionExit->toolTip());
        ui->actionExit->setShortcut(QKeySequence(QStringLiteral("Ctrl+Q")));
    }
    if (m_actionAppSettings != nullptr) {
        // 0.5.63: Settings is a direct menubar action, not a drop-down menu.
        m_actionAppSettings->setText(uiText("mi_all_settings", "All settings …"));
        m_actionAppSettings->setToolTip(uiText("action.appSettings", "Settings..."));
        m_actionAppSettings->setStatusTip(m_actionAppSettings->toolTip());
    }
    if (ui->actionOpenWeatherFaxWav != nullptr) ui->actionOpenWeatherFaxWav->setText(uiText("action.openWefaxWav", "Analyze WEFAX WAV..."));
    if (ui->actionAboutM3 != nullptr) ui->actionAboutM3->setText(uiText("action.about", "About MM"));
    if (m_actionHelpContents != nullptr) {
        const QString helpTip = uiText("help.contents.tooltip", "Open the built-in MM help browser.");
        m_actionHelpContents->setText(uiText("action.helpContents", "Help contents..."));
        m_actionHelpContents->setStatusTip(helpTip);
        m_actionHelpContents->setToolTip(helpTip);
        m_actionHelpContents->setWhatsThis(helpTip);
    }
    if (m_actionWhatsThisMode != nullptr) {
        const QString whatsTip = uiText("help.whatsThis.tooltip", "Enter context-help mode. Click a control to see its explanation.");
        m_actionWhatsThisMode->setText(uiText("action.whatsThis", "What's This?"));
        m_actionWhatsThisMode->setStatusTip(whatsTip);
        m_actionWhatsThisMode->setToolTip(whatsTip);
        m_actionWhatsThisMode->setWhatsThis(whatsTip);
    }
    if (m_actionLogbook != nullptr) m_actionLogbook->setText(uiText("action.logbook", "+ Logbook..."));
    if (m_actionSstvEditor != nullptr) m_actionSstvEditor->setText(uiText("action.sstvEditor", "SSTV image editor..."));
    updateRxAudioRecordingActions();

    if (m_btnSstvEditor != nullptr) m_btnSstvEditor->setText(uiText("button.openSstvEditor", "Open SSTV editor..."));
    if (m_btnFaxForceRx != nullptr) m_btnFaxForceRx->setText(uiText("button.forceWefaxRx", "Force WEFAX RX now"));
    if (m_btnSstvForceRx != nullptr) m_btnSstvForceRx->setText(uiText("sstv_start_free_run", "Start RX without synchronization"));
    refreshSstvArchiveStatus();
    // Texts assembled at run time (value + caption) are rebuilt, not looked up.
    updateModeBandUis();
    js8RefreshMacroButtons();
    refreshTextMacroButtons();
    updateFt8TxPeriodButton();
    updateCwDualRxStatusLabel();
    refreshFt8StandardMessages();   // also updates the sequencer status
    if (m_lcdRigReadoutFrequency != nullptr) {
        m_lcdRigReadoutFrequency->setToolTip(uiText("rig_readout_tune_tooltip", "Dial frequency read by CAT. Mouse wheel over a digit tunes that digit; double-click enters a frequency (MHz, kHz or Hz). Not possible while transmitting."));
        if (QWidget *readout = m_lcdRigReadoutFrequency->parentWidget())
            readout->setToolTip(uiText("rig_readout_tooltip", "Dial frequency read from the transceiver by CAT. During transmission the output power, SWR and ALC reported by the transceiver are shown; afterwards the last reading stays visible in grey. -- means the transceiver does not report the value."));
    }
    for (QAction *action : m_actFt8FilterContinents) {
        const QString code = action->data().toString();
        action->setText(QStringLiteral("%1  %2").arg(code, uiText(QStringLiteral("continent_") + code.toLower(), code)));
    }
    if(m_chkSstvAutoSave)m_chkSstvAutoSave->setText(uiText("sstv_auto_save", "Automatically save received images"));
    if(m_btnSstvBrowseFolder)m_btnSstvBrowseFolder->setToolTip(uiText("sstv_choose_folder", "Choose received-image folder"));
    if(m_btnSstvOpenFolder)m_btnSstvOpenFolder->setText(uiText("sstv_open_folder", "Open received-image folder"));
    if(m_btnSstvAdjust)m_btnSstvAdjust->setText(uiText("sstv_adjust_image", "Adjust received image"));
    if(m_btnSstvClearAdjust)m_btnSstvClearAdjust->setText(uiText("sstv_clear_adjust", "Reset adjustments"));
    if(m_lblSstvManualHelp)m_lblSstvManualHelp->setText(uiText("sstv_free_run_help", "Restarts the image and disables VIS and line sync."));
    ui->lblSstvHorizontalShift->setText(uiText("sstv_horizontal_position", "Horizontal position"));
    ui->lblSstvRedShift->setText(uiText("sstv_red_alignment", "Red alignment"));
    ui->lblSstvBlueShift->setText(uiText("sstv_blue_alignment", "Blue alignment"));
    if (m_btnStartImageTx != nullptr && ui->cmbMode != nullptr && ui->cmbMode->currentText() == SstvDecoder::modeName()) {
        m_btnStartImageTx->setText(uiText("button.sendSstv", "Send SSTV"));
    }
    if (m_btnLoadTxImage != nullptr) m_btnLoadTxImage->setText(uiText("button.loadImage", "Load image..."));
    if (m_btnStopImageTx != nullptr) m_btnStopImageTx->setText(uiText("button.stopTx", "Stop TX"));

    if (m_lblSstvTxCall != nullptr) m_lblSstvTxCall->setText(uiText("label.call", "Call"));
    if (m_lblSstvTxName != nullptr) m_lblSstvTxName->setText(uiText("label.name", "Name"));
    if (m_lblSstvTxQth != nullptr) m_lblSstvTxQth->setText(uiText("label.qth", "QTH"));
    if (m_lblSstvTxInfo != nullptr) m_lblSstvTxInfo->setText(uiText("label.info", "Info"));
    if (m_grpWaterfallDisplay != nullptr) {
        m_grpWaterfallDisplay->setTitle(QString());
    }
    if (ui->grpStatusMeters != nullptr) {
        ui->grpStatusMeters->setTitle(QString());
    }
    if (m_lblWaterfallScale != nullptr) {
        m_lblWaterfallScale->setText(uiText("waterfall_color_scale", "Colour scale") +
                                     QStringLiteral(": %1%").arg(qBound(0, m_settings.waterfallColorScalePercent, 100)));
    }
    if (m_sliderWaterfallScale != nullptr) {
        m_sliderWaterfallScale->setToolTip(uiText("waterfall_scale_tooltip", "Display contrast/gamma for the waterfall. Lower values push the noise floor down while strong signals still reach the hot colours."));
    }
    if (m_cmbWaterfallPalette != nullptr) {
        const QSignalBlocker blocker(m_cmbWaterfallPalette);
        if (m_cmbWaterfallPalette->count() >= 6) {
            m_cmbWaterfallPalette->setItemText(0, uiText("waterfall_palette_m3", "MultiModeModem / WSJT-X default"));
            m_cmbWaterfallPalette->setItemText(1, uiText("waterfall_palette_wsjtx", "WSJT-X default"));
            m_cmbWaterfallPalette->setItemText(2, uiText("waterfall_palette_mshv", "MSHV contrast"));
            m_cmbWaterfallPalette->setItemText(3, uiText("waterfall_palette_fldigi", "fldigi colours"));
            m_cmbWaterfallPalette->setItemText(4, uiText("waterfall_palette_raptor", "Raptor green"));
            m_cmbWaterfallPalette->setItemText(5, uiText("waterfall_palette_grayscale", "Grayscale"));
        }
        m_cmbWaterfallPalette->setToolTip(uiText("waterfall_palette_tooltip", "Selects the waterfall colour palette. The default palette follows WSJT-X-style weak-signal contrast."));
    }
    if (ui->sideTabWidget != nullptr) {
        if (ui->tabStatus != nullptr && ui->sideTabWidget->tabBar() != nullptr) {
            const int i = ui->sideTabWidget->indexOf(ui->tabStatus);
            if (i >= 0) ui->sideTabWidget->tabBar()->setTabVisible(i, false);
        }
        if (ui->tabModeSettings != nullptr) {
            const int i = ui->sideTabWidget->indexOf(ui->tabModeSettings);
            if (i >= 0) ui->sideTabWidget->setTabText(i, uiText("tab_operating", "Operating"));
        }
        if (m_tabModeSetup != nullptr) {
            const int i = ui->sideTabWidget->indexOf(m_tabModeSetup);
            if (i >= 0) ui->sideTabWidget->setTabText(i, uiText("tab_parameters", "Parameters"));
        }
        if (m_tabDspSettings != nullptr) {
            const int i = ui->sideTabWidget->indexOf(m_tabDspSettings);
            if (i >= 0) ui->sideTabWidget->setTabText(i, uiText("tab_dsp", "DSP"));
        }
        if (m_tabRttyContest != nullptr) {
            const int i = ui->sideTabWidget->indexOf(m_tabRttyContest);
            if (i >= 0) ui->sideTabWidget->setTabText(i, uiText("rtty_contest", "Contest"));
        }
        if (m_tabQrz != nullptr) {
            const int i = ui->sideTabWidget->indexOf(m_tabQrz);
            if (i >= 0) ui->sideTabWidget->setTabText(i, uiText("tab_qrz", "QRZ"));
        }
        if (m_grpFrequencyHeader != nullptr) m_grpFrequencyHeader->setTitle(uiText("frequency", "Frequency"));
        if (m_btnFrequencyDetails != nullptr) {
            m_btnFrequencyDetails->setText(uiText("frequency_details", "Details"));
            m_btnFrequencyDetails->setToolTip(uiText("frequency_details_tooltip", "Shows or hides the stored frequencies and the free frequency entry."));
        }
        if (m_tabCatRotator != nullptr) {
            const int i = ui->sideTabWidget->indexOf(m_tabCatRotator);
            if (i >= 0) ui->sideTabWidget->setTabText(i, uiText("tab_rotator", "Rotator"));
        }
    }
    updateCwTxMethodNotice();
    if (m_btnCwTxSettings) m_btnCwTxSettings->setText(uiText("cw_tx_settings", "CW transmission"));
    if (m_lblCwReceptionTitle != nullptr) m_lblCwReceptionTitle->setText(uiText("cw_reception", "CW reception"));
    if (m_cmbCwSkimmerDisplay) {
        m_cmbCwSkimmerDisplay->setItemText(0, uiText("cw_skimmer_text", "Text"));
        m_cmbCwSkimmerDisplay->setItemText(1, uiText("cw_skimmer_cq", "CQ calls only"));
    }
    if (m_cmbRttySkimmerDisplay) {
        m_cmbRttySkimmerDisplay->setItemText(0, uiText("cw_skimmer_text", "Text"));
        m_cmbRttySkimmerDisplay->setItemText(1, uiText("cw_skimmer_cq", "CQ calls only"));
    }
    if (m_lblCwRxATitle != nullptr) m_lblCwRxATitle->setText(uiText("cw_rx_a_panel", "RX A · green marker"));
    if (m_lblCwRxBTitle != nullptr) m_lblCwRxBTitle->setText(uiText("cw_rx_b_panel", "RX B · blue marker"));
    if (m_btnCwClearRx != nullptr) m_btnCwClearRx->setText(uiText("cw_clear_rx_a", "Clear RX A"));
    if (m_btnCwClearRxB != nullptr) m_btnCwClearRxB->setText(uiText("cw_clear_rx_b", "Clear RX B"));
    if (m_txtCwRx != nullptr) m_txtCwRx->setPlaceholderText(uiText("cw_rx_a_placeholder", "Decoded CW from the green RX A marker appears here."));
    if (m_txtCwRxB != nullptr) m_txtCwRxB->setPlaceholderText(uiText("cw_rx_b_placeholder", "Decoded CW from the blue RX B marker appears here. Right-click the waterfall to enable or retune RX B."));
    if (m_cwDisplayTabs != nullptr && m_cwDiagnosticWidget != nullptr) {
        const int diagIndex = m_cwDisplayTabs->indexOf(m_cwDiagnosticWidget);
        if (diagIndex >= 0) m_cwDisplayTabs->setTabText(diagIndex, uiText("cw_diagnostics_tab", "Diagnostics"));
        m_cwDiagnosticWidget->retranslateUi();
    }
    if (m_cmbAutoStage != nullptr) {
        QString stageTip = uiText("ft_auto_stage_tooltip", "What Auto mode does: 0 No automatic transmitting (manual QSOs only); 1 answers only CQ, RR73 and 73 of other stations; 2 only calls CQ and works the stations that answer; 3 switches between answering and calling CQ after the set number of QSOs; 4 m³ answers suitable stations; if there is no suitable station for the set number of slots, m³ calls CQ itself. Applies when Auto mode is on. After STOP or a mode/band change select the stage again to continue.");
        stageTip.replace(QRegularExpression(QStringLiteral(" *; ([1-4] )")), QStringLiteral("\n\\1"));
        m_cmbAutoStage->setToolTip(stageTip + QLatin1Char('\n') +
            uiText("ft_stage_zero_active_qso", "Stage 0 stops automatic CQ series. A QSO already in progress continues through its normal sequence."));
    }
    updateFt8SkipLocatorRowStyle();
    if (m_chkFt8CallerQueue != nullptr) {
        m_chkFt8CallerQueue->setText(uiText("ft8_queue_callers", "Queue stations calling me"));
        m_chkFt8CallerQueue->setToolTip(uiText("ft8_queue_callers_tooltip",
            "Keeps stations that call you directly while another FT QSO is active in a FIFO queue. MM still transmits only one QSO at a time and automatically serves the next caller after completion."));
    }
    if (m_lblFt8SessionQueue != nullptr) {
        m_lblFt8SessionQueue->setToolTip(uiText("ft8_session_stats_tooltip",
            "Counts completed FT4/FT8 QSOs since MultiModeModem was started and shows callers waiting in the passive FIFO."));
        updateFt8SessionQueueUi();
    }

    updateBandSchedulerTabForMode(ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString());
    updateDspTabForMode(ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString());
    updateRttyContestTabVisibility(ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString());
    updateFt8DecodePerformanceUi();

    updateRigControlStatusUi();
    updateMainStateButton();
    updateTxControlState();
}

void MainWindow::setUiLanguageFromAction(QAction *action)
{
    if (action == nullptr) {
        return;
    }
    const QString code = action->data().toString();
    if (code.isEmpty()) {
        return;
    }
    m_uiLanguageCode = code;
    loadUiTranslationFile(m_uiLanguageCode);
    saveUiLanguageSetting();
    applyUiLanguage();
    appendLog(uiText("log.languageChanged", "Language changed.") + " " + action->text());
}
