#ifndef HAMLIBCONTROLLER_H
#define HAMLIBCONTROLLER_H

#include <QObject>
#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QElapsedTimer>
#include <QMutex>
#include <atomic>
#include <chrono>
#include "Ts890FilterQuery.h"

class AppSettings;
class QTcpSocket;

/**
 * @brief Optional Hamlib CAT/PTT controller.
 *
 * The class is compiled as a safe stub when Hamlib headers/libraries are not
 * available.  When MultiModeModem is built with M3_WITH_HAMLIB it owns one
 * Hamlib RIG handle, polls the transceiver frequency, and can key CAT PTT for
 * transmit.  Serial RTS/DTR is a separate, explicitly selected PTT method;
 * this controller never changes PTT route automatically after a failure.
 */
class HamlibController final : public QObject
{
    Q_OBJECT

public:
    struct Config
    {
        bool catEnabled = false;
        bool pttEnabled = false;
        // True for safe read-only tests: open CAT and read frequency only,
        // with Hamlib PTT explicitly disabled even if the dialog PTT checkbox is enabled.
        bool readOnlyTest = false;
        int rigModel = 1;
        QString rigPath;
        int baudRate = 38400;
        int dataBits = 0; // 0 = Hamlib backend default, otherwise 7 or 8
        int stopBits = 0; // 0 = Hamlib backend default, otherwise 1 or 2
        // default, none, xonxoff, hardware
        QString handshake = "default";
        // unchanged, on, off. Never changed unless explicitly selected.
        QString forceDtr = "unchanged";
        QString forceRts = "unchanged";
        // none, cat_hamlib, serial_rts, serial_dtr.
        QString pttMethod = "none";
        QString pttPort;
        int pollIntervalMs = 1000;
        // WSJT-X-like TX mode policy: default = do not change rig mode,
        // usb = force normal USB on TX, data_pkt = force Data/Pkt/USB-D mode on TX.
        // PTT itself remains CAT/RTS/DTR/VOX and is not a vendor route selector.
        QString txAudioRoute = "default";
        // WSJT-X-like transmit audio source hint: front_mic or rear_data.
        // This is not a vendor route selector; it only guides Hamlib MIC/DATA PTT when available.
        QString transmitAudioSource = "rear_data";
        // U-030: the last session ended with an unconfirmed PTT OFF: send PTT OFF first after the next CAT open.
        bool releasePttOnConnect = false;
    };

    explicit HamlibController(QObject *parent = nullptr);
    ~HamlibController() override;

    static void initializeDiagnosticTrace(); // Global logging only; no CAT I/O.
    static bool isCompiledWithHamlib();
    static int hamRadioDeluxeModelId();
    static bool isHamRadioDeluxeModel(int rigModel);

    void configure(const Config &config);
    void configureFromSettings(const AppSettings &settings);
    void setPttMarkerPath(const QString &path) { m_pttMarkerPath = path; m_pttMarkerRequired = true; }   // before the CAT thread starts (P-62)
    static bool pttEnabledFromSettings(const AppSettings &settings);   // PTT keyed through this controller
    Config config() const { return m_config; }

    bool isConnected() const;
    double freshTxDialHz() const;
    // CAT thread, right before PTT ON: the dial is a current readback (not only held over a transmission) and unchanged.
    bool confirmTxDialForKeying(double authorizedDial);
    // False while the configured TX mode could not be set on this connection. *txMode: mode of the Rig split TX VFO
    // while that split is prepared, else empty (the RX mode applies).
    bool txModeForKeying(QString *txMode) const;
    bool txDialNeedsReadback() const { const QMutexLocker lock(&m_txDialMutex); return m_txDialNeedsReadback; }
    double lastFrequencyHz() const { return m_lastFrequencyHz; }
    QString lastModeName() const { return m_lastModeName; }
    QString lastStatus() const { return m_lastStatus; }
    bool lastPttOn() const { return m_lastPtt; }
    bool pttOffConfirmed() const { return m_pttOffConfirmed; } // CAT thread only

public slots:
    bool suspendSerialPortForCw(const QString& port);
    bool resumeSerialPortAfterCw();
    bool connectRig();
    bool disconnectRig();
    void pollNow();
    bool setPtt(bool enabled);
    bool setFrequencyHz(double frequencyHz);
    // Receive passband of SSB/DATA modes (USB, LSB, PKTUSB, PKTLSB) to the
    // waterfall's upper edge; CW, RTTY, AM and FM keep their own filters.
    // The width the rig reports afterwards is published as receiverFilterChanged.
    bool setDataPassbandHz(int widthHz);
    // Lower sideband for modes whose band plan says LSB (SSTV below 10 MHz):
    // switches an SSB/DATA receive mode between PKTUSB and PKTLSB (CW, FM, AM
    // stay untouched) and makes the Data/USB TX route use the lower sideband.
    bool setDataSideband(bool lower);
    // Prepare/restore the temporary CAT frequency transaction used by FT4/FT8
    // Split Operation. operation is "rig" or "fake_it"; rfShiftHz is the
    // 500 Hz-quantized dial correction that keeps TX audio in 1500..2000 Hz.
    bool beginFtSplitTx(const QString &operation, int rfShiftHz);
    bool endFtSplitTx();
    // Transmission keyed outside this controller (serial RTS/DTR, VOX, audio
    // only): read the TX meters during it as for CAT PTT.
    void setExternalTransmit(bool active);

signals:
    void statusChanged(const QString &status);
    void errorOccurred(const QString &message);
    // Informational CAT note for the runtime log (not a status change).
    void infoMessage(const QString &message);
    void frequencyChanged(double frequencyHz);
    void modeChanged(const QString &modeName);
    // source: 0 unavailable, 1 backend-reported (may be nominal), 2 direct CAT.
    void receiverFilterChanged(const QString &modeName, int widthHz, int source);
    void pttChanged(bool enabled);
    // TX meters read by CAT, as JTDX shows them. transmitting=true with
    // negative values: TX started, no reading yet. Readings arrive once per
    // poll interval; transmitting=false repeats the last reading after TX.
    // watts < 0 or swr < 1 means the rig does not report that value.
    void txMetersChanged(bool transmitting, double watts, double swr, double alc);
    // U-019: the CAT link stopped answering (several polls in a row failed) / answers again.
    void catLinkLost(const QString &reason);
    void catLinkRestored();
    void catLinkWatchEnded();   // CAT switched off while a loss was reported: withdraw the warning, nothing restored
    // U-030: PTT OFF was not confirmed (the rig may still transmit) / confirmed again by the recovery (reopen + OFF).
    void pttReleaseUnconfirmed(const QString &reason);
    void pttReleaseRecovered(bool splitRestored);

private:
    void setStatus(const QString &status);
    void emitError(const QString &message);
    void noteCatPollResult(bool ok, const QString &reason = QString());
    QVector<qint64> m_catFailureTimes;   // failed polls of the last 60 s (UTC ms)
    bool m_catLostReported = false;
    // P audit 14.12.: TX mode confirmed for keying (configured USB/Data set on this connection; mode of the split TX VFO).
    std::atomic_bool m_txModeReady{true};
    QString m_ftSplitTxModeName;      // mode of the active Rig split TX VFO, for the band check (under m_txDialMutex)
    quint64 m_connectionGeneration = 0;
    quint64 m_splitTxModeGeneration = 0;
    qint64 m_splitTxModeVfo = -1;
    QString m_splitTxModeName;
    bool confirmSplitTxMode(qint64 txVfo);
    bool m_reconnectAwaitingAnswer = false;   // reopened after a loss, no valid answer yet
    bool m_txModeRetryAfterRelease = false;   // TX mode setting deferred until PTT OFF is confirmed
    bool verifiedIdle() const;                // PTT off and confirmed, no external TX, no split
    void afterVerifiedRelease();
    // U-030: release recovery after a failed PTT OFF: retry OFF, else close the handle (no PTT command), reopen and send
    // OFF first; repeat until confirmed. Never keys.
    bool setPttImpl(bool enabled);
    bool sendPtt(bool enabled);
    void releasePttPendingFromLastSession();
    void closeHandleWithoutPtt();
    void pttRecoveryTick();
    void completePttRecovery();
    QTimer *m_pttRecoveryTimer = nullptr;
    int m_pttRecoveryAttempt = 0;
    bool m_pttRecoveryActive = false;
    QString m_lastCatErrorDetail;   // P-39: full Hamlib error text of the last failed poll, for the runlog only
    // P-38/P-40: reopen CAT every few seconds after a failed open or a lost link.
    static constexpr int kCatReconnectMs = 5000;
    QTimer *m_reconnectTimer = nullptr;
    int m_reconnectAttempt = 0;   // > 0 while retrying: repeated open failures go to the runlog only
    void reportCatLinkLost(const QString &reason);
    void reportCatLinkRestored();
    void closeLostRig();
    void reconnectTick();
    void applyTxModeOnce();
    bool forceUsbMode(bool required);
    bool forceDataUsbMode(bool required);
#ifdef M3_WITH_HAMLIB
    void capturePreTxMode();
#endif
    bool sendRawCatCommand(const QByteArray &command);
    bool setHamlibPttMode(bool enabled, int onMode, const QString &label, bool reportErrors = true);
    bool setWsjtLikeCatPtt(bool enabled);
    void pollTxMeters();
    void txMeteringChanged();

    bool connectHrd();
    void disconnectHrd();
    bool pollHrd();
    void setTxDialReading(double frequencyHz);
    void syncTxDialHold();          // after every change of m_lastPtt or m_ftSplitTxActive
    void readBackAfterPttOff();
    std::chrono::milliseconds txDialValidity() const;
    bool setHrdPtt(bool enabled);
    QString hrdEndpoint() const;
    bool hrdSendCommand(const QString &command,
                        QString *reply,
                        bool prependContext = true,
                        QString *errorMessage = nullptr);
    bool hrdSendSimpleCommand(const QString &command, QString *errorMessage = nullptr);
    bool hrdWriteAll(const QByteArray &data);
    void hrdDropConnection(const QString &command, const QString &reason);
    bool hrdConfirmPttOff(const QString &button, QString *errorMessage);
    bool hrdReadResponse(const QString &command, QString *reply, QString *errorMessage);
    int hrdFindButton(const QStringList &patterns) const;

    bool m_cwPortSuspended = false;
    bool m_cwReconnect = false;
    Config m_config;
    QTimer *m_pollTimer = nullptr;
    double m_lastFrequencyHz = 0.0;
    std::atomic_bool m_backendConnected{false};
    mutable QMutex m_txDialMutex;
    double m_txDialHz = 0.0;
    std::chrono::steady_clock::time_point m_txDialValidUntil;
    bool m_txDialNeedsReadback = false;   // held value after a transmission, no readback yet (under m_txDialMutex)
    bool m_txDialHold = false;      // PTT or FT split active: no polling, the checked dial stays valid (under m_txDialMutex)
    QString m_lastModeName;
    Ts890FilterQuery m_ts890Filter;
    QString m_filterContext;
    QElapsedTimer m_filterRetryClock;
    QElapsedTimer m_ftx1WidthClock;   // last direct "SH0;" read (FTX-1)
    int m_ftx1WidthHz = 0;
    // QSY requested while an FT split TX transaction was active (for example a
    // mode change during TX); applied right after the RX state is restored.
    double m_pendingQsyHz = 0.0;
    void applyPendingQsy();
    bool m_lastPtt = false;
    bool m_pttOffConfirmed = true;
    bool m_pttMarkerRequired = false;   // no PTT ON without the marker
    QString m_pttMarkerPath;   // file "PTT may be on" (utils/PttMarker.h)
    QString m_lastStatus;
    bool m_externalTransmit = false;
    bool m_txMetering = false;
    double m_txWatts = -1.0;
    double m_txSwr = -1.0;
    double m_txAlc = -1.0;

    QTcpSocket *m_hrdSocket = nullptr;
    int m_hrdProtocol = 0;
    unsigned m_hrdCurrentRadio = 0;
    QStringList m_hrdButtons;
    int m_hrdPttButton = -1;
    int m_hrdAltPttButton = -1;
    bool m_vendorDataPttActive = false;

    // FT Split Operation is a single bounded transaction owned by the CAT
    // controller. While active, normal CAT frequency polling/writes are
    // suppressed so the temporary TX dial never leaks into the RX/band UI.
    bool m_ftSplitTxActive = false;
    QString m_ftSplitTxOperation;
    double m_ftSplitRxFrequencyHz = 0.0;
    double m_ftSplitTxFrequencyHz = 0.0;

#ifdef M3_WITH_HAMLIB
    struct RigDeleter;
    void *m_rig = nullptr;
    bool m_havePreTxMode = false;
    bool m_txModeChangedByM3 = false;
    bool m_lowerSideband = false;   // setDataSideband()
    bool m_sidebandUnsupportedReported = false;
    qint64 m_preTxMode = 0;
    qint64 m_preTxPassband = 0;
    qint64 m_preTxModeVfo = 0;
    bool m_preTxModeWasSplit = false;

    qint64 m_ftSplitRxVfo = 0;
    qint64 m_ftSplitTxVfo = 0;
    int m_ftSplitPreviousState = 0;
    qint64 m_ftSplitPreviousTxVfo = 0;
    double m_ftSplitPreviousTxFrequencyHz = 0.0;
#endif
};

#endif // HAMLIBCONTROLLER_H
