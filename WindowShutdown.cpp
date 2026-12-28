// End of MainWindow: last session, closing, PTT release first, end requested by the system or the desktop session.
// Split off mainwindow.cpp unchanged (refactoring of mainwindow.cpp, see tools/mainwindow_split.py).

#include <chrono>
#include <QScopedValueRollback>
#include "utils/ButtonFeedback.h"
#include "utils/SerialPortEndpoint.h"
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
#include "utils/PttMarker.h"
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
#include "MainWindowDetail.h"   // after all includes: its helpers use them

using namespace m3mw;

// Start in the mode used last and resume RX if it was running at close.
// TX is never resumed.
void MainWindow::restoreLastSession()
{
    if (!sessionMemoryEnabled() || ui == nullptr || ui->cmbMode == nullptr) return;
    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    const QString mode = settings.value(QStringLiteral("Session/lastMode")).toString();
    const bool modeAllowed = !RadioTelescopeMode::isMode(mode) || radioTelescopeModeAvailable();
    if (!modeAllowed) {
        appendLog(QStringLiteral("Last mode Radio Telescope not restored: no rotator enabled."));
    }
    if (modeAllowed && !mode.isEmpty() && ui->cmbMode->findText(mode) >= 0 && ui->cmbMode->currentText() != mode) {
        ui->cmbMode->setCurrentText(mode);
    }
    if (settings.value(QStringLiteral("Session/rxRunning"), false).toBool()) {
        // After the window is shown and the audio backend has settled.
        QTimer::singleShot(1500, this, [this]() {
            if (!m_rxRunning && !m_runtimeShutdownComplete) {
                appendLog(QStringLiteral("RX was running when the program was closed: starting RX."));
                startRx();
            }
        });
    }
}

void MainWindow::saveLastSession()
{
    if (!sessionMemoryEnabled() || ui == nullptr || ui->cmbMode == nullptr) return;
    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QStringLiteral("Session/lastMode"), ui->cmbMode->currentText());
    settings.setValue(QStringLiteral("Session/rxRunning"), m_rxRunning);
    settings.setValue(QStringLiteral("Session/windowGeometry"), saveGeometry());
    settings.setValue(QStringLiteral("Session/windowMaximized"), isMaximized() || isFullScreen());
    settings.sync();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_logbookStore && !m_runtimeShutdownComplete &&
        (m_logbookStore->busy() || m_logbookStore->hasUnsaved())) {
        if (event) event->ignore();
        if (m_closeAwaitingLogbook) return;
        m_closeAwaitingLogbook = true;
        m_ft8OperatorStopLatched = true;
        stopImageTx();
        setEnabled(false);
        m_logbookStore->retryFailed();
        m_logbookStore->whenIdle([this] {
            m_closeAwaitingLogbook = false;
            setEnabled(true);
            if (m_logbookStore->hasUnsaved()) {
                QMessageBox::warning(this, QStringLiteral("Logbook"),
                    QStringLiteral("Some QSOs could not be saved. Check the logbook path and disk, then close again to retry. The application will remain open."));
                return;
            }
            close();
        });
        return;
    }
    if (event != nullptr) {
        event->accept();
    }
    saveLastSession();
    if (m_pskReporter != nullptr) m_pskReporter->sendReport();
    // Remove the cockpit from the desktop before waiting for worker teardown.
    // Even when a backend needs the bounded emergency path, Close must feel
    // immediate instead of leaving a frozen window visible.
    setEnabled(false);
    hide();
    shutdownRuntime("closeEvent");
    // Some cockpit popup/dialog windows can keep Qt's last-window accounting
    // alive after the main window has accepted Close.  Once the runtime has
    // been stopped explicitly, quit the event loop deterministically instead
    // of relying on quitOnLastWindowClosed.
    QTimer::singleShot(0, qApp, &QCoreApplication::quit);
}

void MainWindow::shutdownLog(const QString &message, QtMsgType severity) const
{
    const QString line = QStringLiteral("[shutdown] ") + message;
    if (severity == QtWarningMsg) qWarning().noquote() << line;
    else qInfo().noquote() << line;
    if (ui != nullptr && ui->txtLog != nullptr) {
        const QString timestamp = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz"));
        ui->txtLog->appendPlainText(QStringLiteral("[%1] %2").arg(timestamp, line));
    }
}

// First step of the shutdown: stop the TX audio (a VOX transmitter drops at once), release PTT and wait (bounded)
// until the CAT thread reports it.
void MainWindow::releasePttForShutdown()
{
    if (m_txAudioEngine != nullptr) {
        disconnect(m_txAudioEngine, nullptr, this, nullptr);
        m_txAudioEngine->stopOutput();
    }
    if (m_ftTxWorker != nullptr) {
        disconnect(m_ftTxWorker, nullptr, this, nullptr);
        m_ftTxWorker->cancelPendingStart();
        if (m_ftTxWorker->thread() != nullptr && m_ftTxWorker->thread()->isRunning())
            QMetaObject::invokeMethod(m_ftTxWorker, "stopOutput", Qt::QueuedConnection);
    }
    // P-62: not confirmed (also: the CAT worker hangs): the next start sends PTT OFF first.
    if (releaseTransmitterNow() != PttReleaseResult::Released && HamlibController::pttEnabledFromSettings(m_settings)) {
        if (!M3PttMarker::set(M3PttMarker::defaultPath()) && !m_settings.pttReleasePending) {   // then at least in the settings
            m_settings.pttReleasePending = true;
            m_settings.save();
        }
    }
}

bool MainWindow::releaseDirectPtt()
{
    // A failed release is retried (Stop, next TX attempt) on a fresh handle of the same port.
    if (!m_pttSerial.isOpen() && m_directPttReleaseFailed && !m_directPttPortName.isEmpty()) {
        // Only a saved change counts (never the port combo, which a device refresh can change), and the same device
        // under another name (/dev/serial/by-id/...) is the same port.
        const QString method = m_settings.pttMethod.trimmed().toLower();
        const QString configured = m_settings.pttPortName.trimmed();
        if ((method != QStringLiteral("serial_rts") && method != QStringLiteral("serial_dtr")) ||
            (!configured.isEmpty() && !M3Serial::samePort(configured, m_directPttPortName))) {
            // The operator moved PTT away from that port: its release stays unconfirmed (said here), TX no longer waits for it.
            appendLog(uiText("ptt_serial_release_given_up", "Serial PTT on %1 is no longer configured; its release was never confirmed. Check the transmitter.")
                          .arg(m_directPttPortName));
            m_directPttReleaseFailed = false;
            m_directPttBlockLogged = false;
            m_directPttPortName.clear();
            return true;
        }
    }
    if (!m_pttSerial.isOpen() && m_directPttReleaseFailed && !m_pttSerial.portName().isEmpty() &&
        !m_pttSerial.open(QIODevice::ReadWrite)) {
        // Also when the adapter is gone: that only says the port cannot be opened, not that the transmitter is off.
        return false;
    }
    if (m_pttSerial.isOpen()) {
        // Both lines low, as before; the one that keys decides.
        const bool rtsLow = m_pttSerial.setRequestToSend(false);
        const bool dtrLow = m_pttSerial.setDataTerminalReady(false);
        m_directPttReleaseFailed = !(m_directPttUsesDtr ? dtrLow : rtsLow);
        if (!m_directPttReleaseFailed) m_directPttBlockLogged = false;
        // P re-check 14.12.: a confirmed release (also a later retry by Stop) ends the external TX for the CAT worker.
        if (!m_directPttReleaseFailed && m_rigController != nullptr) {
            auto *controller = m_rigController;
            QMetaObject::invokeMethod(controller, [controller] { controller->setExternalTransmit(false); }, Qt::QueuedConnection);
        }
        // Closed in any case (closing drops the lines on most adapters); TX stays blocked until a release is confirmed.
        m_pttSerial.close();
    }
    return !m_directPttReleaseFailed;
}

MainWindow::PttReleaseResult MainWindow::releaseTransmitterNow()
{
    const bool directReleased = releaseDirectPtt();
    if (!directReleased) shutdownLog(QStringLiteral("Serial PTT OFF failed; check the transmitter"), QtWarningMsg);
    if (m_catCommand != nullptr) m_catCommand->cancel();
    if (m_rigController == nullptr)
        return directReleased ? PttReleaseResult::Released : PttReleaseResult::Failed;

    constexpr int kPttReleaseTimeoutMs = 2000;
    const auto done = std::make_shared<QSemaphore>(0);
    const auto result = std::make_shared<std::atomic<PttReleaseResult>>(PttReleaseResult::Unconfirmed);
    HamlibController *controller = m_rigController;
    const auto release = [controller, done, result] {
        if (controller->isConnected()) {
            *result = controller->setPtt(false) ? PttReleaseResult::Released : PttReleaseResult::Failed;
        } else if (controller->pttOffConfirmed()) {
            *result = PttReleaseResult::Released;
        }
        done->release();
    };
    if (controller->thread() == QThread::currentThread()) {
        release();
    } else if (controller->thread() == nullptr || !controller->thread()->isRunning() ||
               !QMetaObject::invokeMethod(controller, release, Qt::QueuedConnection)) {
        shutdownLog(QStringLiteral("CAT PTT OFF could not be confirmed; check the transmitter"), QtWarningMsg);
        return directReleased ? PttReleaseResult::Unconfirmed : PttReleaseResult::Failed;
    }
    if (!done->tryAcquire(1, kPttReleaseTimeoutMs)) {
        shutdownLog(QStringLiteral("CAT PTT OFF not confirmed within %1 ms; check the transmitter").arg(kPttReleaseTimeoutMs), QtWarningMsg);
        return directReleased ? PttReleaseResult::Unconfirmed : PttReleaseResult::Failed;
    }
    const PttReleaseResult catResult = result->load();
    if (catResult == PttReleaseResult::Failed) {
        shutdownLog(QStringLiteral("CAT PTT OFF failed; check the transmitter"), QtWarningMsg);
    } else if (catResult == PttReleaseResult::Unconfirmed) {
        shutdownLog(QStringLiteral("CAT PTT OFF could not be confirmed; check the transmitter"), QtWarningMsg);
    } else if (directReleased) {
        shutdownLog(QStringLiteral("PTT released"));
    }
    return directReleased ? catResult : PttReleaseResult::Failed;
}

void MainWindow::endForSystem(const char *reason)
{
    if (!m_runtimeShutdownComplete) saveLastSession();
    shutdownRuntime(reason);
    QCoreApplication::quit();
}

void MainWindow::releaseTransmitterAtExit()
{
    if (m_runtimeShutdownComplete || thread() != QThread::currentThread()) return;
    m_txBlockedForShutdown = true;
    stopCwSerialForShutdown();
    releasePttForShutdown();
}

// The CW KEY worker releases its lines itself, without GUI or CAT events. Bounded: a serial port that hangs must
// not keep PTT keyed.
void MainWindow::stopCwSerialForShutdown()
{
    if (m_cwSerialTx == nullptr) return;
    disconnect(m_cwSerialTx, nullptr, this, nullptr);
    m_cwSerialTx->requestStop();
    constexpr int kCwStopTimeoutMs = 1000;
    if (m_cwSerialTx->wait(kCwStopTimeoutMs)) return;
    shutdownLog(QStringLiteral("CW KEY worker did not stop within %1 ms; check the transmitter").arg(kCwStopTimeoutMs), QtWarningMsg);
    m_cwSerialTx->setParent(nullptr);   // never destroy a running thread; the end of the process closes its port
    m_cwSerialTx = nullptr;
}

void MainWindow::releaseTransmitterForSessionEnd()
{
    if (m_runtimeShutdownComplete) return;
    // First Auto mode off: the WSPR beacon and the JS8 automation must not key again while the session is ending.
    setAutoModeEnabledFromUi(false);
    // End the transmission like the operator's STOP, so the TX state stays consistent if the session end is cancelled.
    const bool ftMode = ui != nullptr && ui->cmbMode != nullptr && Ft8Mode::isFamilyMode(ui->cmbMode->currentText());
    if (ftMode) stopFt8Shell();
    else stopImageTx();
    m_ft8OperatorStopLatched = true;   // nothing keys again by itself while the session ends
    if (m_txAudioEngine != nullptr) m_txAudioEngine->stopOutput();   // at once: a VOX transmitter drops
    const PttReleaseResult release = releaseTransmitterNow();
    if (release == PttReleaseResult::Failed) {
        appendLog(uiText("ptt_session_release_failed", "The desktop session is ending. PTT release failed. Check the transmitter."));
    } else if (release == PttReleaseResult::Unconfirmed || m_cwSerialActive || m_cwKeyReleaseFailed) {
        appendLog(uiText("ptt_session_release_unconfirmed", "The desktop session is ending. PTT release is unconfirmed. Check the transmitter."));
    } else {
        appendLog(QStringLiteral("The desktop session is ending: transmission stopped, PTT released and Auto mode off."));
    }
}

void MainWindow::shutdownRuntime(const char *reason)
{
    if (m_runtimeShutdownComplete) {
        return;
    }
    if (m_shutdownInProgress) {
        shutdownLog(QStringLiteral("recursive shutdown ignored"));
        return;
    }
    m_txBlockedForShutdown = true;
    stopCwSerialForShutdown();
    // The transmitter first: nothing that follows (logbook, audio, threads) may leave it keyed.
    releasePttForShutdown();
    if (m_deferredSettings) {
        // OK was pressed during the last transmission: keep the values for the next start (not applied to the runtime now).
        const QString logbookPath = m_settings.logbookFilePath;   // a new path is taken only after it loaded
        const QString plan = BandSchedulerDialog::serializeEntries(m_deferredSettings->schedulerEntries);
        const bool planEdited = plan != m_deferredSettings->opened.schedulerQsyPlanJson;
        m_settings = mergeChangedSettings(m_deferredSettings->opened, m_deferredSettings->settings);
        m_settings.logbookFilePath = logbookPath;
        if (planEdited) m_settings.schedulerQsyPlanJson = plan;
        m_deferredSettings.reset();
        savePersistentSettings();
        shutdownLog(QStringLiteral("settings from OK during the transmission saved for the next start"));
    }
    if (m_logbookStore) {
        m_logbookStore->drain();
        if (m_logbookStore->hasUnsaved()) {   // session end or SIGTERM: closeEvent() did not ask (P-62 no. 8)
            m_logbookStore->retryFailed();
            m_logbookStore->drain();
        }
        for (const LogbookEntry &entry : m_logbookStore->unsavedEntries()) {
            logbookUnsavedChanged(entry, true);   // again, if the copy failed before
            shutdownLog(QStringLiteral("QSO with %1 not saved to the logbook, emergency copy: %2").arg(entry.callsign, logbookRescuePath()), QtWarningMsg);
        }
    }
    writeWavelogPendingLeftovers();
    m_shutdownInProgress = true;
    if (m_txWaveformPreparer) m_txWaveformPreparer->cancel();

    QElapsedTimer shutdownTimer;
    shutdownTimer.start();
    shutdownLog(QStringLiteral("begin (%1)").arg(QString::fromLatin1(reason != nullptr ? reason : "unknown")));

    auto invokeStopQueued = [](QObject *object, const char *method) {
        if (object == nullptr || method == nullptr) {
            return;
        }
        const Qt::ConnectionType type = (object->thread() == QThread::currentThread())
            ? Qt::DirectConnection
            : Qt::QueuedConnection;
        QMetaObject::invokeMethod(object, method, type);
    };

    m_pttTestTimer.stop();
    m_ft8FullAutoCqSelectionTimer.stop();
    m_qsoUtcTimer.stop();
    m_bandSchedulerTimer.stop();

    shutdownLog(QStringLiteral("disconnecting queued UI callbacks"));

    if (m_ft8RxDecoder != nullptr) {
        // This call only flips atomics and is intentionally safe from the GUI
        // thread. It makes in-flight candidate/OSD loops abandon promptly.
        m_ft8RxDecoder->requestShutdown();
        disconnect(m_ft8RxDecoder, nullptr, this, nullptr);
    }

    if (m_rxAudioRecorder != nullptr) {
        // Prevent a queue of already-delivered AudioBlocks from being written
        // during shutdown. The recorder destructor still finalizes the WAV.
        m_rxAudioRecorder->requestShutdown();
        disconnect(m_rxAudioRecorder, nullptr, this, nullptr);
        invokeStopQueued(m_rxAudioRecorder, "stopRecording");
    }

    if (m_ftSlotScheduler != nullptr) {
        invokeStopQueued(m_ftSlotScheduler, "cancelTransmission");
        invokeStopQueued(m_ftSlotScheduler, "stopClock");
        disconnect(m_ftSlotScheduler, nullptr, nullptr, nullptr);
    }

    if (m_catRotatorController != nullptr) {
        shutdownLog(QStringLiteral("detaching CatRotator backend for process exit"));
        m_catRotatorController->disconnect(this);
        m_catRotatorController->prepareForApplicationShutdown();
    }

    if (m_hellDecoder != nullptr) disconnect(m_hellDecoder, nullptr, this, nullptr);
    if (m_rttyDecoder != nullptr) disconnect(m_rttyDecoder, nullptr, this, nullptr);
    if (m_rttyMultiDecoder != nullptr) disconnect(m_rttyMultiDecoder, nullptr, this, nullptr);
    if (m_bpsk31Decoder != nullptr) disconnect(m_bpsk31Decoder, nullptr, this, nullptr);
    if (m_mfskDecoder != nullptr) disconnect(m_mfskDecoder, nullptr, this, nullptr);
    if (m_cwDecoder != nullptr) disconnect(m_cwDecoder, nullptr, this, nullptr);
    if (m_msk144Decoder != nullptr) disconnect(m_msk144Decoder, nullptr, this, nullptr);
    if (m_q65Decoder != nullptr) disconnect(m_q65Decoder, nullptr, this, nullptr);
    if (m_wsprDecoder != nullptr) disconnect(m_wsprDecoder, nullptr, this, nullptr);
    if (m_js8Decoder != nullptr) disconnect(m_js8Decoder, nullptr, this, nullptr);
    if (m_jttyDecoder != nullptr) disconnect(m_jttyDecoder, nullptr, this, nullptr);
    m_jttyTxTimer.stop();
    if (m_textAssistWorker != nullptr) disconnect(m_textAssistWorker, nullptr, this, nullptr);
    if (m_logbookIndexWorker != nullptr) disconnect(m_logbookIndexWorker, nullptr, this, nullptr);

    endTextTxHighlight();

    // The dispatchers are deleted when their threads finish: detach and empty them BEFORE any thread is told to stop.
    if (m_rxUiAudioDispatcher != nullptr) {
        disconnect(m_rxUiAudioDispatcher, nullptr, this, nullptr);
        m_rxUiAudioDispatcher->clear();
    }
    if (m_dspAudioDispatcher != nullptr) {
        m_dspAudioDispatcher->clear();
    }
    if (m_audioEngine != nullptr) {
        shutdownLog(QStringLiteral("stopping RX audio"));
        disconnect(m_audioEngine, nullptr, this, nullptr);
        m_audioEngine->invalidateInputRequests();
        QMetaObject::invokeMethod(m_audioEngine, [engine = m_audioEngine] {
            engine->stopInput();
            QThread::currentThread()->quit();
        }, Qt::QueuedConnection);
    }
    if (m_ntpClient != nullptr) {
        m_ntpClient->setEnabled(false);
        disconnect(m_ntpClient, nullptr, this, nullptr);
    }

    m_catCommand->cancel();
    if(m_rigController) {
        // Disconnect before the rig thread is told to quit: the controller is deleted when that thread finishes.
        disconnect(m_rigController,nullptr,this,nullptr);
        QMetaObject::invokeMethod(m_rigController,[controller=m_rigController](){controller->disconnectRig();QThread::currentThread()->quit();},Qt::QueuedConnection);
    }

    savePersistentSettings();

    struct RuntimeThreadStop
    {
        QThread *thread = nullptr;
        QString name;
    };
    const QVector<RuntimeThreadStop> workers = {
        {m_rxDecoderThread, QStringLiteral("Live RX decoders")},
        {m_rxAudioRecorderThread, QStringLiteral("RX audio recorder")},
        {m_audioThread, QStringLiteral("RX audio capture")},
        {m_ftTxThread, QStringLiteral("FT TX")},
        {m_ftSlotThread, QStringLiteral("FT slot scheduler")},
        {m_ft8RxThread, QStringLiteral("FT RX decoder")},
        {m_q65Thread, QStringLiteral("Q65 RX decoder")},
        {m_wsprThread, QStringLiteral("WSPR RX decoder")},
        {m_js8Thread, QStringLiteral("JS8 RX decoder")},
        {m_jttyThread, QStringLiteral("JTTY RX decoder")},
        {m_textAssistThread, QStringLiteral("Text assistance")},
        {m_logbookIndexThread, QStringLiteral("Logbook index")},
        {m_rigThread, QStringLiteral("CAT/Hamlib")},
        {m_dspThread, QStringLiteral("DSP")}
    };

    // Request every thread first, then wait against one shared deadline. The
    // old code spent 3+1 seconds per thread sequentially, so six blocked
    // workers could make Close take roughly a minute.
    for (const RuntimeThreadStop &worker : workers) {
        if (worker.thread == nullptr || !worker.thread->isRunning()) {
            continue;
        }
        shutdownLog(QStringLiteral("requesting thread stop: %1").arg(worker.name));
        worker.thread->requestInterruption();
        if(worker.thread!=m_rigThread && worker.thread!=m_audioThread)worker.thread->quit();
    }

    constexpr qint64 kGracefulShutdownBudgetMs = 5000;
    QElapsedTimer gracefulTimer;
    gracefulTimer.start();
    for (;;) {
        bool anyRunning = false;
        for (const RuntimeThreadStop &worker : workers) {
            if (worker.thread != nullptr && worker.thread->isRunning()) {
                anyRunning = true;
                break;
            }
        }
        if (!anyRunning || gracefulTimer.elapsed() >= kGracefulShutdownBudgetMs) {
            break;
        }
        QThread::msleep(10);
    }

    // Never use QThread::terminate(): it can kill a worker while it owns a
    // mutex, an audio handle or a CAT resource.  Join cooperative workers; a
    // genuinely uninterruptible OS/third-party call is detached only for the
    // final process-exit path after all signals and hardware backends above
    // have already been stopped.
    for (const RuntimeThreadStop &worker : workers) {
        if (worker.thread == nullptr) {
            continue;
        }
        if (!worker.thread->isRunning()) {
            worker.thread->wait(0);
        } else {
            shutdownLog(QStringLiteral("thread exceeded shared %1 ms shutdown budget; detaching for process exit: %2")
                            .arg(kGracefulShutdownBudgetMs)
                            .arg(worker.name), QtWarningMsg);
            worker.thread->setParent(nullptr);
        }
    }

    m_rxAudioRecorderThread = nullptr;
    m_rxAudioRecorder = nullptr;
    m_audioThread = nullptr;
    m_audioEngine = nullptr;
    m_rxUiAudioDispatcher = nullptr;
    m_ftTxThread = nullptr;
    m_ftTxWorker = nullptr;
    m_ftSlotThread = nullptr;
    m_ftSlotScheduler = nullptr;
    m_ft8RxThread = nullptr;
    m_ft8RxDecoder = nullptr;
    m_q65Thread = nullptr;
    m_q65Decoder = nullptr;
    m_wsprThread = nullptr;
    m_wsprDecoder = nullptr;
    m_js8Thread = nullptr;
    m_js8Decoder = nullptr;
    m_jttyThread = nullptr;
    m_jttyDecoder = nullptr;
    m_textAssistThread = nullptr;
    m_textAssistWorker = nullptr;
    m_logbookIndexThread = nullptr;
    m_logbookIndexWorker = nullptr;
    m_rigThread = nullptr;
    m_rigController = nullptr;
    m_dspThread = nullptr;
    m_dspEngine = nullptr;
    m_dspAudioDispatcher = nullptr;

    if(m_sstvImageArchive) {
        QCoreApplication::sendPostedEvents(m_sstvImageArchive,QEvent::MetaCall);
        m_sstvImageArchive->finish();
    }
    m_runtimeShutdownComplete = true;
    m_shutdownInProgress = false;
    shutdownLog(QStringLiteral("done in %1 ms").arg(shutdownTimer.elapsed()));
}
