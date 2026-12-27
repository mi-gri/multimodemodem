#ifndef APPSETTINGS_H
#define APPSETTINGS_H

#include "../utils/UiThemeKeys.h"
#include "../runtime/LogLevel.h"

#include <QHash>
#include <QMap>
#include <QDateTime>
#include <QString>
#include <QVector>
#include <QStringList>

/**
 * @brief Stores persistent MultiModeModem user settings.
 *
 * Purpose:
 * - Keep audio input/output device selections.
 * - Keep PTT serial port selection.
 * - Keep current WeatherFax parameters and synchronization preference.
 * - Save and load values from settings.m3cfg.
 */
class AppSettings
{
public:
    M3::LogLevel programLogLevel = M3::LogLevel::Info;
    M3::LogLevel runLogLevel = M3::LogLevel::Detail;
    // Country file (cty.csv): optional weekly check on country-files.com.
    bool ctyWeeklyUpdate = false;
    bool logTechnicalComment = false;   // FT auto-log: write RX/TX audio frequency and last message into the ADIF comment
    QDateTime ctyLastCheckUtc;
    QString sessionDiagnosticsFolder;
    QString qrzUsername;
    QString qrzPassword; // Local profile; never included in diagnostics or URLs.
    /**
     * @brief Returns the full settings file path.
     */
    static QString settingsFilePath();

    /**
     * @brief Loads settings from disk.
     */
    void load(const QString &path = QString());   // empty: settingsFilePath()

    /**
     * @brief Saves settings to disk.
     */
    bool save(const QString &path = QString()) const;
    void enforceProfile();   // what --cb / --emcomm fix whatever is stored or chosen (P-51)

public:
    QString audioInputName = "default";
    QString audioOutputName = "default";
    QString pttPortName;
    // PTT method: none, serial_rts, serial_dtr, cat_hamlib.
    QString pttMethod = "none";
    bool pttReleasePending = false;   // U-030: PTT OFF unconfirmed when the program last stopped; released at CAT connect
    int audioSampleRate = 48000;
    QString logbookFilePath;
    bool logbookStrikeWorkedCalls = true;
    // Optional WSJT-X/JTDX-compatible UDP Logged ADIF broadcast.  Local ADIF
    // persistence remains authoritative; UDP is sent only after a successful append.
    bool logbookUdpEnabled = false;
    QString logbookUdpServer = "127.0.0.1";
    int logbookUdpPort = 2237;
    bool pskReporterAmateurOnly = true; // off: CB callsigns heard in JS8 on 11 m are reported too (B 22.12.)
    bool pskReporterEnabled = false;   // spot received FT8/FT4 stations to pskreporter.info
    // Direct upload to Wavelog / Cloudlog (HTTP API, like WaveLogGate).
    bool wavelogEnabled = false;
    QString wavelogUrl;                 // e.g. https://log.example.com/index.php
    QString wavelogApiKey;              // never written to diagnostics
    QString wavelogStationId;           // station_profile_id
    bool wavelogAllowInsecureHttp = false; // operator accepted plain http to a public host
    bool wavelogRadioEnabled = false;   // publish CAT frequency/mode/power
    QString wavelogRadioName = "MultiModeModem";
    int logbookUdpTextFormat = 0; // 0 bundle, 1 type 5, 2 type 12
    bool logbookVisibleFieldsConfigured = false;
    QStringList logbookVisibleFields;
    int waterfallColorScalePercent = 80;
    QString waterfallPalette = "m3";
    int waterfallMaxHz = 3000;          // upper edge of the waterfall (3000..5000 Hz, rig passband)
    // Waterfall time per row per mode key (FT8, FT4, JS8, Q65, MSK144, WSPR,
    // RTTY, PSK, MFSK, CW, HELL, SSTV, WEFAX, RT); 0 = one row per FFT step
    // (about 43 ms at 48 kHz).  FT8 mirrors ftWaterfallRowMs.
    QMap<QString, int> waterfallRowMs;
    static QStringList waterfallModeKeys();   // short mode keys in the order of all mode lists
    static QString modeKeyLabel(const QString &modeKey);
    int waterfallRowMsFor(const QString &modeKey) const;
    // Own TX signal in the waterfall, per mode (clean, fixed range). Default
    // on, off for FT8/FT4 where the slot-long TX row is more in the way.
    QMap<QString, bool> waterfallShowTx;
    bool waterfallShowTxFor(const QString &modeKey) const;
    // Global UI appearance. Theme names are stable keys, not translated labels:
    QString uiTheme = M3Ui::defaultUiThemeKey();
    bool uiUseThemeFont = true;
    QString uiFontFamily;
    int uiFontPointSize = 10;
    QString decodeTableFontFamily; // Empty = inherit global/application UI font.
    QString decodeTablePreset = "normal"; // custom, compact, normal, large, low_vision.
    int decodeTableFontPointSize = 9;
    int decodeTableRowHeightPx = 20;
    double audioRxClockPpm = 0.0;
    double audioTxClockPpm = 0.0;
    // TX level (audio/TxLevel.h): tenths of a dB, 0..450 = -45.0..0.0 dB. The last
    // level set, plus the level remembered per "<band>_<mode>" for TX and per band for Tune.
    int txLevelUnits = 450;
    QHash<QString, int> txLevelByBandMode;
    QHash<QString, int> tuneLevelByBand;

    bool hamlibCatEnabled = false;
    bool hamlibPttEnabled = false;
    int hamlibRigModel = 1;
    // Runtime rig path passed to Hamlib, rigctld/flrig, or HRD TCP. It is
    // derived from TCP address if set, otherwise from the serial path, but the
    // two UI fields are persisted separately so reopening the dialog does not
    // lose either value.
    QString hamlibRigPath;
    QString hamlibSerialPath;
    QString hamlibTcpAddress;
    int hamlibBaudRate = 38400;
    // WSJT-X style serial options. 0/default leaves Hamlib backend defaults untouched.
    int hamlibDataBits = 0; // 0, 7, 8
    int hamlibStopBits = 0; // 0, 1, 2
    // default, none, xonxoff, hardware
    QString hamlibHandshake = "default";
    // unchanged, on, off. Applied only when explicitly selected.
    QString hamlibForceDtr = "unchanged";
    QString hamlibForceRts = "unchanged";
    int hamlibPollIntervalMs = 1000;
    // WSJT-X-like TX rig mode policy: default, usb, data_pkt.
    QString hamlibTxAudioRoute = "default";
    // FT4/FT8 split policy: none, rig (real RX/TX VFO split), fake_it (single-VFO CAT retune).
    QString hamlibSplitOperation = "none";
    // WSJT-X-like transmit audio source hint for CAT PTT: rear_data or front_mic.
    QString hamlibTransmitAudioSource = "rear_data";

    // Master switch of the QSY plan. schedulerQsyEnabledModes is the older
    // per-mode switch, read once to migrate (any enabled mode -> enabled).
    bool schedulerEnabled = false;
    QStringList schedulerQsyEnabledModes;
    QString schedulerQsyPlanJson;

    // Bands (Settings > Bands). Until the page was saved once
    // (bandsConfigured), every amateur band counts as TX-allowed so existing
    // stations keep working; afterwards only txBands may transmit without a
    // confirmation, and automatic TX never runs elsewhere.
    bool bandsConfigured = false;
    QStringList txBands;         // "80m", "2m" ... (M3StandardFrequencies::allBands names)
    QStringList preferredBands;  // quick-select row and top of band lists
    QStringList preferredModes;  // mode buttons in the quick-select row (waterfallModeKeys())

    int weatherFaxLpm = 120;
    int weatherFaxBlackHz = 1500;
    int weatherFaxWhiteHz = 2300;
    bool weatherFaxAutoStartPhasing = true;
    bool weatherFaxAutoToneTracking = true;
    bool weatherFaxInputBandpass = true;
    bool weatherFaxAutoSlantCorrection = false;
    double weatherFaxManualSlantPpm = 0.0;

    QString weatherFaxLinePreset = "DWD_PINNEBERG";
    int weatherFaxImageLines = 8000;
    bool weatherFaxAutoSave = false;
    QString weatherFaxOutputFolder;
    bool weatherFaxEndOfSignal = true;
    int weatherFaxEndOfSignalTimeoutSec = 20;
    bool weatherFaxNoiseReductionEnabled = false;
    bool weatherFaxAgcEnabled = false;
    bool weatherFaxWaveletDenoiseEnabled = false;

    QString sstvMode = "Martin M1";
    bool sstvAutoSync = true;
    bool sstvAutoVis = true;
    bool sstvAutoSave = false;
    QString sstvOutputFolder;
    int sstvHorizontalShiftPixels = 0;
    int sstvRedShiftPixels = 0;
    int sstvBlueShiftPixels = 0;
    bool sstvNoiseReductionEnabled = false;
    bool sstvAgcEnabled = false;
    bool sstvWaveletDenoiseEnabled = false;

    QString rttyPreset = "45.45 / 170 / high tones";
    double rttyBaudRate = 45.45;
    int rttyShiftHz = 170;
    int rttyMarkHz = 2125;
    bool rttyReverse = false;
    bool rttyNarrowFilterEnabled = true;
    bool rttyAfcEnabled = true;
    int rttyAfcRangeHz = 20;
    bool rttyNoiseReductionEnabled = false;
    // RTTY Baudot slicers often work worse with a broad audio AGC because it
    // changes Mark/Space balance during QSB. Keep it opt-in.
    bool rttyAgcEnabled = false;
    bool rttyAdaptiveLineEnhancerEnabled = false;
    bool rttyMultiDecodeEnabled = false;
    bool rttySkimmerCqOnly = false;
    bool rttyWaterfallTextOverlayEnabled = false;
    int rttyMaxParallelDecoders = 12;

    QString bpsk31Variant = "BPSK31";
    int bpsk31ToneHz = 1000;
    bool bpsk31AfcEnabled = true;
    int bpsk31AfcRangeHz = 20;
    bool bpsk31InvertBits = false;
    bool bpsk31NoiseReductionEnabled = false;
    bool bpsk31AgcEnabled = true;
    bool bpsk31CoherentTrackingEnabled = true;

    QString mfskVariant = "MFSK16";
    int mfskCenterHz = 1000;
    int jttyToneHz = 1500;     // JTTY: lowest tone of the RX focus
    int jttyTxToneHz = 1500;   // JTTY: lowest tone of the own signal
    bool mfskAfcEnabled = false;
    int mfskAfcRangeHz = 50;
    bool mfskNoiseReductionEnabled = false;
    bool mfskAgcEnabled = true;

    int cwToneHz = 1000;
    QString cwDecodeEngine = "native"; // native (R12) or neural_search (R13); selected RX A/B only.
    int cwTxToneHz = 1000;
    int cwSecondaryToneHz = 1400;
    bool cwSecondaryEnabled = false;
    int cwWpmA = 20;
    int cwWpmB = 20;
    int cwTxWpm = 20;
    QString cwTxMethod = "audio"; // audio or serial_key; KEY is distinct from PTT.
    QString cwKeyPort;
    QString cwKeyLine = "rts";
    QString cwKeyPttLine = "none";
    int cwKeyLeadMs = 40;
    int cwKeyTailMs = 100;
    int cwBandwidthHz = 120;
    bool cwAutoBandwidth = true;
    bool cwSkimmerEnabled = false;
    bool cwSkimmerCqOnly = false;
    bool cwAfcEnabled = true;
    bool cwNoiseTextGate = true;   // hold back noise-like decoded text
    int cwAfcRangeHz = 20;
    bool cwAutoWpmA = true;
    bool cwAutoWpmB = true;
    bool cwNoiseReductionEnabled = false;
    // Retained only for settings-file migration; CW always runs without software AGC.
    bool cwAgcEnabled = false;
    bool cwAdaptiveLineEnhancerEnabled = false;

    QString hellVariant = "FeldHell";
    int hellToneHz = 1000;
    double hellColumnRate = 17.5;
    int hellBandwidthHz = 245;
    bool hellAfcEnabled = true;
    int hellAfcRangeHz = 20;
    int hellPaperScale = 4;
    bool hellNoiseReductionEnabled = false;
    bool hellAgcEnabled = true;

    QString ft8MyCallsign;
    QString ft8MyGrid;
    QString ft8Band = "20m";
    QString ft8DxCallsign;
    QString ft8DxGrid;
    int ft8RxFrequencyHz = 1500;
    int ft8TxFrequencyHz = 1500;
    QString ft8CqTarget;
    bool ft8TxFirstPeriod = true;
    bool ft8AutoSequence = true;
    bool ft8CqRepeat = false;
    bool ft8AutoLog = true;
    // When enabled, direct callers that arrive while another FT QSO is active
    // are kept in a passive FIFO. Only one QSO is ever active/transmitted at a time.
    bool ft8QueueCallers = false;
    bool ft8HoldTxFrequency = false;
    bool ft8SkipLocatorAnswer = false;   // Tx2 skipped: answer a station directly with the report (Tx3), JTDX "Skip Tx1"
    // fixed = manual TX marker / Hold TX, auto_free = choose a clear slot, follow_rx = follow correspondent RX.
    QString ft8TxFrequencyStrategy = "auto_free";
    int ft8TxGuardHz = 110;
    // FT live decode depth: fast = one pass, adaptive = guarded subtract/rescan only
    // after a successful first pass.  Deep/4-pass UI was removed in v3.22.
    QString ft8LiveDecodeDepth = "adaptive";
    bool ftGpuSyncEnabled = false;
    bool ftGpuDecodeEnabled = false;
    bool autoTxAllowed = false;        // TX design 16.12.: Auto TX may be used at all (stage selector top right); set once with the notice
    bool ftAutoModeEnabled = false;    // Auto mode on; NEVER restored from the file: it is switched on by the operator (with the notice) after every start
    int ftAutoIdleMinutes = 30;           // Auto mode pauses itself after this many minutes without a completed QSO (0 = never)
    QStringList ftWaitStations;           // stage 1: stations the operator is waiting for (idle pause suspended, preferred in the queue)
    bool ftWaitOnlyThese = false;         // stage 1: answer only the stations above
    int ftQueueValuableKeepMinutes = 60;  // FT queue: a valuable CQ (new DXCC, new DXCC on this band) stays this long after it was last heard
    QStringList ftQueueKept;              // FT queue: stations kept by the operator ("CALL|band|mode|grid|workedUtc"), restored on the same band
    bool ftHideSuspectApDecodes = true;   // FT: hide a-priori (AP) decodes that look like phantoms (implausible call, rover/portable call with a contest exchange)
    bool ftDoubleMessage = false;      // FT8: RR73 to one station and the report for a waiting caller in ONE transmission ("A RR73; B <MYCALL> -nn")
    int ftAutoStage = 1;               // Auto mode stage: 0 none, 1 respond, 2 call CQ, 3 alternate, 4 CQ if no target (see FtAutoPlanner)
    int ftAutoAlternateCount = 3;      // stage 3: completed QSOs per phase (1-20)
    int ftAutoNoTargetSlots = 2;       // stages 3/4: slots without a target before CQ is called (1-20)
    bool ftLateDecodeEnabled = true;   // continue the R30 recovery after the reply deadline, display only
    bool ftDriftRxEnabled = false;
    double ftDriftMaxHzPerSec = 2.0;
    // Working-frequency list (Settings -> Frequencies) as JSON; empty = the
    // built-in WSJT-X/JS8Call defaults.  IARU region filter: ALL, R1, R2, R3.
    QString frequencyListJson;
    QStringList frequencyListModes;     // modes the saved list knew (new modes get defaults)
    QString frequencyRegion = "ALL";
    bool frequencyQsyOnModeChange = true;   // tune to the mode's frequency on a mode change
    bool ft8DeepDecode = true; // internal compatibility flag: adaptive enables subtract/rescan.
    bool ft8DspPlusDecode = false; // deprecated compatibility flag; forced false.
    int ft8CqRepeatTimeoutMinutes = 5;
    QString ft8DecodeEngine = "mshv"; // v2.19: fixed MSHV-derived native pipeline

    // FT4/FT8 decode table colours, as in JTDX. Stored as #RRGGBB strings so
    // settings.m3cfg remains human-editable and no GUI type leaks into AppSettings.
    // Text colour = kind of message; background = what the station is new for.
    // The values are the light JTDX set; a dark theme darkens them itself.
    QString ftHighlightMyCallForeground = "#FF0000";
    QString ftHighlightCqForeground = "#000000";      // CQ and QSO ends (RR73/73)
    QString ftHighlightStandardForeground = "#707070"; // other traffic
    QString ftHighlightNewDxccBackground = "#C000C0";
    QString ftHighlightNewDxccBandBackground = "#D080D0";
    QString ftHighlightNewGridBackground = "#00A0A0";
    QString ftHighlightNewGridBandBackground = "#80D0D0";
    QString ftHighlightNewCallBackground = "#A0A030";
    QString ftHighlightNewCallBandBackground = "#E0E070";
    QString ftHighlightTxBackground = "#EEEE00";
    QString ftHighlightTxForeground = "#000000";
    bool ftHighlightNewDxcc = true;          // JTDX defaults: DXCC and call on, grid off
    bool ftHighlightNewGrid = false;
    bool ftHighlightNewCall = true;

    int ftWaterfallRowMs = 200;             // FT8 waterfall: ms per row (FT4: half); JTDX ~290
    int ftWaterfallCqSeconds = 30;          // CQ calls on the waterfall: seconds shown, 0 = off (as in JTDX)

    // Filters of the FT decode table. Lines to my call and my own TX lines
    // always stay visible.
    bool ftDecodeFilterCqEnd = false;       // only CQ/RR73/73
    bool ftDecodeFilterWorked = false;      // hide stations already worked ...
    int ftDecodeFilterWorkedDays = 0;       // ... within this many days, 0 = all worked
    int tuneSeconds = 60;                   // length of the Tune carrier (5-120 s); FT rounds up to whole slots
    bool txSwrAbort = true;                 // stop a transmission (not Tune) when the rig reports a high SWR
    double txSwrAbortLimit = 2.5;
    bool ftAnswerUnsolicited = false;       // Auto mode answers a call although no CQ/QSO of mine is running
    bool ftDecodeFilterKeepMine = true;     // messages to my station stay visible whatever the filters say
    bool ftDecodeFilterHideBlocked = true;  // views hide the blocked countries/continents (the block list itself drives the automation)
    bool ftDecodeFilterCountries = false;   // hide stations from these DXCC entities
    QString ftDecodeFilterCountryList;      // comma separated cty.dat primary prefixes
    QString ftDecodeFilterContinentList;    // hidden continents, e.g. "AS,OC" (empty = off)

    // FT4/FT8 operator filters and supervised automation policy.  Callsign
    // lists are normalized on use and stored as one call per line/list item.
    bool ftHighlightNewCountryEnabled = false;
    bool ftWatchListIconEnabled = true;
    QStringList ftBlacklistCalls;
    QStringList ftWatchListCalls;
    // Auto QSO duplicates follow ftDecodeFilterWorked/ftDecodeFilterWorkedDays
    // (the former FT8/autoQsoDuplicatePolicy setting is no longer read).
    // Directed CQs: Auto QSO answers "CQ DX/NA/USA ..." only when my station
    // fits; "CQ DX" from my own continent (or country) is skipped.
    bool ftAutoQsoRespectCqDirective = true;
    QString ftAutoQsoCqDxRule = "continent";   // continent | country
    // With a CQ destination set (e.g. CQ USA), Auto QSO and the sequencer work
    // only stations inside that destination.
    bool ftAutoQsoOnlyCqTarget = true;
    int ft8CqRepeatCount = 3;
    // Maximum number of unanswered FT TX attempts during a started QSO.
    // Counts the first call plus automatic retries; after this MM stops and returns to RX standby.
    int ft8NoResponseRetryCount = 3;
    int ft8CqResumeWaitSlots = 1;          // Auto mode: wait slots before the CQ series continues after an unanswered QSO (0-10)


    // CatRotator integration. The original CatRotator WSJT-X/AirScout
    // tracking inputs are intentionally not exposed here; the rotator follows only
    // MultiModeModem-selected QSO targets or manual commands.
    // Rotator hardware communication is intentionally separate from radio CAT/PTT.
    struct RotatorBandSettings
    {
        QString band;
        bool enabled = false;
        double azimuthSearchSpanDeg = 30.0;
        double elevationSearchSpanDeg = 0.0;
        bool autoPeakEnabled = false;
    };

    struct RotatorProfileSettings
    {
        QString label = QStringLiteral("Rotator");
        QString bandsCsv; // Derived from bandSettings for legacy matching and older configs.
        QVector<RotatorBandSettings> bandSettings;
        QString peakSearchAlgorithm = QStringLiteral("pattern-search");
        int hamlibModel = 1;
        QString path;
        int baudRate = 9600;
        int pollIntervalMs = 750;
        bool useElevation = false;
        bool overlap = false;
        QString azimuthGeometryPreset = QStringLiteral("north-stop-360");
        double azimuthStopDeg = 0.0;
        bool autoReverseOnStall = true;
        int noMovementTimeoutMs = 3000;
        double noMovementThresholdDeg = 2.0;
        double parkAzimuth = 0.0;
        double parkElevation = 0.0;
        int targetToleranceDeg = 3;
        double antennaBeamWidthDeg = 15.0; // Radio Telescope / auto-peak tiling beamwidth.
        double azimuthMinDeg = 0.0;
        double azimuthMaxDeg = 359.9;
        double elevationMinDeg = 0.0;
        double elevationMaxDeg = 90.0;
        double azimuthMsPerDeg = 0.0;
        double elevationMsPerDeg = 0.0;
        int startupDelayMs = 250;
        int settleDelayMs = 700;
        int txGuardMarginMs = 800;
        QString calibrationStampUtc;
    };

    bool rotatorEnabled = false;
    bool rotatorAutoConnect = false;
    bool rotatorShowWindowOnStart = false;
    bool rotatorTrackSelectedQso = false;
    bool rotatorTrackOnlyWhenQsoActive = true;
    int rotatorActiveProfile = 0;
    RotatorProfileSettings rotatorProfiles[3] = {
        { QStringLiteral("Rotator 1"), QStringLiteral("40m,30m,20m,17m,15m,12m,10m,6m,4m,2m,70cm,33cm,23cm,13cm,9cm,6cm,3cm,10GHz") },
        { QStringLiteral("Rotator 2"), QString() },
        { QStringLiteral("Rotator 3"), QString() }
    };

    // Legacy aliases kept for older code/settings.mad files. They mirror profile 1.
    int rotatorHamlibModel = 1;
    QString rotatorPath;
    int rotatorBaudRate = 9600;
    int rotatorPollIntervalMs = 750;
    bool rotatorUseElevation = false;
    double rotatorParkAzimuth = 0.0;
    double rotatorParkElevation = 0.0;
    int rotatorTargetToleranceDeg = 3;

    QString textMyCallsign;
    QString textOperatorCall;   // club / special-event call: the operator's own call (ADIF OPERATOR); empty = station call
    QString textMyName;
    QString textMyQth;
    QString textMyLocator;
    bool textMyCoordinatesEnabled = false;
    double textMyLatitudeDeg = 0.0;
    double textMyLongitudeDeg = 0.0;
    QString textRig;
    QString textAntenna;                       // default antenna ({ANT}, PSK Reporter)
    QMap<QString, QString> textAntennaByBand;  // "20m" -> antenna on that band; empty: textAntenna
    // The antenna used on a band ("20m"): its own entry, else the default.
    QString antennaForBand(const QString &band) const
    {
        const QString own = textAntennaByBand.value(band.trimmed().toLower()).trimmed();
        return own.isEmpty() ? textAntenna.trimmed() : own;
    }
    QString textPower;
    QStringList textMacroLabels = {
        "CQ",
        "Reply",
        "RST",
        "Name/QTH",
        "Rig",
        "73"
    };
    // JS8 macro bar (Settings -> User / QTH / Macros, section JS8).  Sent
    // to the station in "To:" unless the text starts with a call or @group.
    static QStringList defaultJs8MacroLabels()
    {
        return {"HW CPY?", "SNR", "QSL?", "NAME/QTH", "GRID?", "INFO?", "HEARING?", "QUERY MSGS", "73"};
    }
    static QStringList defaultJs8MacroTexts()
    {
        return {"HW CPY?", "SNR {RST}", "QSL?", "NAME {MYNAME}, QTH {MYQTH} {MYGRID}", "GRID?", "INFO?",
                "HEARING?", "QUERY MSGS", "TNX FER QSO, 73 {MYNAME}"};
    }
    QStringList js8MacroLabels = defaultJs8MacroLabels();
    QStringList js8MacroTexts = defaultJs8MacroTexts();
    QStringList textMacroTexts = {
        "CQ CQ CQ de {MYCALL} {MYCALL} {MYCALL} pse k",
        "{CALL} de {MYCALL} tnx fer call. ur rst {RST} {RST}. hw cpy? {CALL} de {MYCALL} kn",
        "{CALL} de {MYCALL} ur rst {RST} {RST} bk",
        "My name is {MYNAME} and QTH is {MYQTH}. Locator {LOC}. hw?",
        "Rig {RIG}, antenna {ANT}, power {PWR} W.",
        "{CALL} de {MYCALL} tnx qso 73 good dx sk"
    };
};

#endif // APPSETTINGS_H
