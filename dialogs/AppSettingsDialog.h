#ifndef APPSETTINGSDIALOG_H
#define APPSETTINGSDIALOG_H

#include "../settings/AppSettings.h"
#include "../rig/HamlibController.h"
#include "BandSchedulerDialog.h"

#include <QColor>
#include <QDialog>
#include <QHash>
#include <QList>
#include <QMap>
#include <QRect>
#include <QSize>
#include <QString>

#include <functional>

class AudioSettingsDialog;
class LogbookSettingsDialog;
class RigControlSettingsDialog;
class SoundCardCalibrationDialog;
class TextMacroSettingsDialog;
class QDialogButtonBox;
class QPushButton;
class QTabWidget;
class QWidget;
class QCheckBox;
class QComboBox;
class QGroupBox;
class QSpinBox;
class QDoubleSpinBox;
class QLineEdit;
class QPlainTextEdit;
class QLabel;
class QShowEvent;

/**
 * @brief Unified application settings window.
 *
 * This dialog embeds the existing settings editors as tab pages so MultiModeModem
 * exposes one WSJT-X-like Settings entry instead of many separate menu items.
 * The old editor classes remain reusable, but their local OK/Cancel buttons are
 * hidden and the outer dialog performs one final commit.
 */
class AppSettingsDialog final : public QDialog
{
    Q_OBJECT

public:
    using TextTranslator = std::function<QString(const QString &)>;
    using SchedulerTranslator = BandSchedulerDialog::Translator;

    enum class InitialPage
    {
        AudioPtt,
        RadioCat,
        UserQthMacros,
        Logbook,
        Rotator,
        Scheduler,
        Appearance,
        QrzAccount,
        FtDecoder,
        SoundCardCalibration,
        Diagnostics,
        Display,
        Frequencies,
        Bands
    };

    explicit AppSettingsDialog(const AppSettings &settings,
                               const QString &currentLogbookPath,
                               const QString &defaultLogbookPath,
                               const QList<ScheduledQsyEntry> &schedulerEntries,
                               TextTranslator textTranslator,
                               SchedulerTranslator schedulerTranslator,
                               InitialPage initialPage = InitialPage::AudioPtt,
                               QWidget *parent = nullptr);

    AppSettings settings() const { return m_resultSettings; }
    QString selectedLogbookPath() const { return m_selectedLogbookPath; }
    QList<ScheduledQsyEntry> schedulerEntries() const { return m_resultSchedulerEntries; }

public slots:
    void setExternalCatTestStatus(const QString &message, bool ok);
    void setTransmitGuard(std::function<bool()> transmitting, std::function<void(bool)> toneActive);
    void setRotatorCalibrationResult(int profileIndex, double azimuthMsPerDeg, double elevationMsPerDeg, const QString &stampUtc, const QString &message);
    void setRotatorConnectionStatus(int profileIndex, bool connected, const QString &message);

signals:
    void catTestRequested(const HamlibController::Config &config);
    void pttTestRequested(const HamlibController::Config &config, bool enabled);
    void rotatorCalibrationRequested(int profileIndex, bool elevationAxis);
    void rotatorConnectionRequested(int profileIndex, bool connectRequested);
    void pageBuilt(QWidget *page);

protected:
    void accept() override;
    void reject() override;
    void showEvent(QShowEvent *event) override;

private:
    void updateAntennaByBandButton();
    void editAntennaByBand();
    struct ColourButton
    {
        QPushButton *button = nullptr;
        QString title;
        QString value;
    };

    QWidget *embedDialogPage(QDialog *dialog);
    QWidget *makeDeferredSettingsPage(const QString &title);
    QWidget *buildSettingsPage(InitialPage page);
    int addSettingsTab(InitialPage page, const QString &title, bool buildNow);
    void ensureSettingsTabBuilt(int index);
    void growToFitContent();
    QWidget *makeUserQthMacrosPage();
    QWidget *makeAudioCatPage();
    QWidget *makeLogbookPage();
    QWidget *makeAppearancePage();
    QWidget *makeDiagnosticsPage();
    QWidget *makeFtColourEditor();
    QWidget *makeRotatorPage();
    QGroupBox *makeQrzAccountGroup(QWidget *parent);
    QWidget *makeDisplayPage();
    QWidget *makeFtDecoderPage();
    void prepareEmbeddedDialog(QDialog *dialog);
    void setInitialPage(InitialPage page);
    void updateRotatorEndpointWarning();
    bool rotatorEndpointConflictRequiresConfirmation() const;
    QString L(const QString &source) const;
    void collectSettings();
    void setColourButton(QPushButton *button, const QColor &colour);
    void applyStoredRotatorConnectionStatuses();
    QColor colourFromString(const QString &name, const QColor &fallback) const;
    void chooseColour(ColourButton *entry);

    AppSettings m_initialSettings;
    AppSettings m_resultSettings;
    QString m_currentLogbookPath;
    QString m_defaultLogbookPath;
    QString m_selectedLogbookPath;
    QList<ScheduledQsyEntry> m_initialSchedulerEntries;
    QList<ScheduledQsyEntry> m_resultSchedulerEntries;
    TextTranslator m_textTranslator;
    SchedulerTranslator m_schedulerTranslator;

    QTabWidget *m_tabs = nullptr;
    QDialogButtonBox *m_buttons = nullptr;

    AudioSettingsDialog *m_audioPage = nullptr;
    RigControlSettingsDialog *m_rigPage = nullptr;
    TextMacroSettingsDialog *m_textMacroPage = nullptr;
    QLineEdit *m_editMyCallsign = nullptr;
    QLineEdit *m_editOperatorCall = nullptr;
    QLineEdit *m_editQrzUsername = nullptr;
    QLineEdit *m_editQrzPassword = nullptr;
    QCheckBox *m_chkFtGpuSync = nullptr;
    QCheckBox *m_chkFtGpuDecode = nullptr;
    QCheckBox *m_chkFtLateDecode = nullptr;
    QCheckBox *m_chkFtAutoMode = nullptr;
    QCheckBox *m_chkFtDriftRx = nullptr;
    QDoubleSpinBox *m_spinFtDriftMax = nullptr;
    QLineEdit *m_editMyName = nullptr;
    QLineEdit *m_editMyQth = nullptr;
    QLineEdit *m_editMyLocator = nullptr;
    QCheckBox *m_chkUsePreciseCoordinates = nullptr;
    QDoubleSpinBox *m_spinMyLatitude = nullptr;
    QDoubleSpinBox *m_spinMyLongitude = nullptr;
    QLineEdit *m_editRig = nullptr;
    QLineEdit *m_editAntenna = nullptr;
    QLineEdit *m_editPower = nullptr;
    QList<QLineEdit *> m_macroLabelEdits;
    QList<QPlainTextEdit *> m_macroTextEdits;
    QList<QLineEdit *> m_js8MacroLabelEdits;
    QList<QLineEdit *> m_js8MacroTextEdits;
    LogbookSettingsDialog *m_logbookPage = nullptr;
    BandSchedulerDialog *m_schedulerPage = nullptr;
    class FrequencyListEditor *m_frequencyPage = nullptr;
    class QTableWidget *m_bandsTable = nullptr;   // Band | preferred | TX allowed
    QVector<class QCheckBox *> m_preferredModeChecks;   // quick-select row, property "modeKey"
    class QSpinBox *m_spinTuneSeconds = nullptr;
    class QCheckBox *m_chkTxSwrAbort = nullptr;
    class QDoubleSpinBox *m_spinTxSwrAbortLimit = nullptr;
    QWidget *makeBandsPage();
    SoundCardCalibrationDialog *m_calibrationPage = nullptr;
    std::function<bool()> m_transmitting;
    std::function<void(bool)> m_txToneActive;
    QWidget *m_rotatorPage = nullptr;
    QHash<int, InitialPage> m_deferredSettingsTabs;
    bool m_rotatorConnectionKnown[3] = {false, false, false};
    bool m_rotatorConnectionConnected[3] = {false, false, false};
    QString m_rotatorConnectionMessage[3];
    bool m_initialGeometryApplied = false;

    ColourButton m_colourMyCallFg;
    ColourButton m_colourCqFg;
    ColourButton m_colourStandardFg;
    ColourButton m_colourTxBg;
    ColourButton m_colourTxFg;
    ColourButton m_colourNewDxccBg;
    ColourButton m_colourNewDxccBandBg;
    ColourButton m_colourNewGridBg;
    ColourButton m_colourNewGridBandBg;
    ColourButton m_colourNewCallBg;
    ColourButton m_colourNewCallBandBg;
    QCheckBox *m_chkHighlightNewDxcc = nullptr;
    QCheckBox *m_chkHighlightNewGrid = nullptr;
    QCheckBox *m_chkHighlightNewCall = nullptr;

    QCheckBox *m_chkHighlightNewCountry = nullptr;
    QCheckBox *m_chkWatchListIcon = nullptr;
    QCheckBox *m_chkLogbookStrikeWorkedCalls = nullptr;
    QCheckBox *m_chkLogbookUdpEnabled = nullptr;
    QCheckBox *m_chkCtyWeeklyUpdate = nullptr;
    QCheckBox *m_chkLogTechnicalComment = nullptr;
    QCheckBox *m_chkPskReporterEnabled = nullptr;
    QCheckBox *m_chkPskReporterAmateurOnly = nullptr;
    QPushButton *m_btnAntennaByBand = nullptr;
    QMap<QString, QString> m_antennaByBand;
    QLineEdit *m_editLogbookUdpServer = nullptr;
    QSpinBox *m_spinLogbookUdpPort = nullptr;
    QComboBox *m_comboLogbookUdpFormat = nullptr;
    QCheckBox *m_chkWavelogEnabled = nullptr;
    QLineEdit *m_editWavelogUrl = nullptr;
    QLineEdit *m_editWavelogApiKey = nullptr;
    QComboBox *m_cmbWavelogStation = nullptr;
    QLabel *m_lblWavelogStatus = nullptr;
    QCheckBox *m_chkWavelogRadio = nullptr;
    QCheckBox *m_chkWavelogInsecure = nullptr;
    QLineEdit *m_editWavelogRadioName = nullptr;
    class WavelogClient *m_wavelogProbe = nullptr;
    QComboBox *m_comboUiTheme = nullptr;
    QComboBox *m_comboWaterfallMaxHz = nullptr;
    QComboBox *m_cmbProgramLogLevel = nullptr;
    QComboBox *m_cmbRunLogLevel = nullptr;
    QLineEdit *m_editDiagnosticsFolder = nullptr;
    QCheckBox *m_chkUiUseThemeFont = nullptr;
    QCheckBox *m_chkShowStartMenu = nullptr;   // installation-wide (M3ConfigChooser), not part of AppSettings
    QComboBox *m_comboUiFontFamily = nullptr;
    QSpinBox *m_spinUiFontSize = nullptr;
    QComboBox *m_comboDecodeTablePreset = nullptr;
    QComboBox *m_comboDecodeTableFontFamily = nullptr;
    QSpinBox *m_spinDecodeTableFontSize = nullptr;
    QSpinBox *m_spinDecodeTableRowHeight = nullptr;
    QSpinBox *m_spinFtWaterfallCqSeconds = nullptr;
    QPlainTextEdit *m_editFtBlacklist = nullptr;
    QPlainTextEdit *m_editFtWatchList = nullptr;
    QCheckBox *m_chkAutoQsoRespectCqDirective = nullptr;
    QComboBox *m_cmbAutoQsoCqDxRule = nullptr;
    QCheckBox *m_chkAutoQsoOnlyCqTarget = nullptr;
    QSpinBox *m_spinCqRepeatCount = nullptr;

    QCheckBox *m_chkRotatorEnabled = nullptr;
    QCheckBox *m_chkRotatorAutoConnect = nullptr;
    QComboBox *m_comboRotatorModel = nullptr;
    QComboBox *m_comboRotatorPath = nullptr;
    QLabel *m_lblRotatorEndpointWarning = nullptr;
    QSpinBox *m_spinRotatorBaud = nullptr;
    QSpinBox *m_spinRotatorPollMs = nullptr;
    QCheckBox *m_chkRotatorUseElevation = nullptr;
    QDoubleSpinBox *m_spinRotatorParkAz = nullptr;
    QDoubleSpinBox *m_spinRotatorParkEl = nullptr;
    QCheckBox *m_chkRotatorTrackSelectedQso = nullptr;
    QCheckBox *m_chkRotatorTrackOnlyQso = nullptr;
    QSpinBox *m_spinRotatorTolerance = nullptr;
};

#endif // APPSETTINGSDIALOG_H
