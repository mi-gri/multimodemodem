// Logbook side of MainWindow: QSO forms, logging, Wavelog, UDP, PSK Reporter, QSO maps, text assistance, FT logbook lookups, cty.dat updates.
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
#include "logbook/LogbookMessages.h"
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
#include <QCryptographicHash>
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

// PSK Reporter (taken over from JTDX, see network/PskReporter.h): a station
// that sent its locator, with the dial of the receive period. Not for WAV
// analysis, not for stations cty.dat does not know (unallocated prefixes).
void MainWindow::spotFt8ToPskReporter(const Ft8RxDecoder::Decode &decode, const QString &call,
                                      const QString &grid, const QString &mode)
{
    if (mode != QLatin1String("FT8") && mode != QLatin1String("FT4")) return;
    reportPskSpot(call, grid, decode.frequencyHz, mode, decode.snrDb, true, true);
}

bool MainWindow::reportPskSpot(const QString &call, const QString &grid, double audioHz, const QString &mode,
                               int snrDb, bool hasSnr, bool requireGrid)
{
    if (!m_settings.pskReporterEnabled || M3Profile::isEmcomm() || m_offlineAnalysisActive || m_txRunning) return false;
    // After a QSY the decodes of the last old-band slot arrive with the new dial
    // frequency: nothing is reported until they are through (notePskDialChange).
    if (QDateTime::currentMSecsSinceEpoch() < m_pskHoldUntilMs) return false;
    const QString myCall = stationCallsign();
    const QString myGrid = stationLocator();
    if (myCall.isEmpty() || myGrid.size() < 4 || mode.trimmed().isEmpty()) return false;
    const qint64 frequencyHz = m_lastRxDialHz > 0 ? qint64(std::llround(m_lastRxDialHz + audioHz)) : 0;
    const QString station = AdifLogbook::normalizeCallsign(call);
    const QString locator = grid.trimmed().toUpper();
    if (!PskReport::isReportable(station, locator, frequencyHz, myCall, requireGrid)) return false;
    // B 22.12. (P-50): JS8 on 11 m also shows CB callsigns. They are reported only when "Amateur radio only" is off;
    // the DXCC lookup does not decide here (1AT5 would match the prefix 1A).
    if ((Js8Mode::isMode(mode) || M3Profile::isCb()) && Js8Message::isCbFrequency(m_lastRxDialHz) && !Js8Message::isPlausibleAmateurCall(station)) {
        if (!Js8Message::cbSpotAllowed(station, m_settings.pskReporterAmateurOnly)) return false;
    } else if (!CtyCountryFile::instance().lookupCallsign(station).valid) {
        return false;
    }
    if (m_pskReporter == nullptr) m_pskReporter = new PskReporter(this);
    m_pskReporter->setLocalStation({myCall, myGrid, m_settings.antennaForBand(bandFromFrequencyHz(double(frequencyHz))),
        QStringLiteral("%1 %2 build %3").arg(ProductName::longName(), QStringLiteral(M3_VERSION_STRING),
                                             QString::fromLatin1(M3Build::number()))});
    PskReport::Spot spot;
    spot.call = station;
    spot.grid = locator;
    spot.frequencyHz = frequencyHz;
    spot.mode = mode.trimmed().toUpper();
    spot.snr = snrDb;
    spot.hasSnr = hasSnr;
    spot.unixTime = quint32(QDateTime::currentSecsSinceEpoch());
    return m_pskReporter->addSpot(spot);
}

// One period of the current mode plus 3 s: every slot that began before the
// QSY has been decoded by then.  Text modes decode almost at once.
int MainWindow::pskHoldMs() const
{
    const QString mode = ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString();
    int periodMs = 0;
    if (Ft8Mode::isFamilyMode(mode)) periodMs = Ft8Mode::profileForMode(mode).slotMs;
    else if (Js8Mode::isMode(mode)) periodMs = Js8Mode::parameters(currentJs8Submode()).periodSeconds * 1000;
    else if (Q65Mode::isFamilyMode(mode)) periodMs = (m_cmbQ65Period != nullptr ? m_cmbQ65Period->currentData().toInt() : 60) * 1000;
    else if (Msk144Mode::isMode(mode)) periodMs = (m_cmbMsk144Period != nullptr ? m_cmbMsk144Period->currentData().toInt() : 15) * 1000;
    else if (WsprMode::isMode(mode)) periodMs = 120000;
    else if (mode == RttyDecoder::modeName() || mode == Bpsk31Decoder::modeName() || mode == MfskDecoder::modeName() || mode == JttyDecoder::modeName() ||
             mode == CwDecoder::modeName() || mode == HellschreiberDecoder::modeName())
        return 5000;
    else return 20000;
    return periodMs > 0 ? periodMs + 3000 : 20000;
}

// A QSY of 1 kHz or more: hold the PSK Reporter spots back; on a band change
// send what is queued (the old band's spots) right away.
void MainWindow::notePskDialChange(double previousHz, double newHz)
{
    if (previousHz <= 0.0 || newHz <= 0.0 || qAbs(newHz - previousHz) < 1000.0) return;
    const int holdMs = pskHoldMs();
    m_pskHoldUntilMs = QDateTime::currentMSecsSinceEpoch() + holdMs;
    appendLog(uiText("psk_hold_log", "PSK Reporter: spots paused for %1 s after the frequency change to %2.")
                  .arg(holdMs / 1000).arg(formatRigFrequency(newHz)));
    if (M3StandardFrequencies::bandOf(previousHz) != M3StandardFrequencies::bandOf(newHz)) {
        ++m_pskSendReportCalls;
        if (m_pskReporter != nullptr) m_pskReporter->sendReport();
    }
}

void MainWindow::spotFromDecodedText(const QString &channel, const QString &text, double audioHz, const QString &mode)
{
    if (!m_settings.pskReporterEnabled || m_offlineAnalysisActive || m_txRunning || text.isEmpty()) return;
    TextCallSpotter &spotter = m_textCallSpotters[channel];
    for (const QString &call : spotter.append(text)) reportPskSpot(call, QString(), audioHz, mode, 0, false, false);
}

void MainWindow::spotFromSkimmer(const QVector<SkimmerSpot> &spots, const QString &mode)
{
    if (!m_settings.pskReporterEnabled || m_offlineAnalysisActive || m_txRunning) return;
    for (const SkimmerSpot &spot : spots)
        if (!spot.cqCall.isEmpty()) reportPskSpot(spot.cqCall, QString(), spot.frequencyHz, mode, 0, false, false);
}

void MainWindow::spotWeakSignalMessage(const QString &message, double audioHz, int snrDb, const QString &mode)
{
    if (!m_settings.pskReporterEnabled || m_offlineAnalysisActive) return;
    // MSK144/Q65 carry the same 77-bit messages as FT8: the CQ caller or the
    // sender, with its locator.
    const ParsedFt8Message parsed = parseFt8MessageText(message, stationCallsign());
    const QString call = parsed.cq ? ft8CqCallsignFromMessage(parsed) : parsed.senderCall;
    if (FtDecodedText::isAckLikeGridTrap(parsed.grid.left(4))) return;
    reportPskSpot(call, parsed.grid, audioHz, mode, snrDb, true, true);
}

void MainWindow::setSstvQsoMapVisible(bool visible)
{
    if (m_imageDisplayTabs == nullptr || m_sstvMapPage == nullptr) {
        return;
    }

    const int existingIndex = m_imageDisplayTabs->indexOf(m_sstvMapPage);
    if (visible) {
        if (existingIndex < 0) {
            m_imageDisplayTabs->addTab(m_sstvMapPage, uiText("qso_map_tab", "QSO map"));
        }
        if (m_imageDisplayTabs->tabBar() != nullptr) {
            m_imageDisplayTabs->tabBar()->setVisible(true);
        }
        if (m_sstvQsoMapWidget != nullptr) {
            m_sstvQsoMapWidget->setModeFilter(QStringLiteral("SSTV"));
        }
        refreshQsoMaps();
    } else {
        if (existingIndex >= 0) {
            if (m_imageDisplayTabs->currentIndex() == existingIndex) {
                m_imageDisplayTabs->setCurrentIndex(0);
            }
            m_imageDisplayTabs->removeTab(existingIndex);
        }
        if (m_imageDisplayTabs->tabBar() != nullptr) {
            m_imageDisplayTabs->tabBar()->setVisible(false);
        }
    }
}

void MainWindow::refreshQsoMaps()
{
    const QVector<LogbookEntry> records = m_logbook.records();
    QString homeGrid = stationLocator();
    for (QsoMapWidget *map : m_qsoMapWidgets) {
        if (map == nullptr) {
            continue;
        }
        map->setHomeGrid(homeGrid);
        map->setRecords(records);
    }
}

void MainWindow::recordHeardStationForMaps(const QString &callsign,
                                         const QString &grid,
                                         const QString &mode,
                                         const QString &band,
                                         const QString &comment)
{
    const QString call = callsign.trimmed().toUpper();
    const QString locator = grid.trimmed().toUpper();
    if (call.isEmpty() || locator.size() < 4) {
        return;
    }
    if (!isFt8CallsignToken(call) || !isFt8GridToken(locator.left(4))) {
        return;
    }

    LogbookEntry entry;
    entry.callsign = call;
    entry.grid = locator;
    entry.mode = mode.trimmed().isEmpty() ? currentAdifMode() : mode.trimmed().toUpper();
    entry.band = band.trimmed().toLower();
    if (entry.band.isEmpty()) {
        if (ui != nullptr && Ft8Mode::isFamilyMode(ui->cmbMode->currentText()) && m_cmbFt8Band != nullptr) {
            entry.band = m_cmbFt8Band->currentText().trimmed().toLower();
        }
    }
    entry.comment = comment;
    entry.utc = QDateTime::currentDateTimeUtc();

    for (QsoMapWidget *map : m_qsoMapWidgets) {
        if (map != nullptr) {
            map->addHeardStation(entry);
        }
    }
}

void MainWindow::updateFtQsoMapModeFilter()
{
    if (m_ftQsoMapWidget == nullptr || ui == nullptr || ui->cmbMode == nullptr) {
        return;
    }
    const QString mode = Ft8Mode::profileForMode(ui->cmbMode->currentText()).adifMode;
    m_ftQsoMapWidget->setModeFilter(mode);
    refreshQsoMaps();
}

void MainWindow::placeQsoFormInModePanel(QVBoxLayout *layout, QsoFormWidgets *form)
{
    if (layout == nullptr || form == nullptr || form->container == nullptr) {
        return;
    }

    QWidget *panel = form->container;
    if (QWidget *oldParent = panel->parentWidget()) {
        if (QLayout *oldLayout = oldParent->layout()) {
            oldLayout->removeWidget(panel);
        }
    }

    panel->setParent(layout->parentWidget());
    panel->setVisible(true);
    panel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    panel->setMaximumHeight(QWIDGETSIZE_MAX);
    layout->addWidget(panel);
}

QWidget *MainWindow::createQsoFormPanel(QWidget *parent, const QString &modeLabel, QsoFormWidgets **qsoForm)
{
    QGroupBox *box = new QGroupBox(M3I18n::text(QStringLiteral("QSO Info")), parent);
    // v1.55: do not force a too-small maximum height here.  The v1.53 cap made
    // translated labels and the macro row paint over the QSO fields on Linux
    // and Windows.  Let the grid compute its own natural height and keep the
    // density with smaller margins/fields instead of clipping the contents.
    box->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    QGridLayout *grid = new QGridLayout(box);
    grid->setContentsMargins(8, 6, 8, 8);
    grid->setHorizontalSpacing(6);
    grid->setVerticalSpacing(3);

    QsoFormWidgets *form = new QsoFormWidgets();
    form->container = box;
    form->callsign = new QLineEdit(box);
    form->rstSent = new QLineEdit(box);
    form->rstReceived = new QLineEdit(box);
    form->band = new QLineEdit(box);
    form->mode = new QLineEdit(box);
    form->grid = new QLineEdit(box);
    form->utc = new QLineEdit(box);
    form->addButton = new QPushButton("+ Add to log", box);
    form->addButton->setIcon(QIcon());

    const QList<QLineEdit *> qsoEdits = { form->callsign, form->band, form->rstSent, form->rstReceived, form->mode, form->grid, form->utc };
    for (QLineEdit *edit : qsoEdits) {
        edit->setMinimumHeight(22);
        edit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }
    form->addButton->setMinimumHeight(26);
    form->addButton->setMaximumWidth(QWIDGETSIZE_MAX);
    form->addButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    form->callsign->setPlaceholderText(M3I18n::placeholder(QStringLiteral("Call")));
    const bool snrReport = modeLabel == JttyDecoder::modeName() || modeLabel == QStringLiteral("JS8") ||
                           modeLabel == QStringLiteral("MSK144") || modeLabel == QStringLiteral("Q65");   // reports in dB
    form->rstSent->setPlaceholderText(snrReport ? QStringLiteral("-10") : QStringLiteral("599"));
    form->rstReceived->setPlaceholderText(form->rstSent->placeholderText());
    form->band->setPlaceholderText("20m");
    form->mode->setPlaceholderText(modeLabel);
    form->grid->setPlaceholderText(M3I18n::placeholder(QStringLiteral("JN61")));
    form->utc->setReadOnly(true);
    form->utc->setToolTip(M3I18n::text(QStringLiteral("UTC is written automatically when the QSO is added to the ADIF logbook.")));
    form->addButton->setToolTip(M3I18n::text(QStringLiteral("Add this QSO to logbook. The UTC time is taken at save time.")));

    form->rstSent->setMaxLength(8);
    form->rstReceived->setMaxLength(8);
    form->band->setMaxLength(12);
    form->mode->setMaxLength(16);
    form->grid->setMaxLength(8);

    auto *lblCall = new QLabel("Callsign", box);
    auto *lblBand = new QLabel("Band", box);
    auto *lblSent = new QLabel("RST sent", box);
    auto *lblRecv = new QLabel("RST received", box);
    if (snrReport) {
        lblSent->setText(uiText("qso_snr_sent", "SNR sent"));
        lblRecv->setText(uiText("qso_snr_received", "SNR received"));
    }
    auto *lblMode = new QLabel("Mode", box);
    auto *lblGrid = new QLabel("Grid", box);
    auto *lblUtc = new QLabel("UTC save time", box);
    const QList<QLabel *> labels = { lblCall, lblBand, lblSent, lblRecv, lblMode, lblGrid, lblUtc };
    for (QLabel *label : labels) {
        label->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        label->setWordWrap(false);
    }

    // Compact side-panel layout: these fields now live in the Mode tab, so avoid
    // the old wide horizontal strip that consumed central RX/TX space.
    grid->addWidget(lblCall, 0, 0);
    grid->addWidget(form->callsign, 0, 1, 1, 3);
    grid->addWidget(lblBand, 1, 0);
    grid->addWidget(form->band, 1, 1);
    grid->addWidget(lblMode, 1, 2);
    grid->addWidget(form->mode, 1, 3);
    grid->addWidget(lblSent, 2, 0);
    grid->addWidget(form->rstSent, 2, 1);
    grid->addWidget(lblRecv, 2, 2);
    grid->addWidget(form->rstReceived, 2, 3);
    grid->addWidget(lblGrid, 3, 0);
    grid->addWidget(form->grid, 3, 1, 1, 3);
    grid->addWidget(lblUtc, 4, 0);
    grid->addWidget(form->utc, 4, 1, 1, 3);
    grid->addWidget(form->addButton, 5, 0, 1, 4);

    grid->setColumnMinimumWidth(0, 48);
    grid->setColumnMinimumWidth(1, 58);
    grid->setColumnMinimumWidth(2, 54);
    grid->setColumnMinimumWidth(3, 58);
    grid->setColumnStretch(0, 0);
    grid->setColumnStretch(1, 1);
    grid->setColumnStretch(2, 0);
    grid->setColumnStretch(3, 1);

    // Before the defaults: they depend on which form this is (SNR or RST).
    if (qsoForm != nullptr) {
        *qsoForm = form;
    }
    populateQsoFormDefaults(form, ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString());

    connect(form->addButton, &QPushButton::clicked,
            this, [this, form]() {
                addQsoToLogFromForm(form);
            });

    connect(form->callsign, &QLineEdit::textChanged, this, [this, form]() {
        if (form != contestQsoForm()) return;
        for (auto *edit : m_rttyContestReceivedFieldEdits) if (edit) edit->clear();
        if (form->grid) form->grid->clear();
    });

    // A valid text-mode locator is also a precise rotator target.  Do not
    // derive a V/U/SHF bearing from a country centroid: QSO tracking is armed
    // only when the operator/decoder has supplied a real Maidenhead locator.
    connect(form->callsign, &QLineEdit::textChanged, this, [this](const QString &) {
        updateCatRotatorTextQsoTarget(QStringLiteral("text-mode QSO callsign/grid changed"));
    });
    connect(form->grid, &QLineEdit::textChanged, this, [this](const QString &) {
        updateCatRotatorTextQsoTarget(QStringLiteral("text-mode QSO callsign/grid changed"));
    });
    connect(form->band, &QLineEdit::textChanged, this, [this](const QString &) {
        updateCatRotatorTextQsoTarget(QStringLiteral("text-mode QSO band changed"));
    });

    return box;
}

MainWindow::QsoFormWidgets *MainWindow::activeQsoForm() const
{
    if (ui == nullptr || ui->cmbMode == nullptr) {
        return nullptr;
    }

    const QString modeName = ui->cmbMode->currentText();

    if (modeName == RttyDecoder::modeName()) {
        return m_rttyQsoForm;
    }
    if (modeName == Bpsk31Decoder::modeName()) {
        return m_bpsk31QsoForm;
    }
    if (modeName == MfskDecoder::modeName()) {
        return m_mfskQsoForm;
    }
    if (modeName == JttyDecoder::modeName()) {
        return m_jttyQsoForm;
    }
    if (modeName == CwDecoder::modeName()) {
        return m_cwQsoForm;
    }

    if (modeName == HellschreiberDecoder::modeName()) {
        return m_hellQsoForm;
    }
    if (Msk144Mode::isMode(modeName)) {
        return m_msk144QsoForm;
    }
    if (Q65Mode::isFamilyMode(modeName)) {
        return m_q65QsoForm;
    }
    if (Js8Mode::isMode(modeName)) {
        return m_js8QsoForm;
    }
    return nullptr;
}

MainWindow::QsoFormWidgets *MainWindow::qsoFormForTerminal(QPlainTextEdit *terminal) const
{
    if (terminal == m_txtRttyRx) {
        return m_rttyQsoForm;
    }
    if (terminal == m_txtBpsk31Rx) {
        return m_bpsk31QsoForm;
    }
    if (terminal == m_txtMfskRx) {
        return m_mfskQsoForm;
    }
    if (terminal == m_txtJttyRx) {
        return m_jttyQsoForm;
    }
    if (terminal == m_txtCwRx || terminal == m_txtCwRxB) {
        return m_cwQsoForm;
    }
    return activeQsoForm();
}

QString MainWindow::currentAdifMode() const
{
    if (ui == nullptr || ui->cmbMode == nullptr) {
        return QString();
    }

    const QString modeName = ui->cmbMode->currentText();
    if (modeName == RttyDecoder::modeName()) {
        return "RTTY";
    }
    if (modeName == Bpsk31Decoder::modeName()) {
        if (m_cmbBpsk31Variant != nullptr) {
            return m_cmbBpsk31Variant->currentData().toString().toUpper();
        }
        return "BPSK31";
    }
    if (modeName == MfskDecoder::modeName()) {
        if (m_cmbMfskVariant != nullptr) {
            return m_cmbMfskVariant->currentData().toString().toUpper();
        }
        return "MFSK16";
    }
    if (modeName == JttyDecoder::modeName()) {
        return JttyDecoder::modeName();
    }
    if (modeName == CwDecoder::modeName()) {
        return "CW";
    }
    if (modeName == HellschreiberDecoder::modeName()) {
        if (m_cmbHellVariant != nullptr && m_cmbHellVariant->currentData().toString() == "FSK105") {
            return "HELL-FSK105";
        }
        return "HELL";
    }
    if (Ft8Mode::isFamilyMode(modeName)) {
        return Ft8Mode::profileForMode(modeName).adifMode;
    }
    if (Msk144Mode::isMode(modeName)) {
        return QStringLiteral("MSK144");
    }

    if (Q65Mode::isFamilyMode(modeName)) {
        return QStringLiteral("Q65");
    }
    if (Js8Mode::isMode(modeName)) {
        return QStringLiteral("JS8");
    }
    return shortModeLabel(modeName).toUpper();
}

void MainWindow::populateQsoFormDefaults(QsoFormWidgets *form, const QString &modeName)
{
    if (form == nullptr) {
        return;
    }

    QString adifMode;
    if (modeName == RttyDecoder::modeName() || modeName.compare("RTTY", Qt::CaseInsensitive) == 0) {
        adifMode = "RTTY";
    } else if (modeName == Bpsk31Decoder::modeName() || modeName.compare("BPSK", Qt::CaseInsensitive) == 0 || modeName.compare("PSK", Qt::CaseInsensitive) == 0) {
        adifMode = (m_cmbBpsk31Variant != nullptr) ? m_cmbBpsk31Variant->currentData().toString().toUpper() : QString("BPSK31");
    } else if (modeName == MfskDecoder::modeName() || modeName.compare("MFSK", Qt::CaseInsensitive) == 0) {
        adifMode = (m_cmbMfskVariant != nullptr) ? m_cmbMfskVariant->currentData().toString().toUpper() : QString("MFSK16");
    } else if (modeName == JttyDecoder::modeName()) {
        adifMode = JttyDecoder::modeName();
    } else if (modeName == CwDecoder::modeName() || modeName.compare("CW", Qt::CaseInsensitive) == 0) {
        adifMode = "CW";
    } else if (modeName == HellschreiberDecoder::modeName() || modeName.compare("Hell", Qt::CaseInsensitive) == 0) {
        adifMode = (m_cmbHellVariant != nullptr && m_cmbHellVariant->currentData().toString() == "FSK105") ? QString("HELL-FSK105") : QString("HELL");
    } else if (Msk144Mode::isMode(modeName)) {
        adifMode = QStringLiteral("MSK144");
    } else if (Q65Mode::isFamilyMode(modeName)) {
        adifMode = QStringLiteral("Q65");
    } else if (Js8Mode::isMode(modeName)) {
        adifMode = QStringLiteral("JS8");
    } else {
        adifMode = currentAdifMode().isEmpty() ? shortModeLabel(modeName).toUpper() : currentAdifMode();
    }

    const bool snrReport = form == m_jttyQsoForm || form == m_js8QsoForm || form == m_msk144QsoForm || form == m_q65QsoForm;   // no made-up value: filled from the received line
    if (!snrReport && form->rstSent != nullptr && form->rstSent->text().trimmed().isEmpty()) {
        form->rstSent->setText("599");
    }
    if (!snrReport && form->rstReceived != nullptr && form->rstReceived->text().trimmed().isEmpty()) {
        form->rstReceived->setText("599");
    }
    if (form->mode != nullptr) {
        form->mode->setText(adifMode);
    }
    // Callsign is intentionally left empty: it is a live per-QSO value, not a saved default.
    if (form->utc != nullptr) {
        form->utc->setText(QDateTime::currentDateTimeUtc().toString("yyyy-MM-dd HH:mm:ss 'UTC'"));
    }
}

void MainWindow::broadcastLoggedQsoUdp(const LogbookEntry &entry)
{
    if (!m_settings.logbookUdpEnabled) {
        return;
    }

    const QString server = m_settings.logbookUdpServer.trimmed().isEmpty()
                               ? QStringLiteral("127.0.0.1")
                               : m_settings.logbookUdpServer.trimmed();
    const quint16 port = static_cast<quint16>(qBound(1, m_settings.logbookUdpPort, 65535));
    const QString normalizedMode = entry.mode.trimmed().toUpper();
    const bool contestTextMode = normalizedMode == QStringLiteral("CW") ||
                                 normalizedMode == QStringLiteral("RTTY");
    QsoUdpBroadcaster::SendResult result;
    if (contestTextMode) {
        QsoUdpBroadcaster::SendContext context;
        context.messageFormat = m_settings.logbookUdpTextFormat;
        context.myCall = entry.stationCallsign;
        context.myGrid = stationLocator();
        context.operatorCall = entry.operatorCall;
        context.txFrequencyHz = static_cast<quint64>(qRound64(entry.freq.toDouble() * 1.0e6));
        result = QsoUdpBroadcaster::sendQsoLoggedBundle(
            entry, context, server, port, QCoreApplication::applicationVersion());
    } else {
        // Preserve the already-working notification used by the other modes.
        // The compatibility bundle is deliberately limited to CW/RTTY in this
        // contest-focused pass.
        result = QsoUdpBroadcaster::sendLoggedAdif(
            entry, server, port, QCoreApplication::applicationVersion());
    }

    if (result.ok) {
        appendLog(uiText("qso_udp_sent", "QSO UDP: %1 sent to %2:%3 (%4 bytes).")
                      .arg(entry.callsign, server, QString::number(port), QString::number(result.bytesWritten)));
        return;
    }

    appendLog(uiText("qso_udp_failed", "QSO UDP: %1 was saved locally, but UDP send to %2:%3 failed: %4")
                  .arg(entry.callsign, server, QString::number(port), result.error), M3::LogLevel::Error);
}

void MainWindow::setupWavelog()
{
    m_wavelog = new WavelogClient(this);
    connect(m_wavelog, &WavelogClient::qsoUploaded, this,
            [this](const QString &callsign, bool ok, const QString &message, bool willRetry,
                   const QString &adifRecord, bool duplicate) {
        const QString pendingPath = WavelogPendingLog::defaultPath();
        if (!willRetry) m_wavelogPendingInFlight.remove(WavelogPendingLog::qsoKey(adifRecord));
        if (ok) {
            appendLog(uiText("wavelog_qso_sent", "Wavelog/Cloudlog: %1 logged.").arg(callsign));
        } else if (duplicate) {
            appendLog(uiText("wavelog_qso_duplicate", "Wavelog/Cloudlog: %1 is already in the online log.").arg(callsign));
        } else if (willRetry) {
            appendLog(uiText("wavelog_qso_retry", "Wavelog/Cloudlog: %1 not sent yet (%2); will retry.").arg(callsign, message));
        } else {
            appendLog(uiText("wavelog_qso_failed", "Wavelog/Cloudlog: %1 was saved locally, but the upload failed: %2").arg(callsign, message), M3::LogLevel::Error);
        }
        QString error;
        if (ok || duplicate) {
            if (WavelogPendingLog::remove(pendingPath, adifRecord, &error))
                appendLog(uiText("wavelog_pending_removed", "Wavelog/Cloudlog: %1 removed from the pending file (%2 left).")
                              .arg(callsign).arg(WavelogPendingLog::records(pendingPath).size()));
            for (int i = m_wavelogPendingUnwritten.size() - 1; i >= 0; --i)
                if (WavelogPendingLog::qsoKey(m_wavelogPendingUnwritten.at(i)) == WavelogPendingLog::qsoKey(adifRecord)) m_wavelogPendingUnwritten.removeAt(i);
        } else {
            addWavelogPending(callsign, adifRecord);
        }
        if (!error.isEmpty())
            appendLog(uiText("wavelog_pending_error", "Wavelog/Cloudlog: pending file %1 could not be updated: %2").arg(pendingPath, error), M3::LogLevel::Error);
    });
    // QSOs left from earlier failures: again shortly after start, then every 30 min.
    m_wavelogPendingTimer = new QTimer(this);
    m_wavelogPendingTimer->setInterval(30 * 60 * 1000);
    connect(m_wavelogPendingTimer, &QTimer::timeout, this, &MainWindow::retryPendingWavelogQsos);
    m_wavelogPendingTimer->start();
    QTimer::singleShot(60 * 1000, this, &MainWindow::retryPendingWavelogQsos);
    const int pending = WavelogPendingLog::records(WavelogPendingLog::defaultPath()).size();
    if (pending > 0)
        appendLog(uiText("wavelog_pending_startup", "Wavelog/Cloudlog: %1 QSO(s) not yet uploaded, kept in %2.")
                      .arg(pending).arg(WavelogPendingLog::defaultPath()));
    connect(m_wavelog, &WavelogClient::radioSent, this, [this](bool ok, const QString &error) {
        // Report a failing radio update once, not every few seconds.
        if (ok) {
            m_wavelogRadioErrorLogged = false;
        } else if (!m_wavelogRadioErrorLogged) {
            m_wavelogRadioErrorLogged = true;
            appendLog(uiText("wavelog_radio_failed", "Wavelog/Cloudlog: radio update failed: %1").arg(error), M3::LogLevel::Error);
        }
    });
    m_wavelogRadioTimer = new QTimer(this);
    m_wavelogRadioTimer->setInterval(2000);
    connect(m_wavelogRadioTimer, &QTimer::timeout, this, &MainWindow::publishWavelogRadio);
    m_wavelogRadioTimer->start();
}

void MainWindow::uploadLoggedQsoToWavelog(const LogbookEntry &entry)
{
    if (!m_settings.wavelogEnabled || m_wavelog == nullptr) return;
    WavelogClient::Config config;
    config.url = m_settings.wavelogUrl;
    config.apiKey = m_settings.wavelogApiKey;
    config.stationId = m_settings.wavelogStationId;
    config.allowInsecureHttp = m_settings.wavelogAllowInsecureHttp;
    const QString record = AdifLogbook::entryToAdif(entry);
    if (!config.isComplete()) {
        appendLog(uiText("wavelog_incomplete", "Wavelog/Cloudlog: %1 not sent - URL, API key or station location missing in Settings.").arg(entry.callsign));
        addWavelogPending(entry.callsign, record);
        return;
    }
    m_wavelogPendingInFlight.insert(WavelogPendingLog::qsoKey(record));
    m_wavelog->uploadQso(config, entry.callsign, record);
}

bool MainWindow::addWavelogPending(const QString &callsign, const QString &record)
{
    const QString path = WavelogPendingLog::defaultPath();
    QString error;
    if (WavelogPendingLog::add(path, record, &error)) {
        appendLog(uiText("wavelog_pending_added", "Wavelog/Cloudlog: %1 kept in %2 for a later upload (%3 pending).")
                      .arg(callsign, path).arg(WavelogPendingLog::records(path).size()));
        return true;
    }
    if (error.isEmpty()) return true;   // already there
    if (!m_wavelogPendingUnwritten.contains(record)) m_wavelogPendingUnwritten << record;
    appendLog(uiText("wavelog_pending_error", "Wavelog/Cloudlog: pending file %1 could not be updated: %2").arg(path, error), M3::LogLevel::Error);
    return false;
}

void MainWindow::writeWavelogPendingLeftovers()
{
    const QStringList leftovers = std::exchange(m_wavelogPendingUnwritten, {});
    for (const QString &record : leftovers) addWavelogPending(WavelogPendingLog::fieldValue(record, QStringLiteral("CALL")), record);
}

void MainWindow::retryPendingWavelogQsos()
{
    writeWavelogPendingLeftovers();
    if (!m_settings.wavelogEnabled || m_wavelog == nullptr) return;
    WavelogClient::Config config;
    config.url = m_settings.wavelogUrl;
    config.apiKey = m_settings.wavelogApiKey;
    config.stationId = m_settings.wavelogStationId;
    config.allowInsecureHttp = m_settings.wavelogAllowInsecureHttp;
    if (!config.isComplete()) return;
    const QStringList pending = WavelogPendingLog::records(WavelogPendingLog::defaultPath());
    int started = 0;
    for (const QString &record : pending) {
        const QString key = WavelogPendingLog::qsoKey(record);
        if (m_wavelogPendingInFlight.contains(key)) continue;   // its own retries are still running
        m_wavelogPendingInFlight.insert(key);
        m_wavelog->uploadQso(config, WavelogPendingLog::fieldValue(record, QStringLiteral("CALL")), record, false);
        ++started;
    }
    if (started > 0)
        appendLog(uiText("wavelog_pending_retry", "Wavelog/Cloudlog: sending %1 pending QSO(s) again.").arg(started));
}

// Radio status as WaveLogGate sends it: on every change of frequency, mode
// or TX power, and at least once a minute so the server keeps it current.
void MainWindow::publishWavelogRadio()
{
    if (!m_settings.wavelogRadioEnabled || m_wavelog == nullptr || !m_settings.hamlibCatEnabled) return;
    const qint64 hz = qRound64(m_lastRigFrequencyHz);
    if (hz <= 0 || m_settings.wavelogUrl.trimmed().isEmpty() || m_settings.wavelogApiKey.trimmed().isEmpty()) return;
    const QString mode = currentAdifMode().trimmed().toUpper();
    const double watts = m_rigTxWatts > 0.0 ? m_rigTxWatts : -1.0;
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    const bool changed = hz != m_wavelogRadioSentHz || mode != m_wavelogRadioSentMode ||
                         qAbs(watts - m_wavelogRadioSentWatts) >= 1.0;
    if (!changed && nowMs - m_wavelogRadioSentMs < 60000) return;
    m_wavelogRadioSentHz = hz;
    m_wavelogRadioSentMode = mode;
    m_wavelogRadioSentWatts = watts;
    m_wavelogRadioSentMs = nowMs;
    WavelogClient::Config config;
    config.url = m_settings.wavelogUrl;
    config.apiKey = m_settings.wavelogApiKey;
    config.allowInsecureHttp = m_settings.wavelogAllowInsecureHttp;
    m_wavelog->sendRadio(config, m_settings.wavelogRadioName, hz, mode, watts);
}

void MainWindow::updateQsoFormBands()
{
    // The band field follows the rig (CAT) unless the operator typed a band:
    // only an empty field or one m³ filled itself is updated.
    const QString band = m_lastRigFrequencyHz > 0.0 ? bandFromFrequencyHz(m_lastRigFrequencyHz) : QString();
    const QList<QsoFormWidgets *> forms = {m_rttyQsoForm, m_bpsk31QsoForm, m_mfskQsoForm, m_jttyQsoForm, m_cwQsoForm, m_hellQsoForm, m_msk144QsoForm, m_q65QsoForm, m_js8QsoForm};
    for (QsoFormWidgets *form : forms) {
        if (form == nullptr || form->band == nullptr) continue;
        QLineEdit *edit = form->band;
        const QString current = edit->text().trimmed();
        const QString autoBand = edit->property("m3AutoBand").toString();
        edit->setPlaceholderText(band.isEmpty() ? QStringLiteral("20m") : band);
        if (band.isEmpty() || (!current.isEmpty() && current != autoBand)) continue;
        if (current != band) edit->setText(band);
        edit->setProperty("m3AutoBand", band);
    }
}

void MainWindow::updateQsoUtcFields()
{
    const QString utc = QDateTime::currentDateTimeUtc().toString("yyyy-MM-dd HH:mm:ss 'UTC'");
    const QList<QsoFormWidgets *> forms = {m_rttyQsoForm, m_bpsk31QsoForm, m_mfskQsoForm, m_jttyQsoForm, m_cwQsoForm, m_hellQsoForm, m_msk144QsoForm, m_q65QsoForm, m_js8QsoForm};
    for (QsoFormWidgets *form : forms) {
        if (form != nullptr && form->utc != nullptr) {
            form->utc->setText(utc);
        }
    }
}

QString MainWindow::logbookRescuePath() const
{
    const QFileInfo logbook(m_logbook.fileName());
    const QByteArray id = QCryptographicHash::hash(logbook.absoluteFilePath().toUtf8(), QCryptographicHash::Sha1).toHex().left(10);
    return QFileInfo(WavelogPendingLog::defaultPath()).absolutePath() + QStringLiteral("/logbook-rescue/") +
        logbook.completeBaseName() + QLatin1Char('-') + QString::fromLatin1(id) + QStringLiteral(".adi");
}

void MainWindow::logbookUnsavedChanged(const LogbookEntry &entry, bool unsaved)
{
    if (!unsaved && m_rescuedQsos.isEmpty()) return;
    const QString record = AdifLogbook::entryToAdif(entry);
    const QString key = WavelogPendingLog::qsoKey(record);
    QString error;
    if (!unsaved) {
        const QString path = m_rescuedQsos.take(key);
        if (!path.isEmpty()) WavelogPendingLog::remove(path, record, &error);   // left behind: found as a duplicate at the next start
        return;
    }
    const QString path = m_rescuedQsos.value(key, logbookRescuePath());
    const bool added = WavelogPendingLog::add(path, record, &error, QStringLiteral(
        "MultiModeModem: emergency copy of QSOs that could not be saved to the logbook\n%1\n"
        "They are saved there at the next start and then removed here.").arg(QString(m_logbook.fileName()).replace(QLatin1Char('<'), QLatin1Char('_'))));
    if (!error.isEmpty()) {
        appendLog(uiText("logbook_rescue_failed", "Logbook: emergency copy of the QSO with %1 could not be written: %2").arg(entry.callsign, error), M3::LogLevel::Error);
        return;
    }
    m_rescuedQsos.insert(key, path);
    if (added) appendLog(uiText("logbook_rescue_kept", "Logbook: QSO with %1 is not saved yet; emergency copy in %2.").arg(entry.callsign, path), M3::LogLevel::Error);
}

// After every successful load of the logbook: QSOs an earlier session could not save.
void MainWindow::restoreRescuedQsos()
{
    const QString path = logbookRescuePath();
    if (m_logbookStore == nullptr || !QFile::exists(path)) return;
    for (const QString &record : WavelogPendingLog::records(path)) {
        const QString key = WavelogPendingLog::qsoKey(record);
        if (m_rescuedQsos.contains(key)) continue;   // of this session: the store itself tries again
        const auto parsed = AdifLogbook::parseAdif(record);
        if (parsed.size() != 1) continue;
        const LogbookEntry entry = parsed.first();
        m_rescuedQsos.insert(key, path);
        m_logbookStore->append(entry, [this, entry](int count, const QString &error) {
            if (count < 0) {
                appendLog(QStringLiteral("QSO save failed: ") + localizedLogbookMessage(error, m_logbook), M3::LogLevel::Error);
                return;
            }
            appendLog(uiText("logbook_rescue_restored", "Logbook: QSO with %1 from the emergency copy saved.").arg(entry.callsign));
            if (count > 0) {
                queueLogbookIndexAdd(entry);
                broadcastLoggedQsoUdp(entry);
                uploadLoggedQsoToWavelog(entry);
                refreshLogbookHighlights(true);
                refreshQsoMaps();
            }
        }, false, true);
    }
}

bool MainWindow::addQsoToLogFromForm(QsoFormWidgets *form)
{
    if (m_pendingLogForms.contains(form)) {
        if (!m_logbookStore->busy()) m_logbookStore->retryFailed();
        return false;
    }
    if (m_closeAwaitingLogbook || form == nullptr || form->callsign == nullptr) {
        return false;
    }

    const bool contestForm = (form == m_rttyQsoForm || form == m_cwQsoForm);
    const RttyContestProfile *contestProfile = (contestForm && m_chkRttyContestMode != nullptr && m_chkRttyContestMode->isChecked())
                                                   ? currentRttyContestProfile()
                                                   : nullptr;
    if (contestProfile != nullptr) {
        updateRttyContestBandFromCat();
    }

    LogbookEntry entry;
    entry.callsign = AdifLogbook::normalizeCallsign(form->callsign->text());
    entry.rstSent = form->rstSent != nullptr ? form->rstSent->text().trimmed().toUpper() : QStringLiteral("599");
    entry.rstReceived = form->rstReceived != nullptr ? form->rstReceived->text().trimmed().toUpper() : QStringLiteral("599");
    entry.band = form->band != nullptr ? form->band->text().trimmed().toLower() : QString();
    if (entry.band.isEmpty() && m_lastRigFrequencyHz > 0.0)   // never log without a band
        entry.band = bandFromFrequencyHz(m_lastRigFrequencyHz).toLower();
    entry.mode = form->mode != nullptr ? form->mode->text().trimmed().toUpper() : currentAdifMode();
    entry.grid = form->grid != nullptr ? form->grid->text().trimmed().toUpper() : QString();
    entry.utc = QDateTime::currentDateTimeUtc();
    entry.utcEnd = entry.utc;
    entry.adifFields.insert(QStringLiteral("APP_M3_QSO_ID"), QUuid::createUuid().toString(QUuid::WithoutBraces));
    entry.stationCallsign = stationCallsign();
    entry.operatorCall = operatorCallsign();
    if (m_lastRigFrequencyHz > 0.0) entry.freq = QString::number(m_lastRigFrequencyHz / 1.0e6, 'f', 6);

    if (entry.callsign.isEmpty()) {
        QMessageBox::information(this,
                                 uiText("add_qso_to_log", "Add QSO to log"),
                                 uiText("insert_correspondent_callsign", "Insert the correspondent callsign first."));
        return false;
    }

    const bool snrReport = form == m_jttyQsoForm || form == m_js8QsoForm || form == m_msk144QsoForm || form == m_q65QsoForm;   // an unknown SNR stays empty in the log
    if (!snrReport && entry.rstSent.isEmpty()) {
        entry.rstSent = QStringLiteral("599");
    }
    if (!snrReport && entry.rstReceived.isEmpty()) {
        entry.rstReceived = QStringLiteral("599");
    }
    if (entry.mode.isEmpty()) {
        entry.mode = currentAdifMode();
    }

    if (contestProfile != nullptr) {
        QStringList missing;
        if (!contestProfile->bands.isEmpty() && !contestProfile->bands.contains(entry.band)) missing << QStringLiteral("Band");
        for (bool sent : {true, false}) {
            const auto &fields = sent ? contestProfile->sentFields : contestProfile->receivedFields;
            for (const auto &field : fields) {
                if (!rttyContestConditionMatches(field.when, &entry, entry.callsign)) continue;
                const QString value = rttyContestFieldValue(field, sent);
                if ((field.required && value.isEmpty()) ||
                    (!value.isEmpty() && !field.regex.isEmpty() && !QRegularExpression(field.regex, QRegularExpression::CaseInsensitiveOption).match(value).hasMatch()) ||
                    (field.type == QStringLiteral("zone") && !value.isEmpty() && (value.toInt() < 1 || value.toInt() > 40)))
                    missing << (sent ? QStringLiteral("TX ") : QStringLiteral("RX ")) + field.label;
            }
        }
        if (!missing.isEmpty()) {
            QMessageBox::warning(this, QStringLiteral("Contest"), QStringLiteral("Invalid / missing: %1").arg(missing.join(QStringLiteral(", "))));
            return false;
        }
        entry.adifFields.insert(QStringLiteral("CONTEST_ID"), contestProfile->cabrilloId);
        ensureRttyContestSession(false);
        entry.adifFields.insert(contestAdifRuleKey(), contestProfile->id);
        entry.adifFields.insert(contestAdifSessionKey(), m_rttyContestActiveSessionId);
        entry.adifFields.insert(QStringLiteral("STX_STRING"), rttyContestExchange(true));
        entry.adifFields.insert(QStringLiteral("SRX_STRING"), rttyContestExchange(false));
        for (const RttyContestFieldRule &field : contestProfile->sentFields) {
            const QString value = rttyContestFieldValue(field, true);
            if (!value.isEmpty()) {
                entry.adifFields.insert(contestFieldAdifKey(QStringLiteral("TX"), field.id), value);
                if (field.id == QStringLiteral("SERIAL")) entry.adifFields.insert(QStringLiteral("STX"), value);
                if (field.id == QStringLiteral("CQZONE")) entry.adifFields.insert(QStringLiteral("MY_CQ_ZONE"), value);
            }
        }
        for (const RttyContestFieldRule &field : contestProfile->receivedFields) {
            const QString value = rttyContestFieldValue(field, false);
            if (!value.isEmpty()) {
                entry.adifFields.insert(contestFieldAdifKey(QStringLiteral("RX"), field.id), value);
                if (field.id == QStringLiteral("SERIAL")) entry.adifFields.insert(QStringLiteral("SRX"), value);
                if (field.id == QStringLiteral("CQZONE")) entry.adifFields.insert(QStringLiteral("CQZ"), value);
                if (field.id == QStringLiteral("QTH")) {
                    QString state = value;
                    if (value == QStringLiteral("NF") || value == QStringLiteral("LB")) state = QStringLiteral("NL");
                    else if (value == QStringLiteral("NWT")) state = QStringLiteral("NT");
                    else if (value == QStringLiteral("PEI")) state = QStringLiteral("PE");
                    entry.adifFields.insert(QStringLiteral("STATE"), state);
                }
                if (field.type == QStringLiteral("locator") && entry.grid.isEmpty()) entry.grid = value;
            }
        }
    }

    if (contestProfile && contestProfile->id == QStringLiteral("cq_ww_rtty")) {
        if (entry.freq.isEmpty()) {
            bool accepted = false;
            const double mhz = QInputDialog::getDouble(this, QStringLiteral("CQ WW RTTY"),
                QStringLiteral("MHz"), 14.085, 1.0, 30.0, 6, &accepted);
            if (!accepted) return false;
            entry.freq = QString::number(mhz, 'f', 6);
        }
        const QString why = CqWwRtty::validate(entry);
        if (!why.isEmpty()) {
            QMessageBox::warning(this, QStringLiteral("CQ WW RTTY"), why);
            return false;
        }
    }
    const bool wasKnown = m_logbook.containsCallsign(entry.callsign);
    const QString sessionId = m_rttyContestActiveSessionId;
    const QString profileId = contestProfile ? contestProfile->id : QString();
    const bool contest = contestProfile != nullptr;
    const int sentSerial = entry.adifFields.value(QStringLiteral("STX")).toInt();
    const QString serialSettingsKey = contestSettingsRoot() + QStringLiteral("/serial/%1").arg(profileId);
    const QString receivedExchange = entry.adifFields.value(QStringLiteral("SRX_STRING"));
    if (contest && sentSerial > 0 && m_spinRttyContestSerial && m_spinRttyContestSerial->value() <= sentSerial) {
        const QSignalBlocker blocker(m_spinRttyContestSerial);
        m_spinRttyContestSerial->setValue(sentSerial + 1);
        QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
        settings.setValue(serialSettingsKey, sentSerial + 1);
        refreshTextMacroButtons();
    }
    m_pendingLogForms.insert(form);
    if (form->addButton) form->addButton->setEnabled(false);
    m_logbookStore->append(entry, [this, form, entry, wasKnown, sessionId, profileId, contest,
                                  sentSerial, serialSettingsKey, receivedExchange](int count, const QString &error) {
        if (form->addButton) form->addButton->setEnabled(true);
        if (count < 0) {
            appendLog(QStringLiteral("QSO save failed: ") + localizedLogbookMessage(error, m_logbook), M3::LogLevel::Error);
            if (!m_txBlockedForShutdown)   // no dialog may hold up the end of the session
                QMessageBox::warning(this, uiText("add_qso_to_log", "Add QSO to log"),
                                 uiText("cannot_save_logbook", "Cannot save logbook: %1").arg(localizedLogbookMessage(error, m_logbook)));
            return;
        }
        m_pendingLogForms.remove(form);
        if (count > 0) {
            queueLogbookIndexAdd(entry);
            broadcastLoggedQsoUdp(entry);
            uploadLoggedQsoToWavelog(entry);
        }
        appendLog(QStringLiteral("Logged QSO: %1 %2 %3 %4%5")
            .arg(entry.callsign, entry.rstSent, entry.rstReceived, entry.mode,
                 wasKnown ? QStringLiteral(" (worked before)") : QString()));
        refreshLogbookHighlights(true);
        refreshQsoMaps();
        const auto *currentProfile = currentRttyContestProfile();
        const bool sameContest = contest && sessionId == m_rttyContestActiveSessionId &&
            currentProfile && currentProfile->id == profileId;
        if (contest && sentSerial > 0) {
            QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
            const int nextSerial = qMax(sentSerial + 1, settings.value(serialSettingsKey, 1).toInt());
            settings.setValue(serialSettingsKey, nextSerial);
            if (sameContest && m_spinRttyContestSerial && m_spinRttyContestSerial->value() <= sentSerial) {
                const QSignalBlocker blocker(m_spinRttyContestSerial);
                m_spinRttyContestSerial->setValue(nextSerial);
            }
        }
        if (sameContest) {
            if (count > 0) ++m_rttyContestSessionQsoCount;
            // Do not erase a new correspondent/exchange typed while disk I/O ran.
            if (AdifLogbook::normalizeCallsign(form->callsign->text()) == entry.callsign &&
                rttyContestExchange(false) == receivedExchange) {
                form->callsign->clear();
                for (auto *edit : m_rttyContestReceivedFieldEdits) if (edit) edit->clear();
            }
            refreshRttyContestScore();
            refreshTextMacroButtons();
        }
        if (!contest && !m_closeAwaitingLogbook && !m_txBlockedForShutdown)
            QMessageBox::information(this, uiText("add_qso_to_log", "Add QSO to log"),
                uiText("qso_saved_to_adif", "QSO with %1 saved to ADIF logbook.%2").arg(entry.callsign, QString()));
    });
    return true; // accepted; success is reported only after durable commit
}

QString MainWindow::extractCallsignFromText(const QString &text) const
{
    const QRegularExpression re(QStringLiteral("(?<![A-Z0-9/])(?:[A-Z0-9]{1,4}/)?[A-Z0-9]{1,3}[0-9][A-Z]{1,4}(?:/[A-Z0-9]{1,4})?(?![A-Z0-9/])"),
                                QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch match = re.match(text.toUpper());
    if (match.hasMatch()) {
        return AdifLogbook::normalizeCallsign(match.captured(0));
    }

    const QStringList parts = text.simplified().split(QLatin1Char(' '));
    for (const QString &part : parts) {
        const QString normalized = AdifLogbook::normalizeCallsign(part);
        if (!normalized.isEmpty()) {
            return normalized;
        }
    }
    return QString();
}

void MainWindow::installRxTextContextMenu(QPlainTextEdit *terminal)
{
    if (terminal == nullptr) {
        return;
    }

    if (terminal->viewport() != nullptr) {
        terminal->viewport()->installEventFilter(this);
        terminal->viewport()->setCursor(Qt::IBeamCursor);
    }

    terminal->setToolTip(uiText("callsign_underline_help", "Underlined calls are recognised by their text format. Colours show local logbook status, not QRZ verification. Click a call to select it and view its station details."));
    terminal->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(terminal, &QPlainTextEdit::customContextMenuRequested,
            this, [this, terminal](const QPoint &pos) {
                QMenu *menu = terminal->createStandardContextMenu();
                menu->setStyleSheet(QStringLiteral("QMenu::item { padding: 6px 26px; }"));
                const QString selected = terminal->textCursor().selectedText().trimmed();
                if (!selected.isEmpty()) {
                    menu->addSeparator();
                    QAction *callAction = menu->addAction("Send selection to log: Callsign");
                    QAction *rstSentAction = menu->addAction("Send selection to log: RST sent");
                    QAction *rstReceivedAction = menu->addAction("Send selection to log: RST received");
                    QAction *bandAction = menu->addAction("Send selection to log: Band");
                    QAction *modeAction = menu->addAction("Send selection to log: Mode");
                    QAction *gridAction = menu->addAction("Send selection to log: Grid square");

                    connect(callAction, &QAction::triggered,
                            this, [this, terminal]() { sendSelectedRxTextToQsoField(terminal, "CALL"); });
                    connect(rstSentAction, &QAction::triggered,
                            this, [this, terminal]() { sendSelectedRxTextToQsoField(terminal, "RST_SENT"); });
                    connect(rstReceivedAction, &QAction::triggered,
                            this, [this, terminal]() { sendSelectedRxTextToQsoField(terminal, "RST_RCVD"); });
                    connect(bandAction, &QAction::triggered,
                            this, [this, terminal]() { sendSelectedRxTextToQsoField(terminal, "BAND"); });
                    connect(modeAction, &QAction::triggered,
                            this, [this, terminal]() { sendSelectedRxTextToQsoField(terminal, "MODE"); });
                    connect(gridAction, &QAction::triggered,
                            this, [this, terminal]() { sendSelectedRxTextToQsoField(terminal, "GRID"); });
                }
                menu->exec(terminal->viewport()->mapToGlobal(pos));
                delete menu;
            });
}

void MainWindow::sendSelectedRxTextToQsoField(QPlainTextEdit *terminal, const QString &fieldName)
{
    if (terminal == nullptr) {
        return;
    }

    QsoFormWidgets *form = qsoFormForTerminal(terminal);
    if (form == nullptr) {
        return;
    }

    QString selected = terminal->textCursor().selectedText().trimmed();
    selected.replace(QChar::ParagraphSeparator, ' ');
    selected = selected.simplified();
    if (selected.isEmpty()) {
        return;
    }

    if (fieldName == "CALL" && form->callsign != nullptr) {
        form->callsign->setText(extractCallsignFromText(selected));
    } else if (fieldName == "RST_SENT" && form->rstSent != nullptr) {
        form->rstSent->setText(selected.left(8).toUpper());
    } else if (fieldName == "RST_RCVD" && form->rstReceived != nullptr) {
        form->rstReceived->setText(selected.left(8).toUpper());
    } else if (fieldName == "BAND" && form->band != nullptr) {
        form->band->setText(selected.left(12).toLower());
    } else if (fieldName == "MODE" && form->mode != nullptr) {
        form->mode->setText(selected.left(16).toUpper());
    } else if (fieldName == "GRID" && form->grid != nullptr) {
        form->grid->setText(selected.left(8).toUpper());
    }
}

QString MainWindow::textAssistConsumerId(QPlainTextEdit *terminal) const
{
    if (terminal == m_txtRttyRx) return QStringLiteral("RTTY");
    if (terminal == m_txtBpsk31Rx) return QStringLiteral("PSK");
    if (terminal == m_txtMfskRx) return QStringLiteral("MFSK");
    if (terminal == m_txtJttyRx) return QStringLiteral("JTTY");
    if (terminal == m_txtCwRx) return QStringLiteral("CW_A");
    if (terminal == m_txtCwRxB) return QStringLiteral("CW_B");
    return QString();
}

QPlainTextEdit *MainWindow::textAssistTerminal(const QString &consumerId) const
{
    if (consumerId == QStringLiteral("RTTY")) return m_txtRttyRx;
    if (consumerId == QStringLiteral("PSK")) return m_txtBpsk31Rx;
    if (consumerId == QStringLiteral("MFSK")) return m_txtMfskRx;
    if (consumerId == QStringLiteral("JTTY")) return m_txtJttyRx;
    if (consumerId == QStringLiteral("CW_A")) return m_txtCwRx;
    if (consumerId == QStringLiteral("CW_B")) return m_txtCwRxB;
    return nullptr;
}

QString MainWindow::textAssistMode(QPlainTextEdit *terminal) const
{
    if (terminal == m_txtRttyRx) return QStringLiteral("RTTY");
    if (terminal == m_txtBpsk31Rx) {
        const QString variant = m_cmbBpsk31Variant != nullptr ? m_cmbBpsk31Variant->currentData().toString().trimmed().toUpper() : QString();
        return variant.isEmpty() ? QStringLiteral("BPSK31") : variant;
    }
    if (terminal == m_txtMfskRx) {
        const QString variant = m_cmbMfskVariant != nullptr ? m_cmbMfskVariant->currentData().toString().trimmed().toUpper() : QString();
        return variant.isEmpty() ? QStringLiteral("MFSK16") : variant;
    }
    if (terminal == m_txtJttyRx) return QStringLiteral("JTTY");
    if (terminal == m_txtCwRx || terminal == m_txtCwRxB) return QStringLiteral("CW");
    return currentAdifMode();
}

bool MainWindow::textAssistContestEnabled(QPlainTextEdit *terminal) const
{
    if (m_chkRttyContestMode == nullptr || !m_chkRttyContestMode->isChecked() || currentRttyContestProfile() == nullptr) return false;
    if (contestContextIsCw()) return terminal == m_txtCwRx || terminal == m_txtCwRxB;
    return terminal == m_txtRttyRx;
}

LogbookIndexWorker::ContestConfig MainWindow::currentLogbookContestConfig() const
{
    LogbookIndexWorker::ContestConfig config;
    const RttyContestProfile *profile = currentRttyContestProfile();
    if (profile == nullptr || m_chkRttyContestMode == nullptr || !m_chkRttyContestMode->isChecked()) return config;
    config.active = true;
    config.mode = contestModeForLog();
    config.sessionId = m_rttyContestActiveSessionId;
    config.ruleId = profile->id;
    config.cabrilloId = profile->cabrilloId;
    config.sessionAdifKey = contestAdifSessionKey();
    config.ruleAdifKey = contestAdifRuleKey();
    config.dupeScope = profile->dupeScope;
    config.periods = profile->periods;
    return config;
}

void MainWindow::queueLogbookIndexRebuild()
{
    invalidateFtLogbookCache();
    if (m_logbookIndexWorker == nullptr) return;
    const auto records = m_logbook.records(); // Qt implicit sharing: no GUI record-vector copy.
    const LogbookIndexWorker::ContestConfig config = currentLogbookContestConfig();
    LogbookIndexWorker *worker = m_logbookIndexWorker;
    QMetaObject::invokeMethod(worker, [worker, records, config]() {
        worker->rebuildFromRecords(records, config);
    }, Qt::QueuedConnection);
}

void MainWindow::queueContestIndexRebuild()
{
    if (m_logbookIndexWorker == nullptr) return;
    const auto records = m_logbook.records(); // Qt implicit sharing: no GUI record-vector copy.
    const LogbookIndexWorker::ContestConfig config = currentLogbookContestConfig();
    LogbookIndexWorker *worker = m_logbookIndexWorker;
    QMetaObject::invokeMethod(worker, [worker, records, config]() {
        worker->setContestConfigFromRecords(records, config);
    }, Qt::QueuedConnection);
}

void MainWindow::queueLogbookIndexAdd(const LogbookEntry &entry)
{
    invalidateFtLogbookCache();
    if (m_logbookIndexWorker == nullptr) return;
    LogbookIndexWorker *worker = m_logbookIndexWorker;
    QMetaObject::invokeMethod(worker, [worker, entry]() { worker->addEntry(entry); }, Qt::QueuedConnection);
}

void MainWindow::highlightCallsignsInTerminal(QPlainTextEdit *terminal, bool recentOnly)
{
    if (terminal == nullptr || terminal->document() == nullptr || m_textAssistWorker == nullptr) return;
    const QString consumerId = textAssistConsumerId(terminal);
    if (consumerId.isEmpty()) return;

    const int documentEnd = safeDocumentEndPosition(terminal->document());
    if (documentEnd <= 0) return;
    constexpr int kLiveHighlightTailCharacters = 4096;
    constexpr int kTokenBoundaryMargin = 64;
    int scanStart = recentOnly ? qMax(0, documentEnd - kLiveHighlightTailCharacters) : 0;
    if (recentOnly && scanStart > 0) scanStart = qMax(0, scanStart - kTokenBoundaryMargin);

    QTextCursor readCursor(terminal->document());
    if (!selectDocumentRange(readCursor, scanStart, documentEnd)) return;
    QString text = readCursor.selectedText();
    text.replace(QChar::ParagraphSeparator, QLatin1Char('\n'));
    if (text.isEmpty()) return;

    const quint64 requestId = ++m_textAssistRequestCounter;
    m_textAssistLatestRequest.insert(terminal, requestId);
    m_textAssistPendingTerminal.insert(requestId, terminal);
    m_textAssistPendingGeneration.insert(requestId, m_textTerminalGeneration.value(terminal, 0));
    m_textAssistPendingScanStart.insert(requestId, scanStart);
    m_textAssistPendingScanEnd.insert(requestId, documentEnd);
    const bool contestScoped = textAssistContestEnabled(terminal);
    m_textAssistPendingContestScoped.insert(requestId, contestScoped);
    QsoFormWidgets *form = qsoFormForTerminal(terminal);
    m_textAssistPendingBand.insert(requestId, form != nullptr && form->band != nullptr ? form->band->text().trimmed().toLower() : QString());
    const RttyContestProfile *profile = currentRttyContestProfile();
    m_textAssistPendingPeriod.insert(requestId, profile != nullptr ? rttyContestPeriodId(*profile, QDateTime::currentDateTimeUtc()) : QString());

    const QString mode = textAssistMode(terminal);
    const QString ownCall = stationCallsign();
    const RttyContestProfile profileCopy = profile != nullptr ? *profile : RttyContestProfile();
    TextAssistWorker *worker = m_textAssistWorker;
    QMetaObject::invokeMethod(worker,
                              [worker, requestId, consumerId, text = std::move(text), scanStart, mode, ownCall, contestScoped, profileCopy]() {
                                  worker->analyze(requestId, consumerId, text, scanStart, mode, ownCall, contestScoped, profileCopy);
                              },
                              Qt::QueuedConnection);
}

void MainWindow::handleTextAssistAnalysisReady(quint64 requestId,
                                                const QString &consumerId,
                                                const QVariantList &annotations,
                                                const QVariantMap &contestCandidate,
                                                const QVariantList &heardStations)
{
    QPlainTextEdit *terminal = textAssistTerminal(consumerId);
    if (terminal == nullptr || m_textAssistLatestRequest.value(terminal) != requestId ||
        m_textAssistPendingGeneration.value(requestId) != m_textTerminalGeneration.value(terminal, 0)) {
        m_textAssistPendingTerminal.remove(requestId);
        m_textAssistPendingGeneration.remove(requestId);
        m_textAssistPendingScanStart.remove(requestId);
        m_textAssistPendingScanEnd.remove(requestId);
        m_textAssistPendingContestScoped.remove(requestId);
        m_textAssistPendingBand.remove(requestId);
        m_textAssistPendingPeriod.remove(requestId);
        return;
    }

    m_textAssistPendingAnnotations.insert(requestId, annotations);
    m_textAssistPendingContest.insert(requestId, contestCandidate);
    m_textAssistPendingHeard.insert(requestId, heardStations);

    QStringList calls;
    QSet<QString> unique;
    for (const QVariant &item : annotations) {
        const QVariantMap annotation = item.toMap();
        if (annotation.value(QStringLiteral("kind")).toString() != QStringLiteral("call")) continue;
        const QString call = AdifLogbook::normalizeCallsign(annotation.value(QStringLiteral("value")).toString());
        if (!call.isEmpty() && !unique.contains(call)) {
            unique.insert(call);
            calls.push_back(call);
        }
    }

    if (m_logbookIndexWorker == nullptr || calls.isEmpty()) {
        applyTextAssistResult(requestId, QStringList());
        return;
    }
    const bool contestScoped = m_textAssistPendingContestScoped.value(requestId, false);
    const QString band = m_textAssistPendingBand.value(requestId);
    const QString period = m_textAssistPendingPeriod.value(requestId);
    LogbookIndexWorker *worker = m_logbookIndexWorker;
    QMetaObject::invokeMethod(worker,
                              [worker, requestId, consumerId, calls, contestScoped, band, period]() {
                                  worker->lookup(requestId, consumerId, calls, contestScoped, band, period);
                              },
                              Qt::QueuedConnection);
}

void MainWindow::handleLogbookLookupReady(quint64 requestId,
                                           const QString &consumerId,
                                           const QStringList &workedCalls)
{
    Q_UNUSED(consumerId)
    applyTextAssistResult(requestId, workedCalls);
}

QVariantMap MainWindow::makeFtLogbookQuery(const QString &call,
                                            const QString &band,
                                            const QString &mode,
                                            const QString &dxcc,
                                            const QString &grid,
                                            int recentHours,
                                            int recentBandModeMinutes) const
{
    return m_ftLogbookLookup.makeQuery(call, band, mode, dxcc, grid, recentHours, recentBandModeMinutes);
}

QVariantMap MainWindow::cachedFtLogbookStatus(const QVariantMap &query) const
{
    return m_ftLogbookLookup.cached(query);
}

void MainWindow::queueFtLogbookQueries(const QVariantList &queries)
{
    if (m_logbookIndexWorker == nullptr || queries.isEmpty()) return;
    const QVariantList pending = m_ftLogbookLookup.takeUnasked(queries);
    if (pending.isEmpty()) return;
    const quint64 requestId = m_ftLogbookLookup.nextRequestId();
    LogbookIndexWorker *worker = m_logbookIndexWorker;
    QMetaObject::invokeMethod(worker, [worker, requestId, pending]() {
        worker->lookupFt(requestId, QStringLiteral("FT_CACHE"), pending);
    }, Qt::QueuedConnection);
}

void MainWindow::queueFtLogbookQueriesForDecode(const Ft8RxDecoder::Decode &decode, bool retryAutoQso)
{
    const QString myCall = stationCallsign();
    const ParsedFt8Message parsed = parseFt8MessageText(decode.message, myCall);
    const QStringList calls = ft8HighlightCandidateCallsigns(parsed, myCall);
    if (calls.isEmpty()) return;
    const QString band = (m_cmbFt8Band != nullptr) ? m_cmbFt8Band->currentText().trimmed().toLower()
                                                   : m_settings.ft8Band.trimmed().toLower();
    const QString mode = currentAdifMode().trimmed().toUpper();
    const int recentHours = kFtLogbookRecentHours;
    QVariantList queries;
    QSet<QString> seen;
    for (const QString &rawCall : calls) {
        const QString call = AdifLogbook::normalizeCallsign(rawCall);
        if (call.isEmpty() || seen.contains(call)) continue;
        seen.insert(call);
        QString grid;
        if (FtDecodedText::callMatches(call, parsed.senderCall) || parsed.cq) grid = parsed.grid;
        if (!FtDecodedText::isGrid(grid.left(4)) || FtDecodedText::isAckLikeGridTrap(grid.left(4))) {
            grid = m_ftSession.knownGridFor(call);
        }
        const CtyCountryFile::LookupResult cty = CtyCountryFile::instance().lookupCallsign(call);
        const QVariantMap query = makeFtLogbookQuery(call,
                                                     band,
                                                     mode,
                                                     cty.valid ? cty.entity.dxcc : QString(),
                                                     grid,
                                                     recentHours,
                                                     0);
        queries.push_back(query);
        const QString autoTargetCall = parsed.cq ? ft8CqCallsignFromMessage(parsed) : ft8QsoEndSender(parsed);
        if (retryAutoQso && !autoTargetCall.isEmpty() && FtDecodedText::callMatches(call, autoTargetCall)) {
            const QString key = query.value(QStringLiteral("cacheKey")).toString();
            if (!key.isEmpty() && cachedFtLogbookStatus(query).isEmpty()) {
                QVector<Ft8RxDecoder::Decode> &waiting = m_ftPendingAutoQsoByKey[key];
                bool duplicate = false;
                for (const Ft8RxDecoder::Decode &queued : std::as_const(waiting)) {
                    if (queued.slotStartUtcMs == decode.slotStartUtcMs &&
                        queued.message.trimmed().compare(decode.message.trimmed(), Qt::CaseInsensitive) == 0 &&
                        qAbs(queued.frequencyHz - decode.frequencyHz) <= 12) {
                        duplicate = true;
                        break;
                    }
                }
                if (!duplicate) waiting.push_back(decode);
                if (canCollectFt8FullAutoCqs()) traceFtAutomation("candidate.wait", "logbook_lookup",
                    {{"candidate_call",call},{"rx_slot_utc_ms",decode.slotStartUtcMs},{"rx_message",decode.message}},true);
            }
        }
    }
    queueFtLogbookQueries(queries);
}

void MainWindow::handleFtLogbookLookupReady(quint64 requestId,
                                             const QString &consumerId,
                                             const QVariantList &results)
{
    Q_UNUSED(requestId)
    Q_UNUSED(consumerId)

    QSet<QString> answeredCalls;
    for (const QVariant &item : results) {
        const QVariantMap status = item.toMap();
        const QString key = m_ftLogbookLookup.accept(status);
        if (key.isEmpty()) continue;   // keyless or from before the last invalidation
        answeredCalls.insert(FtLogbookLookup::callOfKey(key));

        const QVector<Ft8RxDecoder::Decode> waiting = m_ftPendingAutoQsoByKey.take(key);
        for (const Ft8RxDecoder::Decode &decode : waiting) {
            if (canCollectFt8FullAutoCqs()) {
                traceFtAutomation("candidate.lookup", "logbook_ready", {{"rx_message",decode.message},{"rx_slot_utc_ms",decode.slotStartUtcMs}},true);
                tryStartFt8FullAutoQso(decode, status);
            }
        }
    }
    // Only the rows of the stations answered are coloured again (all rows: refreshFt8DecodeWorkedHighlights, after a
    // filter change or a logged QSO). Answers in quick succession are restyled together.
    if (answeredCalls.isEmpty()) return;
    m_ftHighlightRefreshCalls.unite(answeredCalls);
    if (!m_ftHighlightRefreshPending) {
        m_ftHighlightRefreshPending = true;
        QTimer::singleShot(0, this, [this]() {
            m_ftHighlightRefreshPending = false;
            refreshFt8DecodeRowsForCalls(std::exchange(m_ftHighlightRefreshCalls, {}));
        });
    }
}

void MainWindow::invalidateFtLogbookCache()
{
    m_ftLogbookLookup.invalidate();
    m_ftPendingAutoQsoByKey.clear();
}

void MainWindow::applyTextAssistContestCandidate(const QVariantMap &candidate)
{
    if (candidate.isEmpty() || m_chkRttyContestMode == nullptr || !m_chkRttyContestMode->isChecked()) return;
    const RttyContestProfile *profile = currentRttyContestProfile();
    QsoFormWidgets *form = contestQsoForm();
    if (profile == nullptr || form == nullptr) return;

    const QString dxCall = AdifLogbook::normalizeCallsign(candidate.value(QStringLiteral("dxCall")).toString());
    if (dxCall.isEmpty() || form->callsign == nullptr) return;
    const QString current = AdifLogbook::normalizeCallsign(form->callsign->text());
    // An exchange from another caller must never populate the selected QSO.
    if (!current.isEmpty() && current != dxCall) return;
    form->callsign->setText(dxCall);
    const QVariantMap fields = candidate.value(QStringLiteral("fields")).toMap();
    for (const RttyContestFieldRule &field : profile->receivedFields) {
        if (field.type == QStringLiteral("call") || !fields.contains(field.id)) continue;
        if (!rttyContestConditionMatches(field.when, nullptr, dxCall)) continue;
        const QString value = fields.value(field.id).toString().trimmed().toUpper();
        if (value.isEmpty()) continue;
        if (field.type == QStringLiteral("rst") && form->rstReceived != nullptr) form->rstReceived->setText(value);
        else if (field.type == QStringLiteral("locator") && form->grid != nullptr) form->grid->setText(value);
        else if (m_rttyContestReceivedFieldEdits.contains(field.id) && m_rttyContestReceivedFieldEdits.value(field.id) != nullptr)
            m_rttyContestReceivedFieldEdits.value(field.id)->setText(value);
    }
}

void MainWindow::applyTextAssistResult(quint64 requestId, const QStringList &workedCalls)
{
    QPointer<QPlainTextEdit> terminal = m_textAssistPendingTerminal.value(requestId);
    if (terminal.isNull() || m_textAssistLatestRequest.value(terminal.data()) != requestId ||
        m_textAssistPendingGeneration.value(requestId) != m_textTerminalGeneration.value(terminal.data(), 0)) {
        m_textAssistPendingTerminal.remove(requestId);
        m_textAssistPendingGeneration.remove(requestId);
        m_textAssistPendingScanStart.remove(requestId);
        m_textAssistPendingScanEnd.remove(requestId);
        m_textAssistPendingAnnotations.remove(requestId);
        m_textAssistPendingContest.remove(requestId);
        m_textAssistPendingHeard.remove(requestId);
        m_textAssistPendingContestScoped.remove(requestId);
        m_textAssistPendingBand.remove(requestId);
        m_textAssistPendingPeriod.remove(requestId);
        return;
    }

    const int scanStart = m_textAssistPendingScanStart.value(requestId, 0);
    const int scanEnd = qMin(m_textAssistPendingScanEnd.value(requestId, 0), safeDocumentEndPosition(terminal->document()));
    const QVariantList annotations = m_textAssistPendingAnnotations.value(requestId);
    const QVariantMap contestCandidate = m_textAssistPendingContest.value(requestId);
    const QVariantList heardStations = m_textAssistPendingHeard.value(requestId);
    QSet<QString> workedSet;
    for (const QString &call : workedCalls) workedSet.insert(AdifLogbook::normalizeCallsign(call));

    const int cursorPosition = terminal->textCursor().position();
    QSignalBlocker blocker(terminal.data());
    QTextCursor cursor(terminal->document());
    QTextCharFormat normal;
    normal.setForeground(terminal->palette().color(QPalette::Text));
    normal.setFontUnderline(false);
    normal.setFontStrikeOut(false);
    normal.setUnderlineStyle(QTextCharFormat::NoUnderline);
    if (scanEnd > scanStart && selectDocumentRange(cursor, scanStart, scanEnd)) cursor.mergeCharFormat(normal);

    for (const QVariant &item : annotations) {
        const QVariantMap annotation = item.toMap();
        const QString kind = annotation.value(QStringLiteral("kind")).toString();
        const int start = qBound(scanStart, annotation.value(QStringLiteral("start")).toInt(), scanEnd);
        const int end = qBound(start, start + annotation.value(QStringLiteral("length")).toInt(), scanEnd);
        if (end <= start || !selectDocumentRange(cursor, start, end)) continue;
        QTextCharFormat fmt;
        if (kind == QStringLiteral("call")) {
            const QString call = AdifLogbook::normalizeCallsign(annotation.value(QStringLiteral("value")).toString());
            const bool worked = workedSet.contains(call);
            const QColor color = M3Ui::themeColor(worked ? M3Ui::ThemeColorRole::Negative
                                                               : M3Ui::ThemeColorRole::Positive);
            fmt.setForeground(color);
            fmt.setFontUnderline(true);
            fmt.setUnderlineColor(color);
            fmt.setUnderlineStyle(QTextCharFormat::SingleUnderline);
            if (worked && m_settings.logbookStrikeWorkedCalls) fmt.setFontStrikeOut(true);
        } else if (kind == QStringLiteral("locator")) {
            const QColor color = M3Ui::themeColor(M3Ui::ThemeColorRole::RxSecondary);
            fmt.setForeground(color);
            fmt.setFontUnderline(true);
            fmt.setUnderlineColor(color);
            fmt.setUnderlineStyle(QTextCharFormat::SingleUnderline);
        } else {
            continue;
        }
        cursor.mergeCharFormat(fmt);
    }

    QTextCursor restore(terminal->document());
    moveCursorToDocumentPosition(restore, qBound(0, cursorPosition, safeDocumentEndPosition(terminal->document())));
    terminal->setTextCursor(restore);
    terminal->ensureCursorVisible();

    if (textAssistContestEnabled(terminal.data())) applyTextAssistContestCandidate(contestCandidate);
    const QString band = m_textAssistPendingBand.value(requestId);
    for (const QVariant &item : heardStations) {
        const QVariantMap heard = item.toMap();
        recordHeardStationForMaps(heard.value(QStringLiteral("call")).toString(),
                                  heard.value(QStringLiteral("grid")).toString(),
                                  heard.value(QStringLiteral("mode")).toString(),
                                  band,
                                  QStringLiteral("RX text terminal"));
    }

    m_textAssistPendingTerminal.remove(requestId);
    m_textAssistPendingGeneration.remove(requestId);
    m_textAssistPendingScanStart.remove(requestId);
    m_textAssistPendingScanEnd.remove(requestId);
    m_textAssistPendingAnnotations.remove(requestId);
    m_textAssistPendingContest.remove(requestId);
    m_textAssistPendingHeard.remove(requestId);
    m_textAssistPendingContestScoped.remove(requestId);
    m_textAssistPendingBand.remove(requestId);
    m_textAssistPendingPeriod.remove(requestId);
}

void MainWindow::scheduleTerminalHighlight(QPlainTextEdit *terminal)
{
    if (terminal == nullptr || terminal->document() == nullptr) {
        return;
    }
    m_pendingTerminalHighlights.insert(terminal);
    if (!m_terminalHighlightTimer.isActive()) {
        m_terminalHighlightTimer.start();
    }
}

void MainWindow::refreshLogbookHighlights(bool recentOnly)
{
    highlightCallsignsInTerminal(m_txtRttyRx, recentOnly);
    highlightCallsignsInTerminal(m_txtBpsk31Rx, recentOnly);
    highlightCallsignsInTerminal(m_txtMfskRx, recentOnly);
    highlightCallsignsInTerminal(m_txtJttyRx, recentOnly);
    highlightCallsignsInTerminal(m_txtCwRx, recentOnly);
    highlightCallsignsInTerminal(m_txtCwRxB, recentOnly);
    refreshFt8DecodeWorkedHighlights();
}

void MainWindow::autoLogFt8Qso(const QString &reason)
{
    autoLogFt8QsoFor(m_ftSession, reason);
}

void MainWindow::autoLogFt8QsoFor(const FtQsoSession &session, const QString &reason)
{
    const bool autoLog = (m_chkFt8AutoLog != nullptr) ? m_chkFt8AutoLog->isChecked() : m_settings.ft8AutoLog;
    if (!autoLog || session.autoLogDone || session.dxCall.isEmpty()) {
        return;
    }

    LogbookEntry entry;
    entry.callsign = AdifLogbook::normalizeCallsign(session.dxCall);
    entry.stationCallsign = stationCallsign();
    entry.operatorCall = operatorCallsign();
    entry.adifFields.insert(QStringLiteral("APP_M3_QSO_ID"), QUuid::createUuid().toString(QUuid::WithoutBraces));
    entry.adifFields.insert(QStringLiteral("MY_GRIDSQUARE"), stationLocator());
    entry.rstSent = session.reportSent.isEmpty() ? QStringLiteral("-10") : cleanFt8Report(session.reportSent);
    entry.rstReceived = session.reportReceived.isEmpty() ? QStringLiteral("-10") : cleanFt8Report(session.reportReceived);
    entry.band = (m_cmbFt8Band != nullptr) ? m_cmbFt8Band->currentText().trimmed().toLower() : m_settings.ft8Band.toLower();
    entry.mode = Ft8Mode::profileForMode(ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QStringLiteral("FT8")).adifMode;
    QString qsoGrid = session.dxGrid.trimmed().toUpper();
    if (qsoGrid.isEmpty() || !FtDecodedText::isGrid(qsoGrid.left(4))) {
        qsoGrid = session.knownGridFor(session.dxCall).trimmed().toUpper();
    }
    qsoGrid = CtyCountryFile::instance().refinedGridForCallsign(session.dxCall, qsoGrid, 6);
    entry.grid = FtDecodedText::isGrid(qsoGrid.left(4)) ? qsoGrid.left(qsoGrid.size() >= 6 ? 6 : 4) : QString();
    const CtyCountryFile::LookupResult qsoCty = CtyCountryFile::instance().lookupCallsign(session.dxCall);
    if (qsoCty.valid) {
        entry.country = qsoCty.entity.name;
        entry.adifFields.insert(QStringLiteral("DXCC"), qsoCty.entity.dxcc);
        entry.adifFields.insert(QStringLiteral("CTY_NAME"), qsoCty.entity.name);
        entry.adifFields.insert(QStringLiteral("CTY_PREFIX"), qsoCty.entity.primaryPrefix);
        entry.adifFields.insert(QStringLiteral("CTY_CONT"), qsoCty.entity.continent);
        entry.adifFields.insert(QStringLiteral("CTY_GRID"), qsoCty.entity.referenceGrid);
        entry.adifFields.insert(QStringLiteral("CTY_LAT"), QString::number(qsoCty.entity.latitude, 'f', 4));
        entry.adifFields.insert(QStringLiteral("CTY_LON"), QString::number(qsoCty.entity.longitude, 'f', 4));
    }
    entry.utc = session.qsoStartUtc.isValid() ? session.qsoStartUtc : QDateTime::currentDateTimeUtc();
    entry.utcEnd = QDateTime::currentDateTimeUtc();
    // FREQ as WSJT-X logs it: dial (receive dial, also with split) plus the TX audio frequency of this QSO.
    // The dial of the QSO's own transmission counts: a late final may arrive up to 15 min later, after a QSY.
    // That dial also gives the band. Without it the current dial, only when it lies on the logged band.
    const int txAudioHz = session.lastTxPlan.audioFrequencyHz > 0 ? session.lastTxPlan.audioFrequencyHz
        : (m_spinFt8TxFreq != nullptr ? m_spinFt8TxFreq->value() : m_settings.ft8TxFrequencyHz);
    // Only a transmission to this station counts (not a CQ, Tune or an earlier QSO).
    const bool ownTxToThisStation = session.lastTxDialHz > 0.0 && !session.lastTxPlan.tune &&
        FtDecodedText::callMatches(session.lastTxPlan.dxCall, session.dxCall);
    const QString qsoBand = ownTxToThisStation ? bandFromFrequencyHz(session.lastTxDialHz + txAudioHz) : QString();
    if (!qsoBand.isEmpty()) {
        entry.band = qsoBand.toLower();
        entry.freq = QString::number((session.lastTxDialHz + txAudioHz) / 1.0e6, 'f', 6);
    } else if (const double dialHz = txReferenceDialHz(); dialHz > 0.0 &&
               bandFromFrequencyHz(dialHz + txAudioHz).compare(entry.band, Qt::CaseInsensitive) == 0) {
        entry.freq = QString::number((dialHz + txAudioHz) / 1.0e6, 'f', 6);
    }
    // Technical details only when switched on (Settings -> Logbook): some logging programs choke on them.
    if (m_settings.logTechnicalComment)
    entry.comment = QString("%1; RX audio %2 Hz; TX audio %3 Hz; final: %4")
                        .arg(reason,
                             QString::number(session.audioFreqHz > 0 ? session.audioFreqHz : (m_spinFt8RxFreq != nullptr ? m_spinFt8RxFreq->value() : 0)),
                             QString::number(m_spinFt8TxFreq != nullptr ? m_spinFt8TxFreq->value() : m_settings.ft8TxFrequencyHz),
                             session.lastTxPlan.message.isEmpty() ? QStringLiteral("--") : session.lastTxPlan.message);

    if (entry.callsign.isEmpty()) {
        return;
    }


    finishAutoLogFt8Qso(entry, reason, {});
}

void MainWindow::finishAutoLogFt8Qso(const LogbookEntry &entry, const QString &reason,
                                     const QVariantMap &logbookStatus)
{
    Q_UNUSED(reason)
    Q_UNUSED(logbookStatus)
    if (!m_logbookStore || entry.callsign.isEmpty()) return;
    const QString key = entry.callsign + QLatin1Char('|') + entry.band + QLatin1Char('|') +
        entry.mode + QLatin1Char('|') + QString::number(entry.utc.toMSecsSinceEpoch());
    if (m_pendingFtLogKeys.contains(key)) return;
    const bool currentSession = AdifLogbook::normalizeCallsign(m_ftSession.dxCall) == entry.callsign &&
                                m_ftSession.qsoStartUtc == entry.utc;
    if (currentSession && m_ftSession.autoLogDone) return;
    m_pendingFtLogKeys.insert(key);
    const QString automationTrace=m_ftAutomationTraceId;
    m_logbookStore->append(entry, [this, entry, key, automationTrace](int count, const QString &error) {
        traceFtAutomation("qso.log",count < 0 ? "save_failed" : (count > 0 ? "saved" : "duplicate_skipped"),
            {{"trace_id",automationTrace},{"logged_call",entry.callsign},{"logged_qso_id",entry.callsign+QLatin1Char('|')+QString::number(entry.utc.toMSecsSinceEpoch())},
             {"adif_id",entry.adifFields.value(QStringLiteral("APP_M3_QSO_ID"))},{"error",error}});
        if (count < 0) {
            appendLog(QStringLiteral("FT auto-log failed; QSO retained for retry: ") + localizedLogbookMessage(error, m_logbook), M3::LogLevel::Error);
            return;
        }
        m_pendingFtLogKeys.remove(key);
        if (AdifLogbook::normalizeCallsign(m_ftSession.dxCall) == entry.callsign && m_ftSession.qsoStartUtc == entry.utc)
            m_ftSession.autoLogDone = true;
        if (count > 0) {
            queueLogbookIndexAdd(entry);
            broadcastLoggedQsoUdp(entry);
            uploadLoggedQsoToWavelog(entry);
            refreshLogbookHighlights(true);
            refreshQsoMaps();
        }
        appendLog(QStringLiteral("FT auto-log %1: %2 %3 %4")
            .arg(count > 0 ? QStringLiteral("saved") : QStringLiteral("duplicate skipped"),
                 entry.callsign, entry.band,
                 entry.freq.isEmpty() ? entry.mode : entry.mode + QStringLiteral(" %1 MHz").arg(entry.freq)));
    }, true);
}

void MainWindow::showLogbookDialog()
{
    LogbookDialog dialog(&m_logbook, &m_settings, this);
    dialog.setStore(m_logbookStore);
    dialog.setTextTranslator([this](const QString &source) {
        return uiTextFromSource("text", source);
    });
    applyUiLanguageToObjectTree(&dialog);
    connect(&dialog, &LogbookDialog::logbookChanged,
            this, [this]() {
                queueLogbookIndexRebuild();
                refreshLogbookHighlights();
                refreshQsoMaps();
                appendLog(QString("Logbook updated: %1 QSOs.").arg(m_logbook.count()));
            });
    dialog.exec();
    refreshLogbookHighlights();
    refreshQsoMaps();
}

void MainWindow::refreshQrzStationPanel()
{
    if (!m_qrzLookupPanel || !ui || !ui->cmbMode) return;
    const bool ft = Ft8Mode::isFamilyMode(ui->cmbMode->currentText());
    const auto *form = activeQsoForm();
    m_qrzLookupPanel->setVisible(ft || form != nullptr);
    m_qrzLookupPanel->setCallsign(ft && m_editFt8DxCall ? m_editFt8DxCall->text() :
                                (form && form->callsign ? form->callsign->text() : QString()));
}

void MainWindow::startCtyUpdate(bool userInitiated)
{
    if (m_ctyUpdater == nullptr) {
        m_ctyUpdater = new CtyUpdater(this);
        connect(m_ctyUpdater, &CtyUpdater::finished, this, &MainWindow::handleCtyUpdateFinished);
    }
    if (m_ctyUpdater->isRunning()) return;
    appendLog(QStringLiteral("Country file: checking %1 ...").arg(CtyCountryFile::downloadUrl()));
    if (m_actionCtyUpdate != nullptr) m_actionCtyUpdate->setEnabled(false);
    m_ctyUpdater->start(userInitiated);
}

void MainWindow::handleCtyUpdateFinished(bool ok, bool updated, const QString &message, bool userInitiated)
{
    if (m_actionCtyUpdate != nullptr) m_actionCtyUpdate->setEnabled(true);
    appendLog(QStringLiteral("Country file: %1").arg(message));
    SessionDiagnostics::instance().record("cty.update", {{"ok", ok}, {"updated", updated}, {"message", message},
                                                          {"version", CtyCountryFile::instance().version()}});
    if (ok) {
        m_settings.ctyLastCheckUtc = QDateTime::currentDateTimeUtc();
        savePersistentSettings();
    }
    if (updated) {
        // New country data: show the maps' countries and markers from it now.
        if (m_ftQsoMapWidget != nullptr) m_ftQsoMapWidget->countryDataChanged();
        if (m_sstvQsoMapWidget != nullptr) m_sstvQsoMapWidget->countryDataChanged();
    }
    if (userInitiated) {
        const CtyCountryFile &cty = CtyCountryFile::instance();
        const QString text = ok
            ? uiText("cty_update_result_ok", "Country file in use: version %1, %2 entities.")
                  .arg(cty.version().isEmpty() ? QStringLiteral("?") : cty.version()).arg(cty.entityCount())
            : uiText("cty_update_result_failed", "The country file could not be updated; the previous file stays in use.");
        if (ok) QMessageBox::information(this, uiText("cty_update_title", "Country file"), text + QStringLiteral("\n\n") + M3I18n::status(message));
        else QMessageBox::warning(this, uiText("cty_update_title", "Country file"), text + QStringLiteral("\n\n") + M3I18n::status(message));
    }
}

void MainWindow::scheduleWeeklyCtyCheck()
{
    static bool reported = false;
    if (!reported) {
        reported = true;
        const CtyCountryFile &cty = CtyCountryFile::instance();
        appendLog(cty.isLoaded()
            ? QStringLiteral("Country file: version %1, %2 entities, %3")
                  .arg(cty.version().isEmpty() ? QStringLiteral("?") : cty.version()).arg(cty.entityCount()).arg(cty.sourcePath())
            : QStringLiteral("Country file: not loaded (%1)").arg(cty.errorString()), M3::LogLevel::Error);
    }
    if (!m_settings.ctyWeeklyUpdate) return;
    const QDateTime last = m_settings.ctyLastCheckUtc;
    if (last.isValid() && last.secsTo(QDateTime::currentDateTimeUtc()) < 7 * 86400) return;
    // Not during startup work; a quiet background check a little later.
    QTimer::singleShot(90 * 1000, this, [this]() {
        if (m_settings.ctyWeeklyUpdate) startCtyUpdate(false);
    });
}
