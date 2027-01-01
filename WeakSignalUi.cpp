// MSK144 and Q65 of MainWindow: pages, settings, RX/TX shells, decodes, period-aligned TX.
// Split off mainwindow.cpp unchanged (refactoring of mainwindow.cpp, see tools/mainwindow_split.py).

#include <chrono>
#include <QScopedValueRollback>
#include <QTimeZone>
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
#include "utils/PlainLabel.h"
#include "utils/QsoReport.h"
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
#include "MainWindowDetail.h"   // after all includes: its helpers use them

using namespace m3mw;

namespace {

// Standard messages of MSK144 and Q65. Row texts typed by the operator stay until the text the program would put there changes
// (new station, new report ...) or until the operator resets them.
constexpr int kStandardTextRole = Qt::UserRole + 1;
constexpr char kArmedTextProperty[] = "armedTxText";   // the message waiting for its slot or on air

void fillStandardMessages(QTableWidget *table, const QStringList &messages)
{
    table->setRowCount(int(messages.size()));
    for (int r = 0; r < messages.size(); ++r) {
        if (table->item(r, 0) == nullptr) {
            auto *label = new QTableWidgetItem(QStringLiteral("Tx%1").arg(r + 1));
            label->setFlags(label->flags() & ~Qt::ItemIsEditable);
            table->setItem(r, 0, label);
        }
        QTableWidgetItem *item = table->item(r, 1);
        if (item == nullptr) {
            item = new QTableWidgetItem;
            table->setItem(r, 1, item);
        }
        const QString text = messages.at(r).trimmed();
        const QVariant before = item->data(kStandardTextRole);
        if (before.isValid() && before.toString() == text) continue;
        item->setData(kStandardTextRole, text);
        item->setText(text);
    }
    if (table->currentRow() < 0) table->selectRow(0);
}

void forgetTypedMessages(QTableWidget *table, int firstRow = 0)
{
    for (int r = firstRow; table != nullptr && r < table->rowCount(); ++r)
        if (table->item(r, 1) != nullptr) table->item(r, 1)->setData(kStandardTextRole, QVariant());
}

QString selectedStandardMessage(const QTableWidget *table)
{
    const QTableWidgetItem *item = table != nullptr ? table->item(table->currentRow(), 1) : nullptr;
    return item != nullptr ? item->text().trimmed() : QString();
}

} // namespace

void MainWindow::setupMsk144Page()
{
    if (ui == nullptr || ui->stkModeSettings == nullptr) {
        return;
    }

    m_pageMsk144Settings = new QWidget(ui->stkModeSettings);
    QVBoxLayout *outer = new QVBoxLayout(m_pageMsk144Settings);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(8);
    installModeFrequencyGroup(QStringLiteral("MSK144"));

    QGroupBox *rxGroup = new QGroupBox(uiText("msk144_rx_tx_settings", "MSK144 RX/TX settings"), m_pageMsk144Settings);
    QGridLayout *grid = new QGridLayout(rxGroup);
    grid->setContentsMargins(8, 8, 8, 8);
    grid->setHorizontalSpacing(6);
    grid->setVerticalSpacing(6);

    m_cmbMsk144Period = new QComboBox(rxGroup);
    m_cmbMsk144Period->addItem(QStringLiteral("15 s"), 15);
    m_cmbMsk144Period->addItem(QStringLiteral("30 s"), 30);
    // MSHV exposes MSK/FT/Q65 decode depth from the global Decode menu,
    // not as a bulky per-mode panel control. Keep a hidden combo as the
    // single source of truth for settings/apply logic, but expose it through
    // Decode -> MSK144 decode depth below. Mapping follows MSHV:
    //   1 = Fast   : short-ping decoder only
    //   2 = Normal : short-ping + 4-frame coherent averages
    //   3 = Deep   : short-ping + 4/5/7-frame coherent averages
    m_cmbMsk144DecodeDepth = new QComboBox(rxGroup);
    m_cmbMsk144DecodeDepth->addItem(QStringLiteral("Fast"), 1);
    m_cmbMsk144DecodeDepth->addItem(QStringLiteral("Normal"), 2);
    m_cmbMsk144DecodeDepth->addItem(QStringLiteral("Deep"), 3);
    const int savedMskDepth = qBound(1, QSettings(AppSettings::settingsFilePath(), QSettings::IniFormat)
                                           .value(QStringLiteral("MSK144/decodeDepth"), 2).toInt(), 3);
    const int savedMskDepthIndex = m_cmbMsk144DecodeDepth->findData(savedMskDepth);
    m_cmbMsk144DecodeDepth->setCurrentIndex(savedMskDepthIndex >= 0 ? savedMskDepthIndex : 1);
    m_cmbMsk144DecodeDepth->hide();

    m_spinMsk144RxFreq = new QSpinBox(rxGroup);
    m_spinMsk144RxFreq->setRange(600, 2700);
    m_spinMsk144RxFreq->setValue(1500);
    m_spinMsk144RxFreq->setSuffix(QStringLiteral(" Hz"));
    m_spinMsk144TxFreq = new QSpinBox(rxGroup);
    m_spinMsk144TxFreq->setRange(600, 2700);
    m_spinMsk144TxFreq->setValue(1500);
    m_spinMsk144TxFreq->setSuffix(QStringLiteral(" Hz"));
    m_cmbMsk144FrequencyTolerance = new QComboBox(rxGroup);
    for (const int hz : {50, 100, 200, 500}) {
        m_cmbMsk144FrequencyTolerance->addItem(QStringLiteral("%1 Hz").arg(hz), hz);
    }
    const int savedMskFTol = QSettings(AppSettings::settingsFilePath(), QSettings::IniFormat)
                                 .value(QStringLiteral("MSK144/fToleranceHz"), 200).toInt();
    int savedMskFTolIndex = m_cmbMsk144FrequencyTolerance->findData(savedMskFTol);
    if (savedMskFTolIndex < 0) savedMskFTolIndex = m_cmbMsk144FrequencyTolerance->findData(200);
    m_cmbMsk144FrequencyTolerance->setCurrentIndex(savedMskFTolIndex);

    m_chkMsk144ShortMessages = new QCheckBox(uiText("msk144_short_messages", "Short messages"), rxGroup);
    m_chkMsk144Swl = new QCheckBox(uiText("msk144_swl", "SWL"), rxGroup);
    m_chkMsk144Contest = new QCheckBox(uiText("msk144_contest", "Contest"), rxGroup);
    m_chkMsk144TxFirst = new QCheckBox(uiText("msk144_tx_first", "TX first period"), rxGroup);
    m_chkMsk144TxFirst->setChecked(
        QSettings(AppSettings::settingsFilePath(), QSettings::IniFormat)
            .value(QStringLiteral("MSK144/txFirstPeriod"), true).toBool());

    m_editMsk144DxCall = new QLineEdit(rxGroup);
    m_editMsk144DxCall->setPlaceholderText(uiText("dx_callsign", "DX callsign"));
    m_editMsk144DxGrid = new QLineEdit(rxGroup);
    m_editMsk144DxGrid->setPlaceholderText(uiText("dx_grid", "DX grid"));

    m_btnMsk144GenerateStd = new QPushButton(uiText("generate_standard_messages", "Generate standard messages"), rxGroup);
    m_btnMsk144Rx = new QPushButton(uiText("rx", "RX"), rxGroup);
    m_btnMsk144Tx = new QPushButton(uiText("tx", "TX"), rxGroup);
    m_btnMsk144Stop = new QPushButton(uiText("button.stop", "STOP"), rxGroup);
    // RX and Stop are the transport buttons of every mode; TX and the reset of the messages belong to this page (P-70).
    m_btnMsk144Rx->hide();
    m_btnMsk144Stop->hide();
    m_btnMsk144Tx->setToolTip(uiText("native_tx_button_tip", "Sends the selected standard message in the next slot of the chosen half (TX first period). Sent once; Stop withdraws or ends it."));
    m_btnMsk144GenerateStd->setToolTip(uiText("native_tx_reset_tip", "Rebuilds the standard messages from your callsign, locator and the DX station. Replaces texts you have changed; sends nothing."));
    m_lblMsk144Status = new QLabel(uiText("msk144_status_idle", "MSK144: idle"), rxGroup);
    m_lblMsk144Status->setWordWrap(true);
    m_lblMsk144Status->setStyleSheet(QStringLiteral("font-weight: 500;"));
    M3Ui::setSemanticRole(m_lblMsk144Status, QStringLiteral("rxSecondary"));
    m_lblMsk144PeriodStatus = new QLabel(rxGroup);
    m_lblMsk144PeriodStatus->setWordWrap(true);

    int row = 0;
    grid->addWidget(new QLabel(uiText("period", "Slot"), rxGroup), row, 0);
    grid->addWidget(m_cmbMsk144Period, row, 1);
    ++row;
    grid->addWidget(new QLabel(uiText("rx_frequency", "RX freq"), rxGroup), row, 0);
    grid->addWidget(m_spinMsk144RxFreq, row, 1);
    grid->addWidget(new QLabel(uiText("tx_frequency", "TX freq"), rxGroup), row, 2);
    grid->addWidget(m_spinMsk144TxFreq, row, 3);
    ++row;
    grid->addWidget(new QLabel(uiText("msk144_f_tolerance", "F Tol"), rxGroup), row, 0);
    grid->addWidget(m_cmbMsk144FrequencyTolerance, row, 1);
    ++row;
    grid->addWidget(m_chkMsk144ShortMessages, row, 0);
    grid->addWidget(m_chkMsk144Swl, row, 1);
    grid->addWidget(m_chkMsk144Contest, row, 2, 1, 2);
    rxGroup->setProperty("modeSetup", true);   // -> Parameters tab

    // Operating: TX slot, DX and the receive status.
    QGroupBox *mskOpGroup = new QGroupBox(QStringLiteral("MSK144"), m_pageMsk144Settings);
    QGridLayout *opGrid = new QGridLayout(mskOpGroup);
    opGrid->setContentsMargins(8, 8, 8, 8);
    opGrid->setHorizontalSpacing(6);
    opGrid->setVerticalSpacing(6);
    int orow = 0;
    auto *txRow = new QHBoxLayout;   // beside the slot choice: visible without scrolling
    txRow->addWidget(m_chkMsk144TxFirst, 1);
    txRow->addWidget(m_btnMsk144Tx);
    opGrid->addLayout(txRow, orow++, 0, 1, 4);
    opGrid->addWidget(new QLabel(uiText("dx_callsign", "DX callsign"), mskOpGroup), orow, 0);
    opGrid->addWidget(m_editMsk144DxCall, orow++, 1, 1, 3);
    opGrid->addWidget(new QLabel(uiText("dx_grid", "DX grid"), mskOpGroup), orow, 0);
    opGrid->addWidget(m_editMsk144DxGrid, orow++, 1, 1, 3);
    opGrid->addWidget(m_lblMsk144Status, orow++, 0, 1, 4);
    opGrid->addWidget(m_lblMsk144PeriodStatus, orow++, 0, 1, 4);
    opGrid->setColumnStretch(1, 1);
    opGrid->setColumnStretch(3, 1);

    QGroupBox *mskSeqGroup = new QGroupBox(uiText("msk144_sequence_status", "MSK144 sequence status"), m_pageMsk144Settings);
    QVBoxLayout *mskSeqLayout = new QVBoxLayout(mskSeqGroup);
    mskSeqLayout->setContentsMargins(8, 8, 8, 8);
    mskSeqLayout->setSpacing(4);
    m_lblMsk144SequencerStatus = new QLabel(uiText("msk144_seq_idle", "Sequencer: idle"), mskSeqGroup);
    m_lblMsk144SequencerStatus->setWordWrap(true);
    m_lblMsk144SequencerStatus->setStyleSheet(QStringLiteral("font-weight: 500;"));
    mskSeqLayout->addWidget(m_lblMsk144SequencerStatus);

    QWidget *mskQsoPanel = createQsoFormPanel(m_pageMsk144Settings, QStringLiteral("MSK144"), &m_msk144QsoForm);

    QGroupBox *mskTxGroup = new QGroupBox(uiText("standard_messages", "Standard messages"), m_pageMsk144Settings);
    QVBoxLayout *mskTxLayout = new QVBoxLayout(mskTxGroup);
    mskTxLayout->setContentsMargins(8, 8, 8, 8);
    mskTxLayout->setSpacing(4);
    if (m_tableMsk144TxMessages != nullptr) {
        m_tableMsk144TxMessages->setParent(mskTxGroup);
        // Exactly as high as its rows: no empty space below the last message.
        {
            QTableWidget *t = m_tableMsk144TxMessages;
            const int h = t->horizontalHeader()->sizeHint().height() +
                          t->rowCount() * t->verticalHeader()->defaultSectionSize() + 2 * t->frameWidth() + 2;
            t->setMinimumHeight(h);
            t->setMaximumHeight(h);
            t->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        }
        mskTxLayout->addWidget(m_tableMsk144TxMessages);
        // As Tx1-Tx6 of FT8/FT4: a double-click sends, typing or F2 edits.
        m_tableMsk144TxMessages->setEditTriggers(QAbstractItemView::EditKeyPressed | QAbstractItemView::AnyKeyPressed);
        m_tableMsk144TxMessages->setToolTip(uiText("native_tx_rows_tooltip", "Double-click a row: send this message in the next TX slot. To change a text select the row and type (or F2)."));
        connect(m_tableMsk144TxMessages, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
            m_tableMsk144TxMessages->selectRow(row);
            startMsk144TxShell();
        });
    }
    mskTxLayout->addWidget(m_btnMsk144GenerateStd, 0, Qt::AlignLeft);

    outer->addWidget(mskOpGroup);
    // The sequencer line sits in the operating group (one frame less).
    if (m_lblMsk144SequencerStatus != nullptr) {
        auto *opLayout = qobject_cast<QGridLayout *>(mskOpGroup->layout());
        if (opLayout != nullptr) opLayout->addWidget(m_lblMsk144SequencerStatus, opLayout->rowCount(), 0, 1, 4);
    }
    mskSeqGroup->hide();
    outer->addWidget(mskTxGroup);
    outer->addWidget(mskQsoPanel);
    outer->addWidget(rxGroup);
    outer->addStretch(1);
    ui->stkModeSettings->addWidget(m_pageMsk144Settings);

    auto apply = [this]() { applyMsk144Settings(); };
    connect(m_cmbMsk144Period, QOverload<int>::of(&QComboBox::currentIndexChanged), this, apply);
    connect(m_cmbMsk144DecodeDepth, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() {
        QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
        settings.setValue(QStringLiteral("MSK144/decodeDepth"),
                          m_cmbMsk144DecodeDepth != nullptr ? m_cmbMsk144DecodeDepth->currentData().toInt() : 2);
        applyMsk144Settings();
    });
    connect(m_spinMsk144RxFreq, QOverload<int>::of(&QSpinBox::valueChanged), this, apply);
    connect(m_spinMsk144TxFreq, QOverload<int>::of(&QSpinBox::valueChanged), this, apply);
    connect(m_cmbMsk144FrequencyTolerance, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, apply]() {
        QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
        settings.setValue(QStringLiteral("MSK144/fToleranceHz"),
                          m_cmbMsk144FrequencyTolerance != nullptr ? m_cmbMsk144FrequencyTolerance->currentData().toInt() : 200);
        apply();
    });
    connect(m_chkMsk144ShortMessages, &QCheckBox::toggled, this, [this, apply]() { apply(); refreshMsk144StandardMessages(); });
    connect(m_chkMsk144Swl, &QCheckBox::toggled, this, apply);
    connect(m_chkMsk144Contest, &QCheckBox::toggled, this, [this, apply]() { apply(); refreshMsk144StandardMessages(); });
    connect(m_chkMsk144TxFirst, &QCheckBox::toggled, this, [this](bool checked) {
        QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
        settings.setValue(QStringLiteral("MSK144/txFirstPeriod"), checked);
        if (m_nativeWeakSignalTxPending) {
            cancelNativeWeakSignalPeriodTx(QStringLiteral("MSK144 TX period changed"));
        }
    });
    connect(m_editMsk144DxCall, &QLineEdit::textChanged, this, [this, apply]() {
        apply();
        forgetTypedMessages(m_tableMsk144TxMessages, 1);   // never a typed text with the previous station's callsign; the own CQ stays
        refreshMsk144StandardMessages();
    });
    connect(m_editMsk144DxGrid, &QLineEdit::textChanged, this, &MainWindow::refreshMsk144StandardMessages);
    if (m_msk144QsoForm != nullptr) {
        connect(m_msk144QsoForm->callsign, &QLineEdit::textChanged, this, [this]() { weakSignalFillReports(true, true); refreshMsk144StandardMessages(); });
        connect(m_msk144QsoForm->rstSent, &QLineEdit::textChanged, this, &MainWindow::refreshMsk144StandardMessages);
    }
    connect(m_btnMsk144GenerateStd, &QPushButton::clicked, this, [this]() {
        forgetTypedMessages(m_tableMsk144TxMessages);
        refreshMsk144StandardMessages();
    });
    connect(m_btnMsk144Rx, &QPushButton::clicked, this, &MainWindow::startMsk144RxShell);
    connect(m_btnMsk144Tx, &QPushButton::clicked, this, &MainWindow::startMsk144TxShell);
    connect(m_btnMsk144Stop, &QPushButton::clicked, this, &MainWindow::stopMsk144Shell);

    M3Noise::loadSettings(); // IC8TEM: noise blanker settings for every decoder
    if (ui != nullptr && ui->menubar != nullptr && m_cmbMsk144DecodeDepth != nullptr) {
        QMenu *decodeMenu = new QMenu(uiText("menu_decode", "Decode"), this);
        m_menuDecode = decodeMenu;
        hardenPopupMenuForFullscreen(decodeMenu);

        QMenu *mskDepthMenu = decodeMenu->addMenu(uiText("msk144_decode_depth", "MSK144 decode depth"));
        hardenPopupMenuForFullscreen(mskDepthMenu);
        QActionGroup *depthGroup = new QActionGroup(mskDepthMenu);
        depthGroup->setExclusive(true);

        auto addDepthAction = [this, mskDepthMenu, depthGroup](const QString &label, int value, const QString &hint) {
            QAction *action = mskDepthMenu->addAction(label);
            action->setCheckable(true);
            action->setData(value);
            action->setToolTip(hint);
            action->setStatusTip(hint);
            depthGroup->addAction(action);
            if (m_cmbMsk144DecodeDepth != nullptr && m_cmbMsk144DecodeDepth->currentData().toInt() == value) {
                action->setChecked(true);
            }
            connect(action, &QAction::triggered, this, [this, value]() {
                if (m_cmbMsk144DecodeDepth == nullptr) {
                    return;
                }
                const int index = m_cmbMsk144DecodeDepth->findData(value);
                if (index >= 0 && m_cmbMsk144DecodeDepth->currentIndex() != index) {
                    m_cmbMsk144DecodeDepth->setCurrentIndex(index);
                } else {
                    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
                    settings.setValue(QStringLiteral("MSK144/decodeDepth"), value);
                    applyMsk144Settings();
                }
                appendLog(QStringLiteral("MSK144 decode depth set to %1.")
                              .arg(value <= 1 ? QStringLiteral("Fast") : (value == 2 ? QStringLiteral("Normal") : QStringLiteral("Deep"))));
            });
        };

        addDepthAction(uiText("msk144_depth_fast", "Fast"), 1,
                       uiText("msk144_depth_fast_hint", "MSHV mapping: short-ping decoder only."));
        addDepthAction(uiText("msk144_depth_normal", "Normal"), 2,
                       uiText("msk144_depth_normal_hint", "MSHV default for MSK144: short-ping decoder plus 4-frame coherent averages."));
        addDepthAction(uiText("msk144_depth_deep", "Deep"), 3,
                       uiText("msk144_depth_deep_hint", "MSHV deep MSK144: short-ping decoder plus 4-, 5- and 7-frame coherent averages."));

        connect(m_cmbMsk144DecodeDepth, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [depthGroup, this]() {
            if (m_cmbMsk144DecodeDepth == nullptr) {
                return;
            }
            const int depth = m_cmbMsk144DecodeDepth->currentData().toInt();
            for (QAction *action : depthGroup->actions()) {
                if (action->data().toInt() == depth) {
                    action->setChecked(true);
                    break;
                }
            }
        });

        M3Noise::installMenu(decodeMenu, [this](const QString &message) { appendLog(message); });
        {
            QAction *hideAp = decodeMenu->addAction(uiText("decode_hide_ap", "Hide suspicious a-priori (AP) decodes"));
            hideAp->setCheckable(true);
            hideAp->setChecked(m_settings.ftHideSuspectApDecodes);
            hideAp->setToolTip(uiText("decode_hide_ap_tip", "A-priori decodes assume your call or CQ and can come out of noise as phantom stations. With this on, AP decodes with an implausible callsign or a rover/portable call with a contest exchange are not shown at all. Other AP decodes are marked with \"?\"; none is ever answered automatically or reported to PSK Reporter."));
            connect(hideAp, &QAction::toggled, this, [this](bool on) { m_settings.ftHideSuspectApDecodes = on; m_settings.save(); });
        }

        QAction *insertBefore = m_actionAppSettings != nullptr ? m_actionAppSettings : nullptr;
        if (insertBefore == nullptr && ui->menuHelp != nullptr) {
            insertBefore = ui->menuHelp->menuAction();
        }
        if (insertBefore != nullptr && ui->menubar->actions().contains(insertBefore)) {
            ui->menubar->insertMenu(insertBefore, decodeMenu);
        } else {
            ui->menubar->addMenu(decodeMenu);
        }
    }

    if (m_msk144Decoder != nullptr) {
        connect(m_msk144Decoder, &Msk144Decoder::decoded, this, &MainWindow::handleMsk144DecodeReady, Qt::QueuedConnection);
        connect(m_msk144Decoder, &Msk144Decoder::statusChanged, this, [this](const QString &s) {
            if (m_lblMsk144Status != nullptr) setPlainLabel(m_lblMsk144Status, M3I18n::status(s));
            appendLog(s);
        }, Qt::QueuedConnection);
        connect(m_msk144Decoder, &Msk144Decoder::pingDetected, this, &MainWindow::handleMsk144Ping, Qt::QueuedConnection);
        connect(m_msk144Decoder, &Msk144Decoder::periodReady, this, [this](int buffered, int period) {
            if (m_lblMsk144PeriodStatus != nullptr && !m_nativeWeakSignalTxPending && !m_txRunning) {
                m_lblMsk144PeriodStatus->setText(
                    M3I18n::text(QStringLiteral("Last MSK144 period: %1/%2 s buffered"))
                        .arg(buffered).arg(period));
            }
        }, Qt::QueuedConnection);
    }

    refreshMsk144StandardMessages();
    applyMsk144Settings();
}

void MainWindow::setupQ65Page()
{
    if (ui == nullptr || ui->stkModeSettings == nullptr) {
        return;
    }

    m_pageQ65Settings = new QWidget(ui->stkModeSettings);
    QVBoxLayout *outer = new QVBoxLayout(m_pageQ65Settings);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(8);
    installModeFrequencyGroup(QStringLiteral("Q65"));

    QGroupBox *rxGroup = new QGroupBox(uiText("q65_rx_tx_settings", "Q65 RX/TX settings"), m_pageQ65Settings);
    QGridLayout *grid = new QGridLayout(rxGroup);
    grid->setContentsMargins(8, 8, 8, 8);
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(6);

    m_cmbQ65Submode = new QComboBox(rxGroup);
    m_cmbQ65Submode->addItem(QStringLiteral("A"), 1);
    m_cmbQ65Submode->addItem(QStringLiteral("B"), 2);
    m_cmbQ65Submode->addItem(QStringLiteral("C"), 4);
    m_cmbQ65Submode->addItem(QStringLiteral("D"), 8);
    const int savedSubmode = qBound(1, QSettings(AppSettings::settingsFilePath(), QSettings::IniFormat)
                                           .value(QStringLiteral("Q65/submode"), 1).toInt(), 8);
    int submodeIndex = m_cmbQ65Submode->findData(savedSubmode);
    if (submodeIndex < 0) submodeIndex = 0;
    m_cmbQ65Submode->setCurrentIndex(submodeIndex);

    m_cmbQ65Period = new QComboBox(rxGroup);
    m_cmbQ65Period->addItem(QStringLiteral("15 s"), 15);
    m_cmbQ65Period->addItem(QStringLiteral("30 s"), 30);
    m_cmbQ65Period->addItem(QStringLiteral("60 s"), 60);
    m_cmbQ65Period->addItem(QStringLiteral("120 s"), 120);
    const int savedPeriod = qBound(15, QSettings(AppSettings::settingsFilePath(), QSettings::IniFormat)
                                          .value(QStringLiteral("Q65/period"), 60).toInt(), 120);
    int periodIndex = m_cmbQ65Period->findData(savedPeriod);
    if (periodIndex < 0) periodIndex = m_cmbQ65Period->findData(60);
    m_cmbQ65Period->setCurrentIndex(periodIndex >= 0 ? periodIndex : 2);

    m_cmbQ65DecodeDepth = new QComboBox(rxGroup);
    m_cmbQ65DecodeDepth->addItem(QStringLiteral("Fast"), 1);
    m_cmbQ65DecodeDepth->addItem(QStringLiteral("Normal"), 2);
    m_cmbQ65DecodeDepth->addItem(QStringLiteral("Deep"), 3);
    const int savedDepth = qBound(1, QSettings(AppSettings::settingsFilePath(), QSettings::IniFormat)
                                         .value(QStringLiteral("Q65/decodeDepth"), 2).toInt(), 3);
    const int depthIndex = m_cmbQ65DecodeDepth->findData(savedDepth);
    m_cmbQ65DecodeDepth->setCurrentIndex(depthIndex >= 0 ? depthIndex : 1);

    m_spinQ65RxFreq = new QSpinBox(rxGroup);
    m_spinQ65RxFreq->setRange(300, 2700);
    m_spinQ65RxFreq->setValue(1500);
    m_spinQ65RxFreq->setSuffix(QStringLiteral(" Hz"));
    m_spinQ65TxFreq = new QSpinBox(rxGroup);
    m_spinQ65TxFreq->setRange(300, 2700);
    m_spinQ65TxFreq->setValue(1500);
    m_spinQ65TxFreq->setSuffix(QStringLiteral(" Hz"));
    m_spinQ65DfTolerance = new QSpinBox(rxGroup);
    m_spinQ65DfTolerance->setRange(10, 1000);
    m_spinQ65DfTolerance->setValue(100);
    m_spinQ65DfTolerance->setPrefix(QString::fromUtf8("±"));
    m_spinQ65DfTolerance->setSuffix(QStringLiteral(" Hz"));

    m_chkQ65AverageDecode = new QCheckBox(uiText("q65_avg_decode", "Average"), rxGroup);
    m_chkQ65AverageDecode->setChecked(true);
    m_chkQ65AutoClearAvg = new QCheckBox(uiText("q65_auto_clear_avg", "Auto clear AVG"), rxGroup);
    m_chkQ65AutoClearAvg->setChecked(true);
    m_chkQ65SingleDecode = new QCheckBox(uiText("q65_single_decode", "Single decode"), rxGroup);
    m_chkQ65ApDecode = new QCheckBox(uiText("q65_ap_decode", "AP decode"), rxGroup);
    m_chkQ65ApDecode->setChecked(true);
    m_chkQ65MaxDrift = new QCheckBox(uiText("q65_max_drift", "Max drift"), rxGroup);
    m_chkQ65EmeDelay = new QCheckBox(uiText("q65_eme_delay", "EME delay"), rxGroup);
    m_chkQ65TxFirst = new QCheckBox(uiText("q65_tx_first", "TX first period"), rxGroup);
    m_chkQ65TxFirst->setChecked(
        QSettings(AppSettings::settingsFilePath(), QSettings::IniFormat)
            .value(QStringLiteral("Q65/txFirstPeriod"), true).toBool());

    m_editQ65DxCall = new QLineEdit(rxGroup);
    m_editQ65DxCall->setPlaceholderText(uiText("dx_callsign", "DX callsign"));
    m_editQ65DxGrid = new QLineEdit(rxGroup);
    m_editQ65DxGrid->setPlaceholderText(uiText("dx_grid", "DX grid"));

    m_btnQ65GenerateStd = new QPushButton(uiText("generate_standard_messages", "Generate standard messages"), rxGroup);
    m_btnQ65Rx = new QPushButton(uiText("rx", "RX"), rxGroup);
    m_btnQ65Tx = new QPushButton(uiText("tx", "TX"), rxGroup);
    m_btnQ65Stop = new QPushButton(uiText("button.stop", "STOP"), rxGroup);
    m_btnQ65ClearAvg = new QPushButton(uiText("q65_clear_avg", "Clear AVG"), rxGroup);
    // RX and Stop are the transport buttons of every mode; TX and the reset of the messages belong to this page (P-70).
    m_btnQ65Rx->hide();
    m_btnQ65Stop->hide();
    m_btnQ65Tx->setToolTip(uiText("native_tx_button_tip", "Sends the selected standard message in the next slot of the chosen half (TX first period). Sent once; Stop withdraws or ends it."));
    m_btnQ65GenerateStd->setToolTip(uiText("native_tx_reset_tip", "Rebuilds the standard messages from your callsign, locator and the DX station. Replaces texts you have changed; sends nothing."));
    m_btnQ65ClearAvg->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    m_lblQ65Status = new QLabel(uiText("q65_status_idle", "Q65: idle"), rxGroup);
    m_lblQ65Status->setWordWrap(true);
    m_lblQ65Status->setStyleSheet(QStringLiteral("font-weight: 500;"));
    M3Ui::setSemanticRole(m_lblQ65Status, QStringLiteral("rxSecondary"));
    m_lblQ65AverageStatus = new QLabel(QStringLiteral("AVG: 0 | 0"), rxGroup);
    m_lblQ65AverageStatus->setWordWrap(true);

    auto compactLabel = [rxGroup](const QString &label) {
        QLabel *l = new QLabel(label, rxGroup);
        l->setWordWrap(false);
        l->setMinimumWidth(46);
        l->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
        return l;
    };
    auto compactInput = [](QWidget *widget) {
        if (widget != nullptr) {
            widget->setMinimumWidth(78);
            widget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        }
    };
    for (QWidget *w : {static_cast<QWidget *>(m_cmbQ65Submode), static_cast<QWidget *>(m_cmbQ65Period),
                      static_cast<QWidget *>(m_cmbQ65DecodeDepth), static_cast<QWidget *>(m_spinQ65RxFreq),
                      static_cast<QWidget *>(m_spinQ65TxFreq), static_cast<QWidget *>(m_spinQ65DfTolerance),
                      static_cast<QWidget *>(m_editQ65DxCall), static_cast<QWidget *>(m_editQ65DxGrid)}) {
        compactInput(w);
    }
    m_chkQ65AutoClearAvg->setText(uiText("q65_auto_clear_avg_short", "Auto clear"));
    m_chkQ65SingleDecode->setText(uiText("q65_single_decode_short", "Single"));
    m_chkQ65ApDecode->setText(uiText("q65_ap_decode_short", "AP"));
    m_chkQ65MaxDrift->setText(uiText("q65_max_drift_short", "Drift"));
    m_chkQ65EmeDelay->setText(uiText("q65_eme_delay_short", "EME"));

    int row = 0;
    grid->addWidget(compactLabel(uiText("submode", "Sub")), row, 0);
    grid->addWidget(m_cmbQ65Submode, row, 1);
    grid->addWidget(compactLabel(uiText("period", "Slot")), row, 2);
    grid->addWidget(m_cmbQ65Period, row, 3);
    ++row;
    grid->addWidget(compactLabel(uiText("decode_depth", "Decode")), row, 0);
    grid->addWidget(m_cmbQ65DecodeDepth, row, 1);
    grid->addWidget(compactLabel(uiText("df_tolerance", "DF")), row, 2);
    grid->addWidget(m_spinQ65DfTolerance, row, 3);
    ++row;
    grid->addWidget(compactLabel(uiText("rx_frequency", "RX")), row, 0);
    grid->addWidget(m_spinQ65RxFreq, row, 1);
    grid->addWidget(compactLabel(uiText("tx_frequency", "TX")), row, 2);
    grid->addWidget(m_spinQ65TxFreq, row, 3);
    ++row;
    grid->addWidget(m_chkQ65AverageDecode, row, 0, 1, 2);
    grid->addWidget(m_chkQ65AutoClearAvg, row, 2, 1, 2);
    ++row;
    grid->addWidget(m_chkQ65SingleDecode, row, 0, 1, 2);
    grid->addWidget(m_chkQ65ApDecode, row, 2, 1, 2);
    ++row;
    grid->addWidget(m_chkQ65MaxDrift, row, 0, 1, 2);
    grid->addWidget(m_chkQ65EmeDelay, row, 2, 1, 2);
    ++row;
    grid->setColumnStretch(1, 1);
    grid->setColumnStretch(3, 1);
    rxGroup->setProperty("modeSetup", true);   // -> Parameters tab

    // Operating: TX slot, DX, averaging state.
    QGroupBox *q65OpGroup = new QGroupBox(QStringLiteral("Q65"), m_pageQ65Settings);
    QGridLayout *opGrid = new QGridLayout(q65OpGroup);
    opGrid->setContentsMargins(8, 8, 8, 8);
    opGrid->setHorizontalSpacing(8);
    opGrid->setVerticalSpacing(6);
    int orow = 0;
    auto *txRow = new QHBoxLayout;   // beside the slot choice: visible without scrolling
    txRow->addWidget(m_chkQ65TxFirst, 1);
    txRow->addWidget(m_btnQ65Tx);
    opGrid->addLayout(txRow, orow++, 0, 1, 4);
    opGrid->addWidget(compactLabel(uiText("dx_callsign", "DX")), orow, 0);
    opGrid->addWidget(m_editQ65DxCall, orow++, 1, 1, 3);
    opGrid->addWidget(compactLabel(uiText("dx_grid", "Grid")), orow, 0);
    opGrid->addWidget(m_editQ65DxGrid, orow++, 1, 1, 3);
    opGrid->addWidget(m_btnQ65ClearAvg, orow++, 0, 1, 2);
    opGrid->addWidget(m_lblQ65Status, orow++, 0, 1, 4);
    opGrid->addWidget(m_lblQ65AverageStatus, orow++, 0, 1, 4);
    opGrid->setColumnStretch(1, 1);
    opGrid->setColumnStretch(3, 1);

    QGroupBox *q65SeqGroup = new QGroupBox(uiText("q65_sequence_status", "Q65 sequence status"), m_pageQ65Settings);
    QVBoxLayout *q65SeqLayout = new QVBoxLayout(q65SeqGroup);
    q65SeqLayout->setContentsMargins(8, 8, 8, 8);
    q65SeqLayout->setSpacing(4);
    m_lblQ65SequencerStatus = new QLabel(uiText("q65_seq_idle", "Sequencer: idle"), q65SeqGroup);
    m_lblQ65SequencerStatus->setWordWrap(true);
    m_lblQ65SequencerStatus->setStyleSheet(QStringLiteral("font-weight: 500;"));
    q65SeqLayout->addWidget(m_lblQ65SequencerStatus);

    QWidget *q65QsoPanel = createQsoFormPanel(m_pageQ65Settings, QStringLiteral("Q65"), &m_q65QsoForm);

    QGroupBox *txGroup = new QGroupBox(uiText("standard_messages", "Standard messages"), m_pageQ65Settings);
    QVBoxLayout *txLayout = new QVBoxLayout(txGroup);
    txLayout->setContentsMargins(8, 8, 8, 8);
    txLayout->setSpacing(4);
    if (m_tableQ65TxMessages != nullptr) {
        m_tableQ65TxMessages->setParent(txGroup);
        // Exactly as high as its rows: no empty space below the last message.
        {
            QTableWidget *t = m_tableQ65TxMessages;
            const int h = t->horizontalHeader()->sizeHint().height() +
                          t->rowCount() * t->verticalHeader()->defaultSectionSize() + 2 * t->frameWidth() + 2;
            t->setMinimumHeight(h);
            t->setMaximumHeight(h);
            t->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        }
        txLayout->addWidget(m_tableQ65TxMessages);
        // As Tx1-Tx6 of FT8/FT4: a double-click sends, typing or F2 edits.
        m_tableQ65TxMessages->setEditTriggers(QAbstractItemView::EditKeyPressed | QAbstractItemView::AnyKeyPressed);
        m_tableQ65TxMessages->setToolTip(uiText("native_tx_rows_tooltip", "Double-click a row: send this message in the next TX slot. To change a text select the row and type (or F2)."));
        connect(m_tableQ65TxMessages, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
            m_tableQ65TxMessages->selectRow(row);
            startQ65TxShell();
        });
    }
    txLayout->addWidget(m_btnQ65GenerateStd, 0, Qt::AlignLeft);

    outer->addWidget(q65OpGroup);
    // The sequencer line sits in the operating group (one frame less).
    if (m_lblQ65SequencerStatus != nullptr) {
        auto *opLayout = qobject_cast<QGridLayout *>(q65OpGroup->layout());
        if (opLayout != nullptr) opLayout->addWidget(m_lblQ65SequencerStatus, opLayout->rowCount(), 0, 1, 4);
    }
    q65SeqGroup->hide();
    outer->addWidget(txGroup);
    outer->addWidget(q65QsoPanel);
    outer->addWidget(rxGroup);
    outer->addStretch(1);
    ui->stkModeSettings->addWidget(m_pageQ65Settings);

    auto apply = [this]() { applyQ65Settings(); };
    connect(m_cmbQ65Submode, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() {
        QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
        settings.setValue(QStringLiteral("Q65/submode"), m_cmbQ65Submode != nullptr ? m_cmbQ65Submode->currentData().toInt() : 1);
        applyQ65Settings();
        refreshQ65StandardMessages();
    });
    connect(m_cmbQ65Period, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() {
        QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
        settings.setValue(QStringLiteral("Q65/period"), m_cmbQ65Period != nullptr ? m_cmbQ65Period->currentData().toInt() : 60);
        applyQ65Settings();
        refreshQ65StandardMessages();
    });
    connect(m_cmbQ65DecodeDepth, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() {
        QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
        settings.setValue(QStringLiteral("Q65/decodeDepth"), m_cmbQ65DecodeDepth != nullptr ? m_cmbQ65DecodeDepth->currentData().toInt() : 2);
        applyQ65Settings();
    });
    connect(m_spinQ65RxFreq, QOverload<int>::of(&QSpinBox::valueChanged), this, apply);
    connect(m_spinQ65TxFreq, QOverload<int>::of(&QSpinBox::valueChanged), this, apply);
    connect(m_spinQ65DfTolerance, QOverload<int>::of(&QSpinBox::valueChanged), this, apply);
    connect(m_chkQ65AverageDecode, &QCheckBox::toggled, this, apply);
    connect(m_chkQ65AutoClearAvg, &QCheckBox::toggled, this, apply);
    connect(m_chkQ65SingleDecode, &QCheckBox::toggled, this, apply);
    connect(m_chkQ65ApDecode, &QCheckBox::toggled, this, apply);
    connect(m_chkQ65MaxDrift, &QCheckBox::toggled, this, apply);
    connect(m_chkQ65EmeDelay, &QCheckBox::toggled, this, apply);
    connect(m_chkQ65TxFirst, &QCheckBox::toggled, this, [this](bool checked) {
        QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
        settings.setValue(QStringLiteral("Q65/txFirstPeriod"), checked);
        if (m_nativeWeakSignalTxPending) {
            cancelNativeWeakSignalPeriodTx(QStringLiteral("Q65 TX period changed"));
        }
    });
    connect(m_editQ65DxCall, &QLineEdit::textChanged, this, [this, apply]() {
        apply();
        forgetTypedMessages(m_tableQ65TxMessages, 1);   // never a typed text with the previous station's callsign; the own CQ stays
        refreshQ65StandardMessages();
    });
    connect(m_editQ65DxGrid, &QLineEdit::textChanged, this, &MainWindow::refreshQ65StandardMessages);
    if (m_q65QsoForm != nullptr) {
        connect(m_q65QsoForm->callsign, &QLineEdit::textChanged, this, [this]() { weakSignalFillReports(false, true); refreshQ65StandardMessages(); });
        connect(m_q65QsoForm->rstSent, &QLineEdit::textChanged, this, &MainWindow::refreshQ65StandardMessages);
    }
    connect(m_btnQ65GenerateStd, &QPushButton::clicked, this, [this]() {
        forgetTypedMessages(m_tableQ65TxMessages);
        refreshQ65StandardMessages();
    });
    connect(m_btnQ65Rx, &QPushButton::clicked, this, &MainWindow::startQ65RxShell);
    connect(m_btnQ65Tx, &QPushButton::clicked, this, &MainWindow::startQ65TxShell);
    connect(m_btnQ65Stop, &QPushButton::clicked, this, &MainWindow::stopQ65Shell);
    connect(m_btnQ65ClearAvg, &QPushButton::clicked, this, [this]() {
        if (m_q65Decoder != nullptr) {
            QMetaObject::invokeMethod(m_q65Decoder, "clearAverages", Qt::QueuedConnection);
        }
    });

    if (m_q65Decoder == nullptr) {
        m_q65Decoder = new Q65Decoder();
        connect(m_q65Decoder,&Q65Decoder::statusChanged,m_q65Decoder,[](const QString &text){SessionDiagnostics::instance().record("rx.status",{{"mode","Q65"},{"message",text}});},Qt::DirectConnection);

        m_q65Thread = new QThread(this);
        m_q65Decoder->moveToThread(m_q65Thread);
        auto *queue = new BoundedAudioDispatcher(64);
        queue->moveToThread(m_q65Thread);
        connect(m_q65Thread, &QThread::finished, queue, &QObject::deleteLater);
        connect(m_audioEngine, &AudioEngine::audioBlockReady, queue,
                [queue, decoder = m_q65Decoder](const AudioBlock &block) {
                    if (decoder->liveInputEnabled()) queue->enqueue(block);
                }, Qt::DirectConnection);
        connect(queue, &BoundedAudioDispatcher::blocksAvailable, m_q65Decoder,
                [queue, decoder = m_q65Decoder]() {
                    int dropped=0;const auto blocks = queue->takePending(4,&dropped);
                    if (!decoder->liveInputEnabled()) return;
                    if(dropped){decoder->reset();emit decoder->statusChanged(QStringLiteral("Q65 audio queue overflow: %1 block(s) lost; incomplete period reset.").arg(dropped));}
                    for (const auto &block : blocks) decoder->processAudioBlock(block);
                }, Qt::QueuedConnection);

        connect(m_q65Thread, &QThread::finished,
                m_q65Decoder, &QObject::deleteLater);
        connect(m_q65Decoder, &Q65Decoder::decoded, this, &MainWindow::handleQ65DecodeReady, Qt::QueuedConnection);
        connect(m_q65Decoder, &Q65Decoder::statusChanged, this, [this](const QString &s) {
            if (m_lblQ65Status != nullptr && !m_nativeWeakSignalTxPending && !m_txRunning) setPlainLabel(m_lblQ65Status, M3I18n::status(s));
            if(s.startsWith(QStringLiteral("Q65 audio")) || s.contains(QStringLiteral("backlog")) || s.contains(QStringLiteral("decode failed")))appendLog(s);
        }, Qt::QueuedConnection);
        connect(m_q65Decoder, &Q65Decoder::periodReady, this, [this](int buffered, int period) {
            if (m_lblQ65AverageStatus != nullptr) {
                m_lblQ65AverageStatus->setText(
                    M3I18n::text(QStringLiteral("Last Q65 period: %1/%2 s buffered"))
                        .arg(buffered).arg(period));
            }
        }, Qt::QueuedConnection);
        connect(m_q65Decoder, &Q65Decoder::averageStatusChanged, this, [this](int usable, int all) {
            if (m_lblQ65AverageStatus != nullptr) {
                m_lblQ65AverageStatus->setText(
                    M3I18n::text(QStringLiteral("AVG: %1 | %2")).arg(usable).arg(all));
            }
        }, Qt::QueuedConnection);
        m_q65Thread->start();
    }

    refreshQ65StandardMessages();
    applyQ65Settings();
}

void MainWindow::applyMsk144Settings()
{
    if (m_msk144Decoder == nullptr) {
        return;
    }
    const int period = (m_cmbMsk144Period != nullptr) ? m_cmbMsk144Period->currentData().toInt() : 15;
    const int depth = (m_cmbMsk144DecodeDepth != nullptr) ? m_cmbMsk144DecodeDepth->currentData().toInt() : 2;
    const int rxHz = (m_spinMsk144RxFreq != nullptr) ? m_spinMsk144RxFreq->value() : 1500;
    const int txHz = (m_spinMsk144TxFreq != nullptr) ? m_spinMsk144TxFreq->value() : 1500;
    const int fTol = (m_cmbMsk144FrequencyTolerance != nullptr) ? m_cmbMsk144FrequencyTolerance->currentData().toInt() : 200;
    invokeRxDecoder(m_msk144Decoder, &Msk144Decoder::setPeriodSeconds, period);
    invokeRxDecoder(m_msk144Decoder, &Msk144Decoder::setDecodeDepth, depth);
    invokeRxDecoder(m_msk144Decoder, &Msk144Decoder::setRxFrequencyHz, rxHz);
    invokeRxDecoder(m_msk144Decoder, &Msk144Decoder::setFrequencyToleranceHz, fTol);
    invokeRxDecoder(m_msk144Decoder, &Msk144Decoder::setShortMessagesEnabled, m_chkMsk144ShortMessages != nullptr && m_chkMsk144ShortMessages->isChecked());
    invokeRxDecoder(m_msk144Decoder, &Msk144Decoder::setSwlEnabled, m_chkMsk144Swl != nullptr && m_chkMsk144Swl->isChecked());
    invokeRxDecoder(m_msk144Decoder, &Msk144Decoder::setContestModeEnabled, m_chkMsk144Contest != nullptr && m_chkMsk144Contest->isChecked());
    invokeRxDecoder(m_msk144Decoder, &Msk144Decoder::setMyCall, stationCallsign());
    invokeRxDecoder(m_msk144Decoder, &Msk144Decoder::setDxCall, m_editMsk144DxCall != nullptr ? m_editMsk144DxCall->text() : QString());
    if (m_lblMsk144Status != nullptr) {
        setPlainLabel(m_lblMsk144Status, M3I18n::text(QStringLiteral("MSK144 RX: %1 s, %2, RX %3 Hz, F Tol ±%4 Hz; TX %5 Hz"))
                                       .arg(period)
                                       .arg(depth <= 1 ? QStringLiteral("Fast") : (depth == 2 ? QStringLiteral("Normal") : QStringLiteral("Deep")))
                                       .arg(rxHz)
                                       .arg(fTol)
                                       .arg(txHz));
    }
    if (m_lblMsk144PeriodStatus != nullptr && !m_nativeWeakSignalTxPending && !m_txRunning) m_lblMsk144PeriodStatus->clear();
    updateWaterfallMarkers();
}

QString MainWindow::weakSignalSender(const QString &message) const
{
    const QString own = stationCallsign().trimmed().toUpper();
    const QString from = M3QsoReport::parties(message).from;
    if (!from.isEmpty()) return from == own ? QString() : from;
    const QString call = extractCallsignFromText(message);
    return call == own ? QString() : call;
}

// From the newest lines of the RX table: how I hear the station of the QSO form, and the report it sent to me.
void MainWindow::weakSignalFillReports(bool msk144, bool newStation)
{
    const QsoFormWidgets *form = msk144 ? m_msk144QsoForm : m_q65QsoForm;
    const QTableWidget *table = msk144 ? m_tableMsk144Rx : m_tableQ65Rx;
    if (form == nullptr || table == nullptr) return;
    const QString call = form->callsign->text().trimmed().toUpper();
    const QString own = stationCallsign().trimmed().toUpper();
    QString sent, received;
    for (int row = call.isEmpty() ? -1 : table->rowCount() - 1; row >= 0 && (sent.isEmpty() || received.isEmpty()); --row) {
        const QTableWidgetItem *snr = table->item(row, 1), *text = table->item(row, 4);
        if (snr == nullptr || text == nullptr) continue;
        const M3QsoReport::Parties parties = M3QsoReport::parties(text->text());
        if (parties.from != call) continue;
        if (sent.isEmpty()) sent = M3QsoReport::format(snr->text().toInt());
        if (received.isEmpty() && !own.isEmpty() && parties.to == own) received = M3QsoReport::inText(text->text());
    }
    const auto fill = newStation ? &M3QsoReport::reset : &M3QsoReport::offer;
    fill(form->rstSent, sent);
    fill(form->rstReceived, received);
}

QString MainWindow::weakSignalReport(bool msk144, const QString &dxCall) const
{
    const QsoFormWidgets *form = msk144 ? m_msk144QsoForm : m_q65QsoForm;
    static const QRegularExpression shape(QStringLiteral("^[+-]?\\d{1,2}$"));
    if (form == nullptr || dxCall.isEmpty() || form->callsign->text().trimmed().toUpper() != dxCall) return QString();
    const QString text = form->rstSent->text().trimmed();
    return shape.match(text).hasMatch() ? M3QsoReport::format(qBound(-50, text.toInt(), 49)) : QString();
}

void MainWindow::refreshMsk144StandardMessages()
{
    if (m_tableMsk144TxMessages == nullptr) {
        return;
    }
    const QString myCall = stationCallsign().isEmpty() ? QStringLiteral("MYCALL") : stationCallsign();
    const QString myGrid = stationLocator().left(4).toUpper();
    const QString dxCall = (m_editMsk144DxCall != nullptr) ? m_editMsk144DxCall->text().trimmed().toUpper() : QString();
    const QString dxGrid = (m_editMsk144DxGrid != nullptr) ? m_editMsk144DxGrid->text().trimmed().left(4).toUpper() : QString();
    const bool contest = m_chkMsk144Contest != nullptr && m_chkMsk144Contest->isChecked();
    const bool sh = m_chkMsk144ShortMessages != nullptr && m_chkMsk144ShortMessages->isChecked();

    // The measured SNR of the station (QSO form); the fixed values only while it is unknown.
    QString report = weakSignalReport(true, dxCall);
    if (sh && !report.isEmpty()) report = M3QsoReport::format(M3QsoReport::shortMessageStep(report.toInt()));
    const QString plain = report.isEmpty() ? QStringLiteral("-01") : report;
    const QString roger = QLatin1Char('R') + (report.isEmpty() ? QStringLiteral("+00") : report);

    QStringList msgs;
    msgs << QStringLiteral("CQ %1 %2").arg(myCall, myGrid.isEmpty() ? QStringLiteral("JN61") : myGrid);
    if (!dxCall.isEmpty()) {
        msgs << QStringLiteral("%1 %2 %3").arg(dxCall, myCall, myGrid.isEmpty() ? QStringLiteral("JN61") : myGrid);
        if (contest) {
            msgs << QStringLiteral("%1 %2 R %3").arg(dxCall, myCall, dxGrid.isEmpty() ? QStringLiteral("JN61") : dxGrid);
            msgs << QStringLiteral("%1 %2 RRR").arg(dxCall, myCall);
            msgs << QStringLiteral("CQ %1 %2").arg(myCall, myGrid.isEmpty() ? QStringLiteral("JN61") : myGrid);
        } else if (sh) {
            msgs << QStringLiteral("%1 %2 %3").arg(dxCall, myCall, plain);
            msgs << QStringLiteral("<%1 %2> %3").arg(dxCall, myCall, roger);
            msgs << QStringLiteral("<%1 %2> RRR").arg(dxCall, myCall);
            msgs << QStringLiteral("<%1 %2> 73").arg(dxCall, myCall);
        } else {
            msgs << QStringLiteral("%1 %2 %3").arg(dxCall, myCall, plain);
            msgs << QStringLiteral("%1 %2 %3").arg(dxCall, myCall, roger);
            msgs << QStringLiteral("%1 %2 RRR").arg(dxCall, myCall);
            msgs << QStringLiteral("%1 %2 73").arg(dxCall, myCall);
        }
    } else {
        msgs << QStringLiteral("CQ %1 %2").arg(myCall, myGrid.isEmpty() ? QStringLiteral("JN61") : myGrid);
        msgs << QStringLiteral("%1 TEST").arg(myCall);
        msgs << QStringLiteral("%1 73").arg(myCall);
    }
    while (msgs.size() < 7) msgs << QString();

    fillStandardMessages(m_tableMsk144TxMessages, msgs);
    updateTxPreview();
}

void MainWindow::startMsk144RxShell()
{
    if (ui != nullptr && ui->cmbMode != nullptr && !Msk144Mode::isMode(ui->cmbMode->currentText())) {
        ui->cmbMode->setCurrentText(Msk144Mode::modeName());
    }
    applyMsk144Settings();
    startRx();
}

void MainWindow::startMsk144TxShell()
{
    if (ui != nullptr && ui->cmbMode != nullptr && !Msk144Mode::isMode(ui->cmbMode->currentText())) {
        ui->cmbMode->setCurrentText(Msk144Mode::modeName());
    }
    if (m_nativeWeakSignalTxPending || m_txRunning || m_txPreparationPending) {
        appendLog(uiText("native_tx_busy_log", "A transmission is already armed or running; Stop first to send another message."));
        return;
    }
    // Exactly the text of the selected row goes out; an empty row sends nothing.
    if (selectedStandardMessage(m_tableMsk144TxMessages).isEmpty()) {
        appendLog(uiText("native_tx_empty_log", "The selected message is empty; nothing is sent."));
        return;
    }
    m_tableMsk144TxMessages->setProperty(kArmedTextProperty, QVariant());
    applyMsk144Settings();
    startImageTx();
}

void MainWindow::stopMsk144Shell()
{
    if (m_nativeWeakSignalTxPending) {
        cancelNativeWeakSignalPeriodTx(QStringLiteral("operator STOP"));
        return;
    }
    if (m_txRunning || m_txPreparationPending) {
        stopImageTx();
        return;
    }
    if (m_rxRunning || m_rxStartPending) {
        stopRx();
    }
    if (m_msk144Decoder != nullptr) {
        invokeRxDecoder(m_msk144Decoder, &Msk144Decoder::flushPeriod);
    }
}

void MainWindow::handleMsk144DecodeReady(const Msk144Decode &decode)
{
    SessionDiagnostics::instance().record("rx.message.delivery",{{"mode","MSK144"},{"message",decode.message},{"snr",decode.snrDb},{"frequency",decode.frequencyHz}});
    spotWeakSignalMessage(decode.message, decode.frequencyHz, decode.snrDb, QStringLiteral("MSK144"));
    if (m_tableMsk144Rx != nullptr) {
        const int row = m_tableMsk144Rx->rowCount();
        m_tableMsk144Rx->insertRow(row);
        m_tableMsk144Rx->setItem(row, 0, new QTableWidgetItem(decode.utc.time().toString(QStringLiteral("HHmmss"))));
        m_tableMsk144Rx->setItem(row, 1, new QTableWidgetItem(QString::number(decode.snrDb)));
        m_tableMsk144Rx->setItem(row, 2, new QTableWidgetItem(QString::number(decode.tSeconds, 'f', 1)));
        m_tableMsk144Rx->setItem(row, 3, new QTableWidgetItem(QString::number(decode.dfHz)));
        m_tableMsk144Rx->setItem(row, 4, new QTableWidgetItem(decode.message));
        m_tableMsk144Rx->setItem(row, 5, new QTableWidgetItem(decode.pingWidthMs > 0 ? QString::number(decode.pingWidthMs) : QString()));
        while (m_tableMsk144Rx->rowCount() > 600) {
            m_tableMsk144Rx->removeRow(0);
        }
        m_tableMsk144Rx->scrollToBottom();
    }

    appendLog(QStringLiteral("MSK144 decode: %1 dB T %2 DF %3: %4")
                  .arg(decode.snrDb)
                  .arg(decode.tSeconds, 0, 'f', 1)
                  .arg(decode.dfHz)
                  .arg(decode.message));

    const QString call = weakSignalSender(decode.message);
    if (!call.isEmpty()) {
        if (m_editMsk144DxCall != nullptr && m_editMsk144DxCall->text().trimmed().isEmpty() && call != stationCallsign()) {
            m_editMsk144DxCall->setText(call);
        }
        if (m_msk144QsoForm != nullptr && m_msk144QsoForm->callsign != nullptr &&
            m_msk144QsoForm->callsign->text().trimmed().isEmpty() && call != stationCallsign()) {
            m_msk144QsoForm->callsign->setText(call);
        }
    }
    weakSignalFillReports(true, false);
    refreshMsk144StandardMessages();
    updateMsk144SequencerFromDecode(decode.message, decode.snrDb);
}

void MainWindow::updateMsk144SequencerFromDecode(const QString &message, int snrDb)
{
    if (m_tableMsk144TxMessages == nullptr || m_lblMsk144SequencerStatus == nullptr) {
        return;
    }
    const QString my = stationCallsign().trimmed().toUpper();
    const QString msg = message.trimmed().toUpper();
    if (my.isEmpty() || msg.isEmpty() || !msg.contains(my)) {
        return;
    }

    const QString dx = extractCallsignFromText(msg);
    int row = -1;
    QString reason;
    if (msg.contains(QStringLiteral(" RR73")) || msg.contains(QStringLiteral(" RRR")) || msg.endsWith(QStringLiteral(" 73"))) {
        row = 5; // courtesy/final 73
        reason = uiText("seq_completed", "QSO completed / send 73 if needed");
    } else if (msg.contains(kRegexRReportWord)) {
        row = 4; // acknowledge with RR73
        reason = uiText("seq_send_rr73", "received R-report; selected RR73");
    } else if (msg.contains(kRegexReportWord)) {
        row = 3; // reply with R-report
        reason = uiText("seq_send_r_report", "received report; selected R-report");
    } else if (!dx.isEmpty()) {
        row = 2; // send report after calls/grid exchange
        reason = uiText("seq_send_report", "received directed call/grid; selected report");
    }

    if (row >= 0) {
        row = qBound(0, row, m_tableMsk144TxMessages->rowCount() - 1);
        m_tableMsk144TxMessages->selectRow(row);
        QTableWidgetItem *item = m_tableMsk144TxMessages->item(row, 1);
        const QString selected = item != nullptr ? item->text().trimmed() : QString();
        setPlainLabel(m_lblMsk144SequencerStatus, M3I18n::text(QStringLiteral("Sequencer: %1 | Tx%2 %3 | SNR %4 dB"))
                                                .arg(reason)
                                                .arg(row + 1)
                                                .arg(selected)
                                                .arg(snrDb));
        updateTxPreview();
    }
}

void MainWindow::handleMsk144Ping(double frequencyHz, int snrDb, double tSeconds)
{
    // Keep ping detection as a textual/status hint only.  The waterfall must not
    // accumulate transient MSK dB labels: they flicker, hide real traces, and are
    // not operator-selectable markers.  Decoded messages remain in the RX table.
    if (m_lblMsk144PeriodStatus != nullptr && !m_nativeWeakSignalTxPending && !m_txRunning) {
        m_lblMsk144PeriodStatus->setText(M3I18n::text(QStringLiteral("MSK144 ping near %1 Hz: %2 dB at T=%3 s"))
                                             .arg(qRound(frequencyHz))
                                             .arg(snrDb)
                                             .arg(tSeconds, 0, 'f', 1));
    }
}

void MainWindow::clearMsk144RxTable()
{
    if (m_tableMsk144Rx != nullptr) {
        m_tableMsk144Rx->setRowCount(0);
    }
    m_msk144PingOverlays.clear();
    updateWaterfallMarkers();
}

Q65Mode::Submode MainWindow::currentQ65Submode() const
{
    if (m_cmbQ65Submode != nullptr) {
        const int value = m_cmbQ65Submode->currentData().toInt();
        switch (value) {
        case 2: return Q65Mode::Submode::B;
        case 4: return Q65Mode::Submode::C;
        case 8: return Q65Mode::Submode::D;
        default: return Q65Mode::Submode::A;
        }
    }
    if (ui == nullptr || ui->cmbMode == nullptr) return Q65Mode::Submode::A;
    return Q65Mode::submodeForMode(ui->cmbMode->currentText());
}

void MainWindow::applyQ65Settings()
{
    if (m_q65Decoder == nullptr) return;
    const int period = (m_cmbQ65Period != nullptr) ? m_cmbQ65Period->currentData().toInt() : 60;
    const int depth = (m_cmbQ65DecodeDepth != nullptr) ? m_cmbQ65DecodeDepth->currentData().toInt() : 2;
    const Q65Mode::Submode submode = currentQ65Submode();
    const int minimumBaseToneHz = Q65Mode::minimumBaseToneHz(submode, period);
    const int maximumBaseToneHz = Q65Mode::maximumBaseToneHz(submode, period);
    if (m_spinQ65RxFreq != nullptr) {
        m_spinQ65RxFreq->setMinimum(minimumBaseToneHz);
        m_spinQ65RxFreq->setMaximum(maximumBaseToneHz);
    }
    if (m_spinQ65TxFreq != nullptr) {
        m_spinQ65TxFreq->setMinimum(minimumBaseToneHz);
        m_spinQ65TxFreq->setMaximum(maximumBaseToneHz);
    }
    const int rxHz = (m_spinQ65RxFreq != nullptr) ? m_spinQ65RxFreq->value() : 1500;
    const int dfTol = (m_spinQ65DfTolerance != nullptr) ? m_spinQ65DfTolerance->value() : 100;
    const bool averaging = m_chkQ65AverageDecode != nullptr && m_chkQ65AverageDecode->isChecked();
    const bool autoClear = m_chkQ65AutoClearAvg != nullptr && m_chkQ65AutoClearAvg->isChecked();
    const bool singleDecode = m_chkQ65SingleDecode != nullptr && m_chkQ65SingleDecode->isChecked();
    const bool apDecode = m_chkQ65ApDecode != nullptr && m_chkQ65ApDecode->isChecked();
    const bool maxDrift = m_chkQ65MaxDrift != nullptr && m_chkQ65MaxDrift->isChecked();
    const bool emeDelay = m_chkQ65EmeDelay != nullptr && m_chkQ65EmeDelay->isChecked();
    const QString myCall = stationCallsign();
    const QString dxCall = m_editQ65DxCall != nullptr ? m_editQ65DxCall->text() : QString();
    const QString dxGrid = m_editQ65DxGrid != nullptr ? m_editQ65DxGrid->text() : QString();

    QMetaObject::invokeMethod(m_q65Decoder,
                              [decoder = m_q65Decoder, submode, period, depth, rxHz, dfTol,
                               averaging, autoClear, singleDecode, apDecode, maxDrift,
                               emeDelay, myCall, dxCall, dxGrid]() {
                                  decoder->setSubmode(submode);
                                  decoder->setPeriodSeconds(period);
                                  decoder->setDecodeDepth(depth);
                                  decoder->setRxFrequencyHz(rxHz);
                                  decoder->setDfToleranceHz(dfTol);
                                  decoder->setAveragingEnabled(averaging);
                                  decoder->setAutoClearAverages(autoClear);
                                  decoder->setSingleDecode(singleDecode);
                                  decoder->setApDecodeEnabled(apDecode);
                                  decoder->setMaxDriftEnabled(maxDrift);
                                  decoder->setEmeDelayEnabled(emeDelay);
                                  decoder->setMyCall(myCall);
                                  decoder->setDxCall(dxCall);
                                  decoder->setDxGrid(dxGrid);
                              },
                              Qt::QueuedConnection);

    if (m_lblQ65Status != nullptr) {
        setPlainLabel(m_lblQ65Status, M3I18n::text(QStringLiteral("%1 RX: %2 s, %3, RX %4 Hz, DF ±%5 Hz; TX %6 Hz"))
                                    .arg(Q65Mode::modeName(submode))
                                    .arg(period)
                                    .arg(depth <= 1 ? QStringLiteral("Fast") : (depth == 2 ? QStringLiteral("Normal") : QStringLiteral("Deep")))
                                    .arg(rxHz)
                                    .arg(dfTol)
                                    .arg(m_spinQ65TxFreq != nullptr ? m_spinQ65TxFreq->value() : 1500));
    }
    updateWaterfallMarkers();
}

void MainWindow::refreshQ65StandardMessages()
{
    if (m_tableQ65TxMessages == nullptr) return;
    const QString myCall = stationCallsign().isEmpty() ? QStringLiteral("MYCALL") : stationCallsign();
    const QString myGrid = stationLocator().left(4).toUpper();
    const QString dxCall = (m_editQ65DxCall != nullptr) ? m_editQ65DxCall->text().trimmed().toUpper() : QString();
    const QString dxGrid = (m_editQ65DxGrid != nullptr) ? m_editQ65DxGrid->text().trimmed().left(4).toUpper() : QString();

    QStringList msgs;
    msgs << QStringLiteral("CQ %1 %2").arg(myCall, myGrid.isEmpty() ? QStringLiteral("JN61") : myGrid);
    if (!dxCall.isEmpty()) {
        msgs << QStringLiteral("%1 %2 %3").arg(dxCall, myCall, myGrid.isEmpty() ? QStringLiteral("JN61") : myGrid);
        const QString measured = weakSignalReport(false, dxCall);
        const QString report = measured.isEmpty() ? QStringLiteral("-10") : measured;
        msgs << QStringLiteral("%1 %2 %3").arg(dxCall, myCall, report);
        msgs << QStringLiteral("%1 %2 R%3").arg(dxCall, myCall, report);
        msgs << QStringLiteral("%1 %2 RR73").arg(dxCall, myCall);
        msgs << QStringLiteral("%1 %2 73").arg(dxCall, myCall);
        if (!dxGrid.isEmpty()) msgs << QStringLiteral("%1 %2 %3").arg(dxCall, myCall, dxGrid);
    } else {
        msgs << QStringLiteral("CQ %1 %2").arg(myCall, myGrid.isEmpty() ? QStringLiteral("JN61") : myGrid);
        msgs << QStringLiteral("%1 TEST").arg(myCall);
        msgs << QStringLiteral("%1 73").arg(myCall);
    }
    while (msgs.size() < 7) msgs << QString();

    fillStandardMessages(m_tableQ65TxMessages, msgs);
    updateTxPreview();
}

void MainWindow::startQ65RxShell()
{
    if (ui != nullptr && ui->cmbMode != nullptr && !Q65Mode::isFamilyMode(ui->cmbMode->currentText())) {
        ui->cmbMode->setCurrentText(Q65Mode::familyName());
    }
    applyQ65Settings();
    startRx();
}

void MainWindow::startQ65TxShell()
{
    if (ui != nullptr && ui->cmbMode != nullptr && !Q65Mode::isFamilyMode(ui->cmbMode->currentText())) {
        ui->cmbMode->setCurrentText(Q65Mode::familyName());
    }
    if (m_nativeWeakSignalTxPending || m_txRunning || m_txPreparationPending) {
        appendLog(uiText("native_tx_busy_log", "A transmission is already armed or running; Stop first to send another message."));
        return;
    }
    // Exactly the text of the selected row goes out; an empty row sends nothing.
    if (selectedStandardMessage(m_tableQ65TxMessages).isEmpty()) {
        appendLog(uiText("native_tx_empty_log", "The selected message is empty; nothing is sent."));
        return;
    }
    m_tableQ65TxMessages->setProperty(kArmedTextProperty, QVariant());
    applyQ65Settings();
    startImageTx();
}

void MainWindow::stopQ65Shell()
{
    if (m_nativeWeakSignalTxPending) {
        cancelNativeWeakSignalPeriodTx(QStringLiteral("operator STOP"));
        return;
    }
    if (m_txRunning || m_txPreparationPending) { stopImageTx(); return; }
    if (m_rxRunning || m_rxStartPending) stopRx();
    if (m_q65Decoder != nullptr) {
        QMetaObject::invokeMethod(m_q65Decoder, "flushPeriod", Qt::QueuedConnection);
    }
}

void MainWindow::scheduleNativeWeakSignalPeriodTx()
{
    if (m_nativeWeakSignalTxPending) {
        cancelNativeWeakSignalPeriodTx(QStringLiteral("operator TX toggle"));
        return;
    }
    if (ui == nullptr || ui->cmbMode == nullptr) return;

    const QString modeName = ui->cmbMode->currentText();
    if (WsprMode::isMode(modeName)) {
        // A WSPR period that could not start on time is not shifted: the
        // beacon plans the next period itself.
        m_nativeWeakSignalPreparedModulator.reset();
        appendLog(QStringLiteral("WSPR TX period missed; the beacon plans the next period."));
        updateTxControlState();
        return;
    }
    const bool msk144 = Msk144Mode::isMode(modeName);
    const bool q65 = Q65Mode::isFamilyMode(modeName);
    const bool js8 = Js8Mode::isMode(modeName);
    if (!msk144 && !q65 && !js8) return;
    if (js8 && m_js8PendingFrames.isEmpty()) return;

    const int periodSeconds = js8 ? Js8Mode::parameters(currentJs8Submode()).periodSeconds
        : msk144
        ? ((m_cmbMsk144Period != nullptr) ? m_cmbMsk144Period->currentData().toInt() : 15)
        : ((m_cmbQ65Period != nullptr) ? m_cmbQ65Period->currentData().toInt() : 60);
    const bool txFirst = msk144
        ? (m_chkMsk144TxFirst == nullptr || m_chkMsk144TxFirst->isChecked())
        : (m_chkQ65TxFirst == nullptr || m_chkQ65TxFirst->isChecked());
    const qint64 periodMs = static_cast<qint64>(qMax(1, periodSeconds)) * 1000LL;
    const qint64 nowMs = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
    const qint64 currentPeriod = nowMs / periodMs;
    const int requestedParity = txFirst ? 0 : 1;

    // An operator action cannot retroactively own the boundary at the start of
    // the current period. Always arm a future period with the selected parity;
    // this is the single rule for both Q65 and MSK144 and guarantees that TX
    // never begins with a protocol frame already shortened at its front edge.
    qint64 targetPeriod = currentPeriod + 1;
    // JS8 has no even/odd sequence: every frame goes out in the next period.
    if (!js8 && (targetPeriod & 1LL) != requestedParity) ++targetPeriod;

    m_nativeWeakSignalTxMode = modeName;
    m_nativeWeakSignalTxBoundaryUtcMs = targetPeriod * periodMs;
    m_nativeWeakSignalTxPending = true;
    if (!m_nativeWeakSignalPreparedModulator && js8) {
        const int sampleRate = (m_settings.audioSampleRate == 44100 || m_settings.audioSampleRate == 48000 ||
                                m_settings.audioSampleRate == 96000) ? m_settings.audioSampleRate : 48000;
        const double hz = m_js8PendingTxHz > 0 ? m_js8PendingTxHz
                                               : (m_spinJs8TxFreq != nullptr ? m_spinJs8TxFreq->value() : 1500);
        const auto generation = ++m_nativeTxPreparationGeneration;
        m_txWaveformPreparer->prepareJs8(m_js8PendingFrames, currentJs8Submode(), sampleRate, hz,
            [this, generation, modeName](std::unique_ptr<TxModulator> waveform, const QString &error) {
                if (m_shutdownInProgress || generation != m_nativeTxPreparationGeneration ||
                    !m_nativeWeakSignalTxPending || modeName != m_nativeWeakSignalTxMode) return;
                if (!waveform) {
                    appendLog(QStringLiteral("JS8 waveform preparation failed: ") + error);
                    cancelNativeWeakSignalPeriodTx(error);
                    return;
                }
                if (auto *js8 = dynamic_cast<Js8Transmitter *>(waveform.get())) m_js8Live = js8->liveState();
                m_nativeWeakSignalPreparedModulator = std::move(waveform);
                m_txPreparedImage = m_nativeWeakSignalPreparedModulator->previewImage();
            });
    } else if (!m_nativeWeakSignalPreparedModulator) {
        auto *table = msk144 ? m_tableMsk144TxMessages : m_tableQ65TxMessages;
        // A slot missed before the waveform was ready keeps its message: a decode may have moved the selection meanwhile.
        QString message = table->property(kArmedTextProperty).toString();
        if (message.isEmpty()) message = selectedStandardMessage(table);
        table->setProperty(kArmedTextProperty, message);
        const int sampleRate = (m_settings.audioSampleRate == 44100 || m_settings.audioSampleRate == 48000 ||
                                m_settings.audioSampleRate == 96000) ? m_settings.audioSampleRate : 48000;
        auto *frequency = msk144 ? m_spinMsk144TxFreq : m_spinQ65TxFreq;
        // IC8TEM: with Split Operation the tone goes to 1500..2000 Hz, CAT moves the dial.
        const double hz = ftEffectiveTxAudioFrequency(frequency ? frequency->value() : 1500);
        const bool shortMessage = msk144 && m_chkMsk144ShortMessages && m_chkMsk144ShortMessages->isChecked();
        const auto generation = ++m_nativeTxPreparationGeneration;
        m_txWaveformPreparer->prepareNative(msk144, message, sampleRate, periodSeconds,
            shortMessage, currentQ65Submode(), hz,
            [this, generation, modeName](std::unique_ptr<TxModulator> waveform, const QString &error) {
                if (m_shutdownInProgress || generation != m_nativeTxPreparationGeneration ||
                    !m_nativeWeakSignalTxPending || modeName != m_nativeWeakSignalTxMode) return;
                if (!waveform) {
                    appendLog(QStringLiteral("Weak-signal waveform preparation failed: ") + error);
                    cancelNativeWeakSignalPeriodTx(error);
                    return;
                }
                m_nativeWeakSignalPreparedModulator = std::move(waveform);
                m_txPreparedImage = m_nativeWeakSignalPreparedModulator->previewImage();
            });
    }

    const qint64 delayMs = qBound<qint64>(
        qint64{1},
        m_nativeWeakSignalTxBoundaryUtcMs - nowMs,
        static_cast<qint64>(std::numeric_limits<int>::max()));
    m_nativeWeakSignalTxTimer.start(static_cast<int>(delayMs));

    const QString label = js8 ? QStringLiteral("JS8 ") + Js8Mode::submodeName(currentJs8Submode())
                        : msk144 ? QStringLiteral("MSK144")
                                 : Q65Mode::modeName(currentQ65Submode());
    const QString boundary = QDateTime::fromMSecsSinceEpoch(
                                 m_nativeWeakSignalTxBoundaryUtcMs, QTimeZone::utc())
                                 .time().toString(QStringLiteral("HH:mm:ss.zzz"));
    const QString armed = js8
        ? M3I18n::text(QStringLiteral("%1 TX armed: UTC %2")).arg(label, boundary)
        : M3I18n::text(QStringLiteral("%1 TX armed: UTC %2, period %3")).arg(label, boundary).arg(txFirst ? 1 : 2);
    appendLog(armed);
    if (js8 && m_lblJs8TxStatus != nullptr) {
        setPlainLabel(m_lblJs8TxStatus, armed + QStringLiteral(" – ") + m_js8PendingText);
    } else if (msk144 && m_lblMsk144PeriodStatus != nullptr) {
        setPlainLabel(m_lblMsk144PeriodStatus, armed + QStringLiteral(" – ") + m_tableMsk144TxMessages->property(kArmedTextProperty).toString());
    } else if (q65 && m_lblQ65Status != nullptr) {
        setPlainLabel(m_lblQ65Status, armed + QStringLiteral(" – ") + m_tableQ65TxMessages->property(kArmedTextProperty).toString());
    }
    updateTxControlState();
}

void MainWindow::cancelNativeWeakSignalPeriodTx(const QString &reason)
{
    Q_UNUSED(reason)
    ++m_nativeTxPreparationGeneration;
    if (m_nativeWeakSignalTxPending && m_txWaveformPreparer) m_txWaveformPreparer->cancel();
    const bool wasPending = m_nativeWeakSignalTxPending;
    const QString mode = m_nativeWeakSignalTxMode;
    m_nativeWeakSignalTxTimer.stop();
    m_nativeWeakSignalTxPending = false;
    m_nativeWeakSignalTxMode.clear();
    m_nativeWeakSignalTxBoundaryUtcMs = 0;
    m_nativeWeakSignalPreparedModulator.reset();
    if (!m_txRunning) m_js8Live.reset();
    for (QTableWidget *table : {m_tableMsk144TxMessages, m_tableQ65TxMessages})
        if (table != nullptr) table->setProperty(kArmedTextProperty, QVariant());
    if (wasPending) {
        const QString cancelled = M3I18n::text(QStringLiteral("%1 TX schedule cancelled."))
                                      .arg(mode.isEmpty() ? QStringLiteral("Weak-signal") : mode);
        appendLog(cancelled);
        if (Msk144Mode::isMode(mode) && m_lblMsk144PeriodStatus != nullptr) setPlainLabel(m_lblMsk144PeriodStatus, cancelled);
        if (Q65Mode::isFamilyMode(mode) && m_lblQ65Status != nullptr) setPlainLabel(m_lblQ65Status, cancelled);
    }
    updateTxControlState();
}

void MainWindow::handleNativeWeakSignalPeriodTxDue()
{
    if (!m_nativeWeakSignalTxPending || ui == nullptr || ui->cmbMode == nullptr) return;

    const QString activeMode = ui->cmbMode->currentText();
    const bool sameFamily =
        (Msk144Mode::isMode(activeMode) && Msk144Mode::isMode(m_nativeWeakSignalTxMode)) ||
        (Q65Mode::isFamilyMode(activeMode) && Q65Mode::isFamilyMode(m_nativeWeakSignalTxMode)) ||
        (Js8Mode::isMode(activeMode) && Js8Mode::isMode(m_nativeWeakSignalTxMode)) ||
        (WsprMode::isMode(activeMode) && WsprMode::isMode(m_nativeWeakSignalTxMode));
    if (!sameFamily || m_txRunning || m_offlineAnalysisActive) {
        cancelNativeWeakSignalPeriodTx(QStringLiteral("mode or runtime state changed"));
        return;
    }
    // R-U-P016: an armed automatic JS8 message keys only if its stage still allows it.
    if (Js8Mode::isMode(activeMode)) {
        dropJs8PendingAutoTxIfNotPermitted(QStringLiteral("stage at the slot start"));
        if (!m_nativeWeakSignalTxPending) return;
    }

    const qint64 nowMs = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
    const qint64 remainingMs = m_nativeWeakSignalTxBoundaryUtcMs - nowMs;
    if (remainingMs > 2) {
        m_nativeWeakSignalTxTimer.start(static_cast<int>(qMin<qint64>(
            remainingMs, static_cast<qint64>(std::numeric_limits<int>::max()))));
        return;
    }

    // Normal precise-timer jitter is accepted, while a genuinely late wakeup
    // is moved to the next selected period. The transmitters retain a larger
    // end guard for CAT/PTT and audio-stream startup latency.
    constexpr qint64 kMaximumBoundaryLatenessMs = 100;
    if (-remainingMs > kMaximumBoundaryLatenessMs || !m_nativeWeakSignalPreparedModulator) {
        appendLog(M3I18n::text(
            QStringLiteral("Weak-signal TX boundary missed by %1 ms; complete frame deferred."))
                      .arg(-remainingMs));
        m_nativeWeakSignalTxPending = false;
        m_nativeWeakSignalTxMode.clear();
        m_nativeWeakSignalTxBoundaryUtcMs = 0;
        scheduleNativeWeakSignalPeriodTx();
        return;
    }

    m_nativeWeakSignalTxPending = false;
    m_nativeWeakSignalTxMode.clear();
    m_nativeWeakSignalTxBoundaryStart = true;
    const qint64 js8TxStartUtcMs = m_nativeWeakSignalTxBoundaryUtcMs > 0 ? m_nativeWeakSignalTxBoundaryUtcMs : nowMs;
    updateTxControlState();
    startImageTx();
    bool js8StartFailed = false;
    if (Js8Mode::isMode(activeMode) && (m_txRunning || m_txPreparationPending) && !m_js8PendingFrames.isEmpty()) {
        js8BeginTxProgress(js8TxStartUtcMs);
    } else if (Js8Mode::isMode(activeMode) && !m_js8PendingFrames.isEmpty()) {
        // The start failed at once (audio output could not open): shown as failed, nothing counts as sent.
        js8BeginTxProgress(js8TxStartUtcMs);
        m_js8TxEnd = Js8TxEnd::Failed;
        m_js8TxEndElapsedMs = 0;
        updateJs8TxProgress();
        js8StartFailed = true;
    }
    m_nativeWeakSignalTxBoundaryStart = false;
    if (Js8Mode::isMode(activeMode) && !m_nativeWeakSignalTxPending) {
        // The frames are on air now; a new Send builds the next message.
        m_js8PendingFrames.clear();
        m_js8PendingTxHz = 0;
        if (m_lblJs8TxStatus != nullptr && !m_js8TxProgressTimer.isActive() && !js8StartFailed)
            setPlainLabel(m_lblJs8TxStatus, M3I18n::text(QStringLiteral("JS8 TX: %1")).arg(m_js8PendingText));
    }
    // Preserve a newly deferred period; only discard an unconsumed old plan.
    if (!m_nativeWeakSignalTxPending) {
        m_nativeWeakSignalTxBoundaryUtcMs = 0;
        m_nativeWeakSignalPreparedModulator.reset();
    }
}

void MainWindow::handleQ65DecodeReady(const Q65Decode &decode)
{
    SessionDiagnostics::instance().record("rx.message.delivery",{{"mode","Q65"},{"message",decode.message},{"snr",decode.snrDb},{"frequency",decode.frequencyHz}});
    spotWeakSignalMessage(decode.message, decode.frequencyHz, decode.snrDb, QStringLiteral("Q65"));
    if (m_tableQ65Rx != nullptr) {
        const int row = m_tableQ65Rx->rowCount();
        m_tableQ65Rx->insertRow(row);
        m_tableQ65Rx->setItem(row, 0, new QTableWidgetItem(decode.utc.time().toString(QStringLiteral("HHmmss"))));
        m_tableQ65Rx->setItem(row, 1, new QTableWidgetItem(QString::number(decode.snrDb)));
        m_tableQ65Rx->setItem(row, 2, new QTableWidgetItem(QString::number(decode.dtSeconds, 'f', 1)));
        m_tableQ65Rx->setItem(row, 3, new QTableWidgetItem(QString::number(decode.dfHz)));
        m_tableQ65Rx->setItem(row, 4, new QTableWidgetItem(decode.message));
        while (m_tableQ65Rx->rowCount() > 600) {
            m_tableQ65Rx->removeRow(0);
        }
        m_tableQ65Rx->scrollToBottom();
    }
    appendLog(QStringLiteral("Q65 decode: %1 dB DT %2 DF %3: %4")
                  .arg(decode.snrDb)
                  .arg(decode.dtSeconds, 0, 'f', 1)
                  .arg(decode.dfHz)
                  .arg(decode.message));
    const QString call = weakSignalSender(decode.message);
    if (!call.isEmpty() && call != stationCallsign()) {
        if (m_editQ65DxCall != nullptr && m_editQ65DxCall->text().trimmed().isEmpty()) m_editQ65DxCall->setText(call);
        if (m_q65QsoForm != nullptr && m_q65QsoForm->callsign != nullptr && m_q65QsoForm->callsign->text().trimmed().isEmpty()) {
            m_q65QsoForm->callsign->setText(call);
        }
    }
    weakSignalFillReports(false, false);
    refreshQ65StandardMessages();
    updateQ65SequencerFromDecode(decode.message, decode.snrDb);
}

void MainWindow::updateQ65SequencerFromDecode(const QString &message, int snrDb)
{
    if (m_tableQ65TxMessages == nullptr || m_lblQ65SequencerStatus == nullptr) {
        return;
    }
    const QString my = stationCallsign().trimmed().toUpper();
    const QString msg = message.trimmed().toUpper();
    if (my.isEmpty() || msg.isEmpty() || !msg.contains(my)) {
        return;
    }

    const QString dx = extractCallsignFromText(msg);
    int row = -1;
    QString reason;
    if (msg.contains(QStringLiteral(" RR73")) || msg.contains(QStringLiteral(" RRR")) || msg.endsWith(QStringLiteral(" 73"))) {
        row = 5;
        reason = uiText("seq_completed", "QSO completed / send 73 if needed");
    } else if (msg.contains(kRegexRReportWord)) {
        row = 4;
        reason = uiText("seq_send_rr73", "received R-report; selected RR73");
    } else if (msg.contains(kRegexReportWord)) {
        row = 3;
        reason = uiText("seq_send_r_report", "received report; selected R-report");
    } else if (!dx.isEmpty()) {
        row = 2;
        reason = uiText("seq_send_report", "received directed call/grid; selected report");
    }

    if (row >= 0) {
        row = qBound(0, row, m_tableQ65TxMessages->rowCount() - 1);
        m_tableQ65TxMessages->selectRow(row);
        QTableWidgetItem *item = m_tableQ65TxMessages->item(row, 1);
        const QString selected = item != nullptr ? item->text().trimmed() : QString();
        setPlainLabel(m_lblQ65SequencerStatus, M3I18n::text(QStringLiteral("Sequencer: %1 | Tx%2 %3 | SNR %4 dB"))
                                             .arg(reason)
                                             .arg(row + 1)
                                             .arg(selected)
                                             .arg(snrDb));
        updateTxPreview();
    }
}

void MainWindow::clearQ65RxTable()
{
    if (m_tableQ65Rx != nullptr) m_tableQ65Rx->setRowCount(0);
    if (m_q65Decoder != nullptr) {
        QMetaObject::invokeMethod(m_q65Decoder, "clearAverages", Qt::QueuedConnection);
    }
}

// IC8TEM: the split shown in the MSK144/Q65 TX line, as in the FT one.
QString MainWindow::weakSignalSplitLabel(int logicalTxHz) const
{
    const QString split = ftSplitOperationKey();
    if (split == QStringLiteral("none")) return QString();
    int rfShiftHz = 0;
    const int audioHz = ftEffectiveTxAudioFrequency(logicalTxHz, &rfShiftHz);
    return QStringLiteral(" -> AF %1 Hz, Split %2 (%3 Hz CAT)")
        .arg(audioHz)
        .arg(split == QStringLiteral("rig") ? QStringLiteral("Rig") : QStringLiteral("Fake It"))
        .arg(rfShiftHz);
}

void MainWindow::updateWeakSignalLiveInputs()
{
    // The JS8/Q65/WSPR decoders take audio only while RX runs in their mode.
    // Called on RX start/stop and on every mode change: a switch with RX
    // running (QSY plan, operator) left the new decoder deaf (2026-11-15).
    const bool running = m_rxRunning && !m_offlineAnalysisActive && ui != nullptr && ui->cmbMode != nullptr;
    const QString mode = running ? ui->cmbMode->currentText() : QString();
    if (m_q65Decoder) m_q65Decoder->setLiveInputEnabled(running && Q65Mode::isFamilyMode(mode));
    if (m_wsprDecoder) m_wsprDecoder->setLiveInputEnabled(running && WsprMode::isMode(mode));
    if (m_js8Decoder) m_js8Decoder->setLiveInputEnabled(running && Js8Mode::isMode(mode));
    if (m_jttyDecoder) m_jttyDecoder->setLiveInputEnabled(running && mode == JttyDecoder::modeName());
    // FT4/FT8 likewise.  Only startRx()/stopRx() switched it before: after a
    // plan switch FT8 -> RTTY the FT decoder kept decoding in the background,
    // and after RX was restarted in WSPR (beacon TX) a later switch to FT8
    // left it deaf - no FT decodes on 10m/2m/70cm in the 2026-11-16 plan run.
    // Queued behind the setModeName() of applyFt8Settings().
    if (m_ft8RxDecoder != nullptr) {
        const bool ftLive = running && Ft8Mode::isFamilyMode(mode) &&
                            Ft8Mode::profileForMode(mode).interoperableCoreAvailable;
        // Always sent (a flag set): a cached read could be stale while an
        // earlier queued change is still pending on the FT thread.
        QMetaObject::invokeMethod(m_ft8RxDecoder, "setLiveInputEnabled",
                                  m_ft8RxDecoder->thread() == QThread::currentThread() ? Qt::DirectConnection : Qt::QueuedConnection,
                                  Q_ARG(bool, ftLive));
    }
}
