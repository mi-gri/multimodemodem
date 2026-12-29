#include "runtime/AsyncCatCommand.h"
#include "modems/ft8/FtAutoPlanner.h"
#include "modems/ft8/FtWorkQueue.h"
#include "modems/ft8/FtDoubleMessage.h"
#include "modems/ft8/FtAutoIdle.h"
#include "runtime/RxDecoderWorker.h"
#include "runtime/LogbookIndexWorker.h"
#include "runtime/TextAssistWorker.h"
#include "modems/rtty/RttyAfc.h"
#include "utils/TxOccupiedBand.h"
#include "audio/AudioContinuity.h"
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "audio/AudioEngine.h"
#include "audio/BoundedAudioDispatcher.h"
#include "audio/RxAudioRecorder.h"
#include "audio/TxAudioEngine.h"
#include "audio/FtTxWorker.h"
#include "dsp/DspEngine.h"
#include "dsp/common/DspConditioner.h"
#include "dialogs/BandSchedulerDialog.h"
#include "dialogs/AppSettingsDialog.h"
#include "modems/weatherfax/WeatherFaxDecoder.h"
#include "modems/sstv/SstvDecoder.h"
#include "modems/rtty/RttyDecoder.h"
#include "modems/rtty/RttyMultiDecoder.h"
#include "modems/rtty/contest/RttyContestRules.h"
#include "modems/bpsk31/Bpsk31Decoder.h"
#include "modems/mfsk/MfskDecoder.h"
#include "modems/jtty/JttyDecoder.h"
#include "modems/jtty/tx/JttyTransmitter.h"
#include "modems/cw/CwDecoder.h"
#include "modems/hell/HellschreiberDecoder.h"
#include "modems/ft8/Ft8Mode.h"
#include "modems/ft8/Ft8RxDecoder.h"
#include "modems/ft8/FtSlotScheduler.h"
#include "modems/ft8/FtQsoSequencer.h"
#include "modems/ft8/FtQsoSession.h"
#include "modems/ft8/FtTxPlan.h"
#include "modems/ft8/FtStandardMessageSet.h"
#include "modems/radiotelescope/RadioTelescopeMode.h"
#include "modems/msk144/Msk144Mode.h"
#include "modems/msk144/Msk144Decoder.h"
#include "modems/q65/Q65Mode.h"
#include "modems/q65/Q65Decoder.h"
#include "modems/wspr/WsprDecoder.h"
#include "modems/js8/Js8Decoder.h"
#include "dsp/text/TextCallSpotter.h"
#include "modems/js8/Js8AutoReply.h"
#include "modems/js8/Js8CommandBuffer.h"
#include "modems/js8/Js8Inbox.h"
#include "modems/js8/Js8Message.h"
#include "modems/js8/tx/Js8Transmitter.h"
#include "settings/AppSettings.h"
#include "logbook/AdifLogbook.h"
#include "widgets/FaxImageWidget.h"
#include "widgets/WaterfallWidget.h"
#include "widgets/RadioTelescopeHeatmapWidget.h"
#include "widgets/CwDiagnosticWidget.h"
#include "widgets/QsoMapWidget.h"
#include "logbook/FtLogbookLookup.h"
#include "rig/HamlibController.h"
#include "rotator/CatRotatorController.h"
#include "rotator/CatRotatorPanel.h"
#include "rotator/RotatorPeakSearch.h"
#include "third_party/decodium_gpl/port/NtpClient.hpp"

#include <optional>
#include <QComboBox>
#include <functional>
#include <QColor>
#include <QDateTime>
#include <QImage>
#include <QList>
#include <QPointF>
#include <QHash>
#include <QTextBlock>
#include <QPointer>
#include <QSet>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>
#include <QMainWindow>
#include <QStackedWidget>
#include <QSerialPort>
#include <QElapsedTimer>
#include <QTimer>
#include <memory>
#include <QThread>

class QGroupBox;
class SstvImageArchive;
class QToolButton;
class QuickButtonBar;
class QLabel;
class QProgressBar;
class QPushButton;
class QDoubleSpinBox;
class QSpinBox;
class QSlider;
class QCheckBox;
class QPlainTextEdit;
class QWidget;
class QLineEdit;
class QScrollArea;
class QTableWidget;
class QTableWidgetItem;
class QRadioButton;
class QLCDNumber;
class WavelogClient;
class Ft8SlotClockWidget;
class QAction;
class QActionGroup;
class QDialog;
class QListWidget;
class QMenu;
class RttyScopeWidget;
class QTabWidget;
class QVBoxLayout;
class QGridLayout;
class QCheckBox;
class QCloseEvent;
class LedVuMeterWidget;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE


/**
 * @brief Main application window for MultiModeModem.
 *
 * Purpose:
 * - Own the main UI.
 * - Load and save persistent settings from settings.m3cfg.
 * - Open the Audio / PTT settings dialog from the menu action.
 * - Start and stop the RX audio path using the saved audio input device.
 * - Show input level diagnostics.
 * - Display the live audio waterfall.
 * - Display the WeatherFax decoded image.
 * - Bind WeatherFax UI settings to the decoder.
 * - Enforce mutual exclusion between RX and TX/PTT operations.
 */
class QrzLookupPanel;
class CwSerialTransmitter;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    /**
     * @brief Creates the main window and initializes UI/device/settings state.
     */
    explicit MainWindow(QWidget *parent = nullptr);

    /**
     * @brief Releases UI resources and disables PTT if active.
     */
    ~MainWindow() override;

    // The system ends the program (termination signal): shut down like a close, then leave the event loop.
    void endForSystem(const char *reason);
    // Last resort when the process exits without a close (lost display, session end): release the transmitter.
    void releaseTransmitterAtExit();
    // The desktop session is about to end (it may still be cancelled): stop transmitting, release PTT, latch STOP.
    void releaseTransmitterForSessionEnd();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private slots:
    /**
     * @brief Refreshes hidden compatibility audio and serial device lists.
     */
    void refreshDevices();

    /**
     * @brief Startup variant: fills the device lists once the background
     *        device probe (AudioDeviceCache::prefetch) has finished, so the
     *        window does not wait about 1.5 s for it.
     */
    void refreshDevicesWhenProbed();

    /**
     * @brief Starts the selected RX audio input.
     */
    void startRx();

    /**
     * @brief Stops the active RX audio input.
     */
    void stopRx();

    /** Starts recording the exact live mono RX stream to a WAV file. */
    void startRxAudioRecording();

    /** Stops and finalizes the active RX WAV recording. */
    void stopRxAudioRecording();

    /**
     * @brief Toggles the main receiver state button between Ready and RX.
     */
    void toggleRxReady();

    /**
     * @brief Pulses RTS for a short PTT test.
     */
    void testPtt();

    /**
     * @brief Ends the active PTT test pulse.
     */
    void finishPttTest();

    /**
     * @brief Starts image transmission using the active modem mode.
     */
    void startImageTx();

    /**
     * @brief Stops the active image transmission.
     */
    void stopImageTx();

    /**
     * @brief Loads a still image for WEFAX/SSTV transmission.
     */
    void loadTxImage();

    /**
     * @brief Handles TX audio engine startup.
     */
    void handleTxStarted();

    /**
     * @brief Handles TX audio engine stop.
     */
    void handleTxStopped();

    /**
     * @brief Handles natural end of TX image modulation.
     */
    void handleTxFinished();

    /**
     * @brief Handles TX audio output errors.
     */
    void handleTxError(const QString &message);

    /**
     * @brief Updates the TX progress overlay and progress bar.
     */
    void handleTxProgress(double progress);

    /**
     * @brief Starts image TX from the top operation button.
     */
    void txToneTest();               // the transport button "Stop" (TX design 16.12.)
    void stopAllTransmissions();

    /**
     * @brief Handles input level updates from AudioEngine.
     */
    void handleAudioLevel(int percent, double db, double rms);

    /**
     * @brief Handles audio startup confirmation.
     */
    void handleAudioStarted();

    /**
     * @brief Handles audio stop confirmation.
     */
    void handleAudioStopped();

    /**
     * @brief Handles audio engine errors.
     */
    void handleAudioError(const QString &message);

    /**
     * @brief Handles dominant frequency updates from DspEngine.
     */
    void handleDominantFrequency(double frequencyHz, double levelDb);

    /**
     * @brief Handles WeatherFax decoder status text.
     */
    void handleWeatherFaxStatus(const QString &status);

    /**
     * @brief Handles automatic WeatherFax tone updates from the live decoder.
     */
    void handleWeatherFaxToneRangeUpdated(double blackHz, double whiteHz);

    /**
     * @brief Handles completed WEFAX images for optional unattended auto-save.
     */
    void handleWeatherFaxImageCompleted(const QImage &image, const QString &reason);

    /**
     * @brief Handles completed SSTV images.
     */
    void handleSstvImageCompleted(const QImage &image, const QString &reason);

    /**
     * @brief Applies a WEFAX line-count preset to the UI.
     */
    void handleWeatherFaxLinePresetChanged(int index);

    /**
     * @brief Opens a folder picker for automatic WEFAX image saving.
     */
    void browseWeatherFaxOutputFolder();

    /**
     * @brief Updates the image zoom status label.
     */
    void handleFaxImageZoomChanged(int percent, bool fitMode);

    /**
     * @brief Handles mode changes and updates mode-specific UI.
     */
    void handleModeChanged(const QString &modeName);

    /**
     * @brief Requests a user-visible modem mode change.
     *
     * Purpose:
     * - Stop any active RX or TX safely.
     * - Apply the requested mode after the audio path is idle.
     * - Restart RX automatically when the request interrupted an active session.
     */
    void requestModeChange(const QString &modeName);

    /**
     * @brief Routes one audio block to the active modem decoder.
     */
    void handleRxAudioBlock(const AudioBlock &block);

    /**
     * @brief Applies a narrow marker-relative AFC nudge for text modes.
     */

    /**
     * @brief Retunes RTTY markers from AFC without clearing the text decoder.
     */
    void retuneRttyFromAfc(int markHz, int spaceHz);

    /**
     * @brief Updates the waterfall markers using the selected modem metadata.
     */
    void updateWaterfallMarkers();

    /**
     * @brief Applies a waterfall click as a direct marker/tone tuning request.
     */
    void handleWaterfallFrequencyClicked(double frequencyHz, Qt::MouseButton button);

    /**
     * @brief Applies the CW left+right mouse chord as the dedicated TX tone.
     */
    void handleWaterfallFrequencyChordClicked(double frequencyHz);

    /**
     * @brief Applies MeteoFax UI parameters to the decoder and settings file.
     */
    void applyWeatherFaxSettings();

    /**
     * @brief Applies SSTV UI parameters to the decoder and settings file.
     */
    void applySstvSettings();

    /**
     * @brief Applies RTTY UI parameters to the decoder and settings file.
     */
    void applyRttySettings();

    /**
     * @brief Renders RTTY callouts and the live vertical text stream in the waterfall.
     */
    void updateRttyWaterfallOverlays();

    /**
     * @brief Clears the received RTTY text buffer.
     */
    void clearRttyRxText();

    /**
     * @brief Clears the RTTY TX text editor.
     */
    void clearRttyTxText();

    /**
     * @brief Loads RTTY TX text from a plain-text file.
     */
    void loadRttyTxTextFile();

    /**
     * @brief Handles received RTTY decoded text.
     */
    void handleRttyTextUpdated(const QString &text);

    /**
     * @brief Applies an RTTY preset to baud/shift/tone controls.
     */
    void handleRttyPresetChanged(int index);

    /**
     * @brief Applies BPSK UI parameters to the decoder and settings file.
     */
    void applyBpsk31Settings();

    /**
     * @brief Applies MFSK UI parameters to the decoder and settings file.
     */
    void applyMfskSettings();

    /**
     * @brief Applies CW Morse UI parameters to the decoder and settings file.
     */
    void applyCwSettings();

    /**
     * @brief Applies Feld Hell UI parameters to the decoder and settings file.
     */
    void applyHellSettings();

    /**
     * @brief Returns the current Feld Hell paper vertical scale.
     */
    int hellPaperScale() const;

    /**
     * @brief Displays the Feld Hell paper/preview image with the active scale.
     */
    void updateHellRasterDisplay(const QImage &image);
    // Paper columns = visible width / zoom, so RX lines wrap in the window.
    void applyHellPaperWidth();
    // Puts the Hell TX raster up to this column (already played) on the paper.
    void paintHellTxColumns(int columns);

    /**
     * @brief Clears the received BPSK text buffer.
     */
    void clearBpsk31RxText();

    /**
     * @brief Clears the received MFSK text buffer.
     */
    void clearMfskRxText();

    /**
     * @brief Clears only the RX A CW terminal and acquisition state.
     */
    void clearCwRxAText();

    /**
     * @brief Clears only the RX B CW terminal and acquisition state.
     */
    void clearCwRxBText();

    /**
     * @brief Clears the CW Morse TX text editor.
     */
    void clearCwTxText();

    /**
     * @brief Loads CW Morse TX text from a plain-text file.
     */
    void loadCwTxTextFile();

    /**
     * @brief Clears the Feld Hell TX text editor.
     */
    void clearHellTxText();

    /**
     * @brief Loads Feld Hell TX text from a plain-text file.
     */
    void loadHellTxTextFile();

    /**
     * @brief Clears the BPSK TX text editor.
     */
    void clearBpsk31TxText();

    /**
     * @brief Loads BPSK TX text from a plain-text file.
     */
    void loadBpsk31TxTextFile();

    /**
     * @brief Handles received BPSK decoded text.
     */
    void handleBpsk31TextUpdated(const QString &text);

    /**
     * @brief Clears the MFSK TX text editor.
     */
    void clearMfskTxText();

    /**
     * @brief Loads MFSK TX text from a plain-text file.
     */
    void loadMfskTxTextFile();

    /**
     * @brief Handles received MFSK decoded text.
     */
    void handleMfskTextUpdated(const QString &text);

    /**
     * @brief Handles received CW Morse decoded text.
     */

    /**
     * @brief Disables the secondary CW RX marker/decoder.
     */
    void disableCwSecondaryRx();

    /**
     * @brief Sends the pending Feld Hell input line.
     */
    void sendHellTxText();

    /**
     * @brief Opens and analyzes a WEFAX WAV test file.
     */
    void openWeatherFaxWavFile();

    /**
     * @brief Opens and analyzes an FT4/FT8 WAV test file through the isolated FT decoder worker.
     */
    void openFtWavFile();


    /**
     * @brief Forces live MeteoFax reception to start without waiting for APT start/phasing.
     */
    void forceWeatherFaxManualRx();

    /**
     * @brief Clears the current MeteoFax image.
     */
    void resetWeatherFaxImage();

    /**
     * @brief Saves the current MeteoFax image as PNG.
     */
    void saveWeatherFaxImage();

    /**
     * @brief Opens and analyzes an SSTV WAV test file.
     */
    void openSstvWavFile();

    /**
     * @brief Forces live SSTV reception to start in manual/free-running mode.
     */
    void forceSstvManualRx();

    /**
     * @brief Clears the current SSTV image.
     */
    void resetSstvImage();

    /**
     * @brief Saves the current SSTV image as PNG.
     */
    void saveSstvImage();

    /**
     * @brief Opens the ADIF logbook browser/editor window.
     */
    void showLogbookDialog();

    /**
     * @brief Opens the unified WSJT-X-style application settings dialog.
     */
    void showAppSettingsDialog();

    /**
     * @brief Opens the unified settings dialog on a specific page.
     */
    void showAppSettingsDialogPage(AppSettingsDialog::InitialPage page);
    bool settingsApplyMustWait() const;
    bool runtimeTxActive() const;
    void applyDeferredSettingsWhenIdle();
    AppSettings mergeChangedSettings(const AppSettings &opened, const AppSettings &accepted) const;
    void restoreRigAfterSettingsTest();
    bool autoStageListensDuringCq() const;
    void leaveAutoCqPhaseForTarget(const QString &call, bool operatorPick);
    void releaseSettingsTestPtt();
    void applyAcceptedSettings(const AppSettings &accepted, const QList<ScheduledQsyEntry> &schedulerEntriesAccepted,
                               const QString &selectedLogbookPath, const QString &oldLogbookPath);

    void pointCatRotatorToDirectTarget(const QString &query);

    /**
     * @brief Opens the SSTV image editor dialog.
     */
    void openSstvImageEditor();

    /**
     * @brief Rebuilds the prepared SSTV TX card preview from the base image and side-panel QSO fields.
     */
    void updateSstvTxPreparedImage();

    /**
     * @brief Updates read-only UTC fields in all QSO forms.
     */
    void updateQsoUtcFields();

    /**
     * @brief Sends the pending RTTY input line.
     */
    void sendRttyTxText();

    /**
     * @brief Sends the pending BPSK31 input line.
     */
    void sendBpsk31TxText();

    /**
     * @brief Sends the pending MFSK input line.
     */
    void sendMfskTxText();

    /**
     * @brief Sends the pending CW Morse input line.
     */
    void sendCwTxText();

    /**
     * @brief Applies FT8 shell UI values to settings and waterfall markers.
     */
    void applyFt8Settings();

    /**
     * @brief Applies MSK144 RX/TX controls and updates scheduler/waterfall state.
     */
    void applyMsk144Settings();
    void refreshMsk144StandardMessages();
    void weakSignalFillReports(bool msk144, bool newStation);   // MSK144/Q65: SNR sent and received in the QSO form
    QString weakSignalReport(bool msk144, const QString &dxCall) const;   // SNR for the standard messages, empty = unknown
    QString weakSignalSender(const QString &message) const;     // the station heard, never the own call
    void startMsk144RxShell();
    void startMsk144TxShell();
    void stopMsk144Shell();
    void handleMsk144DecodeReady(const Msk144Decode &decode);
    void handleMsk144Ping(double frequencyHz, int snrDb, double tSeconds);
    void clearMsk144RxTable();
    void updateMsk144SequencerFromDecode(const QString &message, int snrDb);

    /**
     * @brief Applies radio-telescope UI values and updates the marker pair/heatmap status.
     */
    void applyRadioTelescopeSettings();
    void setupRadioTelescopePage();
    void loadRadioTelescopeSettings();
    void saveRadioTelescopeSettings();
    void clearRadioTelescopeHeatmap();
    void startRadioTelescopeScan();
    void stopRadioTelescopeScan(bool automatic = false);
    void advanceRadioTelescopeScan();
    void updateRadioTelescopeHeatmapWidget();
    bool radioTelescopeRotatorReadyForScan(QString *reason = nullptr) const;
    bool radioTelescopeModeAvailable() const;
    bool radioTelescopeTileWithinRotatorLimits(double azimuthDeg, double elevationDeg, bool useElevation) const;
    void exportRadioTelescopeCsv();
    void pointRadioTelescopeMaxNoise();
    bool continueRadioTelescopePeakRefinement();
    bool radioTelescopeTileMeasuredNear(double azimuthDeg, double elevationDeg, double toleranceDeg = 0.35) const;
    void syncRadioTelescopeBeamFromActiveRotator();
    void handleRadioTelescopeRotatorPosition(double azimuthDeg, double elevationDeg);
    double measureRadioTelescopeBandPower(const AudioBlock &block) const;

    /**
     * @brief Applies Q65 RX/TX controls and updates scheduler/waterfall state.
     */
    void applyQ65Settings();
    void refreshQ65StandardMessages();
    void startQ65RxShell();
    void startQ65TxShell();
    void stopQ65Shell();
    void handleQ65DecodeReady(const Q65Decode &decode);
    void clearQ65RxTable();
    void updateQ65SequencerFromDecode(const QString &message, int snrDb);
    Q65Mode::Submode currentQ65Submode() const;

    // JS8 (Js8Ui.cpp)
    void setupJs8DisplayPage();
    void setupJs8Page();
    void setupWsprDisplayPage();
    void setupWsprPage();
    void applyWaterfallRangeForMode(const QString &modeName);
    double waterfallRowSecondsForMode(const QString &modeName) const;
    void updateWaterfallSpeedControl();
    void applyRigPassbandForWaterfall();
    QStringList wsprTxMessages(QString *error = nullptr) const;
    void wsprPlanNextPeriod();
    void wsprArmPeriod(qint64 periodStartMs);
    // finishRunningTx: the operator unticked the beacon (WSJT-X "Enable Tx"):
    // a transmission already on air ends normally, nothing new starts.
    // Otherwise (TX button, mode/Auto change) TX stops at once.
    void wsprStopBeacon(const QString &reason, bool finishRunningTx = false);
    void updateWsprTxAvailability();
    void handleWsprDecoded(const QVector<WsprSpot> &spots, const QDateTime &periodUtc, int milliseconds);
    void clearWsprTable();
    void applyJs8Settings();
    void handleJs8Decode(const Js8Decode &decode);
    void js8Send(const QString &text, const QString &to);
    // Target ("To"): a callsign or an @group, default @ALLCALL, never empty.
    QString js8SendTarget(bool report = true);   // empty = invalid (message shown)
    void js8LoadGroups();
    void js8RememberGroup(const QString &group);
    void js8ForgetGroup(const QString &group);
    void js8RebuildTargetMenu();
    void js8SendStationCommand(const QString &command);
    /// True for directed commands that only make sense for one station and
    /// that JS8 answers automatically (SNR? GRID? INFO? STATUS? HEARING?
    /// QUERY ... AGN? MSG): they are never sent to an @group or @ALLCALL.
    static bool js8IsStationOnlyCommand(const QString &text);
    void js8SendFromEditor();
    void js8RefreshActivity();
    void js8RefreshCalls();
    void js8AppendRx(const QString &line, const QColor &colour = QColor());
    void clearJs8Activity();
    void stopJs8Shell();
    void js8SetOffset(int hz, bool rx, bool tx);
    void updateJs8WaterfallMarkers();
    Js8Mode::Submode currentJs8Submode() const;
    /// Sends JS8 text now (operator) or from the queue (automatic); false if busy.
    bool js8Transmit(const QString &text, const QString &to, bool automatic, int txHz = 0, int autoClass = 0,
                     bool needsAutoReply = false);
    bool js8QsoRunning(qint64 nowUtcMs) const;   // B 17.12.: one station in To, last exchange at most 3 min ago
    bool js8PendingAutoTxPermitted() const;   // R-U-P016: the armed automatic JS8 message is still allowed
    void dropJs8PendingAutoTxIfNotPermitted(const QString &reason);
    void js8Enqueue(const QString &text, bool lowPriority, const QString &reason, int txHz = 0, int autoClass = 3, int deliverId = -1);
    int js8AutoStage() const;   // TX stage for JS8 automation (0 unless JS8, Auto TX permitted and a stage chosen)
    void js8Tick();
    void js8ProcessCommand(const Js8Command &command);
    void js8OperatorActivity();
    void js8UpdateBandUi();
    void js8RefreshBandList();
    void js8RefreshMacroButtons();
    void js8RunMacro(int index, bool editOnly);
    QString js8ExpandMacro(const QString &source) const;
    // Working-frequency list (ModeFrequencyUi.cpp)
    QWidget *createModeBandGroup(QWidget *parent, const QString &listMode);
    int addFrequencyPickerRows(QGridLayout *grid, int row, QWidget *parent, std::function<QString()> listMode,
                               std::function<QString()> band);
    void refreshFrequencyPickers();
    QWidget *frequencyTabPage(const QString &pageKey);
    void installModeFrequencyGroup(const QString &listMode);
    void setFrequencyDetailsShown(bool shown);
    void applyCompactLayout(bool on);
    bool ftTransportTxEnabled() const;
    void updateTxActiveIndicator();
    void updateSideTabsForMode(const QString &modeName);
    QString frequencyGroupLabel(const QString &group) const;
    void refreshModeBandLists();
    void updateModeBandUis();
    void followCatForModeBands(double frequencyHz);
    void qsyModeBand(const QString &listMode);
    void qsyForModeChange(const QString &modeName);
    void js8QsyToSelectedBand(bool modeChange = false);
    void updateJs8BandFromCat(double frequencyHz);
    void js8UpdateInboxButton();
    void showJs8Inbox();
    void js8ScheduleRepeats();
    void js8ScheduleFullInterval();
    void js8ResumeByStage();
    void js8NoteSkipped(const QString &what, const QString &key, const QString &reason);
    int js8FreeHeartbeatOffset() const;
    int js8WaterfallPeriodMs() const;
    QStringList js8RecentCalls() const;

    /**
     * @brief Arms/cancels the single UTC-period TX scheduler shared by MSK144
     * and Q65. RX remains active until the selected first/second period starts.
     */
    void scheduleNativeWeakSignalPeriodTx();
    void cancelNativeWeakSignalPeriodTx(const QString &reason = QString());
    void handleNativeWeakSignalPeriodTxDue();

    QString ft8TxFrequencyStrategyKey() const;
    int chooseFt8AutoFreeTxFrequency(int wantedHz = 0, QString *reason = nullptr) const;
    int resolveFt8TxFrequencyForStrategy(int correspondentHz, QString *reason = nullptr) const;
    void applyFt8RuntimeFrequencySelection(int rxHz, const QString &source, bool updateTx = true);
    void rememberFt8AudioActivity(const Ft8RxDecoder::Decode &decode, const QString &callHint = QString());
    void pruneFt8AudioActivity();

    /**
     * @brief Refreshes FT8 standard message preview from current calls/grid fields.
     */
    void refreshFt8StandardMessages();
    void toggleFt8SkipLocatorAnswer();
    void updateFt8SkipLocatorRowStyle();
    int ft8AnswerStartRow(const QString &dxCall);
    void fitFt8TxTableHeight();
    void keepAnsweringForOperatorPick();
    void clearFt8DxForBandChange();

    /**
     * @brief Updates the FT4/FT8 UTC slot status label from the scheduler clock.
     */
    void updateFt8SlotStatus();

    /**
     * @brief Shows the FT UTC clock only while an FT4/FT8 mode is selected.
     */
    void updateFtUtcClockVisibility(const QString &modeName = QString());

    void handleFtSlotUpdated(const QString &modeLabel,
                             int slotMs,
                             int cycleMs,
                             bool firstPeriodNow,
                             bool txWindow,
                             int cyclePosMs,
                             int slotElapsedMs,
                             int remainMs,
                             qint64 nowUtcMs);
    void handleFtScheduledPttPrearmDue(const QString &token,
                                        qint64 slotBoundaryUtcMs,
                                        int audioTargetDelayMs,
                                        int pttLeadMs,
                                        qint64 nowUtcMs);
    void handleFtScheduledTxDue(const QString &token,
                                qint64 slotBoundaryUtcMs,
                                int audioTargetDelayMs,
                                int pttLeadMs,
                                qint64 nowUtcMs);
    void handleFtSchedulerPendingChanged(bool pending, qint64 slotBoundaryUtcMs);

    /**
     * @brief Copies a decoded FT8 callsign/grid from the selected RX row into the QSO fields.
     */
    void handleFt8DecodeDoubleClicked(QTableWidgetItem *item);
    void handleFt8QsoHistoryDoubleClicked(QTableWidgetItem *item);

    /**
     * @brief Clears the visible FT4/FT8 decode table and transient waterfall callouts.
     */
    void clearFt8DecodeList();

    /**
     * @brief Starts the FT8 live receiver/decoder.
     */
    void startFt8RxShell();

    /**
     * @brief Appends one decoded FT8 message to the RX table.
     */
    void handleFt8DecodeBatchStarted(qint64 slotStartUtcMs, const QString &phase);
    void handleFt8DecodeReady(const Ft8RxDecoder::Decode &decode);
    void handleFt8DecodeBatchFinished(qint64 slotStartUtcMs, const QString &phase);

    /**
     * @brief Shows profiling data for the latest background FT8 slot decode.
     */
    void handleFt8DecodePerformance(const Ft8RxDecoder::PerfStats &stats);
    void handleFtOfflineAnalysisFinished(const QString &filePath, bool ok, int decodeCount, const QString &message);
    void handleFt8NtpStatus(bool synced, const QString &statusText);
    void handleFt8NtpOffset(double offsetMs);

    /**
     * @brief Refreshes the FT8 decode performance label after language changes.
     */
    void updateFt8DecodePerformanceUi();

    /**
     * @brief Updates transient FT8 CQ/reply callouts drawn over the waterfall.
     */
    void updateFt8WaterfallOverlays();

    /**
     * @brief Adds a CQ or direct-reply callout from one decoded FT8 message.
     */
    void addFt8WaterfallOverlayForDecode(const Ft8RxDecoder::Decode &decode, bool blacklistedDecode = false);

    /**
     * @brief Feeds one received FT8 decode into the QSO auto-sequencer.
     */
    void processFt8SequencerDecode(const Ft8RxDecoder::Decode &decode);
    void queueFt8SequencerDecode(const Ft8RxDecoder::Decode &decode);
    int selectBestFt8SequencerDecode(const QVector<Ft8RxDecoder::Decode> &decodes) const;
    // Passive caller queue: direct callers are remembered while another QSO is
    // active, but the existing linear sequencer remains the sole owner of TX.
    void considerFt8CallerForQueue(const Ft8RxDecoder::Decode &decode, bool blacklistedDecode);
    // P-61: a stronger copy of the message my next transmission answers replaces it as long as that has not begun.
    void adoptStrongerFtCopy(const Ft8RxDecoder::Decode &decode);
    bool ftReplyMayStillChange() const;       // the planned reply can be planned again for the same slot
    int strongestFt8CopyRow(int row) const;   // decode table: row of the strongest copy of the message in @p row
    bool activateNextFt8QueuedCaller();
    // Starts CQ repeat when it is checked and FT is idle; false otherwise.
    bool startFt8CqRepeatIfIdle(const QString &reason);
    // Auto mode stages (see modems/ft8/FtAutoPlanner.h): one control replaces the old
    // "Auto QSO" button and the "CQ retry" box, which stay as hidden models.
    QString ftTxOriginText(const QString &tag) const;
    void configureAutoPlanner();
    bool autoStageActive() const;
    void applyAutoPhase();
    void rearmAutoStage();
    void pauseAutoStage(const QString &reason, bool keepQueue = false);   // keepQueue: the idle pause keeps the FT queue
    // TX design 16.12.: one selector top right: 0 = Manual TX, 1..n = Auto stages of the current mode.
    QVector<int> txStagesForMode(const QString &mode) const;
    QString txStageText(const QString &mode, int stage, bool withNumber = true) const;
    int currentTxStage() const;                 // 0 while Auto is off, paused or STOP-latched
    void applyTxStageFromUser(int stage);       // only from an operator action (activated, menu, shortcut)
    void syncTxStageUi();
    void setAutoTxAllowedFromUi(bool on);       // the setting (notice once); never selects a stage
    void autoStageSlotTick();
    void autoStageQsoCompleted();
    void autoStageCqSeriesUnanswered();
    void updateAutoStageStatus();
    void releaseFtStopLatch();   // U-034: second click on the red Stop (FT)
    bool ftStopLatchMayRelease() const;   // P U-P018: only in a safe idle state
    void updateStopLatchIndicator();
    bool isWaitedStation(const QString &call) const;
    bool waitingForStation() const;
    bool waitOnlyBlocks(const QString &call) const;
    bool waitOnlyActive() const;   // stage 1 with "answer only the stations waited for" (an empty list pauses)
    void setFtWaitStations(const QStringList &calls);
    void setFtWaitOnlyThese(bool on);
    void persistFtQueueKeeps();    // stations kept in the FT queue -> settings (restored on the same band)
    void restoreFtQueueKeeps();
    bool ftTargetWorksOther(const FtQsoSequencer::ParsedMessage &parsed, const Ft8RxDecoder::Decode &decode) const;
    bool ftQsoWithoutTx() const;                 // P-63: QSO active, but nothing planned, sent or waited for
    void dropFtQsoWithoutTx(const QString &why);
    void requeueFtTargetWorkingOther(const FtQsoSequencer::ParsedMessage &parsed, const Ft8RxDecoder::Decode &decode);
    bool servableCallerWaiting() const;
    void restartAutoIdle();
    bool enforceAutoIdle();   // pauses the stage when the idle time is over and no QSO runs; true = paused now
    // Why no QSO with @p call may start by itself (Clear DX, no-reply pause); empty = no objection. With @p consume a
    // call that ends a no-reply pause is counted.
    QString ftAutoStartRefusal(const QString &call, qint64 slotUtcMs, bool consume);
    bool ftOperatorBlocked(const QString &call) const;
    void releaseFtOperatorBlock(const QString &call);   // the operator picked the station again
    // Automodes menu and dialog (AutomodesUi.cpp)
    void buildAutomodesMenu();
    void buildAutomodesDialog();
    void showAutomodesDialog();
    void refreshAutomodesDialog();
    void syncAutomodesMenuStages();
    void noteRecentTxOrigin(const QString &origin, const QString &message);
    void pauseFt8QsoForLaterReply();
    bool resumePausedFt8Qso(const FtQsoSequencer::ParsedMessage &parsed, const Ft8RxDecoder::Decode &decode);
    // Country file (cty.csv) download: Help menu and optional weekly check.
    void startCtyUpdate(bool userInitiated);
    void handleCtyUpdateFinished(bool ok, bool updated, const QString &message, bool userInitiated);
    void scheduleWeeklyCtyCheck();
    // Wavelog/Cloudlog: QSOs whose upload failed live in a second ADIF file.
    void retryPendingWavelogQsos();
    // A given-up QSO whose RR73/73 arrives later (both reports were exchanged):
    // log it and send the 73 after the current QSO.
    void handleFt8LateFinal(const Ft8RxDecoder::Decode &decode, const QString &senderCall);
    bool activateNextFt8LateFinal();
    static bool parsed73IsReplyWorthy(const QString &message);
    void removeFt8QueuedCaller(const QString &call);
    void clearFt8CallerQueue(const QString &reason = QString());
    void updateFt8SessionQueueUi();
    void showFt8CallerQueue();
    void refreshFt8CallerQueueUi();
    bool addFtDecodeToCqWorkList(QTableWidgetItem *item, bool cqOnly);
    void addSelectedFtCqsToWorkList();
    bool ft8DecodeRowPassesFilter(int row) const;   // "Only CQ/RR73/73", worked stations
    void styleFt8DecodeRow(int row, QVariantList *missingQueries, QSet<QString> *queuedKeys);
    void updateFt8DecodeFilterButton();
    void scheduleFt8PendingFilterRecheck();
    bool keepWaterfallHistory(const QString &modeName) const;
    void applyFt8DecodeFilterToRow(int row);
    void applyFt8DecodeFilter();
    void showFtCqWorkList();
    void toggleFtCqWorkList();   // F3
    void refreshFtCqWorkListUi();
    void updateFtQueueWantedUi();
    void processFtCqWorkList();

    /**
     * @brief Starts a supervised WSJT-Z-style full-auto answer to a decoded CQ when enabled.
     */
    bool tryStartFt8FullAutoQso(const Ft8RxDecoder::Decode &decode, const QVariantMap &logbookStatus);



    /**
     * @brief Shows/hides Auto CQ and Auto QSO controls (Auto mode is always on).
     */
    void updateFt8AutoModeVisibility();

    /**
     * @brief Shows the selected FT TX period (I or II) on the toggle button.
     */
    void updateFt8TxPeriodButton();

    /**
     * @brief Starts/stops WSJT-Z-style Auto CQ when the gated checkbox is toggled.
     */
    void handleFt8AutoCqToggled(bool enabled);

    /**
     * @brief Enables/disables supervised WSJT-Z-style Auto QSO CQ answering for FT4/FT8.
     */
    void handleFt8FullAutoQsoToggled(bool enabled);
    void traceFtAutomation(const QString &action, const QString &reason,
                           QJsonObject details = {}, bool coalesce = false);
    QString ftAutomationWaitReason() const;

    /**
     * @brief Selects the opposite transmit period from the decoded station slot.
     */
    void selectFt8OppositePeriodFromDecode(const Ft8RxDecoder::Decode &decode);

    /**
     * @brief Updates the visible FT8 sequencer status label.
     */
    void updateFt8SequencerUi();
    void updateFt8ControlStates();

    /**
     * @brief Moves the FT standard-message arrow to the row currently armed by the sequencer.
     */
    void setFt8ActiveTxRow(int row, bool clearWhenIdle = false);

    /**
     * @brief Updates the large FT4/FT8 TX banner with the exact armed/on-air message.
     */
    void updateFt8TxBannerUi();

    /**
     * @brief Updates the FT8 SNR/signal-report display from the latest or selected decode.
     */
    void updateFt8SignalReportUi();

    /**
     * @brief Starts or restarts repeated CQ calling with the configured timeout.
     */
    void startFt8CqRepeat();
    void handleFt8CqRepeatCountChanged(int count);

    /**
     * @brief Stops the FT8 automatic sequencer and CQ repeat state.
     */
    void stopFt8Sequencer(const QString &reason = QString());
    /**
     * @brief "Clear DX": ends the current QSO (and a running TX for it), clears
     *        DX call/grid, rebuilds the standard messages and then serves the
     *        next caller of the FIFO through the normal sequencer.
     */
    void clearFt8Dx();
    void organizeSidePanel();
    void stopFt8ShellImpl(bool keepAutomation, const char *keepReason = "Clear DX");   // STOP (false) or Clear DX TX cancel (true)

    /**
     * @brief Schedules one FT8 message for the next selected TX period.
     */
    void scheduleFt8SequencerMessage(const QString &message,
                                     const QString &tag,
                                     bool allowManualLatePartial = false);

    /**
     * @brief Handles state transitions after a locally generated FT8 slot finished.
     */
    void handleFt8TxCompleted();

    /**
     * @brief Completes an FT8 QSO, optionally logs it, and resumes CQ if requested.
     */
    void completeFt8Qso(const QString &reason);

    /**
     * @brief Saves the current FT8 QSO to the ADIF logbook without modal prompts.
     */
    void autoLogFt8Qso(const QString &reason);
    void autoLogFt8QsoFor(const FtQsoSession &session, const QString &reason);

    /**
     * @brief Selects one standard FT8 TX row and returns its generated text.
     */
    QString selectFt8TxRow(int row);

    /**
     * @brief Schedules/sends the selected FT8 standard message using the MSHV-derived TX path.
     */
    void startFt8TxShell();

    /**
     * @brief Stops live FT8 RX, pending FT8 TX, or active FT8 TX.
     */
    void stopFt8Shell();

    /**
     * @brief Starts a finite FT8 tune tone at the TX marker.
     */
    void tuneFt8Shell();
    // Mode-independent Tune (rig readout): FT uses tuneFt8Shell, the other
    // modes a TuneModulator carrier through the normal TX path.
    void toggleTune();
    void updateTuneButton();
    bool tuneActive() const;
    double tuneToneHz() const;

    /**
     * @brief Key of the current band and mode in the TX level memory; empty while the band is unknown.
     */
    QString txLevelKey() const;

    /**
     * @brief Shows the TX (or Tune) level remembered for the current band/mode and applies it.
     */
    void restoreTxLevelForContext();

    /**
     * @brief Sends the TX level of the spin box to both TX audio engines.
     */
    void applyTxLevel();

    /**
     * @brief Operator changed the TX level: remember it for the current band/mode or Tune band.
     */
    void handleTxLevelChanged(double db);

    /**
     * @brief Switches the TX level control between the TX and the Tune level.
     */
    void setTxLevelTune(bool tune);

    /**
     * @brief Starts the pending FT8 transmission when the selected UTC slot opens.
     */
    void beginScheduledFt8Transmit();

    /**
     * @brief Minimal low-latency FT TX path used by the UTC scheduler.
     */
    void prearmFtPreparedSlotTransmit();
    void deferPendingFtTx(const QString &reason);
    qint64 pendingFt8AudioStartDeadlineUtcMs() const;

    /**
     * @brief Starts the already pre-armed FT audio worker at the scheduled waveform time.
     */
    void startFtPreparedSlotTransmit();

    /**
     * @brief Shows application information.
     */
    void showAboutM3();
    void restoreLastSession();
    /// PSK Reporter spot for any mode: dial + audio offset; grid optional
    /// unless @p requireGrid; @p hasSnr false for text modes.
    bool reportPskSpot(const QString &call, const QString &grid, double audioHz, const QString &mode,
                       int snrDb, bool hasSnr, bool requireGrid);
    /// Callsign spotting in decoded text of RTTY/PSK/MFSK/CW (per channel key).
    void spotFromDecodedText(const QString &channel, const QString &text, double audioHz, const QString &mode);
    void spotFromSkimmer(const QVector<SkimmerSpot> &spots, const QString &mode);
    void spotWeakSignalMessage(const QString &message, double audioHz, int snrDb, const QString &mode);
    void spotFt8ToPskReporter(const Ft8RxDecoder::Decode &decode, const QString &call, const QString &grid,
                              const QString &mode);
    void saveLastSession();

    /**
     * @brief Opens the built-in MM help browser.
     */
    void showOnlineHelp();

    /**
     * @brief Enters Qt What's This context-help mode.
     */
    void enterWhatsThisMode();

    /**
     * @brief Opens the daily band/frequency scheduler editor.
     */
    void showBandSchedulerDialog();

    /**
     * @brief Periodically checks whether a scheduled QSY is due.
     */
    void handleBandSchedulerTick();

private:
    struct QsoFormWidgets
    {
        QWidget *container = nullptr;
        QLineEdit *callsign = nullptr;
        QLineEdit *rstSent = nullptr;
        QLineEdit *rstReceived = nullptr;
        QLineEdit *band = nullptr;
        QLineEdit *mode = nullptr;
        QLineEdit *grid = nullptr;
        QLineEdit *utc = nullptr;
        QPushButton *addButton = nullptr;
    };


    /**
     * @brief Returns true when Auto QSO is on, idle and allowed to answer a CQ.
     */
    bool canStartFt8FullAutoQsoNow() const;
    bool canCollectFt8FullAutoCqs() const;
    void observeFt8AutoCqActivity(const Ft8RxDecoder::Decode &decode);

    /**
     * @brief Builds the worked-needed priority record for one decoded CQ.
     */
    Ft8FullAutoCqCandidate buildFt8FullAutoCqCandidate(const Ft8RxDecoder::Decode &decode, const QVariantMap &logbookStatus) const;
    /// Why Auto QSO must not answer this directed CQ ("CQ NA" while in EU ...); empty = may answer.
    QString ftCqDirectiveSkipReason(const QStringList &cqParts, const QString &cqCall) const;
    /// Why @p call is outside the own CQ destination (CQ USA ...); empty = inside or no destination.
    QString ftCqTargetSkipReason(const QString &call) const;

    /**
     * @brief Collects a decoded CQ in the persistent, bounded Auto QSO priority queue.
     */
    bool queueFt8FullAutoCqCandidate(const Ft8RxDecoder::Decode &decode, const QVariantMap &logbookStatus);

    /**
     * @brief Selects and starts the best buffered Auto QSO CQ candidate.
     */
    void processFt8FullAutoCqCandidates();
    bool processWorkQueue();
    // Double message ("A RR73; B <MYCALL> -nn"): see maybeDoubleMessage()
    QString apDecodeSuspectReason(const Ft8RxDecoder::Decode &decode, const QString &sender, bool isCq) const;
    QString maybeDoubleMessage(const QString &rr73Message, const Ft8RxDecoder::Decode &decode);
    void finishDoubleMessage();
    void dropDoubleMessage(bool restorePartner);
    bool planReverseDoubleMessage(const FtQsoSequencer::ParsedMessage &parsed, const Ft8RxDecoder::Decode &decode);
    QString applyReverseDoubleMessage(const QString &txMessage);
    void finishReverseDoubleMessage();
    void dropReverseDoubleMessage(bool restorePausedQso);
    void markQueueNoReply(const QString &dx, bool countAttempt = false);
    bool activateQueuedCaller(const M3::FtQueueEntry &queued);

    /**
     * @brief Computes the earliest safe retry-arm time after an FT TX slot.
     *
     * A retry must not stop the receiver before the just-started opposite RX
     * slot has reached the WSJT-X-style decode gate.
     */

    /**
     * @brief Selects the next sequencer message without arming the UTC TX scheduler yet.
     *
     * This is the important FT separation between the QSO state machine and
     * the radio/audio TX path: the sequencer may know the next retry/message
     * while the receiver must still keep collecting and decoding the current
     * opposite slot.  Actual PTT/audio arming remains deferred until the guard
     * time has expired.
     */

    /**
     * @brief Starts the actual FT QSO after priority selection has chosen a candidate.
     */
    bool startFt8FullAutoQsoFromCandidate(const Ft8FullAutoCqCandidate &candidate, bool fromCqWorkList = false);

    void setupBandSchedulerTab();
    void updateBandSchedulerTabForMode(const QString &modeName);
    void updateDspTabForMode(const QString &modeName);
    QWidget *createDspConditionerControls(const QString &modeKey, QWidget *parent);
    QString dspModeKeyForModeName(const QString &modeName) const;
    bool dspNoiseReductionEnabledForModeKey(const QString &modeKey) const;
    bool dspAgcEnabledForModeKey(const QString &modeKey) const;
    void setDspNoiseReductionEnabledForModeKey(const QString &modeKey, bool enabled);
    void setDspAgcEnabledForModeKey(const QString &modeKey, bool enabled);

    QString schedulerModeGroup(const QString &modeName) const;
    QString activeSchedulerModeGroup() const;
    bool isBandSchedulerEnabledForMode(const QString &modeName) const;
    void setBandSchedulerEnabledForMode(const QString &modeName, bool enabled);
    QList<ScheduledQsyEntry> schedulerEntries() const;
    bool shouldRunScheduledQsyForMode(const QString &modeName) const;
    bool canApplyScheduledQsyNow() const;
    void requestScheduledQsy(const ScheduledQsyEntry &entry, const QString &reason);
    void applyScheduledQsy(const ScheduledQsyEntry &entry);
    QString scheduledQsyDescription(const ScheduledQsyEntry &entry) const;

    /**
     * @brief Initializes static UI state.
     */
    void setupUiState();

    /**
     * @brief Creates custom runtime widgets inside Designer placeholders.
     */
    void setupCustomWidgets();

    /**
     * @brief Applies delayed tooltips and dense side-panel sizing.
     */
    void setupHelpTooltips();

    /**
     * @brief Connects audio, DSP, waterfall, and decoder signals.
     */
    void setupProcessingConnections();

    /**
     * @brief Connects UI actions and mode-specific controls.
     */
    void setupUiConnections();

    /**
     * @brief Populates standard WEFAX image line-count presets.
     */
    void populateWeatherFaxLinePresets();

    /**
     * @brief Loads current WeatherFax settings into UI controls.
     */
    void loadWeatherFaxSettingsToUi();

    /**
     * @brief Loads current SSTV settings into UI controls.
     */
    void loadSstvSettingsToUi();

    /**
     * @brief Loads current RTTY settings into runtime-created UI controls.
     */
    void loadRttySettingsToUi();

    /**
     * @brief Loads current BPSK settings into runtime-created UI controls.
     */
    void loadBpsk31SettingsToUi();

    /**
     * @brief Loads current MFSK settings into runtime-created UI controls.
     */
    void loadMfskSettingsToUi();

    /**
     * @brief Loads current CW Morse settings into runtime-created UI controls.
     */
    void loadCwSettingsToUi();

    /**
     * @brief Loads current Feld Hell settings into runtime-created UI controls.
     */
    void loadHellSettingsToUi();

    /**
     * @brief Creates runtime RTTY controls inside the mode stack.
     */
    void setupRttyPage();

    /**
     * @brief Creates runtime BPSK31 controls inside the mode stack.
     */
    void setupBpsk31Page();

    /**
     * @brief Creates runtime MFSK controls inside the mode stack.
     */
    void setupMfskPage();

    // JTTY (JttyUi.cpp): one line per station in the terminal; the text field holds what has not been sent yet and may
    // be typed into while transmitting.
    void setupJttyPage();
    void applyJttySettings();
    void clearJttyRxText();
    void handleJttyMessage(const JttyMessage &message);
    int jttyCenterHz(bool tx) const;                 // middle of the four tones
    void jttySetCenterHz(int hz, bool tx);
    void jttyTuneToLine(const QTextBlock &line);     // RX frequency of a received line
    bool startJttyTx(const QString &text, bool open);   // open: stay on air for typing; otherwise RX after the text
    void endJttyTx();                                // send the rest of the text, then RX
    void jttyTxTick();
    void jttyTakeText(bool all);                     // next words from the text field to the transmitter
    bool jttySend(const QString &text, bool endOfMessage, bool typed);
    void jttyFinishTx();                             // after the end: text that did not go out returns to the text field
    void updateJttyTxControls(bool txBusy);
    void setupTextMacroShortcuts();                  // Ctrl+F1 to Ctrl+F6 in every text mode

    /**
     * @brief Creates runtime CW Morse controls inside the mode stack.
     */
    void setupCwPage();
    void configureCwTransmission();
    void updateCwTxMethodNotice();
    void startCwSerialTransmission(const QString& text);
    void finishCwSerialTransmission(bool natural, const QString& error);

    /**
     * @brief Creates runtime Feld Hell controls inside the mode stack.
     */
    void setupHellPage();

    /**
     * @brief Creates the MSK144 meteor-scatter UI shell and controls.
     */
    void setupMsk144Page();

    /**
     * @brief Creates the Q65 weak-signal UI shell and controls.
     */
    void setupQ65Page();

    /**
     * @brief Creates the FT8 UI shell and side-panel settings.
     */
    void setupFt8Page();

    /**
     * @brief Loads current FT8 shell settings into runtime-created controls.
     */
    void loadFt8SettingsToUi();

    /**
     * @brief Returns the selected FT8 TX table message, falling back to Tx 1.
     */
    QString selectedFt8TxMessage() const;

    /**
     * @brief Calculates milliseconds until the next selected FT8 TX period boundary.
     */
    int millisecondsToNextFt8TxPeriod() const;

    /**
     * @brief Returns the UTC epoch ms of the selected FT4/FT8 TX slot boundary.
     *
     * This is used by the FT TX scheduler to align the generated waveform to
     * the UTC slot in the same spirit as WSJT-X: if the audio engine starts
     * late, the beginning of the waveform is skipped rather than delaying the
     * whole over-the-air frame.
     */
    qint64 selectedFt8TxSlotBoundaryUtcMs(bool allowManualLatePartial = false) const;

    /**
     * @brief Updates FT8 table/status after a local transmission has been requested.
     */
    void appendFt8LocalTxRow(const QString &message, int frequencyHz, const QString &tag);
    void appendFt8QsoHistoryRow(const QString &utc,
                                const QString &direction,
                                const QString &dbOrTag,
                                const QString &dt,
                                int frequencyHz,
                                const QString &message,
                                const QColor &background,
                                const QColor &foreground = QColor(Qt::black));
    void scheduleFt8RetryIfNeeded();
    void finishFt8ResponseWait(quint64 retryGeneration, qint64 replySlotUtcMs);
    void refreshQrzStationPanel();

    /**
     * @brief Creates the central text terminal pages used by RTTY/BPSK.
     */
    void setupTextTerminalPages();

    /**
     * @brief Builds one central text terminal page for a text modem.
     */
    QWidget *createTextTerminalPage(const QString &title,
                                    QPlainTextEdit **rxTerminal,
                                    QPlainTextEdit **txInput,
                                    QPushButton **clearRxButton,
                                    QPushButton **loadTextButton,
                                    QPushButton **clearInputButton,
                                    QPushButton **sendButton,
                                    QList<QPushButton *> *macroButtons,
                                    QsoFormWidgets **qsoForm);

    /**
     * @brief Builds the dedicated dual-receiver CW page with separate RX A/RX B terminals.
     */
    QWidget *createCwTerminalPage();

    /**
     * @brief Wraps a text/FT display page with a second QSO map tab.
     */
    QWidget *wrapTextDisplayPageWithMap(QWidget *mainPage,
                                        const QString &mainTabTitle,
                                        const QString &modeFilter,
                                        QsoMapWidget **mapOut = nullptr,
                                        QTabWidget **tabsOut = nullptr,
                                        QWidget **mapPageOut = nullptr);
    void setSstvQsoMapVisible(bool visible);

    /**
     * @brief Refreshes all QSO map widgets from the current ADIF logbook.
     */
    void refreshQsoMaps();
    void recordHeardStationForMaps(const QString &callsign,
                                   const QString &grid,
                                   const QString &mode,
                                   const QString &band = QString(),
                                   const QString &comment = QString());

    /**
     * @brief Updates the FT map filter when FT4/FT8 selection changes.
     */
    void updateFtQsoMapModeFilter();

    /**
     * @brief Creates the QSO log-entry strip shown under text-mode RX areas.
     */
    QWidget *createQsoFormPanel(QWidget *parent, const QString &modeLabel, QsoFormWidgets **qsoForm);
    void placeQsoFormInModePanel(QVBoxLayout *layout, QsoFormWidgets *form);

    /**
     * @brief Returns the QSO form belonging to the current active text mode.
     */
    QsoFormWidgets *activeQsoForm() const;

    /**
     * @brief Returns the QSO form associated with a specific RX terminal.
     */
    QsoFormWidgets *qsoFormForTerminal(QPlainTextEdit *terminal) const;

    /**
     * @brief Updates a QSO form with current mode/default values.
     */
    void updateQsoFormBands();
    void populateQsoFormDefaults(QsoFormWidgets *form, const QString &modeName);

    /**
     * @brief Writes a QSO form to the ADIF logbook.
     */
    bool addQsoToLogFromForm(QsoFormWidgets *form);

    /**
     * @brief Best-effort WSJT-X/JTDX UDP notification after a QSO is saved locally.
     */
    void broadcastLoggedQsoUdp(const LogbookEntry &entry);
    void setupWavelog();
    void uploadLoggedQsoToWavelog(const LogbookEntry &entry);
    void publishWavelogRadio();

    /**
     * @brief Installs right-click helpers on one RX text terminal.
     */
    void installRxTextContextMenu(QPlainTextEdit *terminal);

    /**
     * @brief Sends selected RX text to a selected QSO form field.
     */
    void sendSelectedRxTextToQsoField(QPlainTextEdit *terminal, const QString &fieldName);

    /**
     * @brief Highlights callsigns in one RX terminal using logbook duplicate state.
     */
    /** Requests background text parsing/highlighting for one terminal snapshot. */
    void highlightCallsignsInTerminal(QPlainTextEdit *terminal, bool recentOnly = false);

    /** Coalesces high-frequency character updates before queueing a background analysis. */
    void scheduleTerminalHighlight(QPlainTextEdit *terminal);

    QString textAssistConsumerId(QPlainTextEdit *terminal) const;
    QPlainTextEdit *textAssistTerminal(const QString &consumerId) const;
    QString textAssistMode(QPlainTextEdit *terminal) const;
    bool textAssistContestEnabled(QPlainTextEdit *terminal) const;
    void handleTextAssistAnalysisReady(quint64 requestId,
                                       const QString &consumerId,
                                       const QVariantList &annotations,
                                       const QVariantMap &contestCandidate,
                                       const QVariantList &heardStations);
    void handleLogbookLookupReady(quint64 requestId,
                                  const QString &consumerId,
                                  const QStringList &workedCalls);
    void applyTextAssistResult(quint64 requestId, const QStringList &workedCalls);
    void applyTextAssistContestCandidate(const QVariantMap &candidate);

    // FT worked/needed metadata is resolved asynchronously by LogbookIndexWorker.
    QVariantMap makeFtLogbookQuery(const QString &call,
                                   const QString &band,
                                   const QString &mode,
                                   const QString &dxcc = QString(),
                                   const QString &grid = QString(),
                                   int recentHours = 0,
                                   int recentBandModeMinutes = 0) const;
    QVariantMap cachedFtLogbookStatus(const QVariantMap &query) const;
    void queueFtLogbookQueries(const QVariantList &queries);
    void queueFtLogbookQueriesForDecode(const Ft8RxDecoder::Decode &decode, bool retryAutoQso);
    void handleFtLogbookLookupReady(quint64 requestId,
                                    const QString &consumerId,
                                    const QVariantList &results);
    void invalidateFtLogbookCache();
    void finishAutoLogFt8Qso(const LogbookEntry &entry,
                             const QString &reason,
                             const QVariantMap &logbookStatus);

    void queueLogbookIndexRebuild();
    void queueLogbookIndexAdd(const LogbookEntry &entry);
    void queueContestIndexRebuild();
    LogbookIndexWorker::ContestConfig currentLogbookContestConfig() const;

    // Data-driven contest mode shared by RTTY and CW. Contest-specific exchange,
    // macros and scoring stay in external runtime files (rtty_rules / cw_rules).
    QString rttyContestRulesPath() const;
    QString cwContestRulesPath() const;
    bool loadRttyContestRules(bool userRequested = false);
    bool loadCwContestRules(bool userRequested = false);
    bool contestContextIsCw() const;
    QString contestSettingsRoot() const;
    QString contestAdifRuleKey() const;
    QString contestAdifSessionKey() const;
    QString contestFieldAdifKey(const QString &direction, const QString &fieldId) const;
    QString contestModeForLog() const;
    QsoFormWidgets *contestQsoForm() const;
    RttyContestRules *activeContestRules();
    const RttyContestRules *activeContestRules() const;
    void populateActiveContestProfiles();
    void syncContestQsoMirrorFromActiveForm();
    const RttyContestProfile *currentRttyContestProfile() const;
    void refreshRttyContestUi();
    void updateRttyContestTabVisibility(const QString &modeName);
    void rebuildRttyContestFieldEditors();
    void updateRttyContestBandFromCat();
    void refreshRttyContestScore();
    void ensureRttyContestSession(bool forceNew = false);
    int nextRttyContestSerialFromLog(const RttyContestProfile &profile) const;
    QString rttyContestFieldValue(const RttyContestFieldRule &field, bool sent) const;
    QString rttyContestExchange(bool sent) const;
    QString expandRttyContestTemplate(const QString &source) const;
    bool fillRttyContestFieldFromClick(QPlainTextEdit *terminal, int clickPos, const QString &text);
    bool rttyContestConditionMatches(const QJsonObject &condition,
                                     const LogbookEntry *entry = nullptr,
                                     const QString &dxCall = QString()) const;
    void refreshFt8DecodeWorkedHighlights();
    bool isFtCallBlacklisted(const QString &call) const;
    // Why Auto QSO must not work @p call: blacklist, or the decode filter's
    // hidden countries/continents (watched stations exempt); empty if allowed.
    QString ftAutoQsoFilterReason(const QString &call) const;
    bool isFtCallWatched(const QString &call) const;

    /**
     * @brief Re-highlights all RX text terminals after logbook changes.
     */
    void refreshLogbookHighlights(bool recentOnly = false);

    /**
     * @brief Extracts a plausible ham-radio callsign from arbitrary selected text.
     */
    QString extractCallsignFromText(const QString &text) const;

    /**
     * @brief Returns the current mode name formatted for ADIF.
     */
    QString currentAdifMode() const;

    /**
     * @brief Switches the main central display between image and text-terminal pages.
     */
    void updateCentralDisplayForMode(const QString &modeName);

    /**
     * @brief Creates the modem-selection menu and keeps it synchronized with the hidden mode combo.
     */
    void setupModeMenu();

    /**
     * @brief Returns the short user-facing label for a modem mode.
     */
    QString shortModeLabel(const QString &modeName) const;

    /**
     * @brief Completes a pending automatic mode change after RX/TX has stopped.
     */
    void finishPendingModeChange();

    /**
     * @brief Populates standard RTTY presets.
     */
    void populateRttyPresets();

    /**
     * @brief Applies persistent settings to decoder/runtime state.
     */
    void applyPersistentSettingsToRuntime(const AppSettings *previousSettings = nullptr);
    void applyDecodeTableVisualSettings();
    void applyDecodeTableVisualSettings(QTableWidget *table);

    void updateRigControlStatusUi();
    // Dial frequency and TX meters (power, SWR) read by CAT, beside the clock.
    void setupRigReadoutPanel();
    void updateRigReadout();
    /// Mouse wheel on the frequency readout: tunes the digit under the pointer.
    int rigDigitPowerAt(double x) const;          // decimal power (0 = Hz) of the readout digit at x
    void tuneRigByStep(int notches, int power);
    void selectRigDigit(int power);               // -1 ends the digit selection
    void layoutRigDigitMarkers();
    /// Double-click on the frequency readout: asks for a dial frequency.
    void promptRigFrequency();
    /// QSY by CAT (connects first if needed); false if CAT is off or TX runs.
    bool tuneRigTo(double frequencyHz, const QString &reason);
    void setupCatRotatorModule();
    void setupCatRotatorSideTab();
    void applyCatRotatorSettings();
    void updateCatRotatorQsoTarget(const QString &reason = QString());
    void updateCatRotatorTextQsoTarget(const QString &reason = QString());
    void updateQsoSignalPeakTracking();
    void resetQsoSignalPeakTracking(const QString &reason = QString(), bool clearCorrection = false);
    void pauseQsoSignalPeakForTransmit();
    void resumeQsoSignalPeakAfterTransmit();
    bool qsoSignalPeakMetricBand(int *lowHz, int *highHz) const;
    void configureQsoSignalPeakMetric(bool enabled);
    int qsoSignalPeakAudioCenterHz() const;
    mm::CatRotatorController::Config catRotatorConfigFromSettings() const;
    void handleRigFrequencyChanged(double frequencyHz);
    void handleRigStatusChanged(const QString &status);
    QString bandFromFrequencyHz(double frequencyHz) const;
    double ftStandardFrequencyHz(const QString &modeName, const QString &band) const;
    QString ftBandFromFrequencyHz(double frequencyHz) const;
    bool isFtFrequencyOnStandardSlot(double frequencyHz, const QString &modeName, const QString &band) const;
    void updateFtBandFrequencyUi();
    void qsyRigToSelectedFtBand(bool modeChange = false);
    QString stationCallsign() const;
    QString operatorCallsign() const;
    QString stationLocator() const;
    bool stationIdentityReady(QString *reason = nullptr) const;
    bool ensureStationIdentityForTx(const QString &modeLabel);
    void showTxBlockedWarning(const QString &modeLabel,
                              const QString &reason,
                              AppSettingsDialog::InitialPage settingsPage,
                              const QString &openSettingsText = QString());
    QString formatRigFrequency(double frequencyHz) const;

    /**
     * @brief Saves persistent settings and logs failures.
     */
    void savePersistentSettings();

    /**
     * @brief Returns the default output directory for automatic WEFAX PNG files.
     */
    QString defaultWeatherFaxOutputFolder() const;

    /**
     * @brief Builds an automatic WeatherFAX PNG file name.
     */
    QString makeWeatherFaxAutoSaveFileName() const;

    /**
     * @brief Saves a WEFAX image to a specific PNG file.
     */
    bool saveWeatherFaxImageToFile(const QImage &image, const QString &fileName);

    /**
     * @brief Updates the line preset combo when manual values no longer match a preset.
     */
    void updateLinePresetSelectionFromCurrentValues();

    /**
     * @brief Builds the currently selected TX image modulator.
     */
    std::unique_ptr<TxModulator> buildCurrentTxModulator(const QString &textSnapshot = QString());

    /**
     * @brief Updates the displayed TX preview after image/mode changes.
     */
    void updateTxPreview();

    /**
     * @brief Applies enabled/disabled state to TX controls.
     */
    void updateTxControlState();

    /**
     * @brief Opens the configured RTS PTT line for image TX.
     */
    // carriesSignal = false: a bare PTT test without audio (only the dial permission applies).
    // signal: audio range of the waveform that goes out (TxModulator::occupiedAudioRange); empty = from the controls.
    void keyPttForTx(std::function<void(bool)> completion, bool carriesSignal = true, qint64 latestKeyUtcMs = 0,
                     const std::optional<M3TxBand::Span> &signal = {});
    M3TxBand::Span txAudioSpan() const;       // audio frequencies of the next transmission in the active mode
    // @p rigModeOverride: the path keys in a mode of its own (serial CW), whatever CAT reports.
    bool txSignalInsideBand(QString *refusal, const QString &rigModeOverride = QString()) const;
    // audioShiftHz: the sound-card tone differs from the logical marker by this amount (split: audio = marker - CAT shift).
    // bandDial: the dial whose band was authorised (default: dial).
    bool txSignalInsideBandAt(double dial, QString *refusal, const QString &rigModeOverride = QString(), double audioShiftHz = 0.0,
                              double bandDial = -1.0, const std::optional<M3TxBand::Span> &signal = {}) const;
    void stopCwSerialForShutdown();
    void endAutomaticFtActivity();
    void releasePttForShutdown();
    enum class PttReleaseResult { Released, Failed, Unconfirmed };
    PttReleaseResult releaseTransmitterNow();
    bool releaseDirectPtt();

    /**
     * @brief Releases the RTS PTT line after image TX.
     */
    void unkeyPttAfterTx();

    /**
     * @brief Returns the active audio output backend name.
     */
    QString selectedAudioOutputName() const;
    bool requestAudioInputStart(const QString &deviceName, int sampleRate);
    void stopAudioInputBlocking();
    void requestAudioInputStop(std::function<void()> completion = {});

    /**
     * @brief Returns the active audio output display label.
     */
    QString selectedAudioOutputLabel() const;

    /**
     * @brief Selects one item in a combo by its backend itemData().
     */
    void selectComboByBackendName(QComboBox *combo, const QString &backendName);

    /**
     * @brief Appends a timestamped line to the log panel.
     */
    void appendLog(const QString &message, M3::LogLevel level = M3::LogLevel::Info);
    void setupProgramLogMenu(QPlainTextEdit *logView);
    void showRuntimeLogDialog();
    void appendRuntimeLogLine(const QString &line, M3::LogLevel level = M3::LogLevel::Info);
    void invokeRigConfigureFromSettings();
    void invokeRigSetFrequency(double frequencyHz);
    // SSTV below 10 MHz (or a frequency-list entry marked "LSB") runs on the
    // lower sideband; everything else on USB.  Asks the rig only on a change.
    bool wantsLowerSideband() const;
    void syncRigSideband();
    bool m_suppressModeChangeQsy = false;   // QSY plan switches mode and sets the frequency itself
    int m_rigSidebandRequested = -1;     // -1 unknown, 0 USB, 1 LSB
    qint64 m_rigSidebandRequestMs = 0;

    QString ftSplitOperationKey() const;
    int ftEffectiveTxAudioFrequency(int logicalFrequencyHz, int *rfShiftHz = nullptr) const;
    QString weakSignalSplitLabel(int logicalTxHz) const;
    void prepareFtSplitForTx(std::function<void(bool)> completion, int logicalTxHz = -1);
    void keyPttForTxWithSplit(bool split, int logicalTxHz, std::function<void(bool)> completion,
                              const std::optional<M3TxBand::Span> &signal = {});
    void restoreFtSplitAfterTx();

    /**
     * @brief Applies receiver running/stopped UI state.
     */
    void setReceiverRunning(bool running);
    void updateWeakSignalLiveInputs();
    bool autoTxPermitted(bool wsprBeacon = false) const;

    // Band TX policy, manual frequency, quick bands (BandTxUi.cpp)
    double txReferenceDialHz() const;
    QString currentTxBand() const;
    bool txBandPermitted(bool automatic) const;
    bool txBandPermittedAt(double dial, bool automatic) const;
    static QString txBandKey(double hz);
    bool ftOperatorEngaged() const;
    bool ftOwnActivityRecent() const;   // a QSO or CQ of mine runs, or I transmitted within the last minute
    // Why the caller queue must not answer this station now; empty = it may.
    QString ftQueuedCallerRefusal(const Ft8RxDecoder::Decode &decode, const QString &call, bool calledDuringActivity) const;
    QString txBandRefusalReason() const;
    bool confirmTxBand(const QString &what);
    void logAutoTxBandRefusal(const QString &key) const;
    void abortTxForBandChange(const QString &from, const QString &to);
    void abortTxForSwr(double swr);           // high SWR during TX (not Tune): stop everything
    int m_swrHighReadings = 0;
    quint64 m_ftCqResumeGen = 0;              // bumped by STOP/Tune/mode/band/SWR: cancels a pending CQ resume
    void setManualDialFrequency(double hz, const QString &source);
    bool qsyOrSetManual(double hz, const QString &reason);
    double quickBandDialHz(const QString &modeName, const QString &band) const;
    void quickBandSelected(const QString &band);
    void quickModeSelected(const QString &modeName);
    void updateQuickModeButtons();
    static QStringList operatingModeNames();
    void setupManualFrequencyAndQuickBands(class QGridLayout *layout, QWidget *readout);
    void rebuildQuickBandButtons();
    void updateQuickBandButtons();
    void applyPreferredBandOrder();
    void schedulerWsprTxTryArm();
    bool wsprPlanBeaconOn() const;          // the beacon of the QSY plan entry is on (display only)
    int displayedTxStage() const;           // currentTxStage(), with a running plan beacon as "Auto 1: Beacon"
    void declineSchedulerWsprTx();          // operator: no plan beacon until the next plan entry
    void endWsprStageWithoutBeacon(const QString &stageReason);
    void schedulerWsprTxEnd(const QString &reason);
    void schedulerRestoreActiveWsprTx(const QString &why);
    QString wsprBeaconRefusalReason() const;

    /**
     * @brief Updates the compact Ready/RX/TX main-state button.
     */
    void updateMainStateButton();

    /**
     * @brief Safely leaves live RX before an offline WAV analysis pass.
     */
    bool prepareForOfflineAnalysis(const QString &label);

    /**
     * @brief Populates available audio input devices.
     */
    void populateAudioInputs();

    /**
     * @brief Populates available audio output devices.
     */
    void populateAudioOutputs();

    /**
     * @brief Populates available serial ports.
     */
    void populateSerialPorts();

    /**
     * @brief Returns the active audio input backend name.
     */
    QString selectedAudioInputName() const;

    /**
     * @brief Returns the active audio input display label.
     */
    QString selectedAudioInputLabel() const;

    /**
     * @brief Returns the active PTT serial port name.
     */
    QString selectedPttPort() const;

    /**
     * @brief Decodes a PCM/float WAV file directly through the RX DSP chain.
     */
    bool analyzeWeatherFaxWavFile(const QString &fileName);

    /**
     * @brief Decodes a PCM/float WAV file directly through the active SSTV path.
     */
    bool analyzeSstvWavFile(const QString &fileName);

    /**
     * @brief Applies the shared DSP conditioning profile for the active modem.
     */
    AudioBlock conditionAudioForActiveMode(const AudioBlock &block);
    AudioBlock conditionAudioForWaterfall(const AudioBlock &block);

    /**
     * @brief Refreshes text macro button labels after settings changes.
     */
    void refreshTextMacroButtons();

    /**
     * @brief Expands QSO text variables inside a macro/template.
     */
    QString expandTextTemplate(const QString &source) const;

    /**
     * @brief Appends local TX echo text into the current text terminal.
     */
    void appendTextTerminal(QPlainTextEdit *terminal, const QString &prefix, const QString &text);
    void appendCwDecoderText(const QString &channel, const QString &text, const QColor &color, bool *lineOpen);
    void recolorCwChannelPrefixes(QPlainTextEdit *terminal);
    void updateCwDualRxStatusLabel();

    /**
     * @brief Prepares the active text TX editor for progress highlighting.
     */
    void beginTextTxHighlight(QPlainTextEdit *editor);

    /**
     * @brief Resets all character formatting inside one text TX editor.
     */
    void resetTextTxHighlight(QPlainTextEdit *editor);

    /**
     * @brief Updates the green transmitted-character highlight from TX progress.
     */
    void updateTextTxHighlight(double progress, int characterPosition = -1);

    /**
     * @brief Clears the active text TX progress highlighter state.
     */
    void endTextTxHighlight();

    /**
     * @brief Appends decoded RX text as a continuous terminal stream.
     */
    void appendRxTextTerminal(QPlainTextEdit *terminal,
                              const QString &text,
                              bool requireLineBreakPair,
                              bool *pendingLineBreak);

    /**
     * @brief Starts text transmission in the active text mode.
     */
    bool startTextModeTx(const QString &text);

    /**
     * @brief Expands and transmits one stored standard text macro.
     */
    void sendTextMacro(int index);
    void editRttyMacros();
    void sendRttyQuickReply();

    /**
     * @brief Expands and transmits one RTTY contest macro from the active rtty_rules profile.
     */
    void sendRttyContestMacro(int index);

    /**
     * @brief Clears the worker-thread DSP engine safely.
     */
    void resetDspEngine();

    /**
     * @brief Sends selected WAV analysis blocks to the waterfall DSP engine.
     *
     * WAV decoding can run much faster than real time; the waterfall is only a
     * diagnostic display, so this path decimates display updates and never blocks
     * the decoder on FFT work.
     */
    void processDspAudioBlockForWav(const AudioBlock &block);

    /**
     * @brief Resets the local TX-side RTTY CRT trace state.
     */
    void resetRttyTxScopeState();

private:
    void setUiLanguageFromAction(QAction *action);
    void setupLanguageMenu();
    void loadUiLanguageSetting();
    void saveUiLanguageSetting() const;
    void loadUiTranslationFile(const QString &languageCode);
    void applyUiLanguage();
    void applyUiLanguageToObjectTree(QObject *root);
    void applyUiAppearanceSettings();
    void translateObjectTree(QObject *object);
    QString uiText(const QString &key, const QString &fallback) const;
    QString uiTextFromSource(const QString &prefix, const QString &source) const;
    QString localizedRuntimeText(const QString &prefix, const QString &message) const;
    void shutdownRuntime(const char *reason);
    void shutdownLog(const QString &message, QtMsgType severity = QtInfoMsg) const;
    void beginPendingRxAudioRecording();
    void updateRxAudioRecordingActions();

    Ui::MainWindow *ui = nullptr;

    AppSettings m_settings;
    AdifLogbook m_logbook;
    class AsyncLogbook *m_logbookStore = nullptr;
    // P-62 no. 8: a QSO the logbook did not take is in memory only; a copy goes to a file in the data folder at once
    // (crash, session end) and is saved to the same logbook at the next start.
    QString logbookRescuePath() const;
    void logbookUnsavedChanged(const LogbookEntry &entry, bool unsaved);
    void restoreRescuedQsos();
    QHash<QString, QString> m_rescuedQsos;   // QSO key -> file, for the QSOs of this session
    QSet<QsoFormWidgets *> m_pendingLogForms;
    QSet<QString> m_pendingFtLogKeys;
    bool m_closeAwaitingLogbook = false;
    QTimer m_qsoUtcTimer;
    bool m_shutdownInProgress = false;
    bool m_runtimeShutdownComplete = false;
    // Set first of all when the program ends, never cleared: nothing keys any more, also not from an event loop
    // that runs inside the shutdown before m_shutdownInProgress is set (logbook completion with a message box).
    bool m_txBlockedForShutdown = false;
    bool m_appSettingsDialogActive = false;
    struct DeferredSettings {   // OK during a transmission: applied when it has ended
        AppSettings opened;     // the settings the dialog started with (only the changes against them are applied)
        AppSettings settings;
        QList<ScheduledQsyEntry> schedulerEntries;
        QString logbookPath;
        QString oldLogbookPath;
    };
    std::optional<DeferredSettings> m_deferredSettings;
    bool m_autoLeaveCqPending = false;   // a target came while my CQ was on air: leave the CQ phase after it
    QString m_autoLeaveCqCall;
    bool m_keepAutoCqEntriesOnStop = false;
    bool m_deferredRigRestore = false;     // Cancel after a CAT/PTT test during TX: restore the rig after it
    bool m_settingsRigTestActive = false;  // the rig controller runs a test configuration from Settings
    bool m_settingsTestPttOn = false;      // a PTT ON test ran (until the restore)
    bool m_settingsTxToneActive = false;   // the sound card TX calibration tone is playing
    QString m_uiLanguageCode = QStringLiteral("en");
    QHash<QString, QString> m_uiTranslations;
    QActionGroup *m_languageActionGroup = nullptr;
    QMenu *m_menuLanguage = nullptr;
    QAction *m_actionLogbook = nullptr;
    QAction *m_actionSstvEditor = nullptr;
    QAction *m_actionAppSettings = nullptr;
    QAction *m_actionStartRxRecording = nullptr;
    QAction *m_actionStopRxRecording = nullptr;
    QAction *m_actionHelpContents = nullptr;
    QAction *m_actionRuntimeLog = nullptr;
    class CtyUpdater *m_ctyUpdater = nullptr;
    QAction *m_actionCtyUpdate = nullptr;
    QTimer *m_wavelogPendingTimer = nullptr;
    QSet<QString> m_wavelogPendingInFlight;
    // Failed uploads the pending file did not take (in use, unreadable): written with the next attempt, at the latest at the end.
    QStringList m_wavelogPendingUnwritten;
    bool addWavelogPending(const QString &callsign, const QString &record);
    void writeWavelogPendingLeftovers();
    QAction *m_actionWhatsThisMode = nullptr;

    AudioEngine *m_audioEngine = nullptr;
    BoundedAudioDispatcher *m_rxUiAudioDispatcher = nullptr;
    QThread *m_audioThread = nullptr;
    RxAudioRecorder *m_rxAudioRecorder = nullptr;
    QThread *m_rxAudioRecorderThread = nullptr;
    QString m_pendingRxRecordingPath;
    bool m_rxAudioRecordingActive = false;
    TxAudioEngine *m_txAudioEngine = nullptr;
    CwSerialTransmitter *m_cwSerialTx = nullptr;
    bool m_cwSerialActive = false;
    bool m_cwKeyReleaseFailed = false;
    bool m_cwSerialFinishing = false;
    bool m_cwCatPortSuspended = false;
    quint64 m_cwSerialGeneration = 0;
    QLabel *m_lblCwTxMethodNotice = nullptr;
    QPushButton *m_btnCwTxSettings = nullptr;
    FtTxWorker *m_ftTxWorker = nullptr;
    QThread *m_ftTxThread = nullptr;
    bool m_ftTxWorkerRunning = false;
    quint64 m_ftTxActiveRequest = 0;
    DspEngine *m_dspEngine = nullptr;
    BoundedAudioDispatcher *m_dspAudioDispatcher = nullptr;
    QThread *m_dspThread = nullptr;
    WeatherFaxDecoder *m_weatherFaxDecoder = nullptr;
    SstvDecoder *m_sstvDecoder = nullptr;
    RttyDecoder *m_rttyDecoder = nullptr;
    RttyMultiDecoder *m_rttyMultiDecoder = nullptr;
    Bpsk31Decoder *m_bpsk31Decoder = nullptr;
    MfskDecoder *m_mfskDecoder = nullptr;
    CwDecoder *m_cwDecoder = nullptr;
    bool m_cwPrimaryLineOpen = false;
    bool m_cwSecondaryEnabled = false;
    bool m_cwSecondaryLineOpen = false;
    int m_cwSecondaryToneHz = 1400;
    double m_cwTrackedWpmA = 0.0;
    double m_cwTrackedWpmB = 0.0;
    HellschreiberDecoder *m_hellDecoder = nullptr;
    AudioContinuity m_rxContinuity;
    Ft8RxDecoder *m_ft8RxDecoder = nullptr;
    QThread *m_ft8RxThread = nullptr;
    NtpClient *m_ntpClient = nullptr;
    HamlibController *m_rigController = nullptr;
    QThread *m_rigThread = nullptr;
    bool m_rigCatConnected = false;
    QString m_rigStatusMirror;
    QString m_lastRigModeName;
    int m_lastRigFilterWidthHz = 0;
    int m_lastRigFilterSource = 0;
    QDialog *m_runtimeLogDialog = nullptr;
    QPlainTextEdit *m_runtimeLogText = nullptr;
    QStringList m_runtimeLogBuffer;
    DspConditioner m_decoderConditioner;
    DspConditioner m_waterfallConditioner;
    int m_wavWaterfallDecimationCounter = 0;

    WaterfallWidget *m_waterfallWidget = nullptr;
    FaxImageWidget *m_faxImageWidget = nullptr;
    QStackedWidget *m_mainDisplayStack = nullptr;
    QWidget *m_imageDisplayPage = nullptr;
    QTabWidget *m_imageDisplayTabs = nullptr;
    QWidget *m_sstvMapPage = nullptr;
    QsoMapWidget *m_sstvQsoMapWidget = nullptr;
    QWidget *m_rttyDisplayPage = nullptr;
    QWidget *m_bpsk31DisplayPage = nullptr;
    QWidget *m_mfskDisplayPage = nullptr;
    QWidget *m_cwDisplayPage = nullptr;
    QTabWidget *m_cwDisplayTabs = nullptr;
    CwDiagnosticWidget *m_cwDiagnosticWidget = nullptr;
    QWidget *m_hellDisplayPage = nullptr;
    QWidget *m_ft8DisplayPage = nullptr;
    QLabel *m_lblHellRaster = nullptr;
    QScrollArea *m_scrollHellRaster = nullptr;
    QTimer m_hellPaperWidthTimer;      // debounces viewport resizes
    QImage m_hellTxRaster;             // raster of the Hell TX in progress
    int m_hellTxColumnsPainted = 0;    // columns of it already on the paper

    QGroupBox *m_grpTxImage = nullptr;
    QLabel *m_lblTxImageName = nullptr;
    QLabel *m_lblTxMode = nullptr;
    QProgressBar *m_progressTx = nullptr;
    QPushButton *m_btnLoadTxImage = nullptr;
    QPushButton *m_btnStartImageTx = nullptr;
    QPushButton *m_btnStopImageTx = nullptr;
    QLabel *m_lblSstvTxPreview = nullptr;
    QLabel *m_lblSstvTxCall = nullptr;
    QLabel *m_lblSstvTxName = nullptr;
    QLabel *m_lblSstvTxQth = nullptr;
    QLabel *m_lblSstvTxInfo = nullptr;
    QLineEdit *m_editSstvTxCall = nullptr;
    QLineEdit *m_editSstvTxName = nullptr;
    QLineEdit *m_editSstvTxQth = nullptr;
    QLineEdit *m_editSstvTxReport = nullptr;
    QPushButton *m_btnSstvEditor = nullptr;
    QPushButton *m_btnFaxForceRx = nullptr;
    QSpinBox *m_spinFaxLineStart = nullptr;   // WEFAX line start (px), display + save
    QPushButton *m_btnSstvForceRx = nullptr;
    QCheckBox *m_chkSstvAutoVis=nullptr;
    SstvImageArchive *m_sstvImageArchive=nullptr;
    QCheckBox *m_chkSstvAutoSave=nullptr;
    QLineEdit *m_editSstvOutputFolder=nullptr;
    QPushButton *m_btnSstvBrowseFolder=nullptr;
    QPushButton *m_btnSstvOpenFolder=nullptr;
    QLabel *m_lblSstvArchiveStatus=nullptr;
    int m_sstvArchiveStatus=0;
    QString m_sstvArchiveDetail;
    void refreshSstvArchiveStatus();
    void browseSstvOutputFolder();
    void openSstvOutputFolder();
    QToolButton *m_btnSstvAdjust=nullptr;
    QGroupBox *m_grpSstvAdjust=nullptr;
    QPushButton *m_btnSstvClearAdjust=nullptr;
    QLabel *m_lblSstvManualHelp=nullptr;
    QImage m_sstvTxBaseImage;
    QByteArray m_sstvEditorProject;

    QWidget *m_pageRttySettings = nullptr;
    QComboBox *m_cmbRttyPreset = nullptr;
    QDoubleSpinBox *m_spinRttyBaud = nullptr;
    QSpinBox *m_spinRttyShiftHz = nullptr;
    QSpinBox *m_spinRttyMarkHz = nullptr;
    QCheckBox *m_chkRttyReverse = nullptr;
    QCheckBox *m_chkRttyNarrowFilter = nullptr;
    QCheckBox *m_chkRttyAfc = nullptr;
    QSpinBox *m_spinRttyAfcRangeHz = nullptr;
    QCheckBox *m_chkRttyMultiDecode = nullptr;
    QComboBox *m_cmbRttySkimmerDisplay = nullptr;
    QCheckBox *m_chkRttyWaterfallTextOverlay = nullptr;
    QSpinBox *m_spinRttyMaxDecoders = nullptr;
    RttyScopeWidget *m_rttyScopeWidget = nullptr;
    QPlainTextEdit *m_txtRttyRx = nullptr;
    QPlainTextEdit *m_txtRttyTx = nullptr;
    QPlainTextEdit *m_txtRttyQuickReply = nullptr;
    QPushButton *m_btnRttyQuickReplySend = nullptr;
    QPushButton *m_btnRttyMacroEdit = nullptr;
    QString m_rttyTxOverrideText;
    QString m_pendingTextTxText;
    QString m_pendingTextTxMode;
    QString m_pendingRttyQuickReply;
    QPushButton *m_btnRttyClearRx = nullptr;
    QPushButton *m_btnRttyLoadTxText = nullptr;
    QPushButton *m_btnRttyClearTx = nullptr;
    QPushButton *m_btnRttySend = nullptr;
    QList<QPushButton *> m_rttyMacroButtons;
    QsoFormWidgets *m_rttyQsoForm = nullptr;

    // Shared RTTY/CW Contest Engine UI/state. Each mode has its own authoritative
    // runtime rules file while the UI and scoring path have one active owner.
    RttyContestRules m_rttyContestRules;
    RttyContestRules m_cwContestRules;
    QWidget *m_tabRttyContest = nullptr;
    QCheckBox *m_chkRttyContestMode = nullptr;
    QComboBox *m_cmbRttyContest = nullptr;
    QPushButton *m_btnRttyContestReloadRules = nullptr;
    QPushButton *m_btnRttyContestNewSession = nullptr;
    QSpinBox *m_spinRttyContestSerial = nullptr;
    QLabel *m_lblRttyContestSerial = nullptr;
    QLabel *m_lblRttyContestRuleStatus = nullptr;
    QLabel *m_lblRttyContestSessionStatus = nullptr;
    QLabel *m_lblRttyContestExchange = nullptr;
    QLabel *m_lblRttyContestBandSource = nullptr;
    QLabel *m_lblRttyContestSessionQsoCount = nullptr;
    QLabel *m_lblRttyContestQsoCount = nullptr;
    QLabel *m_lblRttyContestMultiplierCount = nullptr;
    QLabel *m_lblRttyContestPoints = nullptr;
    QLabel *m_lblRttyContestTotal = nullptr;
    QWidget *m_rttyContestFieldsHost = nullptr;
    QGridLayout *m_rttyContestFieldsLayout = nullptr;
    QHash<QString, QLineEdit *> m_rttyContestSentFieldEdits;
    QHash<QString, QLineEdit *> m_rttyContestReceivedFieldEdits;
    QString m_rttyContestActiveSessionId;
    QDateTime m_rttyContestActiveSessionStartedUtc;
    int m_rttyContestSessionQsoCount = 0;
    QLineEdit *m_editRttyContestQsoCall = nullptr;
    QLineEdit *m_editRttyContestQsoBand = nullptr;
    QLineEdit *m_editRttyContestQsoRstSent = nullptr;
    QLineEdit *m_editRttyContestQsoRstReceived = nullptr;
    QLineEdit *m_editRttyContestQsoMode = nullptr;
    QLineEdit *m_editRttyContestQsoGrid = nullptr;
    QLineEdit *m_editRttyContestQsoUtc = nullptr;
    QPushButton *m_btnRttyContestAddQso = nullptr;

    QWidget *m_pageBpsk31Settings = nullptr;
    QComboBox *m_cmbBpsk31Variant = nullptr;
    QSpinBox *m_spinBpsk31ToneHz = nullptr;
    QCheckBox *m_chkBpsk31Afc = nullptr;
    QSpinBox *m_spinBpsk31AfcRangeHz = nullptr;
    QCheckBox *m_chkBpsk31Invert = nullptr;
    QPlainTextEdit *m_txtBpsk31Rx = nullptr;
    QPlainTextEdit *m_txtBpsk31Tx = nullptr;
    QPushButton *m_btnBpsk31ClearRx = nullptr;
    QPushButton *m_btnBpsk31LoadTxText = nullptr;
    QPushButton *m_btnBpsk31ClearTx = nullptr;
    QPushButton *m_btnBpsk31Send = nullptr;
    QList<QPushButton *> m_bpsk31MacroButtons;
    QsoFormWidgets *m_bpsk31QsoForm = nullptr;

    QWidget *m_pageMfskSettings = nullptr;
    QComboBox *m_cmbMfskVariant = nullptr;
    QSpinBox *m_spinMfskCenterHz = nullptr;
    QCheckBox *m_chkMfskAfc = nullptr;
    QSpinBox *m_spinMfskAfcRangeHz = nullptr;
    QPlainTextEdit *m_txtMfskRx = nullptr;
    QPlainTextEdit *m_txtMfskTx = nullptr;
    QPushButton *m_btnMfskClearRx = nullptr;
    QPushButton *m_btnMfskLoadTxText = nullptr;
    QPushButton *m_btnMfskClearTx = nullptr;
    QPushButton *m_btnMfskSend = nullptr;
    QList<QPushButton *> m_mfskMacroButtons;
    QsoFormWidgets *m_mfskQsoForm = nullptr;

    QWidget *m_jttyDisplayPage = nullptr;
    QWidget *m_pageJttySettings = nullptr;
    QSpinBox *m_spinJttyToneHz = nullptr;            // RX focus
    QSpinBox *m_spinJttyTxToneHz = nullptr;
    QLabel *m_lblJttyStatus = nullptr;
    QPlainTextEdit *m_txtJttyRx = nullptr;
    QPlainTextEdit *m_txtJttyTx = nullptr;
    QPushButton *m_btnJttyClearRx = nullptr;
    QPushButton *m_btnJttyLoadTxText = nullptr;
    QPushButton *m_btnJttyClearTx = nullptr;
    QPushButton *m_btnJttySend = nullptr;
    QList<QPushButton *> m_jttyMacroButtons;
    QsoFormWidgets *m_jttyQsoForm = nullptr;
    JttyDecoder *m_jttyDecoder = nullptr;
    QThread *m_jttyThread = nullptr;
    struct JttyLine
    {
        QTextBlock block;                // in the terminal
        QString before;                  // text of the messages this one continues
        QString shown;                   // text of this message in the block
        double frequencyHz = 0.0;
        qint64 latestUtcMs = 0;
        bool ended = false;
    };
    QHash<quint64, JttyLine> m_jttyLines;            // by message
    // The running transmission.
    struct JttyPiece { QString text; bool typed = false; };
    std::vector<M3Jtty::Frame> m_jttyTxFrames;       // for the start; later text goes to the queue
    std::shared_ptr<JttyTransmitter::Queue> m_jttyTxQueue;
    QList<JttyPiece> m_jttyTxPieces;                 // one per frame handed over
    int m_jttyTxShown = 0;                           // of these: begun and shown in the terminal
    int m_jttyTxLength = 0;                          // characters of the message being built
    bool m_jttyTxActive = false;
    bool m_jttyTxOpen = false;
    bool m_jttyTxNeedsSpace = false;                 // the last frame ended with a full word
    QTimer m_jttyTxTimer;
    QElapsedTimer m_jttyLastKey;                     // since the last change of the text field

    QWidget *m_pageCwSettings = nullptr;
    QSpinBox *m_spinCwToneHz = nullptr;
    QComboBox *m_cmbCwDecodeEngine = nullptr;
    QSpinBox *m_spinCwTxToneHz = nullptr;
    QSpinBox *m_spinCwWpmA = nullptr;
    QSpinBox *m_spinCwWpmB = nullptr;
    QSpinBox *m_spinCwTxWpm = nullptr;
    QCheckBox *m_chkCwAutoWpmA = nullptr;
    QCheckBox *m_chkCwAutoWpmB = nullptr;
    QLabel *m_lblCwTrackedWpmA = nullptr;
    QLabel *m_lblCwTrackedWpmB = nullptr;
    QLabel *m_lblCwDualRx = nullptr;
    QPushButton *m_btnCwDisableSecondary = nullptr;
    QSpinBox *m_spinCwBandwidthHz = nullptr;
    QCheckBox *m_chkCwAutoBandwidth = nullptr;
    QCheckBox *m_chkCwSkimmer = nullptr;
    QComboBox *m_cmbCwSkimmerDisplay = nullptr;
    QCheckBox *m_chkCwAfc = nullptr;
    QCheckBox *m_chkCwNoiseGate = nullptr;
    QSpinBox *m_spinCwAfcRangeHz = nullptr;
    QLabel *m_lblCwReceptionTitle = nullptr;
    QLabel *m_lblCwRxATitle = nullptr;
    QLabel *m_lblCwRxBTitle = nullptr;
    QPlainTextEdit *m_txtCwRx = nullptr;
    QPlainTextEdit *m_txtCwRxB = nullptr;
    QPlainTextEdit *m_txtCwTx = nullptr;
    QPushButton *m_btnCwClearRx = nullptr;
    QPushButton *m_btnCwClearRxB = nullptr;
    QPushButton *m_btnCwLoadTxText = nullptr;
    QPushButton *m_btnCwClearTx = nullptr;
    QPushButton *m_btnCwSend = nullptr;
    QList<QPushButton *> m_cwMacroButtons;
    QsoFormWidgets *m_cwQsoForm = nullptr;

    QWidget *m_pageHellSettings = nullptr;
    QComboBox *m_cmbHellVariant = nullptr;
    QSpinBox *m_spinHellToneHz = nullptr;
    QDoubleSpinBox *m_spinHellColumnRate = nullptr;
    QSpinBox *m_spinHellBandwidthHz = nullptr;
    QCheckBox *m_chkHellAfc = nullptr;
    QSpinBox *m_spinHellAfcRangeHz = nullptr;
    QSlider *m_sliderHellPaperScale = nullptr;
    QLabel *m_lblHellPaperScale = nullptr;
    QPlainTextEdit *m_txtHellTx = nullptr;
    QPushButton *m_btnHellLoadTxText = nullptr;
    QPushButton *m_btnHellClearTx = nullptr;
    QPushButton *m_btnHellSend = nullptr;
    QPushButton *m_btnHellResetImage = nullptr;
    QList<QPushButton *> m_hellMacroButtons;
    QsoFormWidgets *m_hellQsoForm = nullptr;

    QWidget *m_msk144DisplayPage = nullptr;
    QWidget *m_pageMsk144Settings = nullptr;
    QTableWidget *m_tableMsk144Rx = nullptr;
    QTableWidget *m_tableMsk144TxMessages = nullptr;
    QPushButton *m_btnMsk144ClearRx = nullptr;
    QPushButton *m_btnMsk144GenerateStd = nullptr;
    QPushButton *m_btnMsk144Rx = nullptr;
    QPushButton *m_btnMsk144Tx = nullptr;
    QPushButton *m_btnMsk144Stop = nullptr;
    QComboBox *m_cmbMsk144Period = nullptr;
    QComboBox *m_cmbMsk144DecodeDepth = nullptr;
    QSpinBox *m_spinMsk144RxFreq = nullptr;
    QSpinBox *m_spinMsk144TxFreq = nullptr;
    QComboBox *m_cmbMsk144FrequencyTolerance = nullptr;
    QCheckBox *m_chkMsk144ShortMessages = nullptr;
    QCheckBox *m_chkMsk144Swl = nullptr;
    QCheckBox *m_chkMsk144Contest = nullptr;
    QCheckBox *m_chkMsk144TxFirst = nullptr;
    QLineEdit *m_editMsk144DxCall = nullptr;
    QLineEdit *m_editMsk144DxGrid = nullptr;
    QsoFormWidgets *m_msk144QsoForm = nullptr;
    QLabel *m_lblMsk144Status = nullptr;
    QLabel *m_lblMsk144PeriodStatus = nullptr;
    QLabel *m_lblMsk144SequencerStatus = nullptr;
    Msk144Decoder *m_msk144Decoder = nullptr;
    QVector<WaterfallTextOverlay> m_msk144PingOverlays;

    struct RadioTelescopeTileRecord
    {
        double azimuthDeg = 0.0;
        double elevationDeg = 0.0;
        double beamWidthDeg = 15.0;
        double noiseDb = -120.0;
        // Normalized sky-plane center used by the Radio Telescope honeycomb renderer.
        // For Alt-Az scans: x/y are in the unit sky disk, zenith at (0,0), horizon at r=1.
        // For azimuth-only scans: x/y are on the annular midline.
        double skyX = 0.0;
        double skyY = 0.0;
        bool hasSkyPosition = false;
        bool measured = false;
    };

    enum class RadioTelescopeScanPhase
    {
        Idle,
        MovingToPark,
        WaitingForRotator,
        Settling,
        Sampling
    };

    QWidget *m_radioTelescopeDisplayPage = nullptr;
    QWidget *m_pageRadioTelescopeSettings = nullptr;
    RadioTelescopeHeatmapWidget *m_radioTelescopeHeatmapWidget = nullptr;
    QTableWidget *m_tableRadioTelescopeSamples = nullptr;
    QPushButton *m_btnRadioTelescopeStartScan = nullptr;
    QPushButton *m_btnRadioTelescopeStopScan = nullptr;
    QPushButton *m_btnRadioTelescopeClearMap = nullptr;
    QPushButton *m_btnRadioTelescopeExportCsv = nullptr;
    QPushButton *m_btnRadioTelescopePointMax = nullptr;
    QComboBox *m_cmbRadioTelescopeRotatorMode = nullptr;
    QDoubleSpinBox *m_spinRadioTelescopeBeamWidthDeg = nullptr;
    QSpinBox *m_spinRadioTelescopeLowHz = nullptr;
    QSpinBox *m_spinRadioTelescopeHighHz = nullptr;
    QSpinBox *m_spinRadioTelescopeDwellMs = nullptr;
    QSpinBox *m_spinRadioTelescopeSettleMs = nullptr;
    QCheckBox *m_chkRadioTelescopeInterpolate = nullptr;
    QCheckBox *m_chkRadioTelescopeAllowNoRotator = nullptr;
    QCheckBox *m_chkRadioTelescopeAutoPointPeak = nullptr;
    QLabel *m_lblRadioTelescopeSummary = nullptr;
    QLabel *m_lblRadioTelescopeStatus = nullptr;
    QLabel *m_lblRadioTelescopeProgress = nullptr;
    QTimer m_radioTelescopeScanTimer;
    QVector<RadioTelescopeTileRecord> m_radioTelescopeTiles;
    RadioTelescopeScanPhase m_radioTelescopeScanPhase = RadioTelescopeScanPhase::Idle;
    int m_radioTelescopeCurrentTileIndex = -1;
    qint64 m_radioTelescopePhaseDeadlineMs = 0;
    double m_radioTelescopeAccumulatedPower = 0.0;
    int m_radioTelescopeAccumulatedBlocks = 0;
    double m_radioTelescopeCurrentAzimuthDeg = 0.0;
    double m_radioTelescopeCurrentElevationDeg = 0.0;
    double m_radioTelescopeTargetAzimuthDeg = 0.0;
    double m_radioTelescopeTargetElevationDeg = 0.0;
    double m_radioTelescopeReturnAzimuthDeg = 0.0;
    double m_radioTelescopeReturnElevationDeg = 0.0;
    bool m_radioTelescopeReturnPositionValid = false;
    bool m_radioTelescopeScanActive = false;
    bool m_radioTelescopePeakRefineActive = false;
    int m_radioTelescopePeakRefineStepsRemaining = 0;
    mm::RotatorPeakSearch::Session m_radioTelescopePeakSearchSession;

    QWidget *m_q65DisplayPage = nullptr;
    QWidget *m_pageQ65Settings = nullptr;
    QTableWidget *m_tableQ65Rx = nullptr;
    QTableWidget *m_tableQ65TxMessages = nullptr;
    QPushButton *m_btnQ65ClearRx = nullptr;
    QPushButton *m_btnQ65GenerateStd = nullptr;
    QPushButton *m_btnQ65Rx = nullptr;
    QPushButton *m_btnQ65Tx = nullptr;
    QPushButton *m_btnQ65Stop = nullptr;
    QPushButton *m_btnQ65ClearAvg = nullptr;
    QComboBox *m_cmbQ65Submode = nullptr;
    QComboBox *m_cmbQ65Period = nullptr;
    QComboBox *m_cmbQ65DecodeDepth = nullptr;
    QSpinBox *m_spinQ65RxFreq = nullptr;
    QSpinBox *m_spinQ65TxFreq = nullptr;
    QSpinBox *m_spinQ65DfTolerance = nullptr;
    QCheckBox *m_chkQ65AverageDecode = nullptr;
    QCheckBox *m_chkQ65AutoClearAvg = nullptr;
    QCheckBox *m_chkQ65SingleDecode = nullptr;
    QCheckBox *m_chkQ65ApDecode = nullptr;
    QCheckBox *m_chkQ65MaxDrift = nullptr;
    QCheckBox *m_chkQ65EmeDelay = nullptr;
    QCheckBox *m_chkQ65TxFirst = nullptr;
    QLineEdit *m_editQ65DxCall = nullptr;
    QLineEdit *m_editQ65DxGrid = nullptr;
    QsoFormWidgets *m_q65QsoForm = nullptr;
    QLabel *m_lblQ65Status = nullptr;
    QLabel *m_lblQ65AverageStatus = nullptr;
    QLabel *m_lblQ65SequencerStatus = nullptr;
    Q65Decoder *m_q65Decoder = nullptr;
    QThread *m_q65Thread = nullptr;
    WsprDecoder *m_wsprDecoder = nullptr;
    QThread *m_wsprThread = nullptr;
    QWidget *m_wsprDisplayPage = nullptr;
    QWidget *m_pageWsprSettings = nullptr;
    QTableWidget *m_tableWspr = nullptr;
    QLabel *m_lblWsprStatus = nullptr;
    QCheckBox *m_chkWsprTx = nullptr;
    QSpinBox *m_spinWsprTxPercent = nullptr;
    QSpinBox *m_spinWsprTxHz = nullptr;
    QComboBox *m_cmbWsprPower = nullptr;
    QLabel *m_lblWsprTxStatus = nullptr;
    QLabel *m_lblWaterfallSpeed = nullptr;
    QSpinBox *m_spinWaterfallSpeed = nullptr;
    QTimer m_wsprTxTimer;
    qint64 m_wsprLastTxPeriodMs = -1;
    int m_wsprMessageIndex = 0;

    // JS8
    struct Js8Activity
    {
        double offsetHz = 0.0;
        QDateTime utc;
        int snrDb = -28;
        QString text;      // rolling text at this offset
        QString current;   // message since the last "last frame"
        QString from;
        bool complete = false;
        Js8Mode::Submode submode = Js8Mode::Submode::Normal;
        int rxLineId = 0;        // B 20.12.: the RX-window line of the running message (0 = none yet)
        bool rxRelevant = false; // the running message is for me / my QSO partner / @ALLCALL / my RX offset
    };
    int m_js8RxLineSerial = 0;
    void js8ShowRxLine(Js8Activity &activity, const QString &line, const QColor &colour, bool finished);
    struct Js8Heard
    {
        QString call;
        QString grid;
        int snrDb = -28;
        QDateTime utc;
        double offsetHz = 0.0;
        QString reportToMe;        // last SNR report this station sent to me
        QDateTime reportUtc;
    };
    void js8FillReports(bool newStation);   // SNR sent and received in the QSO form
    QWidget *m_js8DisplayPage = nullptr;
    QWidget *m_pageJs8Settings = nullptr;
    QTableWidget *m_tableJs8Band = nullptr;
    QTableWidget *m_tableJs8Calls = nullptr;
    QPlainTextEdit *m_txtJs8Rx = nullptr;
    QLineEdit *m_editJs8Tx = nullptr;
    QLineEdit *m_editJs8To = nullptr;
    QToolButton *m_btnJs8ToMenu = nullptr;   // remembered @groups
    QMenu *m_menuJs8To = nullptr;
    QStringList m_js8Groups;                 // @ALLCALL first, then the user's groups
    QPushButton *m_btnJs8Send = nullptr;
    QPushButton *m_btnJs8Cq = nullptr;
    QPushButton *m_btnJs8Hb = nullptr;
    QPushButton *m_btnJs8Snr = nullptr;
    QToolButton *m_btnJs8Cmd = nullptr;      // directed queries (GRID? INFO? ...)
    QPushButton *m_btnJs8Stop = nullptr;
    QPushButton *m_btnJs8ClearTo = nullptr;
    QComboBox *m_cmbJs8Submode = nullptr;
    QComboBox *m_cmbJs8Depth = nullptr;
    QSpinBox *m_spinJs8RxFreq = nullptr;
    QSpinBox *m_spinJs8TxFreq = nullptr;
    QCheckBox *m_chkJs8TxFollowsRx = nullptr;
    QLabel *m_lblJs8Status = nullptr;
    QLabel *m_lblJs8TxStatus = nullptr;
    QsoFormWidgets *m_js8QsoForm = nullptr;
    Js8Decoder *m_js8Decoder = nullptr;
    QThread *m_js8Thread = nullptr;
    QVector<Js8Activity> m_js8Activity;
    QMap<QString, Js8Heard> m_js8Heard;
    QVector<Js8Message::Frame> m_js8PendingFrames;
    // JS8 TX progress: one frame per period from the first boundary.
    QStringList m_js8TxFrameTexts;
    qint64 m_js8TxStartUtcMs = 0;
    int m_js8TxPeriodMs = 0;
    QTimer m_js8TxProgressTimer;
    enum class Js8TxEnd { OnAir, Complete, Stopped, Failed };
    Js8TxEnd m_js8TxEnd = Js8TxEnd::OnAir;   // how the audio of the JS8 transmission ended (not guessed from the time)
    qint64 m_js8TxEndElapsedMs = -1;         // when it ended, ms after the start of the first slot
    QElapsedTimer m_js8TxClock;              // monotonic: a clock correction during the TX does not move the end
    qint64 m_js8TxClockOffsetMs = 0;         // ms after the first slot start at which m_js8TxClock was started
    qint64 m_js8TxSignalMs = 0;              // end of a frame's signal after its slot start (delay + 79 symbols)
    void js8BeginTxProgress(qint64 startUtcMs);
    void updateJs8TxProgress();
    QString m_js8PendingText;
    int m_js8PendingTxHz = 0;             // 0 = TX offset of the spin box
    // R-U-P016: send class of the pending JS8 message, kept until PTT (0 = operator's own send; 1 HB beacon, 2 reply
    // to HB, 3 other automatic); needsAutoReply: a stage-3 reply that also needs the Auto reply box.
    int m_js8PendingAutoClass = 0;
    // B 20.12.: the operator's JS8 message can be corrected or extended while it waits or is on air: frames not yet
    // started are rebuilt from the edited text (shared with the transmitter in the audio path).
    std::shared_ptr<Js8Transmitter::LiveState> m_js8Live;
    QString m_js8PendingSendTo;     // To of the pending operator message (a change of To is a new message)
    QString m_js8EditorSentText;    // editor text of the pending message (cleared from the editor when it is sent)
    bool js8UpdatePendingMessage(const QString &text, const QString &to);
    void js8SyncSendButton();
    // P re-check 19.12. (QSY plan wait): addressee of the pending JS8 message, then end and addressee of the last JS8
    // transmission that was actually on air (cut short by Stop: its real end; a start that failed at once: none).
    QString m_js8PendingTo;
    QString m_js8LastTxTo;
    qint64 m_js8LastTxEndUtcMs = 0;
    bool m_js8PendingNeedsAutoReply = false;
    // P-62 no. 10: a stored message counts as delivered only when its transmission ended normally.
    int m_js8PendingDeliverId = -1;      // carried by the pending message or the one on air
    int m_js8PreparedDeliverId = -1;     // carried by the answer put into the message field (Manual TX) ...
    bool js8CarriesPreparedMessage(const QString &text) const;
    QString m_js8PreparedDeliverText;    // ... as long as its text is not changed
    struct ModeBandWidgets
    {
        QComboBox *band = nullptr;
        QLabel *status = nullptr;
    };
    QHash<QString, ModeBandWidgets> m_modeBandWidgets;   // list mode -> band selector (all modes but FT/JS8)
    // Stored-frequency list and frequency entry, on every mode page.  FT and
    // JS8 keep their own band selector; listMode/band return what applies.
    struct FrequencyPicker
    {
        QComboBox *stored = nullptr;
        QLineEdit *entry = nullptr;
        std::function<QString()> listMode;
        std::function<QString()> band;
        QString signature;   // list mode + band + list version the combo was filled for
    };
    QVector<FrequencyPicker> m_frequencyPickers;
    int m_frequencyListVersion = 0;
    QComboBox *m_cmbJs8Band = nullptr;
    QLabel *m_lblJs8BandStatus = nullptr;
    QWidget *m_js8FrequencySlot = nullptr;
    QCheckBox *m_chkJs8MultiDecode = nullptr;
    QGroupBox *m_grpJs8Auto = nullptr;       // disabled while Auto mode is off in Settings
    QLabel *m_lblJs8AutoModeOff = nullptr;
    QCheckBox *m_chkJs8Auto = nullptr;
    QCheckBox *m_chkJs8HbAck = nullptr;
    QCheckBox *m_chkJs8Relay = nullptr;
    QComboBox *m_cmbJs8HbInterval = nullptr;
    QComboBox *m_cmbJs8CqInterval = nullptr;
    QSpinBox *m_spinJs8Watchdog = nullptr;
    QLineEdit *m_editJs8Info = nullptr;
    QLineEdit *m_editJs8StatusText = nullptr;
    QPushButton *m_btnJs8Inbox = nullptr;
    QList<QPushButton *> m_js8MacroButtons;
    QTimer *m_js8Timer = nullptr;
    Js8CommandBuffer m_js8Commands;
    Js8Inbox m_js8Inbox;
    struct Js8QueuedTx
    {
        QString text;
        bool lowPriority = false;
        QString reason;
        int txHz = 0;
        qint64 queuedMs = 0;
        int deliverId = -1;  // stored message this answer carries
        int autoClass = 3;   // TX design 16.12.: JS8 stage needed (1 HB beacon, 2 reply to HB, 3 everything else)
    };
    QVector<Js8QueuedTx> m_js8TxQueue;
    QString m_js8LastTxText;
    QString m_js8LastTextTo;             // station it was for; empty or @group: for everybody
    qint64 m_js8AutoRetryMs = 0;
    // P-62 no. 4: callsigns are unauthenticated, so a limit per station is none for the transmitter as a whole.
    enum class Js8AutoGate { Send, Wait, TooLong };
    Js8AutoGate js8AutoGate(int periodSeconds, int frames, qint64 nowMs);
    QVector<QPair<qint64, qint64>> m_js8AutoTx;   // start and length (ms) of the automatic JS8 transmissions in the window
    bool m_js8AutoLimitLogged = false;
    qint64 m_js8NextHeartbeatMs = 0;
    qint64 m_js8NextCqMs = 0;
    qint64 m_js8LastOperatorMs = 0;
    bool m_js8WatchdogTripped = false;   // JS8 automation held: idle watchdog or SWR protection
    bool m_js8HeldBySwr = false;         // ... the reason was the SWR protection
    QSet<QString> m_js8SkipLogged;       // reasons already logged for an HB/CQ that was due and not sent
    QHash<QString, qint64> m_js8AllCallReplyMs;   // @ALLCALL/HB answers per station
    QHash<QString, QPair<qint64, int>> m_js8DirectedReplyBudget;   // window start, automatic directed answers

    using Ft8SequencerState = FtQsoSequencer::State;

    QWidget *m_pageFt8Settings = nullptr;
    QWidget *m_pageFt8Time = nullptr;
    QTableWidget *m_tableFt8Rx = nullptr;
    QTableWidget *m_tableFt8QsoHistory = nullptr;
    QPushButton *m_btnFt8ClearRx = nullptr;
    QCheckBox *m_chkFt8AutoScroll = nullptr;
    QToolButton *m_btnFt8DecodeFilter = nullptr;   // decode filter menu
    QAction *m_actFt8FilterCqEnd = nullptr;        // only CQ/RR73/73
    QAction *m_actFt8FilterWorked = nullptr;       // hide worked stations
    QSpinBox *m_spinFt8FilterWorkedDays = nullptr; // ... within N days, 0 = all
    QAction *m_actFt8FilterCountries = nullptr;    // hide DXCC countries (JTDX)
    QLabel *m_lblFt8FilterCountriesResolved = nullptr;
    // Country filter entries resolved to DXCC primary prefixes (R9 -> UA9);
    // cached per list text and country-data instance.
    QStringList hiddenCountryPrimaryPrefixes() const;
    QString describeCountryFilter(const QString &list, QStringList *unknown = nullptr) const;
    mutable QString m_hiddenCountryCacheKey;
    mutable const void *m_hiddenCountryCacheCty = nullptr;
    mutable QStringList m_hiddenCountryCache;
    QLineEdit *m_editFt8FilterCountries = nullptr; // ... cty.dat prefixes, comma separated
    QMenu *m_menuMode = nullptr, *m_menuDecode = nullptr, *m_menuStation = nullptr, *m_menuOperation = nullptr,
          *m_menuView = nullptr, *m_menuTools = nullptr;
    QToolButton *m_btnAutoMode = nullptr;           // always visible Auto mode switch (menu bar corner)
    QWidget *m_txStageCorner = nullptr;
    QComboBox *m_cmbTxStage = nullptr;
    QLabel *m_lblTxStageReason = nullptr;
    QString m_txStageComboKey;                  // mode|language the items were built for
    QString m_txStageReason;                    // why the stage went back to Manual TX
    int m_txStageOther = 0;                     // stage of JS8 / WSPR (FT uses m_autoPlanner)
    QString m_txStageLastMode;                  // mode of the last real mode change
    bool m_schedulerArmedByOperator = false;    // QSY plan WSPR beacons: plan switched on / WSPR Auto 1 chosen this session
    bool m_wsprBoxUserAction = false;           // the beacon box is being clicked by the operator
    bool m_schedulerBoxUserAction = false;      // the QSY plan box is being clicked by the operator
    qint64 m_schedulerKeepWsprBeaconUntilMs = 0; // B 17.12.: operator's WSPR beacon goes on into the next WSPR entry
    qint64 m_ftQsoWithoutTxSlotMs = 0;         // P-63: first slot in which the QSO had nothing planned
    bool m_ftQsoHeldForOperator = false;        // TX design rule 4: after CAT loss / unclear PTT only an operator gesture continues
    bool m_ftQsoHoldLogged = false;
    void holdFtQsoForOperator(const QString &why);   // drops armed/deferred FT plans, keeps the QSO
    void sendFt8TxRowFromUser(int row);         // double-click on Tx1..Tx6: send this message (operator gesture)
    QAction *m_actAutoMode = nullptr;
    QHash<QString, QAction *> m_menuActions;
    void rebuildMenuBar();
    void retranslateMenuBar();
    void setAutoModeEnabledFromUi(bool on);
    void syncAutoModeUi();
    QMenu *m_menuFilter = nullptr;                 // menu bar "Filter": block list + switches for all auto modes
    QAction *m_actFilterHideBlocked = nullptr, *m_actFilterKeepMine = nullptr, *m_actFilterAnswerCalls = nullptr;
    QString m_ftResendCall;                        // RR73 repeated for a partner who did not hear it
    int m_ftResendCount = 0;
    qint64 m_ftResendFirstMs = 0;
    QMenu *m_menuFt8FilterContinents = nullptr;    // hide continents (JTDX)
    QList<QAction *> m_actFt8FilterContinents;     // one per cty.dat continent code
    QTableWidget *m_tableFt8TxMessages = nullptr;
    QLineEdit *m_editFt8MyCall = nullptr;
    QLineEdit *m_editFt8MyGrid = nullptr;
    QLineEdit *m_editFt8DxCall = nullptr;
    QLineEdit *m_editFt8DxGrid = nullptr;
    QComboBox *m_cmbFt8Band = nullptr;
    QLabel *m_lblFt8BandStatus = nullptr;
    QSpinBox *m_spinFt8RxFreq = nullptr;
    QSpinBox *m_spinFt8TxFreq = nullptr;
    QLabel *m_lblFt8DecodeEngine = nullptr;
    QRadioButton *m_radioFt8TxFirst = nullptr;
    QRadioButton *m_radioFt8TxSecond = nullptr;
    QPushButton *m_btnFt8TxPeriod = nullptr;   // toggles TX I / TX II (the radios stay as hidden state)
    QWidget *m_grpFt8UtcClock = nullptr;
    Ft8SlotClockWidget *m_ft8SlotClock = nullptr;
    QTimer m_slotClockTimer;            // period clock for JS8, Q65, MSK144, WSPR
    void updateSlotModeClock();
    QLCDNumber *m_lcdFt8UtcClock = nullptr;
    QLabel *m_lblFt8WindowStatus = nullptr;
    QPushButton *m_btnFt8GenerateStd = nullptr;
    QComboBox *m_cmbFtCqTarget = nullptr;
    QLabel *m_lblFtCqTargetHint = nullptr;   // P-67: what differs for this destination; hidden without anything to say
    void commitFtCqTarget(const QString &text);   // typed destination: checked, kept in the list, used
    QString ftCqTargetHint() const;
    void updateFtCqTargetHint(const QString &refused = QString());
    QPushButton *m_btnFt8Rx = nullptr;
    QPushButton *m_btnFt8Tx = nullptr;
    QPushButton *m_btnFt8Stop = nullptr;
    QPushButton *m_btnFt8ClearDx = nullptr;   // abort the QSO, reset messages, next queued caller
    QCheckBox *m_chkWaterfallShowTx = nullptr;   // footer: own TX in the waterfall, per mode
    QPushButton *m_btnTune = nullptr;          // rig readout, all modes
    bool m_tuneTxRequested = false;            // next startImageTx() sends a carrier
    bool m_tuneTxRunning = false;
    QCheckBox *m_chkFt8AutoSeq = nullptr;
    QCheckBox *m_chkFt8CqRepeat = nullptr;
    QLabel *m_lblFt8CqTimeout = nullptr;
    QCheckBox *m_chkFt8AutoLog = nullptr;
    QCheckBox *m_chkFt8FullAutoQso = nullptr;     // model of Auto QSO (hidden); shown as m_btnFt8AutoQso
    QPushButton *m_btnFt8AutoQso = nullptr;   // hidden (replaced by the stage selector)
    M3::FtAutoPlanner m_autoPlanner;
    M3::FtAutoIdle m_autoIdle;
    QHash<QString, QDateTime> m_ftOperatorBlocks;   // Clear DX: no automatic QSO with this call until then
    QSpinBox *m_automodesIdleSpin = nullptr;
    QLineEdit *m_automodesWaitEdit = nullptr;
    QCheckBox *m_automodesWaitOnly = nullptr;
    QCheckBox *m_ftQueueWaitOnly = nullptr;
    bool m_ftQueueKeepsRestored = false;   // until then the saved kept stations are not overwritten
    bool m_ftQueueRestoreAllowed = false;  // set once the window and the last session (band, mode) are set up
    QDialog *m_automodesDialog = nullptr;
    QMenu *m_menuAutomodes = nullptr;
    QActionGroup *m_automodesStageGroup = nullptr;
    QLabel *m_automodesStatus = nullptr;
    QListWidget *m_automodesRecent = nullptr;
    QCheckBox *m_automodesAutoCheck = nullptr;
    QComboBox *m_automodesStageCombo = nullptr;
    QStringList m_recentTxOrigins;
    QComboBox *m_cmbAutoStage = nullptr;
    QSpinBox *m_spinAutoAlternate = nullptr;
    QSpinBox *m_spinAutoNoTarget = nullptr;
    QLabel *m_lblAutoStageStatus = nullptr;
    QString m_ftTxOriginHint;             // why the next FT transmission is scheduled (set by the caller, consumed once)
    QString m_lastFtTxOriginLine;
    qint64 m_lastFtTxOriginMs = 0;
    qint64 m_ft8StopLatchedSinceMs = 0;   // when STOP was pressed (the second click lifts it)
    bool m_autoStagePaused = false;       // STOP / mode or band change: select the stage again to continue
    bool m_autoPauseKeepsQueue = false;   // the running pause is the idle pause: the FT queue stays
    bool m_applyingAutoPhase = false;
    qint64 m_autoTickSlotUtcMs = 0;
    QCheckBox *m_chkFt8CallerQueue = nullptr;
    QLabel *m_lblFt8SessionQueue = nullptr;
    bool m_ft8AutoModeEnabled = false;  // Settings: Auto mode (Auto QSO) after the legal notice
    QString m_ftAutomationTraceId;
    QHash<QString, QPair<QJsonObject, qint64>> m_ftAutomationLastTrace;
    bool m_ft8OperatorStopLatched = false;
    // PSK Reporter: no spots for one mode period after a QSY (decodes of the old
    // band would get the new band's frequency).
    qint64 m_pskHoldUntilMs = 0;
    int m_pskSendReportCalls = 0;      // test hook: counts the "send now" calls
    int pskHoldMs() const;
    void notePskDialChange(double previousHz, double newHz);
    bool m_ft8ScrollPending = false;
    void scheduleFt8DecodeScroll();   // one scroll to the newest line per event-loop pass
    // Text of the columns of one decode row, prepared by handleFt8DecodeReady (FtDecodeTableUi.cpp).
    struct Ft8DecodeRowText {
        QString message;   // shown message (skull, watch icon, AP mark)
        QString callsign;
        QString locator;
        QString bearing;
        QString country;
        QString countryTooltip;
    };
    int findFt8DecodeTableRow(const Ft8RxDecoder::Decode &decode) const;   // same slot, message and frequency (±12 Hz)
    bool updateFt8DecodeTableRow(int row, const Ft8RxDecoder::Decode &decode, const Ft8DecodeRowText &text,
                                 bool presentationOnly);   // returns whether the row was a preview until now
    void appendFt8DecodeTableRow(const Ft8RxDecoder::Decode &decode, const Ft8DecodeRowText &text, bool presentationOnly);
    void trimFt8DecodeTable();   // at most 600 rows
    void refreshFt8DecodeRowsForCalls(const QSet<QString> &calls);   // restyle only the rows of these stations
    // "Hide worked stations" with a number of days: a hidden row shows again when its last QSO gets older than that.
    // One single-shot check at the earliest such moment (rows are not restyled for it).
    void armFt8WorkedExpiry(int row);
    void recheckFt8HiddenRows();
    bool m_ftCqResumeAfterQso = false;   // a CQ series was running when its reply became a QSO
    bool m_ft8SelectionOnly = false;
    QHash<QString, qint64> m_ft8AutoCqBusySlots;
    QTimer m_ft8FullAutoCqSelectionTimer;
    bool m_ft8DecodeBatchActive = false;
    qint64 m_ft8DecodeBatchSlotStartUtcMs = 0;
    QString m_ft8DecodeBatchPhase;
    QVector<Ft8RxDecoder::Decode> m_ft8PendingSequencerBatch;
    QVector<Ft8RxDecoder::Decode> m_ft8PendingDisplayBatch;
    QStringList m_ft8DeferredDecodeLogs;
    bool m_ft8UiBatchApplying = false;
    QString m_lastFtResourceAdjustment;
    QHash<QString, QDateTime> m_ft8AutoNoResponseCooldown;
    struct DoubleTx
    {
        bool valid = false;
        qint64 createdMs = 0;
        QString callA;                // the station that gets RR73
        QString combined;             // "A RR73; B <MYCALL> -nn"
        QString modeName;
        QString band;
        M3::FtQueueEntry partner;     // B, taken out of the queue for this transmission
        QString report;               // the report B gets, "-12"
        QString plainReportMessage;   // "B MYCALL -12": what is repeated if B does not answer
    } m_doubleTx;
    // The other direction: my QSO with B is at the report and A (a paused QSO that has my report) sends R-report:
    // "A RR73; B <MYCALL> -nn" finishes A and keeps B going (see planReverseDoubleMessage).
    struct ReverseDoubleTx
    {
        bool valid = false;
        qint64 createdMs = 0;
        QString callA;                // the station that gets RR73 (finished with it)
        QString callB;                // my current partner, who gets his report again
        QString plainReportMessage;   // "B MYCALL -13": the transmission that is replaced
        QString combined;             // "A RR73; B <MYCALL> -14"
        QString reportReceivedA;      // A's R-report, for the log
        QString modeName;
        QString band;
    } m_reverseDoubleTx;
    Ft8RxDecoder::Decode m_ftPartnerDecode;      // the partner's message the QSO acted on last ...
    QString m_ftPartnerDecodeCall;               // ... and his call
    M3::FtWorkQueue m_workQueue;                 // callers, Auto CQs and the operator's picks: one queue
    M3::FtQueueEntry m_activeQueueEntry;          // the entry the running QSO was started from (no-reply handling)
    bool m_haveActiveQueueEntry = false;
    qint64 m_ftLastOwnTxMs = 0;                       // last keyed FT message (not Tune)
    bool m_ftServingSolicitedCaller = false;          // the queue is activating a caller of my activity
    QHash<QString, qint64> m_ftCallerRefusalLogged;   // call|reason -> when it was written to the log
    struct Ft8RReportQso
    {
        FtQsoSession session;      // state when our R-report went out
        QDateTime rReportSentUtc;
    };
    QHash<QString, Ft8RReportQso> m_ft8RReportQsos;   // by normalized call
    struct Ft8LateFinal
    {
        FtQsoSession session;
        Ft8RxDecoder::Decode decode;   // the late RR73
        QDateTime receivedUtc;
    };
    QVector<Ft8LateFinal> m_ft8LateFinals;
    // QSOs that were given up without a reply (no-response limit). A message of the partner that
    // is decoded later continues the QSO (see resumePausedFt8Qso); kept for 15 minutes.
    struct Ft8PausedQso
    {
        QString call;
        QString grid;
        int audioHz = 0;
        QString reportSent;
        QString reportReceived;
        FtQsoSession::State state = FtQsoSession::State::Idle;
        QDateTime startUtc;
        QDateTime pausedUtc;
        bool autoTx = false;   // was Auto mode transmitting for it? (a manual QSO may resume without Auto mode)
        bool operatorStarted = false;   // started by hand: it goes on when Auto mode is switched off
    };
    QHash<QString, Ft8PausedQso> m_ft8PausedQsos;   // by normalized call
    Ft8PausedQso m_reverseDoublePausedA;   // A's paused QSO, given back when the transmission does not happen
    QPushButton *m_btnFt8CallerList = nullptr;
    QCheckBox *m_chkFtCqQueue = nullptr;
    QTimer m_ftCqWorkListTimer;
    // P-34: at each slot boundary, the read-only CAT split preparation for a CQ start that Auto may decide later.
    QTimer m_ftEarlyCatTimer;
    void scheduleFtEarlyCatPrep();
    void ftEarlyCatPrepTick();
    QDialog *m_ftCqDialog = nullptr;
    QTableWidget *m_ftCqTable = nullptr;
    QPushButton *m_btnFtCqAdd = nullptr, *m_btnFtCqList = nullptr, *m_btnFtCqRun = nullptr;
    int m_ftSessionQsoCount = 0;
    QString m_ftCallerQueueMode;
    QWidget *m_tabBandScheduler = nullptr;
    QWidget *m_tabDspSettings = nullptr;
    QLabel *m_lblDspMode = nullptr;
    QGroupBox *m_grpDspCore = nullptr;
    QGroupBox *m_grpDspRtty = nullptr;
    QGroupBox *m_grpDspBpsk = nullptr;
    QGroupBox *m_grpDspImage = nullptr;
    QCheckBox *m_chkDspSoftwareAgc = nullptr;
    QCheckBox *m_chkDspNoiseReduction = nullptr;
    QCheckBox *m_chkDspAdaptiveLineEnhancer = nullptr;
    QCheckBox *m_chkDspBpskCoherentTracking = nullptr;
    QCheckBox *m_chkDspImageWaveletDenoise = nullptr;
    QWidget *m_tabFtDecodeDiagnostics = nullptr;
    QLabel *m_lblBandSchedulerMode = nullptr;
    QCheckBox *m_chkBandSchedulerEnabled = nullptr;
    QPushButton *m_btnBandSchedulerSettings = nullptr;
    QLabel *m_lblBandSchedulerHint = nullptr;
    QTimer m_bandSchedulerTimer;
    QHash<QString, QList<QCheckBox *>> m_dspNoiseReductionChecks;
    QHash<QString, QList<QCheckBox *>> m_dspAgcChecks;
    QSet<QString> m_bandSchedulerTriggeredKeys;
    bool m_hasPendingScheduledQsy = false;
    ScheduledQsyEntry m_pendingScheduledQsy;
    QString m_pendingScheduledQsyReason;
    QCheckBox *m_chkFt8HoldTxFreq = nullptr;
    QComboBox *m_cmbFt8TxStrategy = nullptr;
    QCheckBox *m_chkFt8DeepDecode = nullptr;
    QCheckBox *m_chkFt8DspPlusDecode = nullptr;
    QComboBox *m_cmbFtLiveDecodeDepth = nullptr;
    QPushButton *m_btnFt8AnalyzeWav = nullptr;
    QPushButton *m_btnFtDecodeAnalyzeWav = nullptr;
    QSpinBox *m_spinFt8CqTimeoutMin = nullptr;
    QSpinBox *m_spinFt8NoResponseLimit = nullptr;
    QSpinBox *m_spinFt8CqResumeWait = nullptr;      // wait slots before CQ continues after an unanswered QSO
    QLabel *m_lblFt8NoResponseLimit = nullptr;
    QLabel *m_lblFt8TxBanner = nullptr;
    QLabel *m_lblFt8LastSnr = nullptr;
    QLabel *m_lblFt8TxReport = nullptr;
    QGroupBox *m_grpFt8DecodePerformance = nullptr;
    QLabel *m_lblFt8DecodePerformance = nullptr;
    QsoMapWidget *m_ftQsoMapWidget = nullptr;
    QVector<QsoMapWidget *> m_qsoMapWidgets;
    Ft8RxDecoder::PerfStats m_lastFt8PerfStats;
    bool m_haveFt8PerfStats = false;
    QVector<double> m_ft8RecentLiveDecodeMs;
    qint64 m_ftSlowDecodeWarnedMs = 0;   // last "live decode slow" warning
    QVector<QString> m_ft8RecentLiveDecodeSlots;
    QString m_ft8RecentLiveDecodeModeName;

    // 0.5.78: FT display-path diagnostics.  These counters are
    // deliberately UI-only; they do not affect decoder, LDPC, CRC,
    // duplicate decisions or the sequencer.  They exist to prove whether a
    // CRC-valid FT4/FT8 decode reached the visible tables.
    QString m_ftDisplayDiagSlotKey;
    int m_ftDisplayDiagDecodeSignals = 0;
    int m_ftDisplayDiagRowsInserted = 0;
    int m_ftDisplayDiagRowsUpdated = 0;
    int m_ftDisplayDiagBlacklisted = 0;
    int m_ftDisplayDiagRowsBefore = 0;
    int m_ftDisplayDiagRowsAfter = 0;

    QVector<double> m_ft8RecentDtSeconds;

    void retireFtBandHistory(const QString &previousBand, const QString &newBand);
    void discardFtSlotsAfterChange(const QString &reason, qint64 settleMs);
    static void styleOldFtBandRow(QTableWidget *table, int row);
    static constexpr int kFtOtherBandRole = Qt::UserRole + 441;
    QString m_lastFt8RxTableUtc;
    QString m_ftHistoryBand;
    qint64 m_ftHistoryBandChangedUtcMs = 0;
    bool m_ft8PendingFilterRecheckQueued = false;
    QString m_waterfallHistoryMode;   // mode whose waterfall history is on screen
    bool m_ft8NtpSynced = false;
    double m_ft8NtpOffsetMs = 0.0;
    double m_ft8NtpRttMs = 0.0;
    int m_ft8NtpServers = 0;
    QString m_ft8NtpStatusText = QStringLiteral("NTP: starting");
    QDateTime m_ft8NtpLastSyncUtc;
    QGroupBox *m_grpWaterfallDisplay = nullptr;
    QSlider *m_sliderWaterfallScale = nullptr;
    QLabel *m_lblWaterfallScale = nullptr;
    QComboBox *m_cmbWaterfallPalette = nullptr;
    QLabel *m_lblVuMeterDb = nullptr;
    LedVuMeterWidget *m_ledVuMeter = nullptr;
    QGroupBox *m_grpRigStatus = nullptr;
    QLabel *m_lblRigCatStatus = nullptr;
    QLabel *m_lblRigFrequency = nullptr;
    QLabel *m_lblRigPttStatus = nullptr;
    QWidget *m_rigModeRow = nullptr;        // RX mode / filter row under the rig readout (Frequency area)
    QLabel *m_lblRigRxMode = nullptr;
    // U-019: a lost CAT link is shown permanently in the status bar and pauses Auto until the operator resumes.
    QLabel *m_lblCatLinkLost = nullptr;
    QLabel *m_lblPttUnconfirmed = nullptr;   // U-030: the rig may still transmit
    bool m_autoPausedByCatLoss = false;
    void handleCatLinkLost(const QString &reason);
    void handleCatLinkRestored();
    void handleCatLinkWatchEnded();
    void handlePttReleaseUnconfirmed(const QString &reason);
    void handlePttReleaseRecovered(bool splitRestored);
    QGroupBox *m_grpRigReadout = nullptr;
    QWidget *m_rigReadoutWidget = nullptr;   // moved between the FT "Frequency" row and m_grpRigReadout
    QWidget *m_ftFrequencySlot = nullptr;
    WavelogClient *m_wavelog = nullptr;
    QTimer *m_wavelogRadioTimer = nullptr;
    qint64 m_wavelogRadioSentHz = 0;
    QString m_wavelogRadioSentMode;
    double m_wavelogRadioSentWatts = -2.0;
    qint64 m_wavelogRadioSentMs = 0;
    bool m_wavelogRadioErrorLogged = false;
    QLCDNumber *m_lcdRigReadoutFrequency = nullptr;
    QLabel *m_lblRigReadoutPower = nullptr;
    QLabel *m_lblRigReadoutSwr = nullptr;
    QLabel *m_lblRigReadoutAlc = nullptr;
    bool m_rigTxMeterActive = false;
    double m_rigTxWatts = -1.0;
    double m_rigTxSwr = -1.0;
    double m_rigTxAlc = -1.0;
    FtSlotScheduler *m_ftSlotScheduler = nullptr;
    QThread *m_ftSlotThread = nullptr;
    bool m_ft8PendingTxArmed = false;
    QString m_ft8PendingTxToken;
    quint64 m_ft8TxArmGeneration = 0;
    bool m_ft8AudioStartRequested = false;
    int m_ft8TxStartFailureCount = 0;
    qint64 m_ft8LastAttemptedSlotBoundaryUtcMs = 0;
    bool m_pendingFt8PttPrearmed = false;
    bool m_pendingFt8PttKeyed = false;
    bool m_ftSplitPreparedForTx = false;
    int m_ftSplitPreparedShiftHz = 0;    // CAT dial shift of that preparation (Fake It / Rig)
    int m_ft8ArmedLogicalTxHz = -1;      // TX marker the armed FT waveform was built for
    bool m_ftSplitRestoreFailed = false;
    bool m_pttKeyedViaRigController = false;   // P audit 14.12.: PTT ON went through the rig controller; OFF goes the same way
    std::unique_ptr<TxModulator> m_pendingFt8PreparedModulator;
    class WeakSignalTxPreparer *m_txWaveformPreparer = nullptr;
    FtTxPlan m_pendingFt8TxPlan;
    bool m_hasDeferredFt8TxPlan = false;
    FtTxPlan m_deferredFt8TxPlan;
    FtQsoSession m_ftSession;
    QString m_lastCompletedFt8Call;
    QDateTime m_lastCompletedFt8Utc;
    QString m_lastCompletedFt8Reason;
    struct Ft8AudioActivity
    {
        int frequencyHz = 0;
        qint64 slotStartUtcMs = 0;
        QDateTime heardUtc;
        QString call;
    };
    QVector<Ft8AudioActivity> m_ft8RecentAudioActivity;
    FtStandardMessageSet m_ftStandardMessages;
    double m_lastRigFrequencyHz = 0.0;
    double m_manualDialHz = 0.0;            // without CAT: entered, 0 = not confirmed (no TX)
    QString m_txBandOverride;               // receive-only band the operator confirmed TX on
    mutable QString m_autoTxBlockLoggedKey;
    mutable bool m_autoTxNoFrequencyCheckPending = false;   // U-028: "no frequency" logged only when it lasts
    QString m_schedulerWsprTxBand;          // QSY plan entry allowed to send WSPR beacons
    bool m_schedulerWsprTxHeldBySwr = false;  // no plan beacon after an SWR abort until the operator starts Auto or the plan again
    bool m_schedulerWsprTxDeclined = false; // the operator ended the beacon of the active plan entry
    QString m_schedulerWsprTxEntryTime;
    bool m_schedulerWsprTxRefusalLogged = false;
    bool m_schedulerStartupChecked = false;
    QWidget *m_manualFrequencyWidget = nullptr;
    QLineEdit *m_editManualFrequency = nullptr;
    QLabel *m_lblManualFrequencyState = nullptr;
    QuickButtonBar *m_quickBandRow = nullptr;   // below the menu bar: preferred modes left, preferred bands right
    QMap<QString, QToolButton *> m_quickModeButtons;   // mode name -> button
    QMap<QString, QToolButton *> m_quickBandButtons;
    double m_rigTuneTargetHz = 0.0;       // frequency shown while a readout QSY is on its way
    qint64 m_rigTuneHoldUntilMs = 0;
    QString m_bandWheelTarget;            // Ctrl + mouse wheel: band chosen, QSY after a short pause
    QTimer *m_bandWheelTimer = nullptr;
    qint64 m_bandWheelLastStepMs = 0;
    QString m_bandWheelSentBand;          // band last commanded by Ctrl+wheel (until the readback follows)
    qint64 m_bandWheelSentMs = 0;
    void stepBandByWheel(int notches);
    int m_rigDigitPower = -1;             // selected readout digit (click), -1 = none
    QWidget *m_rigDigitOverlay = nullptr; // frame around the selected digit
    QToolButton *m_btnRigDigitUp = nullptr, *m_btnRigDigitDown = nullptr;
    QTimer *m_rigTuneTimer = nullptr;
    QDoubleSpinBox *m_spinTxLevel = nullptr;  // TX level in dB, see audio/TxLevel.h
    bool m_txLevelTune = false;               // the control shows and sets the Tune level
    QTimer m_txLevelSaveTimer;                // spin box steps are saved once they settle
    bool m_lastRigPttOn = false;
    double m_lastRxDialHz = 0.0;              // dial while receiving (not the split-shifted TX dial)
    class PskReporter *m_pskReporter = nullptr;
    QHash<QString, TextCallSpotter> m_textCallSpotters;   // RTTY/PSK/MFSK/CW A/B
    mm::CatRotatorController *m_catRotatorController = nullptr;
    QWidget *m_tabCatRotator = nullptr;
    mm::CatRotatorPanel *m_catRotatorSidePanel = nullptr;

    // QSO signal peak tracking is deliberately discrete and rate-limited. It
    // shares the mathematical optimiser with Radio Telescope but has separate
    // state and a signal-centred RX metric; no telescope noise tile is reused.
    mm::RotatorPeakSearch::Session m_qsoPeakSearchSession;
    bool m_qsoPeakSearchActive = false;
    bool m_qsoPeakProbeSettled = false;
    qint64 m_qsoPeakSettleUntilMs = 0;
    qint64 m_qsoPeakDwellUntilMs = 0;
    qint64 m_qsoPeakProbeCommandMs = 0;
    qint64 m_qsoPeakLastCompletedMs = 0;
    bool m_qsoPeakReturnAfterTx = false;
    QVector<double> m_qsoPeakDwellMetricsDb;
    QString m_qsoPeakTargetKey;
    QString m_qsoPeakCorrectionKey;
    double m_qsoPeakTheoreticalAzDeg = 0.0;
    double m_qsoPeakTheoreticalElDeg = 0.0;
    double m_qsoPeakCorrectionAzDeg = 0.0;
    double m_qsoPeakCorrectionElDeg = 0.0;
    bool m_qsoPeakCorrectionValid = false;
    double m_qsoPeakLatestMetricDb = -99.0;
    bool m_qsoPeakLatestMetricValid = false;
    qint64 m_qsoPeakLatestMetricMs = 0;
    qint64 m_qsoPeakLastMetricConsumedMs = 0;
    qint64 m_qsoPeakLastControlTickMs = 0;
    bool m_qsoPeakMetricWorkerEnabled = false;
    int m_qsoPeakMetricWorkerLowHz = 0;
    int m_qsoPeakMetricWorkerHighHz = 0;

    struct Ft8WaterfallCallout
    {
        int frequencyHz = 0;   // base tone, as in the decode line
        QString call;          // one callout per station: a new one replaces it
        QString label;
        QColor color;
        QDateTime heardUtc;
        int durationMs = 0;
        bool directReplyToMe = false;
        bool blacklisted = false;
    };
    QVector<Ft8WaterfallCallout> m_ft8WaterfallCallouts;
    QVector<SkimmerSpot> m_rttySkimmerSpots;
    // RTTY signal browser (RttyBrowserUi.cpp): one row per skimmer channel.
    struct RttyBrowserRow {
        quint64 id = 0;
        double frequencyHz = 0.0, markHz = 0.0, spaceHz = 0.0;
        QString text, cqCall;
        qint64 lastSeenMs = 0;
    };
    QHash<quint64, RttyBrowserRow> m_rttyBrowserRows;
    QTableWidget *m_tableRttyBrowser = nullptr;
    QLabel *m_lblRttyBrowser = nullptr;
    QTimer m_rttyBrowserTimer;
    void setupRttyBrowser();
    void updateRttyBrowser(const QVector<SkimmerSpot> &spots);
    void renderRttyBrowser();
    void tuneRttyToSignal(double markHz, double spaceHz);
    QString m_rttyWaterfallLiveText;

    QImage m_txSourceImage;
    QImage m_txPreparedImage;
    QString m_txImageFileName;
    QString m_txImageOwnerMode;
    bool m_returnToRxAfterTx = false;
    bool m_txFinishedNaturally = false;
    bool m_currentTxIsTextMode = false;
    bool m_preserveTextTerminalOnNextRx = false;
    // CW/RTTY contest turnaround: after our own TX, keep the learned decoder
    // state and resume capture immediately instead of performing a cold RX start.
    bool m_fastResumeCwRttyRxPending = false;
    QString m_fastResumeCwRttyMode;
    QTimer m_nativeWeakSignalTxTimer;
    bool m_nativeWeakSignalTxPending = false;
    bool m_nativeWeakSignalTxBoundaryStart = false;
    QString m_nativeWeakSignalTxMode;
    qint64 m_nativeWeakSignalTxBoundaryUtcMs = 0;
    std::unique_ptr<TxModulator> m_nativeWeakSignalPreparedModulator;
    quint64 m_nativeTxPreparationGeneration = 0;
    QPlainTextEdit *m_activeTextTxEditor = nullptr;
    int m_activeTextTxLength = 0;
    int m_textTxHighlightedChars = -1;

    bool m_rxRunning = false;
    bool m_rxStartPending = false;
    bool m_rxStopPending = false;
    quint64 m_audioInputRequest = 0;
    std::function<void()> m_audioStopCompletion;
    QWidget *m_tabQrz = nullptr;
    int m_lastSideTabIndex = -1;
    QWidget *m_sideTransportBar = nullptr;       // RX/TX/level bar in the fixed side header
    QWidget *m_tabModeSetup = nullptr;           // "Parameters" side tab
    QStackedWidget *m_stkModeSetup = nullptr;    // one page per mode page
    QHash<QWidget *, QWidget *> m_modeSetupPages; // mode page -> parameters page (nullptr: none)                // for skipping hidden side tabs
    QGroupBox *m_grpFrequencyHeader = nullptr;  // Frequency area above the side tabs (all modes)
    // P-31: stored frequencies and free entry fold away under "Details" (state kept in UI/frequencyDetails).
    QToolButton *m_btnFrequencyDetails = nullptr;
    QList<QPointer<QWidget>> m_frequencyDetailWidgets;
    bool m_frequencyDetailsShown = false;
    // P-31: optional compact layout (View menu, UI/compactLayout): the same areas, denser.
    QAction *m_actCompactLayout = nullptr;
    bool m_compactLayout = false;
    QFont m_regularFont;
    bool m_txAudioConfirmed = false;   // TX audio playback confirmed by the output (P-31 red TX button)
    QWidget *m_frequencyReadoutSlot = nullptr;  // CAT readout inside it
    QStackedWidget *m_stkFrequency = nullptr;
    QHash<QString, QWidget *> m_frequencyPages; // "FT", "JS8", list mode, "" (Radio Telescope)
    QrzLookupPanel *m_qrzLookupPanel = nullptr;
    bool m_txRunning = false;
    bool m_offlineAnalysisActive = false;
    AsyncCatCommand *m_catCommand = nullptr;
    bool m_txPreparationPending = false;
    // UTC ms after which a queued CAT PTT-on of the prepared FT slot must not key
    // any more (the slot is lost); 0 = no deadline (Tune, other modes).
    quint64 m_txRequestGeneration = 0;
    void requestRigPtt(bool enabled, std::function<void(bool)> completion, double authorizedDial = 0.0,
                       qint64 latestKeyUtcMs = 0);
    RxDecoderWorker *m_rxDecoderWorker = nullptr;
    QThread *m_rxDecoderThread = nullptr;
    bool m_rxConfigPending = false;
    void scheduleLiveRxConfig();
    void syncLiveRxConfig();
    DspConditioner::Config decoderConditionerConfig() const;
    template<class T, class Method, class... Args>
    void invokeRxDecoder(T *target, Method method, Args... args) {
        m_rxDecoderWorker->command(target,method,m_offlineAnalysisActive,std::move(args)...);
        scheduleLiveRxConfig();
    }
    qint64 m_lastRxDispatcherDropLogUtcMs = 0;

    QString m_pendingModeName;
    bool m_pendingModeRestartRx = false;

    QString m_lastRttyDecodedText;
    QString m_lastBpsk31DecodedText;
    bool m_rttyPendingRxLineBreak = false;
    bool m_bpsk31PendingRxLineBreak = false;
    bool m_mfskPendingRxLineBreak = false;

    QSerialPort m_pttSerial;
    bool m_directPttUsesDtr = false;
    bool m_directPttReleaseFailed = false;
    bool m_pttMarkerRead = false;   // P-62: the marker of the last session counts once, at the first CAT setup
    bool m_directPttBlockLogged = false;
    QString m_directPttPortName;   // the port keyed last (as configured), for a retried release
    QTimer m_pttTestTimer;
    QTimer m_terminalHighlightTimer;
    QSet<QPlainTextEdit *> m_pendingTerminalHighlights;
    QThread *m_logbookIndexThread = nullptr;
    LogbookIndexWorker *m_logbookIndexWorker = nullptr;
    FtLogbookLookup m_ftLogbookLookup;
    QHash<QString, QVector<Ft8RxDecoder::Decode>> m_ftPendingAutoQsoByKey;
    bool m_ftHighlightRefreshPending = false;
    QSet<QString> m_ftHighlightRefreshCalls;   // stations whose logbook answer arrived, restyled together
    qint64 m_ft8WorkedExpiryAtMs = 0;           // armed check of the worked filter, 0 = none
    quint64 m_ft8WorkedExpiryGeneration = 0;
    QThread *m_textAssistThread = nullptr;
    TextAssistWorker *m_textAssistWorker = nullptr;
    quint64 m_textAssistRequestCounter = 0;
    QHash<QPlainTextEdit *, quint64> m_textAssistLatestRequest;
    QHash<QPlainTextEdit *, quint64> m_textTerminalGeneration;
    QHash<quint64, QPointer<QPlainTextEdit>> m_textAssistPendingTerminal;
    QHash<quint64, quint64> m_textAssistPendingGeneration;
    QHash<quint64, int> m_textAssistPendingScanStart;
    QHash<quint64, int> m_textAssistPendingScanEnd;
    QHash<quint64, QVariantList> m_textAssistPendingAnnotations;
    QHash<quint64, QVariantMap> m_textAssistPendingContest;
    QHash<quint64, QVariantList> m_textAssistPendingHeard;
    QHash<quint64, bool> m_textAssistPendingContestScoped;
    QHash<quint64, QString> m_textAssistPendingBand;
    QHash<quint64, QString> m_textAssistPendingPeriod;
};

#endif // MAINWINDOW_H
