// Rig control of MainWindow: CAT configuration, frequency readout and tuning, sideband, station identity, FT bands and standard frequencies.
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
#include <QStatusBar>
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

void MainWindow::invokeRigConfigureFromSettings()
{
    if (m_rigController == nullptr) {
        return;
    }
    // R-U-P014: a PTT OFF left unconfirmed by the last session blocks TX from the start (not only once the CAT worker
    // reports it); the worker releases first and reports the confirmation.
    if (!m_pttMarkerRead && HamlibController::pttEnabledFromSettings(m_settings)) {
        // P-62: the last session crashed while transmitting, or ended without a confirmed PTT OFF.
        m_pttMarkerRead = true;
        if (M3PttMarker::isSet(M3PttMarker::defaultPath())) m_settings.pttReleasePending = true;
    }
    if (m_settings.pttReleasePending && HamlibController::pttEnabledFromSettings(m_settings) &&
        (m_lblPttUnconfirmed == nullptr || m_lblPttUnconfirmed->isHidden()))
        handlePttReleaseUnconfirmed(QStringLiteral("saved from the last session"));
    const AppSettings settingsCopy = m_settings;
    QMetaObject::invokeMethod(m_rigController, [controller = m_rigController, settingsCopy]() {
        controller->configureFromSettings(settingsCopy);
    }, Qt::QueuedConnection);
    appendLog(m_settings.hamlibCatEnabled
                  ? QStringLiteral("CAT: saved configuration queued; auto-connect enabled.")
                  : QStringLiteral("CAT: saved configuration queued; CAT disabled in settings."));
}

void MainWindow::invokeRigSetFrequency(double frequencyHz)
{
    if (m_rigController == nullptr || frequencyHz <= 0.0) {
        return;
    }
    QMetaObject::invokeMethod(m_rigController, [controller = m_rigController, frequencyHz]() {
        controller->setFrequencyHz(frequencyHz);
    }, Qt::QueuedConnection);
}

bool MainWindow::wantsLowerSideband() const
{
    if (ui == nullptr || ui->cmbMode == nullptr || ui->cmbMode->currentText() != SstvDecoder::modeName() ||
        m_lastRigFrequencyHz <= 0.0) {
        return false;
    }
    // The frequency list decides where it has an entry (3.735 / 7.165 MHz
    // "LSB"); otherwise the voice band plan: LSB below 10 MHz.
    for (const M3StandardFrequencies::Entry &e : M3StandardFrequencies::entriesFor(QStringLiteral("SSTV"), QString())) {
        if (std::fabs(e.hz - m_lastRigFrequencyHz) <= 5000.0)
            return e.description.contains(QStringLiteral("LSB"), Qt::CaseInsensitive);
    }
    return m_lastRigFrequencyHz < 10.0e6;
}

void MainWindow::syncRigSideband()
{
    if (m_rigController == nullptr || !m_settings.hamlibCatEnabled || m_txRunning || m_lastRigPttOn) return;
    const bool lower = wantsLowerSideband();
    const QString rigMode = m_lastRigModeName;
    const bool rigLower = rigMode == QStringLiteral("LSB") || rigMode == QStringLiteral("PKTLSB");
    const bool rigSsbData = rigLower || rigMode == QStringLiteral("USB") || rigMode == QStringLiteral("PKTUSB");
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    // Ask again only when the wish changed, or the rig still shows the other
    // sideband after a few seconds (a refused request is not repeated in a loop).
    const bool changed = m_rigSidebandRequested != (lower ? 1 : 0);
    const bool mismatch = rigSsbData && rigLower != lower && now - m_rigSidebandRequestMs > 10000;
    if (!changed && !mismatch) return;
    m_rigSidebandRequested = lower ? 1 : 0;
    m_rigSidebandRequestMs = now;
    QMetaObject::invokeMethod(m_rigController, [controller = m_rigController, lower]() {
        controller->setDataSideband(lower);
    }, Qt::QueuedConnection);
}

void MainWindow::updateRigControlStatusUi()
{
    const bool hamlibBuilt = HamlibController::isCompiledWithHamlib();
    const bool catEnabled = m_settings.hamlibCatEnabled;
    const bool pttEnabled = m_settings.hamlibPttEnabled;
    const bool connected = m_rigCatConnected;

    if (m_grpRigStatus != nullptr) {
        m_grpRigStatus->setTitle(uiText("rig_status_group", "Rig / CAT"));
        m_grpRigStatus->setVisible(catEnabled || pttEnabled || m_lastRigFrequencyHz > 0.0);
    }

    if (m_lblRigCatStatus != nullptr) {
        QString text;
        if (!catEnabled && !pttEnabled) {
            text = uiText("rig_cat_disabled", "CAT: disabled");
        } else if (!hamlibBuilt) {
            text = uiText("rig_hamlib_not_built", "Hamlib: not compiled in");
        } else {
            const QString status = m_rigStatusMirror;
            text = uiText("rig_cat_status", "CAT status") + QStringLiteral(": ") +
                   (status.isEmpty() ? (connected ? uiText("connected", "connected") : uiText("not_connected", "not connected")) : status);
        }
        m_lblRigCatStatus->setText(text);
    }

    if (m_lblRigFrequency != nullptr) {
        const QString freqText = m_lastRigFrequencyHz > 0.0
            ? formatRigFrequency(m_lastRigFrequencyHz)
            : QStringLiteral("--");
        QString text = uiText("rig_frequency", "Frequency") + QStringLiteral(": ") + freqText;
        const QString band = bandFromFrequencyHz(m_lastRigFrequencyHz);
        if (!band.isEmpty()) {
            text += QStringLiteral("  ") + uiText("band", "Band") + QStringLiteral(": ") + band;
        }
        if (!m_lastRigModeName.isEmpty()) text += QStringLiteral("  RX: ") + m_lastRigModeName;
        if (m_lastRigFilterWidthHz > 0) text += QStringLiteral(" / %1%2 Hz")
            .arg(m_lastRigFilterSource == 1 ? QStringLiteral("~") : QString())
            .arg(m_lastRigFilterWidthHz);
        m_lblRigFrequency->setText(text);
        m_lblRigFrequency->setVisible(catEnabled || pttEnabled || connected);
        m_lblRigFrequency->setToolTip(uiText("rig_rx_filter_hint",
            "RX mode and receiver filter width. ~ marks a Hamlib value that may be nominal. MultiModeModem transmits RTTY and CW as audio; native FSK/CW keying is a separate radio function."));
    }

    if (m_rigModeRow != nullptr) {
        m_rigModeRow->setVisible(hamlibBuilt && catEnabled);
        if (m_lblRigRxMode != nullptr) {
            QString rx = QStringLiteral("RX: ") + (m_lastRigModeName.isEmpty() ? QStringLiteral("--") : m_lastRigModeName);
            if (m_lastRigFilterWidthHz > 0) rx += QStringLiteral(" / %1%2 Hz")
                .arg(m_lastRigFilterSource == 1 ? QStringLiteral("~") : QString()).arg(m_lastRigFilterWidthHz);
            m_lblRigRxMode->setText(rx);
            m_lblRigRxMode->setToolTip(uiText("rig_rx_filter_hint",
                "RX mode and receiver filter width. ~ marks a Hamlib value that may be nominal. MultiModeModem transmits RTTY and CW as audio; native FSK/CW keying is a separate radio function."));
        }
    }

    if (m_lblRigPttStatus != nullptr) {
        QString pttText;
        if (!pttEnabled) {
            pttText = uiText("rig_ptt_serial_or_none", "PTT: serial RTS / none");
        } else {
            pttText = uiText("rig_ptt", "PTT") + QStringLiteral(": ") +
                      (m_lastRigPttOn ? uiText("on", "ON") : uiText("off", "OFF"));
        }
        m_lblRigPttStatus->setText(pttText);
        m_lblRigPttStatus->setStyleSheet(QStringLiteral("font-weight: 500;"));
        M3Ui::setSemanticRole(m_lblRigPttStatus,
                                    m_lastRigPttOn ? QStringLiteral("negative")
                                                   : QStringLiteral("positive"));
    }
    updateRigReadout();
}

void MainWindow::setupRigReadoutPanel()
{
    auto *group = new QGroupBox(uiText("rig_readout_group", "Transceiver"), ui->tabModeSettings);
    group->setObjectName(QStringLiteral("rigReadoutGroup"));
    group->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    auto *groupLayout = new QVBoxLayout(group);
    groupLayout->setContentsMargins(8, 8, 8, 8);
    m_rigReadoutWidget = new QWidget(group);
    m_rigReadoutWidget->setObjectName(QStringLiteral("rigReadout"));
    groupLayout->addWidget(m_rigReadoutWidget);
    QWidget *readout = m_rigReadoutWidget;
    auto *layout = new QGridLayout(readout);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setHorizontalSpacing(8);
    layout->setVerticalSpacing(0);

    m_lcdRigReadoutFrequency = new QLCDNumber(readout);
    m_lcdRigReadoutFrequency->setObjectName(QStringLiteral("rigReadoutFrequency"));
    m_lcdRigReadoutFrequency->setSmallDecimalPoint(true);
    m_lcdRigReadoutFrequency->setDigitCount(8);
    m_lcdRigReadoutFrequency->setSegmentStyle(QLCDNumber::Filled);
    m_lcdRigReadoutFrequency->setMinimumHeight(40);
    m_lcdRigReadoutFrequency->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    auto *unit = new QLabel(QStringLiteral("MHz"), readout);
    unit->setObjectName(QStringLiteral("rigReadoutUnit"));

    m_lblRigReadoutPower = new QLabel(readout);
    m_lblRigReadoutPower->setObjectName(QStringLiteral("rigReadoutPower"));
    m_lblRigReadoutSwr = new QLabel(readout);
    m_lblRigReadoutSwr->setObjectName(QStringLiteral("rigReadoutSwr"));
    m_lblRigReadoutAlc = new QLabel(readout);
    m_lblRigReadoutAlc->setObjectName(QStringLiteral("rigReadoutAlc"));
    for (QLabel *label : {m_lblRigReadoutPower, m_lblRigReadoutSwr, m_lblRigReadoutAlc}) {
        QFont font = label->font();
        font.setBold(true);
        label->setFont(font);
    }

    // One row: frequency | MHz | Tune | PWR over SWR over ALC.
    m_btnTune = new QPushButton(uiText("tune", "Tune"), readout);
    m_btnTune->setObjectName(QStringLiteral("rigReadoutTune"));
    m_btnTune->setCheckable(true);
    m_btnTune->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    m_btnTune->setToolTip(uiText("tune_button_tip", "Transmits a steady carrier on the TX audio frequency of the current mode for tuning (ATU, power, ALC), at the Tune level. Click again to stop; it stops by itself after the set Tune time (Settings -> Audio / PTT / CAT, default 60 s). PWR, SWR and ALC are shown next to it."));
    connect(m_btnTune, &QPushButton::clicked, this, [this](bool) { toggleTune(); });
    layout->addWidget(m_lcdRigReadoutFrequency, 0, 0, 3, 1);
    // Up/down for the clicked digit, beside the display (never over a digit).
    const auto makeArrow = [this, readout](Qt::ArrowType type, int dir) {
        auto *button = new QToolButton(readout);
        button->setText(type == Qt::UpArrow ? QStringLiteral("\u25B2") : QStringLiteral("\u25BC"));
        QFont f = button->font();
        f.setPointSizeF(qMax(6.0, f.pointSizeF() * 0.7));
        button->setFont(f);
        button->setStyleSheet(QStringLiteral("QToolButton { color: #F28C00; padding: 0px; }"));
        button->setFocusPolicy(Qt::NoFocus);
        button->setAutoRepeat(true);
        button->setFixedSize(18, 14);
        button->setVisible(false);
        connect(button, &QToolButton::clicked, this, [this, dir]() { tuneRigByStep(dir, m_rigDigitPower); });
        return button;
    };
    m_btnRigDigitUp = makeArrow(Qt::UpArrow, 1);
    m_btnRigDigitDown = makeArrow(Qt::DownArrow, -1);
    layout->addWidget(m_btnRigDigitUp, 0, 1, Qt::AlignLeft | Qt::AlignTop);
    layout->addWidget(m_btnRigDigitDown, 1, 1, Qt::AlignLeft | Qt::AlignTop);
    layout->addWidget(unit, 2, 1, Qt::AlignLeft | Qt::AlignBottom);
    layout->addWidget(m_btnTune, 0, 2, 3, 1, Qt::AlignVCenter);
    layout->addWidget(m_lblRigReadoutPower, 0, 3, Qt::AlignLeft | Qt::AlignVCenter);
    layout->addWidget(m_lblRigReadoutSwr, 1, 3, Qt::AlignLeft | Qt::AlignVCenter);
    layout->addWidget(m_lblRigReadoutAlc, 2, 3, Qt::AlignLeft | Qt::AlignVCenter);
    setupManualFrequencyAndQuickBands(layout, readout);
    layout->setColumnStretch(0, 1);
    layout->setColumnMinimumWidth(3, m_lblRigReadoutPower->fontMetrics().horizontalAdvance(uiText("rig_readout_power", "PWR %1 W").arg(100)) + 4);
    readout->setToolTip(uiText("rig_readout_tooltip", "Dial frequency read from the transceiver by CAT. During transmission the output power, SWR and ALC reported by the transceiver are shown; afterwards the last reading stays visible in grey. -- means the transceiver does not report the value."));
    m_lcdRigReadoutFrequency->setToolTip(uiText("rig_readout_digit_tooltip", "Dial frequency read by CAT. Click a digit, then change it with the arrow keys Up/Down or the small arrows; Left/Right selects the next digit, Esc ends. Ctrl + mouse wheel changes the band. Double-click enters a frequency (MHz, kHz or Hz). Not possible while transmitting."));
    m_lcdRigReadoutFrequency->setFocusPolicy(Qt::ClickFocus);
    m_lcdRigReadoutFrequency->installEventFilter(this);
    m_lcdRigReadoutFrequency->setCursor(Qt::PointingHandCursor);
    m_rigTuneTimer = new QTimer(this);
    m_rigTuneTimer->setSingleShot(true);
    m_rigTuneTimer->setInterval(150);
    connect(m_rigTuneTimer, &QTimer::timeout, this, [this]() {
        if (m_rigTuneTargetHz > 0.0 && qsyOrSetManual(m_rigTuneTargetHz, QStringLiteral("frequency display"))) {
            m_rigTuneHoldUntilMs = QDateTime::currentMSecsSinceEpoch() + 1500;
        } else {
            m_rigTuneTargetHz = 0.0;
        }
        updateRigReadout();
    });
    m_grpRigReadout = group;
    rebuildQuickBandButtons();
}

bool MainWindow::tuneRigTo(double frequencyHz, const QString &reason)
{
    if (frequencyHz < 100000.0 || frequencyHz > 11000000000.0 || m_rigController == nullptr) return false;
    if (!m_settings.hamlibCatEnabled) {
        appendLog(QStringLiteral("QSY to %1 not possible: CAT is disabled.").arg(formatRigFrequency(frequencyHz)));
        return false;
    }
    if (m_txRunning || m_txPreparationPending) {
        appendLog(QStringLiteral("QSY to %1 refused: transmitting.").arg(formatRigFrequency(frequencyHz)), M3::LogLevel::Error);
        return false;
    }
    if (!m_rigController->isConnected()) invokeRigConfigureFromSettings();
    invokeRigSetFrequency(frequencyHz);
    appendLog(QStringLiteral("CAT QSY (%1): %2.").arg(reason, formatRigFrequency(frequencyHz)));
    return true;
}

int MainWindow::rigDigitPowerAt(double x) const
{
    if (m_lcdRigReadoutFrequency == nullptr) return -1;
    int xOffset = 0, xAdvance = 1, segLen = 1, yOffset = 0;
    lcdDigitGeometry(m_lcdRigReadoutFrequency, &xOffset, &xAdvance, &segLen, &yOffset);
    const int n = qMax(1, m_lcdRigReadoutFrequency->digitCount());
    const int cell = qBound(0, int(std::floor((x - xOffset) / qMax(1, xAdvance))), n - 1);
    return qBound(0, n - 1 - cell, 9);
}

void MainWindow::tuneRigByStep(int notches, int power)
{
    if (m_lcdRigReadoutFrequency == nullptr || notches == 0 || power < 0 || m_txRunning || m_txPreparationPending) return;
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    const bool pending = m_rigTuneTargetHz > 0.0 && (m_rigTuneTimer->isActive() || nowMs < m_rigTuneHoldUntilMs);
    const double base = pending ? m_rigTuneTargetHz : m_lastRigFrequencyHz;
    if (base <= 0.0) return;
    double step = 1.0;
    for (int i = 0; i < power; ++i) step *= 10.0;
    m_rigTuneTargetHz = qMax(100000.0, base + notches * step);
    m_rigTuneTimer->start();
    updateRigReadout();
}

// Ctrl + mouse wheel over the frequency display or the band buttons: next or
// previous preferred band (with a frequency for this mode).  The QSY goes out
// 400 ms after the last notch, so a fast spin sends one command.
void MainWindow::stepBandByWheel(int notches)
{
    if (ui == nullptr || ui->cmbMode == nullptr || m_txRunning || m_txPreparationPending) return;
    // One band per wheel gesture step: mice with smooth scrolling or acceleration send
    // several events (or large deltas) per notch, which jumped straight to the end.
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    if (nowMs - m_bandWheelLastStepMs < 250) return;
    m_bandWheelLastStepMs = nowMs;
    const QString mode = ui->cmbMode->currentText();
    QStringList bands;
    for (const QString &band : M3BandPolicy::preferredInBandOrder(m_settings.preferredBands))
        if (quickBandDialHz(mode, band) > 0.0) bands << band;
    if (bands.isEmpty()) return;
    const double dial = m_settings.hamlibCatEnabled ? m_lastRigFrequencyHz : m_manualDialHz;
    // The rig reports the new band only after the CAT readback: until then (2.5 s)
    // the band just commanded is the starting point, not the old readback.
    const bool sentRecently = !m_bandWheelSentBand.isEmpty() && nowMs - m_bandWheelSentMs < 2500;
    const QString from = !m_bandWheelTarget.isEmpty() ? m_bandWheelTarget
                         : sentRecently ? m_bandWheelSentBand : M3StandardFrequencies::bandOf(dial);
    int index = bands.indexOf(from);
    if (index < 0) index = notches > 0 ? -1 : bands.size();
    index = qBound(0, index + notches, bands.size() - 1);
    m_bandWheelTarget = bands.at(index);
    for (auto it = m_quickBandButtons.cbegin(); it != m_quickBandButtons.cend(); ++it)
        it.value()->setChecked(it.key() == m_bandWheelTarget);
    if (m_bandWheelTimer == nullptr) {
        m_bandWheelTimer = new QTimer(this);
        m_bandWheelTimer->setSingleShot(true);
        m_bandWheelTimer->setInterval(400);
        connect(m_bandWheelTimer, &QTimer::timeout, this, [this]() {
            const QString band = m_bandWheelTarget;
            m_bandWheelTarget.clear();
            const double dial = m_settings.hamlibCatEnabled ? m_lastRigFrequencyHz : m_manualDialHz;
            if (!band.isEmpty() && band != M3StandardFrequencies::bandOf(dial)) {
                m_bandWheelSentBand = band;
                m_bandWheelSentMs = QDateTime::currentMSecsSinceEpoch();
                quickBandSelected(band);
            } else {
                updateQuickBandButtons();
            }
        });
    }
    m_bandWheelTimer->start();
}

void MainWindow::selectRigDigit(int power)
{
    if (m_lcdRigReadoutFrequency == nullptr) return;
    if (m_rigDigitOverlay == nullptr) {
        m_rigDigitOverlay = new QWidget(m_lcdRigReadoutFrequency);
        m_rigDigitOverlay->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_rigDigitOverlay->installEventFilter(this);
    }
    m_rigDigitPower = power;
    layoutRigDigitMarkers();
}

void MainWindow::layoutRigDigitMarkers()
{
    if (m_lcdRigReadoutFrequency == nullptr) return;
    const bool on = m_rigDigitPower >= 0;
    if (m_btnRigDigitUp != nullptr) m_btnRigDigitUp->setVisible(on);
    if (m_btnRigDigitDown != nullptr) m_btnRigDigitDown->setVisible(on);
    if (m_rigDigitOverlay == nullptr) return;
    m_rigDigitOverlay->setVisible(on);
    if (!on) return;
    // An orange bar under the digit; nothing covers the digit itself.
    int xOffset = 0, xAdvance = 1, segLen = 1, yOffset = 0;
    lcdDigitGeometry(m_lcdRigReadoutFrequency, &xOffset, &xAdvance, &segLen, &yOffset);
    const int n = qMax(1, m_lcdRigReadoutFrequency->digitCount());
    const int cell = qBound(0, n - 1 - m_rigDigitPower, n - 1);
    const int x = xOffset + cell * xAdvance;
    const int barH = 3;
    const int y = qMin(m_lcdRigReadoutFrequency->height() - barH, yOffset + 2 * segLen + 1);
    m_rigDigitOverlay->setGeometry(x, y, qMax(4, segLen + segLen / 5), barH);
    m_rigDigitOverlay->raise();
    m_rigDigitOverlay->update();
}

void MainWindow::promptRigFrequency()
{
    if (m_txRunning || m_txPreparationPending) {
        appendLog(QStringLiteral("QSY refused: transmitting."), M3::LogLevel::Error);
        return;
    }
    const double current = m_lastRigFrequencyHz > 0.0 ? m_lastRigFrequencyHz : 14078000.0;
    bool ok = false;
    const QString input = QInputDialog::getText(this, uiText("rig_set_frequency_title", "Set frequency"),
                                                uiText("rig_set_frequency_label", "Dial frequency (e.g. 14.078 MHz, 14078 kHz or 14078000 Hz):"),
                                                QLineEdit::Normal, QString::number(current / 1000000.0, 'f', 6), &ok);
    if (!ok) return;
    const double hz = M3StandardFrequencies::parseFrequency(input);
    if (hz <= 0.0) {
        appendLog(QStringLiteral("Invalid frequency: %1").arg(input));
        return;
    }
    if (!m_settings.hamlibCatEnabled) {
        setManualDialFrequency(hz, QStringLiteral("entered"));
    } else if (tuneRigTo(hz, QStringLiteral("entered"))) {
        m_rigTuneTargetHz = hz;
        m_rigTuneHoldUntilMs = QDateTime::currentMSecsSinceEpoch() + 1500;
        updateRigReadout();
    }
}

void MainWindow::updateRigReadout()
{
    if (m_grpRigReadout == nullptr || m_rigReadoutWidget == nullptr) return;
    // The readout sits in the Frequency area above the side tabs (all modes).
    QWidget *host = m_frequencyReadoutSlot != nullptr ? m_frequencyReadoutSlot : m_grpRigReadout;
    if (m_rigReadoutWidget->parentWidget() != host) {
        auto *hostLayout = qobject_cast<QBoxLayout *>(host->layout());
        if (hostLayout != nullptr) hostLayout->insertWidget(0, m_rigReadoutWidget);
    }
    // U-018: RX mode under the readout, in the always visible Frequency area.
    if (m_rigModeRow != nullptr && m_rigModeRow->parentWidget() != m_rigReadoutWidget) {
        if (auto *grid = qobject_cast<QGridLayout *>(m_rigReadoutWidget->layout())) {
            const bool shown = !m_rigModeRow->isHidden();
            m_rigModeRow->setParent(m_rigReadoutWidget);
            grid->addWidget(m_rigModeRow, grid->rowCount(), 0, 1, -1);
            m_rigModeRow->setVisible(shown);
        }
    }
    // Without CAT the readout shows the entered frequency (and its field).
    m_rigReadoutWidget->setVisible(true);
    m_grpRigReadout->setVisible(host == m_grpRigReadout);
    for (QLabel *meter : {m_lblRigReadoutPower, m_lblRigReadoutSwr, m_lblRigReadoutAlc})
        if (meter != nullptr) meter->setVisible(m_settings.hamlibCatEnabled);
    updateQuickBandButtons();

    if (m_lcdRigReadoutFrequency != nullptr) {
        // While a QSY from the readout is on its way, show its target.
        const bool tuning = m_rigTuneTargetHz > 0.0 &&
                            ((m_rigTuneTimer != nullptr && m_rigTuneTimer->isActive()) ||
                             QDateTime::currentMSecsSinceEpoch() < m_rigTuneHoldUntilMs);
        if (!tuning) m_rigTuneTargetHz = 0.0;
        const double shownHz = m_settings.hamlibCatEnabled ? m_lastRigFrequencyHz : m_manualDialHz;
        const qint64 hz = qRound64(tuning ? m_rigTuneTargetHz : shownHz);
        QString text = QStringLiteral("--.---.---");
        int digits = 8;
        if (hz > 0) {
            text = QStringLiteral("%1.%2.%3")
                       .arg(hz / 1000000)
                       .arg((hz / 1000) % 1000, 3, 10, QLatin1Char('0'))
                       .arg(hz % 1000, 3, 10, QLatin1Char('0'));
            digits = qMax(8, text.size() - 2);
        }
        if (m_lcdRigReadoutFrequency->digitCount() != digits) m_lcdRigReadoutFrequency->setDigitCount(digits);
        m_lcdRigReadoutFrequency->display(text);
    }

    if (m_lblRigReadoutPower != nullptr && m_lblRigReadoutSwr != nullptr) {
        const QString power = m_rigTxWatts < 0.0
            ? QStringLiteral("--")
            : QString::number(m_rigTxWatts, 'f', m_rigTxWatts < 10.0 ? 1 : 0);
        const QString swr = m_rigTxSwr < 1.0 ? QStringLiteral("--") : QString::number(m_rigTxSwr, 'f', 1);
        m_lblRigReadoutPower->setText(uiText("rig_readout_power", "PWR %1 W").arg(power));
        m_lblRigReadoutSwr->setText(uiText("rig_readout_swr", "SWR %1").arg(swr));
        // Red while transmitting, grey for the last reading after TX.
        M3Ui::setSemanticRole(m_lblRigReadoutPower,
                                    m_rigTxMeterActive ? QStringLiteral("negative") : QStringLiteral("muted"));
        QString swrRole = m_rigTxMeterActive ? QStringLiteral("positive") : QStringLiteral("muted");
        if (m_rigTxSwr >= 3.0) swrRole = QStringLiteral("negative");
        else if (m_rigTxSwr >= 2.0) swrRole = QStringLiteral("warning");
        M3Ui::setSemanticRole(m_lblRigReadoutSwr, swrRole);
    }
    if (m_lblRigReadoutAlc != nullptr) {
        // Hamlib reports ALC on a 0..1 scale; shown in percent of full scale.
        // Digital modes want little or no ALC action: yellow from half scale.
        const QString alc = m_rigTxAlc < 0.0 ? QStringLiteral("--") : QString::number(qRound(m_rigTxAlc * 100.0));
        m_lblRigReadoutAlc->setText(uiText("rig_readout_alc", "ALC %1 %").arg(alc));
        QString alcRole = m_rigTxMeterActive ? QStringLiteral("positive") : QStringLiteral("muted");
        if (m_rigTxAlc >= 0.5) alcRole = QStringLiteral("warning");
        M3Ui::setSemanticRole(m_lblRigReadoutAlc, alcRole);
    }
}

void MainWindow::handleRigFrequencyChanged(double frequencyHz)
{
    const double previousFrequencyHz = m_lastRigFrequencyHz;
    const QString previousFtBand = previousFrequencyHz > 0.0
        ? ftBandFromFrequencyHz(previousFrequencyHz) : m_settings.ft8Band;
    if (frequencyHz <= 0.0) return;   // no reading: keep the last one
    {
        const QString fromBand = M3StandardFrequencies::bandOf(previousFrequencyHz);
        const QString toBand = M3StandardFrequencies::bandOf(frequencyHz);
        // Also a QSY between two places outside the amateur bands (different 100 kHz bucket).
        if (previousFrequencyHz > 0.0 && txBandKey(previousFrequencyHz) != txBandKey(frequencyHz)) abortTxForBandChange(fromBand, toBand);
    }
    m_lastRigFrequencyHz = frequencyHz;
    if (!m_lastRigPttOn && !m_ftSplitPreparedForTx) {
        const double previousRxDialHz = m_lastRxDialHz;
        m_lastRxDialHz = frequencyHz;
        notePskDialChange(previousRxDialHz, frequencyHz);
    }
    if (m_ft8RxDecoder) m_ft8RxDecoder->setRadioFrequencyHz(frequencyHz);
    if (previousFrequencyHz > 0 && qAbs(frequencyHz - previousFrequencyHz) >= 1.0 &&
        m_settings.cwSkimmerEnabled && ui->cmbMode->currentText() == CwDecoder::modeName()) {
        invokeRxDecoder(m_cwDecoder, &CwDecoder::resetBandSkimmer);
        if (m_waterfallWidget) m_waterfallWidget->clearSkimmer();
    }

    if (previousFrequencyHz > 0 && qAbs(frequencyHz - previousFrequencyHz) >= 1.0 &&
        m_settings.rttyMultiDecodeEnabled && ui->cmbMode->currentText() == RttyDecoder::modeName()) {
        invokeRxDecoder(m_rttyMultiDecoder, &RttyMultiDecoder::reset);
        m_rttySkimmerSpots.clear();
        if (m_waterfallWidget) m_waterfallWidget->clearSkimmer();
    }

    if (bandFromFrequencyHz(previousFrequencyHz) != bandFromFrequencyHz(frequencyHz)) {
        restoreTxLevelForContext();
        updateQsoFormBands();
    }
    syncRigSideband();

    // The CQ calls stand over audio frequencies: a new dial frequency - another
    // band, a QSY - makes them wrong (as in JTDX).
    if (previousFrequencyHz > 0 && qAbs(frequencyHz - previousFrequencyHz) >= 50.0 &&
        !m_ft8WaterfallCallouts.isEmpty()) {
        m_ft8WaterfallCallouts.clear();
        updateFt8WaterfallOverlays();
    }

    const QString band = ftBandFromFrequencyHz(frequencyHz);
    bool ftBandChanged = false;
    if (!band.isEmpty()) {
        if (m_cmbFt8Band != nullptr && m_cmbFt8Band->currentText() != band) {
            const int idx = m_cmbFt8Band->findText(band);
            if (idx >= 0) {
                const QSignalBlocker blockBand(m_cmbFt8Band);
                m_cmbFt8Band->setCurrentIndex(idx);
                m_settings.ft8Band = band;
                refreshFt8StandardMessages();
                ftBandChanged = true;
            }
        }
    }
    if (previousFrequencyHz > 0.0 && previousFtBand != band && m_ftHistoryBand == band) {
        // The band selector can archive the rows before the rig has reached the new band.
        discardFtSlotsAfterChange(QStringLiteral("band_change"), 1000);
    } else if (ftBandChanged || (previousFrequencyHz > 0.0 && previousFtBand != band)) {
        retireFtBandHistory(previousFtBand, band);
    }

    // Keep the runtime log useful without printing every 1 Hz tuning step:
    // record the initial CAT read, substantial QSYs, and every band change.
    if (previousFrequencyHz <= 0.0 || qAbs(frequencyHz - previousFrequencyHz) >= 1000.0 || ftBandChanged) {
        QString message = QStringLiteral("CAT frequency readback: %1").arg(formatRigFrequency(frequencyHz));
        if (!band.isEmpty()) {
            message += QStringLiteral(" — band %1").arg(band);
        }
        if (ftBandChanged) {
            message += QStringLiteral(" — FT band synchronized");
        }
        appendLog(message);
    }

    // JS8 band activity belongs to one dial frequency.
    if (previousFrequencyHz > 0 && qAbs(frequencyHz - previousFrequencyHz) >= 1000.0 && !m_js8Activity.isEmpty()) {
        m_js8Activity.clear();
        m_js8Commands.clear();
        js8RefreshActivity();
    }
    updateJs8BandFromCat(frequencyHz);
    followCatForModeBands(frequencyHz);
    updateFtBandFrequencyUi();
    updateRigControlStatusUi();
    updateRttyContestBandFromCat();
    updateQuickBandButtons();
    schedulerWsprTxTryArm();
}

void MainWindow::handleRigStatusChanged(const QString &status)
{
    Q_UNUSED(status)
    updateRigControlStatusUi();
    updateRttyContestBandFromCat();
}

QString MainWindow::stationCallsign() const
{
    return m_settings.textMyCallsign.trimmed().toUpper();
}

// The operator's own call at a club / special-event station; else the station call.
QString MainWindow::operatorCallsign() const
{
    const QString op = m_settings.textOperatorCall.trimmed().toUpper();
    return op.isEmpty() ? stationCallsign() : op;
}

QString MainWindow::stationLocator() const
{
    return m_settings.textMyLocator.trimmed().toUpper();
}

bool MainWindow::stationIdentityReady(QString *reason) const
{
    const QString call = stationCallsign();
    const QString locator = stationLocator();
    if (call.isEmpty()) {
        if (reason != nullptr) {
            *reason = uiText("station_identity_missing_call", "Set My Call in Settings -> User/QTH before using TX/PTT or moving the rotator.");
        }
        return false;
    }
    if (locator.isEmpty()) {
        if (reason != nullptr) {
            *reason = uiText("station_identity_missing_locator", "Set My Locator in Settings -> User/QTH before using TX/PTT or moving the rotator.");
        }
        return false;
    }
    QPointF homeLonLat;
    if (!QsoMapWidget::maidenheadToLonLat(locator, &homeLonLat)) {
        if (reason != nullptr) {
            *reason = uiText("station_identity_invalid_locator", "My Locator in Settings -> User/QTH is not a valid Maidenhead locator.");
        }
        return false;
    }
    return true;
}

QString MainWindow::bandFromFrequencyHz(double frequencyHz) const
{
    // One band table for display, logging and the TX permission.
    return frequencyHz > 0.0 ? M3StandardFrequencies::bandOf(frequencyHz) : QString();
}

double MainWindow::ftStandardFrequencyHz(const QString &modeName, const QString &band) const
{
    if (Js8Mode::isMode(modeName)) return M3StandardFrequencies::dialHz(QStringLiteral("JS8"), band);
    const bool ft4 = Ft8Mode::profileForMode(modeName).shortLabel.compare(QStringLiteral("FT4"), Qt::CaseInsensitive) == 0 ||
                     modeName.compare(QStringLiteral("FT4"), Qt::CaseInsensitive) == 0;
    // FT4 falls back to the FT8 frequency on bands without an FT4 entry.
    const double ft4Hz = ft4 ? M3StandardFrequencies::dialHz(QStringLiteral("FT4"), band) : 0.0;
    return ft4Hz > 0.0 ? ft4Hz : M3StandardFrequencies::dialHz(QStringLiteral("FT8"), band);
}

QString MainWindow::ftBandFromFrequencyHz(double frequencyHz) const
{
    return bandFromFrequencyHz(frequencyHz);
}

bool MainWindow::isFtFrequencyOnStandardSlot(double frequencyHz, const QString &modeName, const QString &band) const
{
    const double standard = ftStandardFrequencyHz(modeName, band);
    if (frequencyHz <= 0.0 || standard <= 0.0) {
        return false;
    }
    return qAbs(frequencyHz - standard) <= 1000.0;
}

void MainWindow::updateFtBandFrequencyUi()
{
    if (m_cmbFt8Band == nullptr) {
        return;
    }
    const QString modeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    const QString band = m_cmbFt8Band->currentText();
    const double standard = ftStandardFrequencyHz(modeName, band);
    const bool haveCat = m_lastRigFrequencyHz > 0.0;
    if (m_ft8RxDecoder) {
        const bool connected = m_rigController && m_rigController->isConnected();
        m_ft8RxDecoder->setRadioFrequencyHz(connected ? m_lastRigFrequencyHz : standard);
    }
    const bool onSlot = haveCat && isFtFrequencyOnStandardSlot(m_lastRigFrequencyHz, modeName, band);

    if (m_lblFt8BandStatus != nullptr) {
        const QString stdText = standard > 0.0 ? formatRigFrequency(standard) : QStringLiteral("--");
        QString text = uiText("ft_standard_frequency", "Standard FT frequency") + QStringLiteral(": ") + stdText;
        if (haveCat) {
            // With CAT enabled the readout above already shows the dial frequency.
            if (!m_settings.hamlibCatEnabled) {
                text += QStringLiteral(" — CAT: ") + formatRigFrequency(m_lastRigFrequencyHz);
            }
            if (!onSlot) {
                text += QStringLiteral(" — ") + uiText("off_ft_standard_frequency", "off standard FT frequency");
            }
        }
        m_lblFt8BandStatus->setText(text);
        m_lblFt8BandStatus->setStyleSheet(QStringLiteral("font-weight: 500;"));
        M3Ui::setSemanticRole(m_lblFt8BandStatus,
                                    onSlot || !haveCat ? QStringLiteral("positive")
                                                      : QStringLiteral("negative"));
    }
    m_cmbFt8Band->setStyleSheet(haveCat && !onSlot ? QStringLiteral("font-weight: 500;") : QString());
    M3Ui::setSemanticRole(m_cmbFt8Band,
                                haveCat && !onSlot ? QStringLiteral("negative") : QString());
}

void MainWindow::qsyRigToSelectedFtBand(bool modeChange)
{
    if (m_cmbFt8Band == nullptr) {
        return;
    }
    const QString modeName = (ui != nullptr && ui->cmbMode != nullptr) ? ui->cmbMode->currentText() : QStringLiteral("FT8");
    const QString band = m_cmbFt8Band->currentText();
    const double targetHz = ftStandardFrequencyHz(modeName, band);
    if (targetHz <= 0.0) {
        appendLog(QStringLiteral("%1: no standard FT frequency configured for %2.").arg(modeName, band));
        return;
    }
    if (!m_settings.hamlibCatEnabled) {
        // Without CAT the displayed dial frequency follows (as in WSJT-X); the operator tunes the rig.
        if (modeChange && m_manualDialHz <= 0.0) return;   // no dial frequency entered yet
        if (m_manualDialHz > 0.0 && qAbs(m_manualDialHz - targetHz) < 1.0) return;
        setManualDialFrequency(targetHz, QStringLiteral("%1 %2").arg(modeName, band));
        return;
    }
    if (m_rigController == nullptr) return;
    if (m_rigController != nullptr && !m_rigController->isConnected()) {
        // Queue CAT configuration before the frequency write.  Queued calls to
        // the rig controller are processed in order, so selecting an FT band
        // also tunes a freshly-enabled rig without requiring a separate Test CAT.
        invokeRigConfigureFromSettings();
    }
    invokeRigSetFrequency(targetHz);
    appendLog(QStringLiteral("%1 CAT QSY queued: %2 -> %3.").arg(modeName, band, formatRigFrequency(targetHz)));
}

QString MainWindow::formatRigFrequency(double frequencyHz) const
{
    if (frequencyHz <= 0.0) {
        return QStringLiteral("--");
    }
    if (frequencyHz >= 1000000.0) {
        return QStringLiteral("%1 MHz").arg(frequencyHz / 1000000.0, 0, 'f', 6);
    }
    if (frequencyHz >= 1000.0) {
        return QStringLiteral("%1 kHz").arg(frequencyHz / 1000.0, 0, 'f', 3);
    }
    return QStringLiteral("%1 Hz").arg(frequencyHz, 0, 'f', 0);
}

// Waterfall range of a mode: WSPR 1200-1800 Hz, else 100 Hz up to the
// configured upper edge.  The zoom may lengthen the FFT up to a per-mode
// limit: CW keeps short windows (keying would smear), text modes 16384,
// the FT/WSPR family 65536.
void MainWindow::applyRigPassbandForWaterfall()
{
    if (m_rigController == nullptr || !m_settings.hamlibCatEnabled) return;
    const int widthHz = qBound(3000, m_settings.waterfallMaxHz, 5000);
    appendLog(QStringLiteral("CAT: requesting receive passband %1 Hz for SSB/DATA (waterfall upper edge); the rig's answer follows as \"CAT RX filter\".").arg(widthHz));
    QMetaObject::invokeMethod(m_rigController, [controller = m_rigController, widthHz]() {
        controller->setDataPassbandHz(widthHz);
    }, Qt::QueuedConnection);
}

void MainWindow::handleCatLinkLost(const QString &reason)
{
    if (m_lblCatLinkLost == nullptr) {
        m_lblCatLinkLost = new QLabel(this);
        m_lblCatLinkLost->setObjectName(QStringLiteral("catLinkLost"));
        m_lblCatLinkLost->setStyleSheet(QStringLiteral("QLabel { font-weight: 600; padding: 0px 6px; }"));
        m_lblCatLinkLost->setMaximumHeight(m_lblCatLinkLost->fontMetrics().height());   // P-39: never taller than one line
        m_lblCatLinkLost->setWordWrap(false);
        m_lblCatLinkLost->setTextFormat(Qt::PlainText);
        m_lblCatLinkLost->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
        M3Ui::setSemanticRole(m_lblCatLinkLost, QStringLiteral("negative"));
        statusBar()->addPermanentWidget(m_lblCatLinkLost);
    }
    // P-39: one short line in the status bar, never wider than 480 px; the Hamlib reason only in tooltip and log, cut to
    // one line (the full Hamlib text is in the runlog event cat.link).
    QString shortReason;
    for (const QString &line : reason.split(QLatin1Char('\n'))) {
        shortReason = line.simplified();
        if (!shortReason.isEmpty()) break;
    }
    shortReason.truncate(160);
    const QString detail = uiText("cat_link_lost_status", "CAT connection lost: the radio does not answer (%1). Check USB cable, interface and radio.")
                               .arg(shortReason.isEmpty() ? QStringLiteral("-") : shortReason);
    // P-40: the same line for a failed connect at start and for a lost link, with the configured port.
    const QString portPath = m_settings.hamlibRigPath.trimmed().isEmpty() ? m_settings.hamlibSerialPath.trimmed() : m_settings.hamlibRigPath.trimmed();
    const QString portName = portPath.isEmpty() ? QStringLiteral("-") : QFileInfo(portPath).fileName();
    const QString label = uiText("cat_link_lost_port", "No CAT connection (%1) - check USB cable, interface and radio.").arg(portName);
    constexpr int kMaxLabelWidth = 480;
    m_lblCatLinkLost->setText(m_lblCatLinkLost->fontMetrics().elidedText(label, Qt::ElideRight, kMaxLabelWidth - 12));
    m_lblCatLinkLost->setMaximumWidth(kMaxLabelWidth);
    m_lblCatLinkLost->setToolTip(detail);
    m_lblCatLinkLost->show();
    appendLog(detail, M3::LogLevel::Error);
    m_rigCatConnected = false;
    if (m_ft8AutoModeEnabled && !m_autoStagePaused) {
        pauseAutoStage(uiText("cat_link_lost_reason", "CAT connection lost"), true);
        m_autoPausedByCatLoss = m_autoStagePaused;
    }
    // U-029 (operator decision 14.12., P-41 b): a running QSO is kept and continues when CAT answers again; only new
    // automatic calls stop. Without CAT nothing is sent (no known dial).
    const QString partner = m_ftSession.qsoActive ? m_ftSession.dxCall.trimmed() : QString();
    if (!partner.isEmpty()) {
        holdFtQsoForOperator(QStringLiteral("cat_lost"));
        appendLog(uiText("cat_link_lost_qso_held_log", "The running QSO with %1 is kept, but m³ sends nothing by itself any more. When CAT answers again, continue it with a double-click on the last message of %1.")
                      .arg(partner), M3::LogLevel::Error);
    }
    QApplication::alert(this);   // taskbar attention while the window is in the background
    updateRigControlStatusUi();
}

// U-030: PTT OFF not confirmed (e.g. cable pulled during TX). The rig may still transmit: say it clearly, keep TX
// blocked and pause Auto; the CAT worker keeps trying to release (reopen + PTT OFF). Remembered over a restart.
void MainWindow::handlePttReleaseUnconfirmed(const QString &reason)
{
    if (m_lblPttUnconfirmed == nullptr) {
        m_lblPttUnconfirmed = new QLabel(this);
        m_lblPttUnconfirmed->setObjectName(QStringLiteral("pttUnconfirmed"));
        m_lblPttUnconfirmed->setStyleSheet(QStringLiteral("QLabel { font-weight: 700; padding: 0px 6px; }"));
        m_lblPttUnconfirmed->setWordWrap(false);
        m_lblPttUnconfirmed->setTextFormat(Qt::PlainText);
        m_lblPttUnconfirmed->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
        m_lblPttUnconfirmed->setMaximumHeight(m_lblPttUnconfirmed->fontMetrics().height());
        M3Ui::setSemanticRole(m_lblPttUnconfirmed, QStringLiteral("negative"));
        statusBar()->insertPermanentWidget(0, m_lblPttUnconfirmed);
    }
    const QString text = uiText("ptt_release_unconfirmed_status", "The radio may still be transmitting - check PTT at the radio!");
    constexpr int kMaxLabelWidth = 480;
    m_lblPttUnconfirmed->setText(m_lblPttUnconfirmed->fontMetrics().elidedText(text, Qt::ElideRight, kMaxLabelWidth - 12));
    m_lblPttUnconfirmed->setMaximumWidth(kMaxLabelWidth);
    m_lblPttUnconfirmed->setToolTip(text + QStringLiteral(" (") + reason.simplified().left(160) + QLatin1Char(')'));
    m_lblPttUnconfirmed->show();
    appendLog(uiText("ptt_release_unconfirmed_log", "PTT OFF was not confirmed: the radio may still be transmitting. Check PTT at the radio. m³ keeps trying to release it (also after the CAT port comes back); TX stays blocked."),
              M3::LogLevel::Safety);
    m_ftSplitRestoreFailed = true;   // TX blocked until the release is confirmed
    holdFtQsoForOperator(QStringLiteral("ptt_unconfirmed"));
    if (m_ft8AutoModeEnabled && !m_autoStagePaused) pauseAutoStage(uiText("ptt_release_unconfirmed_reason", "PTT release not confirmed"), true);
    if (!m_settings.pttReleasePending) { m_settings.pttReleasePending = true; m_settings.save(); }
    QApplication::alert(this);
    updateRigControlStatusUi();
}

void MainWindow::handlePttReleaseRecovered(bool splitRestored)
{
    if (m_lblPttUnconfirmed != nullptr) m_lblPttUnconfirmed->hide();
    if (m_settings.pttReleasePending) { m_settings.pttReleasePending = false; m_settings.save(); }
    m_pttKeyedViaRigController = false;
    if (splitRestored) {
        m_ftSplitRestoreFailed = false;
        m_ftSplitPreparedForTx = false;
        m_ftSplitPreparedShiftHz = 0;
        appendLog(uiText("ptt_release_recovered_log", "PTT OFF confirmed by the radio; TX is possible again (Auto stays paused)."), M3::LogLevel::Safety);
        if (m_ftSession.qsoActive && m_ftQsoHeldForOperator)   // U-031: say how the QSO goes on
            appendLog(uiText("ptt_release_recovered_qso_log", "Continue the QSO with %1 with a double-click on its last message.").arg(m_ftSession.dxCall.trimmed()));
    } else {
        appendLog(uiText("ptt_release_recovered_split_log", "PTT OFF confirmed by the radio, but the split frequency could not be restored; TX stays blocked. Check the dial and press Stop."),
                  M3::LogLevel::Safety);
    }
    updateRigControlStatusUi();
}

void MainWindow::handleCatLinkWatchEnded()
{
    if (m_lblCatLinkLost != nullptr) m_lblCatLinkLost->hide();
    m_autoPausedByCatLoss = false;   // Auto stays paused; only the reason is gone
    updateRigControlStatusUi();
}

void MainWindow::handleCatLinkRestored()
{
    if (m_lblCatLinkLost != nullptr) m_lblCatLinkLost->hide();
    const QString partner = m_ftSession.qsoActive ? m_ftSession.dxCall.trimmed() : QString();
    if (!partner.isEmpty() && m_ftQsoHeldForOperator)   // TX design rule 4 (replaces P-41 b of 14.12.)
        appendLog(uiText("cat_link_restored_qso_held_log", "CAT connection restored. Continue the QSO with %1 with a double-click on its last message; Auto stays on Manual TX.").arg(partner));
    else
        appendLog(m_autoPausedByCatLoss
                      ? uiText("cat_link_restored_auto_log", "CAT connection restored. Auto stays paused: select the stage again to continue.")
                      : uiText("cat_link_restored_log", "CAT connection restored."));
    m_autoPausedByCatLoss = false;
    updateRigControlStatusUi();
}
