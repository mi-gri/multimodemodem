#include "utils/AppIcon.h"
#include "utils/ApplicationIdentity.h"
#include "utils/InstallationPaths.h"
#include "utils/InstanceLock.h"
#include "utils/StartupTrace.h"
#include "utils/SystemEndGuard.h"
#include "utils/ProductName.h"
#include "runtime/SessionDiagnosticsUiTap.h"
#include "runtime/SessionDiagnostics.h"
// -----------------------------------------------------------------------------
// MultiModeModem
#include "M3Version.h"
#include "M3BuildInfo.h"
// Cross-platform amateur radio audio modem
// -----------------------------------------------------------------------------

#include "mainwindow.h"
#include "audio/AudioBlock.h"
#include "audio/AudioDeviceCache.h"
#include "modems/js8/Js8Message.h"
#include "settings/AppSettings.h"
#include <QSettings>
#include "modems/ft8/Ft8RxDecoder.h"
#include "utils/CockpitTheme.h"
#include "utils/RuntimeI18n.h"
#include "dialogs/ConfigChooserDialog.h"
#include "dialogs/ProfileNoticeDialog.h"
#include "dialogs/AppSettingsDialog.h"
#include <QMessageBox>
#include <QTemporaryDir>
#include <QPushButton>
#include <QTabWidget>
#include <QScreen>
#include <QDir>

#include <QApplication>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QFileInfo>
#include <QTextStream>
#include <QCoreApplication>
#include <QMetaType>
#include <QIcon>
#include <QPointF>
#include <QVector>
#include <QProxyStyle>
#include <QStyle>
#include <QSurfaceFormat>
#include <QtGlobal>
#include <QThread>
#include <QThreadPool>
#include <QTimer>
#include <cstdio>
#include <cstdlib>
#ifndef QT_NO_SESSIONMANAGER
#include <QSessionManager>
#endif


namespace {

constexpr const char *kFtPerfRecord = "FTPERF\t";
constexpr const char *kFtPerfPass = "\tpass=";
constexpr const char *kFtPerfCandidates = "\tcandidates=";
constexpr const char *kFtPerfDecodes = "\tdecodes=";
constexpr const char *kFtPerfSearchMs = "\tsearch_ms=";
constexpr const char *kFtPerfDecodeMs = "\tdecode_ms=";
constexpr const char *kFtPerfSubtractMs = "\tsubtract_ms=";
constexpr const char *kFtPerfTotalMs = "\ttotal_ms=";
constexpr const char *kFtPerfSyncReject = "\tsync_reject=";
constexpr const char *kFtPerfLdpc = "\tldpc=";
constexpr const char *kFtPerfLdpcFail = "\tldpc_fail=";
constexpr const char *kFtPerfOsd = "\tosd=";
constexpr const char *kFtPerfOsdRecovered = "\tosd_recovered=";
constexpr const char *kFtPerfResidual = "\tresidual=";
constexpr const char *kFtPerfResidualRecovered = "\tresidual_recovered=";
constexpr const char *kFtPerfDecision = "\tdecision=";

/**
 * @brief Application style proxy that delays tooltips for dense control panels.
 *
 * Purpose:
 * - Keep the UI clean without visible help buttons.
 * - Show standard Qt tooltips only after the mouse rests on a component.
 */
class DelayedToolTipStyle final : public QProxyStyle
{
public:
    /**
     * @brief Creates a proxy over the current application style.
     */
    DelayedToolTipStyle()
        : QProxyStyle()
    {
    }

    /**
     * @brief Overrides the standard tooltip wake-up delay.
     */
    int styleHint(StyleHint hint,
                  const QStyleOption *option = nullptr,
                  const QWidget *widget = nullptr,
                  QStyleHintReturn *returnData = nullptr) const override
    {
        if (hint == QStyle::SH_ToolTip_WakeUpDelay) {
            return 3000;
        }

        return QProxyStyle::styleHint(hint, option, widget, returnData);
    }
};

} // namespace

#include "tests/SettingsUiRegression.h"
#include "tests/RuntimeWorkersRegression.h"
#include "tests/ArchitectureRegression.h"
#include "tests/WindowRotatorRegression.h"
#include "tests/LinuxPortableRuntimeRegression.h"
#include "tests/I18nCoverageReport.h"

int main(int argc, char *argv[])
{
    M3StartupTrace::mark("main");
#if defined(Q_OS_LINUX)
    // Keep the receiver and mono TX routing consistent with the Linux Qt 5 station builds.
    if (qEnvironmentVariableIsEmpty("QT_AUDIO_BACKEND"))
        qputenv("QT_AUDIO_BACKEND", QByteArrayLiteral("pulseaudio"));
#endif
    QSurfaceFormat glFormat;
    glFormat.setSwapInterval(0);
    QSurfaceFormat::setDefaultFormat(glFormat);

    QApplication app(argc, argv);
    M3StartupTrace::mark("QApplication");
    qRegisterMetaType<AudioBlock>("AudioBlock");
    qRegisterMetaType<QVector<quint8>>("QVector<quint8>");
    qRegisterMetaType<QVector<QPointF>>("QVector<QPointF>");
    app.setStyle(new DelayedToolTipStyle());
    QCoreApplication::setApplicationName(ProductName::longName());
    // --config NAME|FILE picks the settings before anything reads them.
    {
        const QStringList arguments = app.arguments();
        for (int i = 1; i < arguments.size(); ++i) {
            const QString argument = arguments.at(i);
            QString value;
            if (argument == QStringLiteral("--config") || argument == QStringLiteral("-c")) {
                value = i + 1 < arguments.size() ? arguments.at(++i) : QString();
            } else if (argument.startsWith(QStringLiteral("--config="))) {
                value = argument.mid(9);
            } else {
                continue;
            }
            if (!M3Installation::isValidConfigArgument(value)) {
                std::fprintf(stderr, "--config needs a name (letters, digits, . _ -) or a path to a .m3cfg file\n");
                return 2;
            }
            M3Installation::activeConfig() = value;
        }
    }
    // --cb / --emcomm (P-51): the operating profile, before anything reads settings or bands.
    const QString qtPlatform = QGuiApplication::platformName();
    const bool visibleScreen = qtPlatform != QLatin1String("offscreen") && qtPlatform != QLatin1String("minimal");
    const auto uiText = [](const char *key, const char *fallback) {
        return M3I18n::translate(QString::fromLatin1(key), QString::fromUtf8(fallback));
    };
    const auto refuseStart = [visibleScreen](const QString &message) {
        std::fprintf(stderr, "%s\n", qPrintable(message));
        if (visibleScreen) QMessageBox::warning(nullptr, ProductName::longName(), message);
        return 2;
    };
    {
        const bool cb = app.arguments().contains(QStringLiteral("--cb"));
        const bool emcomm = app.arguments().contains(QStringLiteral("--emcomm"));
        // The language of the messages before the configuration is loaded.
        const QString defaultFile = QDir(M3Installation::baseConfigDirectory()).filePath(QStringLiteral("settings") + M3Installation::configExtension());
        if (cb || emcomm || !M3Installation::activeConfig().isEmpty())
            M3I18n::setLanguageCode(QSettings(defaultFile, QSettings::IniFormat).value(QStringLiteral("UI/language"), QStringLiteral("en")).toString());
        if (cb && emcomm)
            return refuseStart(uiText("profile_both", "--cb and --emcomm cannot be used together. Start m³ with one of them."));
        if (cb) M3Profile::active() = M3Profile::Kind::Cb;
        if (emcomm) M3Profile::active() = M3Profile::Kind::Emcomm;
        switch (M3Installation::configConflict(M3Installation::activeConfig())) {
        case M3Installation::ConfigConflict::NeedsCb:
            return refuseStart(uiText("profile_needs_cb", "\"%1\" is a CB configuration. Start it with --cb.").arg(M3Installation::activeConfig()));
        case M3Installation::ConfigConflict::NotCb:
            return refuseStart(uiText("profile_not_cb", "\"%1\" is not a CB configuration. Start it without --cb.").arg(M3Installation::activeConfig()));
        case M3Installation::ConfigConflict::None: break;
        }
    }
    if (M3Profile::isStandard()) M3Installation::adoptUpstreamUserData();
    // Start menu: pick the configuration in a dialog first. --startupmenu always asks (an explicit --config wins);
    // a plain start without any argument asks unless the operator switched it off (Settings). Help, version, test
    // and analysis calls carry arguments and never ask.
    // Without a screen (offscreen/minimal platform: tests, scripts) nobody could answer the menu.
    // Only --startupmenu may accompany it: with any other argument (version, help, tests, analysis) it never asks.
    const QString platform = QGuiApplication::platformName();
    const bool interactive = platform != QLatin1String("offscreen") && platform != QLatin1String("minimal");
    QStringList startArguments = app.arguments().mid(1);
    startArguments.removeAll(QStringLiteral("--cb"));       // the profile alone is still a plain start
    startArguments.removeAll(QStringLiteral("--emcomm"));
    const bool menuRequested = !startArguments.isEmpty() &&
                               startArguments.count(QStringLiteral("--startupmenu")) == startArguments.size();
    const bool plainStart = startArguments.isEmpty();
    if (interactive && M3Installation::activeConfig().isEmpty() &&
        (menuRequested || (plainStart && M3ConfigChooser::showAtStart()))) {
        QString chosen;
        if (!M3ConfigChooser::choose(&chosen)) return 0;
        M3Installation::activeConfig() = chosen;
        M3Installation::startupMenuUsed() = true;
        M3Installation::startupMenuChoice() = chosen;
    }
    QCoreApplication::setApplicationVersion(QStringLiteral(M3_VERSION_STRING));
    app.setApplicationDisplayName(M3Identity::windowTitle());
    app.setWindowIcon(M3AppIcon::icon());

    // Windows GUI executables can make QCommandLineParser::showVersion open
    // a modal message box when no console is attached. Keep the standalone
    // version probe noninteractive, while still initializing Qt and its native
    // platform plugin above (the installer smoke test relies on that).
    const QStringList startupArguments = app.arguments();
    if (startupArguments.size() == 2 &&
        (startupArguments.at(1) == QStringLiteral("--version") ||
         startupArguments.at(1) == QStringLiteral("-v"))) {
        // Release builds print exactly one line (the installer tests compare it).
        std::fprintf(stdout, "MultiModeModem %s (based on MadModem)\n", M3_VERSION_STRING);
        if (M3Identity::isLocalBuild())
            std::fprintf(stdout, "%s\n", qPrintable(M3Identity::buildLabel()));
        std::fflush(stdout);
        return 0;
    }

    // Compared line by line by the portable updater of the installed (older) version: exactly "MultiModeModem <version>"
    // and "Build <number>" (tests/test_update_helpers.py).
    if (startupArguments.size() == 2 && startupArguments.at(1) == QStringLiteral("--build-info")) {
        std::fprintf(stdout, "MultiModeModem %s\nBuild %s\nCommit %s\n", M3_VERSION_STRING, M3Build::number(), M3_BUILD_COMMIT);
        std::fflush(stdout);
        return 0;
    }

    QCommandLineParser commandLine;
    commandLine.setApplicationDescription(QStringLiteral("MultiModeModem (m\u00b3) cross-platform amateur-radio modem, based on MadModem"));
    commandLine.addHelpOption();
    commandLine.addVersionOption();
    const QCommandLineOption ftRegressionOption(
        QStringList{QStringLiteral("ft-regression")},
        QStringLiteral("Decode positional WAV files without opening the UI and print machine-readable FT regression results."));
    const QCommandLineOption ftModeOption(
        QStringList{QStringLiteral("ft-mode")},
        QStringLiteral("FT mode used by --ft-regression: FT8 or FT4."),
        QStringLiteral("mode"),
        QStringLiteral("FT8"));
    const QCommandLineOption ftDepthOption(
        QStringList{QStringLiteral("ft-depth")},
        QStringLiteral("Decode depth used by --ft-regression: fast, deep or max."),
        QStringLiteral("depth"),
        QStringLiteral("max"));
    const QCommandLineOption uiRegressionOption(QStringLiteral("ui-regression"),
        QStringLiteral("Check translated Settings layouts without connecting radio hardware."));
    const QCommandLineOption architectureRegressionOption(QStringLiteral("architecture-regression"), QStringLiteral("Check asynchronous FT generation and logbook persistence."));
    commandLine.addOption(architectureRegressionOption);
    const QCommandLineOption configOption(QStringList{QStringLiteral("c"), QStringLiteral("config")},
        QStringLiteral("Use another configuration: a name (stored as configs/<name>.m3cfg in the settings folder, "
                       "created as a copy of the default settings) or a path to a .m3cfg file (old .mad files are converted)."),
        QStringLiteral("name|file"));
    commandLine.addOption(configOption);
    const QCommandLineOption startupMenuOption(QStringLiteral("startupmenu"),
        QStringLiteral("Show a dialog with the existing configurations before starting and use the chosen one (ignored with --config)."));
    commandLine.addOption(startupMenuOption);
    commandLine.addOption({QStringLiteral("cb"), QStringLiteral("CB radio: CB callsigns, own configurations and logbook, transmits only within the CB range. CB configurations need this option, also together with --config.")});
    commandLine.addOption({QStringLiteral("emcomm"), QStringLiteral("Emergency communications: transmits by hand on every frequency, no automatic transmissions; the configuration is used but not changed.")});
    const QCommandLineOption runtimeRegressionOption(QStringLiteral("runtime-regression"),QStringLiteral("Check RX worker and asynchronous CAT without radio hardware."));
    const QCommandLineOption windowRegressionOption(QStringLiteral("window-rotator-regression"),QStringLiteral("Check main-window popups and manual rotator controls without radio hardware."));
    const QCommandLineOption portableRuntimeOption(QStringLiteral("portable-runtime-regression"), QStringLiteral("Verify bundled Linux plugins, QML and TLS without radio hardware."));
    commandLine.addOption(portableRuntimeOption);
    const QCommandLineOption i18nReportOption(QStringLiteral("i18n-report"),
        QStringLiteral("List visible texts of the main window and Settings that are still English in the configured language."));
    commandLine.addOption(i18nReportOption);
    commandLine.addOption(windowRegressionOption);
    commandLine.addOption(runtimeRegressionOption);
    commandLine.addOption(uiRegressionOption);
    commandLine.addOption(ftRegressionOption);
    commandLine.addOption(ftModeOption);
    commandLine.addOption(ftDepthOption);
    commandLine.addPositionalArgument(QStringLiteral("wav"),
                                      QStringLiteral("WAV file(s) for --ft-regression."),
                                      QStringLiteral("[wav ...]"));
    commandLine.process(app);

    if (commandLine.isSet(ftRegressionOption)) {
        QTextStream out(stdout);
        QTextStream err(stderr);
        const QString mode = commandLine.value(ftModeOption).trimmed().toUpper();
        const QString depth = commandLine.value(ftDepthOption).trimmed().toLower();
        const QStringList files = commandLine.positionalArguments();
        if (mode != QStringLiteral("FT8") && mode != QStringLiteral("FT4")) {
            err << "ERROR\tinvalid FT mode: " << mode << "\n";
            return 2;
        }
        if (depth != QStringLiteral("fast") && depth != QStringLiteral("deep") && depth != QStringLiteral("max")) {
            err << "ERROR\tinvalid FT depth: " << depth << "\n";
            return 2;
        }
        if (files.isEmpty()) {
            err << "ERROR\t--ft-regression requires at least one WAV path\n";
            return 2;
        }

        bool allOk = true;
        for (const QString &filePath : files) {
            Ft8RxDecoder decoder;
            decoder.setModeName(mode);
            decoder.setDeepDecodeEnabled(depth != QStringLiteral("fast"));
            decoder.setDspPlusDecodeEnabled(depth == QStringLiteral("max"));

            QStringList messages;
            QVector<Ft8RxDecoder::PerfStats> perfRows;
            bool finished = false;
            bool ok = false;
            int decodeCount = 0;
            QString summary;
            QObject::connect(&decoder, &Ft8RxDecoder::decodeReady, &decoder,
                             [&messages](const Ft8RxDecoder::Decode &decode) {
                                 messages.append(QStringLiteral("%1Hz:%2")
                                                     .arg(decode.frequencyHz)
                                                     .arg(decode.message.simplified()));
                             });
            QObject::connect(&decoder, &Ft8RxDecoder::performanceUpdated, &decoder,
                             [&perfRows](const Ft8RxDecoder::PerfStats &stats) {
                                 perfRows.append(stats);
                             });
            QObject::connect(&decoder, &Ft8RxDecoder::offlineAnalysisFinished, &decoder,
                             [&finished, &ok, &decodeCount, &summary](const QString &, bool resultOk, int count, const QString &message) {
                                 finished = true;
                                 ok = resultOk;
                                 decodeCount = count;
                                 summary = message;
                             });

            decoder.analyzeAudioFile(filePath);
            if (!finished) {
                ok = false;
                summary = QStringLiteral("offline decoder did not emit completion");
            }
            allOk = allOk && ok;
            summary.replace(QLatin1Char('\t'), QLatin1Char(' '));
            summary.replace(QLatin1Char('\n'), QLatin1Char(' '));
            out << "FTREG\t" << mode
                << "\t" << depth
                << "\t" << QFileInfo(filePath).fileName()
                << "\t" << (ok ? QStringLiteral("OK") : QStringLiteral("FAIL"))
                << "\t" << decodeCount
                << "\t" << summary
                << "\n";
            for (const QString &message : messages) {
                out << "FTMSG\t" << QFileInfo(filePath).fileName() << "\t" << message << "\n";
            }
            for (const Ft8RxDecoder::PerfStats &stats : perfRows) {
                QString decision = stats.adaptiveDecision;
                if (!stats.adaptiveReasons.isEmpty()) {
                    if (!decision.isEmpty()) decision += QLatin1Char(':');
                    decision += stats.adaptiveReasons.join(QLatin1Char(','));
                }
                if (!stats.earlyStopReason.isEmpty()) {
                    if (!decision.isEmpty()) decision += QLatin1Char(':');
                    decision += stats.earlyStopReason;
                }
                decision.replace(QLatin1Char('\t'), QLatin1Char(' '));
                decision.replace(QLatin1Char('\n'), QLatin1Char(' '));
                out << kFtPerfRecord << QFileInfo(filePath).fileName()
                    << "\t" << stats.phase
                    << kFtPerfPass << stats.passCount
                    << kFtPerfCandidates << stats.candidateCount
                    << kFtPerfDecodes << stats.decodeCount
                    << kFtPerfSearchMs << QString::number(stats.candidateSearchMs, 'f', 1)
                    << kFtPerfDecodeMs << QString::number(stats.candidateDecodeMs, 'f', 1)
                    << kFtPerfSubtractMs << QString::number(stats.subtractionMs, 'f', 1)
                    << kFtPerfTotalMs << QString::number(stats.totalMs, 'f', 1)
                    << kFtPerfSyncReject << stats.syncGateRejects
                    << kFtPerfLdpc << stats.ldpcTried
                    << kFtPerfLdpcFail << stats.ldpcFailures
                    << kFtPerfOsd << stats.osdGf2Tried
                    << kFtPerfOsdRecovered << stats.osdGf2Recovered
                    << kFtPerfResidual << stats.residualSelectedCandidates
                    << kFtPerfResidualRecovered << stats.residualAcceptedDecodes
                    << kFtPerfDecision << decision
                    << "\n";
            }
            out.flush();
        }
        return allOk ? 0 : 3;
    }

    if (commandLine.isSet(portableRuntimeOption)) return runLinuxPortableRuntimeRegression();
    if (commandLine.isSet(windowRegressionOption)) return runWindowRotatorRegression(app);
    if (commandLine.isSet(architectureRegressionOption)) return runArchitectureRegression(app);
    if (commandLine.isSet(runtimeRegressionOption)) return runRuntimeWorkersRegression(app);
    if (commandLine.isSet(uiRegressionOption)) return runSettingsUiRegression(app);

    // P-51: --cb marks its configuration; --emcomm works on a private copy that is deleted at the end. Then the notice.
    std::unique_ptr<QTemporaryDir> emcommDir;   // outlives the main window
    if (!M3Profile::isStandard()) {
        if (M3Profile::isCb()) {
            const QString file = M3Installation::settingsFilePath();
            M3Installation::markCbConfigFile(file);
            QSettings cbSettings(file, QSettings::IniFormat);   // a new CB configuration starts in the operator's language
            if (!cbSettings.contains(QStringLiteral("UI/language"))) cbSettings.setValue(QStringLiteral("UI/language"), M3I18n::languageCode());
        } else {
            emcommDir = std::make_unique<QTemporaryDir>(QDir(QDir::tempPath()).filePath(QStringLiteral("m3-emcomm-XXXXXX")));
            // Read-only: the operator's configuration is neither created nor renamed (P-BETA 26.12.).
            const QString file = M3Installation::existingSettingsFile(QCoreApplication::applicationDirPath(), M3Installation::configDirectory(),
                                                                       M3Installation::activeConfig());
            const QString copy = emcommDir->filePath(QStringLiteral("emcomm") + M3Installation::configExtension());
            if (!emcommDir->isValid() || (!file.isEmpty() && !QFile::copy(file, copy)))
                return refuseStart(uiText("emcomm_no_copy", "EMCOMM mode could not create its temporary copy of the settings."));
            QFile::setPermissions(copy, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
            M3Installation::sessionSettingsFile() = copy;
            M3Installation::sessionSettingsSource() = file;   // whose radio may still be keyed (utils/PttMarker.h)
        }
        const QString language = QSettings(M3Installation::settingsFilePath(), QSettings::IniFormat).value(QStringLiteral("UI/language")).toString();
        if (!language.isEmpty()) M3I18n::setLanguageCode(language);
        if (visibleScreen && !M3ProfileNotice::confirm()) return 0;
    }

    // One instance per configuration: a second one on the same settings file
    // would overwrite its settings and logbook.  Other --config values work.
    std::unique_ptr<QLockFile> instanceLock;
    {
        const QString settingsFile = AppSettings::settingsFilePath();
        QString owner;
        if (M3InstanceLock::acquire(settingsFile, instanceLock, &owner) == M3InstanceLock::Result::AlreadyRunning) {
            const QString language = QSettings(settingsFile, QSettings::IniFormat).value(QStringLiteral("UI/language"), QStringLiteral("en")).toString();
            M3I18n::setLanguageCode(language);
            const auto uiText = [](const char *key, const char *fallback) {
                return M3I18n::translate(QString::fromLatin1(key), QString::fromUtf8(fallback));
            };
            const QString config = M3Installation::activeConfig().isEmpty() ? uiText("instance_default_configuration", "default configuration")
                                                                              : M3Installation::activeConfig();
            const QString message = uiText("instance_already_running",
                "MultiModeModem is already running with this configuration (%1, process %2). A second instance would overwrite its settings and logbook.\n\nClose the running instance first, or start another one with its own configuration: --config NAME.")
                .arg(config, owner);
            std::fprintf(stderr, "%s\nSettings: %s\n", qPrintable(message), qPrintable(QDir::toNativeSeparators(settingsFile)));
            // Without a visible screen (tests, offscreen) there is nobody to click the dialog.
            const QString platform = QGuiApplication::platformName();
            if (platform != QStringLiteral("offscreen") && platform != QStringLiteral("minimal"))
                QMessageBox::warning(nullptr, ProductName::longName(), message);
            return 4;
        }
    }

    // Slow one-time loads run on pool threads while the main window is built;
    // the first real use waits for them instead of loading again.
    QThreadPool::globalInstance()->start([] { Js8Message::dictionaryAvailable(); });   // JS8 word tables
    AppSettings bootSettings;
    bootSettings.load();
    M3StartupTrace::mark("settings loaded");
    SessionDiagnostics::installQtCapture();
    SessionDiagnosticsUiTap diagnosticUiTap;app.installEventFilter(&diagnosticUiTap);
    struct DiagnosticShutdown { ~DiagnosticShutdown(){SessionDiagnostics::instance().stop();SessionDiagnostics::restoreQtCapture();} } diagnosticShutdown;
    auto &log = SessionDiagnostics::instance();
    log.setLevel(bootSettings.runLogLevel);
    if (bootSettings.runLogLevel != M3::LogLevel::Off) {
        log.start(bootSettings.sessionDiagnosticsFolder);
        log.settings(bootSettings);
        log.record("build",{{"source",QStringLiteral(M3_SOURCE_REVISION)},{"build",QString::fromLatin1(M3Build::number())},{"label",M3Identity::buildLabel()},{"commit",QStringLiteral(M3_BUILD_COMMIT)}});
    }

    HamlibController::initializeDiagnosticTrace();
    const QString bootTheme = bootSettings.uiTheme.trimmed().toLower();
    M3Ui::applyUiTheme(app, bootTheme);
    M3StartupTrace::mark("theme applied");

    MainWindow window;
    M3StartupTrace::mark("MainWindow constructed");
    // Use one stable window/chrome ownership path for every theme. The active
    // palette decides whether the rim is Avionica metal, a classic single line
    // or a high-contrast outline, so live theme changes cannot leave behind a
    // native/custom hybrid title bar.
    M3Ui::installCockpitMainWindowChrome(&window);
    // A normal maximized window keeps native popup stacking on Windows.
    // Never reassert fullscreen/activation from delayed startup callbacks.
    // The window comes back as it was closed (MainWindow::saveLastSession);
    // the first start is maximized.
    {
        QSettings session(AppSettings::settingsFilePath(), QSettings::IniFormat);
        const QByteArray geometry = session.value(QStringLiteral("Session/windowGeometry")).toByteArray();
        const bool maximized = session.value(QStringLiteral("Session/windowMaximized"), true).toBool();
        if (!geometry.isEmpty()) window.restoreGeometry(geometry);
        if (maximized || geometry.isEmpty()) {
            M3Ui::showMainWindowMaximized(&window);
        } else {
            window.setWindowState(window.windowState() & ~(Qt::WindowFullScreen | Qt::WindowMaximized | Qt::WindowMinimized));
            window.show();
        }
    }

    M3StartupTrace::mark("window shown");
    if (M3StartupTrace::enabled()) {
        // First paint of the main window and first idle event-loop turn.
        struct FirstPaint : QObject {
            bool eventFilter(QObject *o, QEvent *e) override {
                if (e->type() == QEvent::Paint) { M3StartupTrace::mark("first paint"); o->removeEventFilter(this); }
                return false;
            }
        };
        window.installEventFilter(new FirstPaint);
        QTimer::singleShot(0, &app, [] { M3StartupTrace::mark("event loop running"); });
        QTimer::singleShot(3000, &app, [] { M3StartupTrace::mark("3 s after event loop start"); });
    }
    if (commandLine.isSet(i18nReportOption)) return M3I18nReport::run(app, window);

    // The transmitter must not stay keyed when the program is ended from outside: termination signal (shutdown,
    // log-off, UPS), end of the desktop session, or exit() without a close (for example a lost display).
    M3SystemEnd::watchTerminationSignals(&window, [&window] { window.endForSystem("termination signal"); });
#ifndef QT_NO_SESSIONMANAGER
    QObject::connect(&app, &QGuiApplication::commitDataRequest, &window,
                     [&window](QSessionManager &) { window.releaseTransmitterForSessionEnd(); }, Qt::DirectConnection);
#endif
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &window, [&window] { window.releaseTransmitterAtExit(); });
    static MainWindow *exitWindow = nullptr;
    exitWindow = &window;
    std::atexit([] { if (exitWindow != nullptr) exitWindow->releaseTransmitterAtExit(); });
    const int exitCode = app.exec();
    exitWindow = nullptr;   // the window closes itself down in its destructor
    return exitCode;
}
