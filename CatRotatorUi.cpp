// Rotator of MainWindow: CAT rotator module and side tab, QSO target bearing, signal peak tracking.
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

mm::CatRotatorController::Config MainWindow::catRotatorConfigFromSettings() const
{
    auto normalizeBand = [](QString band) {
        return band.trimmed().toLower().remove(QChar(' '));
    };
    auto profileMatchesBand = [&](const AppSettings::RotatorProfileSettings &profile, const QString &band) {
        const QString wanted = normalizeBand(band);
        if (wanted.isEmpty()) {
            return false;
        }
        const QStringList parts = profile.bandsCsv.split(QRegularExpression(QStringLiteral("[\\s,;]+")), Qt::SkipEmptyParts);
        for (QString part : parts) {
            part = normalizeBand(part);
            if (part == wanted) return true;
        }
        return false;
    };

    QString currentBand;
    if (ui != nullptr && ui->cmbMode != nullptr && Ft8Mode::isFamilyMode(ui->cmbMode->currentText()) && m_cmbFt8Band != nullptr) {
        currentBand = m_cmbFt8Band->currentText();
    }
    if (currentBand.trimmed().isEmpty() && m_lastRigFrequencyHz > 0.0) {
        currentBand = bandFromFrequencyHz(m_lastRigFrequencyHz);
    }
    if (currentBand.trimmed().isEmpty()) {
        currentBand = m_settings.ft8Band;
    }

    const bool currentBandKnown = !normalizeBand(currentBand).isEmpty();
    bool profileMatchedCurrentBand = false;
    int selected = -1;
    for (int i = 0; i < 3; ++i) {
        if (profileMatchesBand(m_settings.rotatorProfiles[i], currentBand)) {
            selected = i;
            profileMatchedCurrentBand = true;
            break;
        }
    }

    // Do not silently fall back to the active profile when the current band is
    // known but no rotator profile is assigned to it. Example: a 2 m rotator
    // must not move when the radio/app is on 20 m. Manual Connect remains
    // blocked too; the panel shows cfg.disabledReason as a clear warning.
    const bool rotatorAllowedForCurrentBand = !currentBandKnown || profileMatchedCurrentBand;
    if (selected < 0) {
        selected = qBound(0, m_settings.rotatorActiveProfile, 2);
    }

    const AppSettings::RotatorProfileSettings &profile = m_settings.rotatorProfiles[selected];
    mm::CatRotatorController::Config cfg;
    cfg.enabled = m_settings.rotatorEnabled && rotatorAllowedForCurrentBand;
    if (m_settings.rotatorEnabled && !rotatorAllowedForCurrentBand) {
        cfg.disabledReason = uiText("rotator_disabled_for_current_band",
                                    "Rotator: disabled for current band %1")
                                 .arg(currentBand.trimmed().isEmpty() ? QStringLiteral("--") : currentBand.trimmed());
    }
    cfg.stationIdentityOk = stationIdentityReady(nullptr);
    cfg.autoConnect = m_settings.rotatorAutoConnect;
    cfg.showWindowOnStart = false;
    cfg.profileIndex = selected;
    cfg.label = profile.label.trimmed().isEmpty() ? QStringLiteral("Rotator %1").arg(selected + 1) : profile.label.trimmed();
    cfg.bandsCsv = profile.bandsCsv;
    cfg.hamlibModel = qMax(1, profile.hamlibModel);
    cfg.path = profile.path;
    cfg.baudRate = qBound(300, profile.baudRate, 1000000);
    cfg.pollIntervalMs = qBound(250, profile.pollIntervalMs, 10000);
    cfg.useElevation = profile.useElevation;
    cfg.overlap = profile.overlap;
    cfg.azimuthGeometryPreset = profile.azimuthGeometryPreset;
    cfg.azimuthStopDeg = profile.azimuthStopDeg;
    cfg.autoReverseOnStall = profile.autoReverseOnStall;
    cfg.noMovementTimeoutMs = profile.noMovementTimeoutMs;
    cfg.noMovementThresholdDeg = profile.noMovementThresholdDeg;
    cfg.parkAzimuth = qBound(0.0, profile.parkAzimuth, 359.9);
    cfg.parkElevation = qBound(-10.0, profile.parkElevation, 180.0);
    cfg.trackSelectedQso = m_settings.rotatorTrackSelectedQso;
    cfg.trackOnlyWhenQsoActive = m_settings.rotatorTrackOnlyWhenQsoActive;
    cfg.targetToleranceDeg = qBound(0, profile.targetToleranceDeg, 45);
    cfg.azimuthMinDeg = profile.azimuthMinDeg;
    cfg.azimuthMaxDeg = profile.azimuthMaxDeg;
    cfg.elevationMinDeg = profile.elevationMinDeg;
    cfg.elevationMaxDeg = profile.elevationMaxDeg;
    cfg.azimuthMsPerDeg = profile.azimuthMsPerDeg;
    cfg.elevationMsPerDeg = profile.elevationMsPerDeg;
    cfg.startupDelayMs = profile.startupDelayMs;
    cfg.settleDelayMs = profile.settleDelayMs;
    cfg.txGuardMarginMs = profile.txGuardMarginMs;
    cfg.calibrationStampUtc = profile.calibrationStampUtc;

    if (m_settings.textMyCoordinatesEnabled &&
        std::isfinite(m_settings.textMyLatitudeDeg) &&
        std::isfinite(m_settings.textMyLongitudeDeg) &&
        m_settings.textMyLatitudeDeg >= -90.0 && m_settings.textMyLatitudeDeg <= 90.0 &&
        m_settings.textMyLongitudeDeg >= -180.0 && m_settings.textMyLongitudeDeg <= 180.0) {
        cfg.homeCoordinatesValid = true;
        cfg.homeLongitudeDeg = m_settings.textMyLongitudeDeg;
        cfg.homeLatitudeDeg = m_settings.textMyLatitudeDeg;
        cfg.homeAltitudeM = 0.0;
    } else {
        QPointF homeLonLat;
        if (QsoMapWidget::maidenheadToLonLat(stationLocator(), &homeLonLat)) {
            cfg.homeCoordinatesValid = true;
            cfg.homeLongitudeDeg = homeLonLat.x();
            cfg.homeLatitudeDeg = homeLonLat.y();
            cfg.homeAltitudeM = 0.0;
        }
    }
    return cfg;
}

void MainWindow::setupCatRotatorModule()
{
    if (m_catRotatorController == nullptr) {
        m_catRotatorController = new mm::CatRotatorController(this);
        connect(m_catRotatorController, &mm::CatRotatorController::statusChanged, this, [this](const QString &text) {
            if (!text.trimmed().isEmpty()) {
                appendLog(QStringLiteral("CatRotator: ") + text.trimmed());
            }
        });
        connect(m_catRotatorController, &mm::CatRotatorController::connectionChanged,
                this, [this](bool connected) {
        });
        connect(m_catRotatorController, &mm::CatRotatorController::positionChanged,
                this, [this](double azimuthDeg, double elevationDeg) {
            handleRadioTelescopeRotatorPosition(azimuthDeg, elevationDeg);
        });
        connect(m_catRotatorController, &mm::CatRotatorController::targetChanged,
                this, [this](double azimuthDeg, double elevationDeg, const QString &reason) {
        });
        connect(m_catRotatorController, &mm::CatRotatorController::motionChanged,
                this, [this](bool moving) {
        });
        connect(m_catRotatorController, &mm::CatRotatorController::calibrationProgress,
                this, [this](int percent, const QString &message) {
            if (!message.trimmed().isEmpty()) {
                appendLog(QStringLiteral("CatRotator calibration %1%: %2").arg(percent).arg(message.trimmed()));
            }
        });
        connect(m_catRotatorController, &mm::CatRotatorController::calibrationFinished,
                this, [this](const mm::CatRotatorController::Config &cfg, const QString &message) {
            if (m_appSettingsDialogActive) {
                // The dialog-specific connection stages the calibration values
                // inside AppSettingsDialog. Persist them only if the user later
                // presses OK; Cancel must discard them.
                appendLog(QStringLiteral("CatRotator calibration result staged in Settings; waiting for OK before saving."));
                return;
            }
            const int profile = qBound(0, cfg.profileIndex, 2);
            AppSettings::RotatorProfileSettings &rp = m_settings.rotatorProfiles[profile];
            rp.azimuthMsPerDeg = cfg.azimuthMsPerDeg;
            rp.elevationMsPerDeg = cfg.elevationMsPerDeg;
            rp.startupDelayMs = cfg.startupDelayMs;
            rp.settleDelayMs = cfg.settleDelayMs;
            rp.txGuardMarginMs = cfg.txGuardMarginMs;
            rp.calibrationStampUtc = cfg.calibrationStampUtc;
            savePersistentSettings();
            if (m_catRotatorSidePanel != nullptr) m_catRotatorSidePanel->applyConfig(cfg);
            if (!message.trimmed().isEmpty()) appendLog(QStringLiteral("CatRotator: ") + message.trimmed());
        });
    }
    applyCatRotatorSettings();
}

void MainWindow::setupCatRotatorSideTab()
{
    if (ui == nullptr || ui->sideTabWidget == nullptr || m_tabCatRotator != nullptr) {
        return;
    }
    if (m_catRotatorController == nullptr) {
        setupCatRotatorModule();
    }

    m_tabCatRotator = new QWidget(ui->sideTabWidget);
    QVBoxLayout *layout = new QVBoxLayout(m_tabCatRotator);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    m_catRotatorSidePanel = new mm::CatRotatorPanel(m_catRotatorController, m_tabCatRotator);
    m_catRotatorSidePanel->applyConfig(catRotatorConfigFromSettings());
    connect(m_catRotatorSidePanel, &mm::CatRotatorPanel::requestDirectTarget,
            this, &MainWindow::pointCatRotatorToDirectTarget);
    auto *scroll = new QScrollArea(m_tabCatRotator);
    scroll->setWidgetResizable(true);
    scroll->setWidget(m_catRotatorSidePanel);
    scroll->setFrameShape(QFrame::NoFrame);
    layout->addWidget(scroll, 2);

    ui->sideTabWidget->insertTab(ui->sideTabWidget->count(), m_tabCatRotator, uiText("tab_rotator", "Rotator"));
    if (ui->sideTabWidget->tabBar() != nullptr) {
        const int idx = ui->sideTabWidget->indexOf(m_tabCatRotator);
        if (idx >= 0) {
            // Only with rotator control on (Settings → Rotator).
            ui->sideTabWidget->tabBar()->setTabVisible(idx, m_settings.rotatorEnabled);
        }
    }
}

void MainWindow::applyCatRotatorSettings()
{
    if (m_catRotatorController == nullptr) {
        return;
    }
    const mm::CatRotatorController::Config cfg = catRotatorConfigFromSettings();
    m_catRotatorController->configure(cfg);
    m_catRotatorController->setTrackingQsoTarget(cfg.trackSelectedQso);
    if (m_catRotatorSidePanel != nullptr) {
        m_catRotatorSidePanel->applyConfig(cfg);
    }
    if (ui != nullptr && ui->sideTabWidget != nullptr && m_tabCatRotator != nullptr && ui->sideTabWidget->tabBar() != nullptr) {
        const int idx = ui->sideTabWidget->indexOf(m_tabCatRotator);
        if (idx >= 0) ui->sideTabWidget->tabBar()->setTabVisible(idx, true);
    }
    updateCatRotatorQsoTarget(QStringLiteral("settings applied"));
}

void MainWindow::pointCatRotatorToDirectTarget(const QString &query)
{
    if (m_catRotatorController == nullptr) {
        setupCatRotatorModule();
    }
    if (m_catRotatorController == nullptr) {
        return;
    }

    QString identityReason;
    if (!stationIdentityReady(&identityReason)) {
        appendLog(uiText("rotator_identity_required_log",
                         "Rotator command blocked: set a valid My Call and My Locator in Settings -> User/QTH first."));
        QMessageBox::warning(this,
                             uiText("station_identity_required", "Station identity required"),
                             uiText("rotator_identity_required_text",
                                    "Set a valid My Call and My Locator in Settings -> User/QTH before moving the rotator.") + QStringLiteral("\n\n") + identityReason);
        return;
    }

    const QString homeGrid = stationLocator();
    QPointF homeLonLat;
    QsoMapWidget::maidenheadToLonLat(homeGrid, &homeLonLat);

    QString q = query.trimmed();
    if (q.isEmpty()) {
        return;
    }

    QPointF targetLonLat;
    QString label = q;
    QString targetGrid;
    bool ok = false;

    if (QsoMapWidget::maidenheadToLonLat(q, &targetLonLat)) {
        ok = true;
        targetGrid = q.trimmed().toUpper();
        label = targetGrid;
    } else {
        const CtyCountryFile::LookupResult cty = CtyCountryFile::instance().lookupEntityNameOrPrefix(q);
        if (cty.valid) {
            targetLonLat = QPointF(cty.entity.longitude, cty.entity.latitude);
            targetGrid = cty.entity.referenceGrid.left(6).toUpper();
            label = QStringLiteral("%1 (%2)").arg(cty.entity.name, cty.entity.primaryPrefix);
            ok = true;
        }
    }

    if (!ok) {
        QMessageBox::warning(this,
                             uiText("rotator_target_not_found", "Target not found"),
                             uiText("rotator_target_not_found_text",
                                    "Enter a Maidenhead locator, a DXCC/country name, or a callsign/prefix known in cty.csv."));
        return;
    }

    const double bearing = QsoMapWidget::bearingDeg(homeLonLat, targetLonLat);
    const double distance = QsoMapWidget::distanceKm(homeLonLat, targetLonLat);

    mm::CatRotatorController::QsoTarget target;
    target.callsign = label.toUpper();
    target.grid = targetGrid;
    target.reason = uiText("rotator_manual_locator_country", "manual locator/country target");
    target.bearingDeg = bearing;
    target.distanceKm = distance;
    target.qsoActive = false;
    target.updatedUtc = QDateTime::currentDateTimeUtc();
    m_catRotatorController->setTrackingMode(mm::CatRotatorController::TrackingMode::Manual);
    m_catRotatorController->setQsoTarget(target);
    m_catRotatorController->setAzEl(bearing, 0.0, uiText("rotator_manual_locator_country", "manual locator/country target"));

    appendLog(QStringLiteral("CatRotator direct target: %1 -> %2° (%3 km)")
              .arg(label, QString::number(bearing, 'f', 1), QString::number(distance, 'f', 0)));
}

void MainWindow::updateCatRotatorQsoTarget(const QString &reason)
{
    if (m_catRotatorController == nullptr) {
        return;
    }
    mm::CatRotatorController::QsoTarget target;
    target.callsign = m_ftSession.dxCall.trimmed().toUpper();
    target.grid = m_ftSession.dxGrid.trimmed().left(6).toUpper();
    if (target.grid.isEmpty() && !target.callsign.isEmpty()) {
        target.grid = m_ftSession.knownGridFor(target.callsign).trimmed().left(6).toUpper();
    }
    target.rxFrequencyHz = m_ftSession.audioFreqHz > 0 ? m_ftSession.audioFreqHz :
        ((m_spinFt8RxFreq != nullptr) ? m_spinFt8RxFreq->value() : m_settings.ft8RxFrequencyHz);
    target.qsoActive = m_ftSession.qsoActive;
    target.reason = reason;
    target.updatedUtc = QDateTime::currentDateTimeUtc();

    QPointF homeLonLat;
    QPointF dxLonLat;
    const QString homeGrid = stationLocator();
    QString bearingGrid = target.grid.left(target.grid.size() >= 6 ? 6 : 4);
    if (!target.callsign.isEmpty() && (bearingGrid.isEmpty() || !QsoMapWidget::maidenheadToLonLat(bearingGrid, &dxLonLat))) {
        const CtyCountryFile::LookupResult cty = CtyCountryFile::instance().lookupCallsign(target.callsign);
        if (cty.valid && QsoMapWidget::maidenheadToLonLat(cty.entity.referenceGrid.left(4), &dxLonLat)) {
            bearingGrid = cty.entity.referenceGrid.left(4).toUpper();
            if (target.grid.isEmpty()) {
                target.grid = bearingGrid;
            }
        }
    }
    if (!homeGrid.trimmed().isEmpty() && !bearingGrid.trimmed().isEmpty() &&
        QsoMapWidget::maidenheadToLonLat(homeGrid, &homeLonLat) &&
        QsoMapWidget::maidenheadToLonLat(bearingGrid, &dxLonLat)) {
        target.bearingDeg = QsoMapWidget::bearingDeg(homeLonLat, dxLonLat);
        target.distanceKm = QsoMapWidget::distanceKm(homeLonLat, dxLonLat);
    }

    QString peakKey;
    if (target.bearingDeg >= 0.0) {
        const QString bandKey = bandFromFrequencyHz(m_lastRigFrequencyHz).trimmed().toUpper();
        peakKey = QStringLiteral("%1|%2|%3")
                                    .arg(target.callsign, target.grid.trimmed().toUpper(), bandKey);
        m_qsoPeakTheoreticalAzDeg = target.bearingDeg;
        m_qsoPeakTheoreticalElDeg = 0.0;
        if (m_qsoPeakCorrectionValid && m_qsoPeakCorrectionKey == peakKey) {
            target.bearingDeg += m_qsoPeakCorrectionAzDeg;
            target.elevationDeg = m_qsoPeakCorrectionElDeg;
        }
        if (m_qsoPeakTargetKey != peakKey) {
            resetQsoSignalPeakTracking(QStringLiteral("FT QSO peak target changed"), false);
            m_qsoPeakTargetKey = peakKey;
        }
    }

    if (target.callsign.isEmpty()) {
        resetQsoSignalPeakTracking(QStringLiteral("FT QSO target cleared"), false);
        m_catRotatorController->clearQsoTarget();
        if (m_catRotatorSidePanel != nullptr) {
            m_catRotatorSidePanel->updateQsoTarget(mm::CatRotatorController::QsoTarget());
        }
    } else {
        if (m_qsoPeakSearchActive && target.qsoActive && !peakKey.isEmpty() && peakKey == m_qsoPeakTargetKey) {
            // The peak-search session owns physical movement until its current
            // probe cycle finishes. Keep FT call/grid/activity fresh without
            // snapping the antenna back to the geometric bearing every decode.
            m_catRotatorController->updateQsoTargetMetadata(target);
        } else {
            if (m_qsoPeakSearchActive && !target.qsoActive) {
                resetQsoSignalPeakTracking(QStringLiteral("FT QSO no longer active"), false);
            }
            m_catRotatorController->setQsoTarget(target);
        }
        if (m_catRotatorSidePanel != nullptr) {
            m_catRotatorSidePanel->updateQsoTarget(target);
        }
    }
}

void MainWindow::updateCatRotatorTextQsoTarget(const QString &reason)
{
    if (m_catRotatorController == nullptr || ui == nullptr || ui->cmbMode == nullptr) return;
    if (Ft8Mode::isFamilyMode(ui->cmbMode->currentText())) return;

    QsoFormWidgets *form = activeQsoForm();
    if (form == nullptr || form->callsign == nullptr || form->grid == nullptr) return;

    const QString call = AdifLogbook::normalizeCallsign(form->callsign->text());
    const QString grid = form->grid->text().trimmed().left(6).toUpper();
    QPointF homeLonLat;
    QPointF dxLonLat;
    if (call.isEmpty() || grid.size() < 4 ||
        !QsoMapWidget::maidenheadToLonLat(stationLocator(), &homeLonLat) ||
        !QsoMapWidget::maidenheadToLonLat(grid, &dxLonLat)) {
        const auto existing = m_catRotatorController->qsoTarget();
        if (existing.reason.startsWith(QStringLiteral("text-mode"))) {
            resetQsoSignalPeakTracking(QStringLiteral("text-mode QSO target cleared"), false);
            m_catRotatorController->clearQsoTarget();
            if (m_catRotatorSidePanel != nullptr) {
                m_catRotatorSidePanel->updateQsoTarget(mm::CatRotatorController::QsoTarget());
            }
        }
        return;
    }

    mm::CatRotatorController::QsoTarget target;
    target.callsign = call;
    target.grid = grid;
    target.reason = QStringLiteral("text-mode QSO target: %1").arg(reason);
    target.rxFrequencyHz = qsoSignalPeakAudioCenterHz();
    target.qsoActive = true;
    target.updatedUtc = QDateTime::currentDateTimeUtc();
    target.bearingDeg = QsoMapWidget::bearingDeg(homeLonLat, dxLonLat);
    target.distanceKm = QsoMapWidget::distanceKm(homeLonLat, dxLonLat);

    QString band = form->band != nullptr ? form->band->text().trimmed() : QString();
    if (band.isEmpty() && m_lastRigFrequencyHz > 0.0) band = bandFromFrequencyHz(m_lastRigFrequencyHz);
    const QString peakKey = QStringLiteral("%1|%2|%3")
                                .arg(call, grid, band.trimmed().toUpper());
    m_qsoPeakTheoreticalAzDeg = target.bearingDeg;
    m_qsoPeakTheoreticalElDeg = 0.0;
    if (m_qsoPeakCorrectionValid && m_qsoPeakCorrectionKey == peakKey) {
        target.bearingDeg += m_qsoPeakCorrectionAzDeg;
        target.elevationDeg = m_qsoPeakCorrectionElDeg;
    }
    if (m_qsoPeakTargetKey != peakKey) {
        resetQsoSignalPeakTracking(QStringLiteral("text-mode QSO peak target changed"), false);
        m_qsoPeakTargetKey = peakKey;
    }

    // Do not force the operator out of Manual/Moon tracking merely because a
    // QSO form was edited.  While a peak scan owns the mechanics, update only
    // metadata so repeated decoder/form refreshes cannot cancel a probe.
    if (m_qsoPeakSearchActive && peakKey == m_qsoPeakTargetKey) {
        m_catRotatorController->updateQsoTargetMetadata(target);
    } else {
        m_catRotatorController->setQsoTarget(target);
    }
    if (m_catRotatorSidePanel != nullptr) m_catRotatorSidePanel->updateQsoTarget(target);
}

int MainWindow::qsoSignalPeakAudioCenterHz() const
{
    if (ui == nullptr || ui->cmbMode == nullptr) return 0;
    const QString mode = ui->cmbMode->currentText();
    if (mode == CwDecoder::modeName()) return m_spinCwToneHz != nullptr ? m_spinCwToneHz->value() : 700;
    if (mode == RttyDecoder::modeName()) {
        const int mark = m_spinRttyMarkHz != nullptr ? m_spinRttyMarkHz->value() : 2125;
        const int shift = m_spinRttyShiftHz != nullptr ? m_spinRttyShiftHz->value() : 170;
        return mark + shift / 2;
    }
    if (mode == Bpsk31Decoder::modeName()) return m_spinBpsk31ToneHz != nullptr ? m_spinBpsk31ToneHz->value() : 1000;
    if (mode == MfskDecoder::modeName()) return m_spinMfskCenterHz != nullptr ? m_spinMfskCenterHz->value() : 1000;
    if (mode == JttyDecoder::modeName()) return jttyCenterHz(false);
    if (mode == HellschreiberDecoder::modeName()) return m_spinHellToneHz != nullptr ? m_spinHellToneHz->value() : 1000;
    if (Msk144Mode::isMode(mode)) return m_spinMsk144RxFreq != nullptr ? m_spinMsk144RxFreq->value() : 1500;
    if (Q65Mode::isFamilyMode(mode)) return m_spinQ65RxFreq != nullptr ? m_spinQ65RxFreq->value() : 1500;
    if (Js8Mode::isMode(mode)) return m_spinJs8RxFreq != nullptr ? m_spinJs8RxFreq->value() : 1500;
    if (Ft8Mode::isFamilyMode(mode)) {
        if (m_ftSession.audioFreqHz > 0) return m_ftSession.audioFreqHz;
        return m_spinFt8RxFreq != nullptr ? m_spinFt8RxFreq->value() : m_settings.ft8RxFrequencyHz;
    }
    return 0;
}

bool MainWindow::qsoSignalPeakMetricBand(int *lowHzOut, int *highHzOut) const
{
    if (lowHzOut != nullptr) *lowHzOut = 0;
    if (highHzOut != nullptr) *highHzOut = 0;
    if (ui == nullptr || ui->cmbMode == nullptr) return false;

    const QString mode = ui->cmbMode->currentText();
    const int centerHz = qsoSignalPeakAudioCenterHz();
    if (centerHz <= 0) return false;

    int lowHz = centerHz - 60;
    int highHz = centerHz + 60;
    if (mode == RttyDecoder::modeName()) {
        const int mark = m_spinRttyMarkHz != nullptr ? m_spinRttyMarkHz->value() : 2125;
        const int shift = m_spinRttyShiftHz != nullptr ? m_spinRttyShiftHz->value() : 170;
        lowHz = qMin(mark, mark + shift) - 55;
        highHz = qMax(mark, mark + shift) + 55;
    } else if (mode == CwDecoder::modeName()) {
        const int bw = m_cwDecoder != nullptr ? qRound(m_rxDecoderWorker->cwSnapshot().bandwidth[0]) : 120;
        const int half = qBound(25, bw / 2, 100);
        lowHz = centerHz - half;
        highHz = centerHz + half;
    } else if (Ft8Mode::isFamilyMode(mode)) {
        const QString adif = Ft8Mode::profileForMode(mode).adifMode.toUpper();
        const int half = adif == QStringLiteral("FT4") ? 140 : 90;
        lowHz = centerHz - half;
        highHz = centerHz + half;
    } else if (Q65Mode::isFamilyMode(mode)) {
        const int half = qBound(100, m_spinQ65DfTolerance != nullptr ? m_spinQ65DfTolerance->value() : 400, 800);
        lowHz = centerHz - half;
        highHz = centerHz + half;
    } else if (Msk144Mode::isMode(mode)) {
        lowHz = centerHz - 1000;
        highHz = centerHz + 1000;
    } else if (mode == Bpsk31Decoder::modeName()) {
        lowHz = centerHz - 45;
        highHz = centerHz + 45;
    } else if (mode == JttyDecoder::modeName()) {
        lowHz = centerHz - 65;
        highHz = centerHz + 65;
    } else if (mode == MfskDecoder::modeName()) {
        lowHz = centerHz - 300;
        highHz = centerHz + 300;
    }

    lowHz = qMax(20, lowHz);
    highHz = qMax(lowHz + 10, highHz);
    if (lowHzOut != nullptr) *lowHzOut = lowHz;
    if (highHzOut != nullptr) *highHzOut = highHz;
    return true;
}

void MainWindow::configureQsoSignalPeakMetric(bool enabled)
{
    if (m_dspEngine == nullptr) return;

    int lowHz = 0;
    int highHz = 0;
    if (enabled && !qsoSignalPeakMetricBand(&lowHz, &highHz)) enabled = false;

    if (m_qsoPeakMetricWorkerEnabled == enabled &&
        (!enabled || (m_qsoPeakMetricWorkerLowHz == lowHz && m_qsoPeakMetricWorkerHighHz == highHz))) {
        return;
    }

    m_qsoPeakMetricWorkerEnabled = enabled;
    m_qsoPeakMetricWorkerLowHz = enabled ? lowHz : 0;
    m_qsoPeakMetricWorkerHighHz = enabled ? highHz : 0;
    m_qsoPeakLatestMetricValid = false;
    m_qsoPeakLatestMetricMs = 0;
    m_qsoPeakLastMetricConsumedMs = 0;
    QMetaObject::invokeMethod(m_dspEngine,
                              "configureSignalPeakMetric",
                              Qt::QueuedConnection,
                              Q_ARG(bool, enabled),
                              Q_ARG(int, m_qsoPeakMetricWorkerLowHz),
                              Q_ARG(int, m_qsoPeakMetricWorkerHighHz));
}

void MainWindow::resetQsoSignalPeakTracking(const QString &reason, bool clearCorrection)
{
    if (m_qsoPeakSearchActive && !reason.trimmed().isEmpty()) {
        appendLog(QStringLiteral("QSO signal peak search reset: %1").arg(reason));
    }
    m_qsoPeakSearchSession = mm::RotatorPeakSearch::Session();
    m_qsoPeakSearchActive = false;
    m_qsoPeakProbeSettled = false;
    m_qsoPeakSettleUntilMs = 0;
    m_qsoPeakDwellUntilMs = 0;
    m_qsoPeakProbeCommandMs = 0;
    m_qsoPeakDwellMetricsDb.clear();
    m_qsoPeakLastMetricConsumedMs = 0;
    configureQsoSignalPeakMetric(false);
    if (clearCorrection) {
        m_qsoPeakCorrectionValid = false;
        m_qsoPeakCorrectionKey.clear();
        m_qsoPeakCorrectionAzDeg = 0.0;
        m_qsoPeakCorrectionElDeg = 0.0;
    }
}

void MainWindow::pauseQsoSignalPeakForTransmit()
{
    if (!m_qsoPeakSearchActive || m_catRotatorController == nullptr) return;

    // A mechanical peak probe must never continue once local TX is about to
    // start. Stop the current movement before PTT, discard only optimiser
    // state, and return to the logical QSO target after PTT is confirmed off.
    m_catRotatorController->stop();
    m_qsoPeakLastCompletedMs = QDateTime::currentMSecsSinceEpoch();
    resetQsoSignalPeakTracking(QStringLiteral("local TX started"), false);
    m_qsoPeakReturnAfterTx = true;
}

void MainWindow::resumeQsoSignalPeakAfterTransmit()
{
    if (!m_qsoPeakReturnAfterTx) return;
    m_qsoPeakReturnAfterTx = false;
    if (m_catRotatorController == nullptr || !m_catRotatorController->isConnected() ||
        m_catRotatorController->trackingMode() != mm::CatRotatorController::TrackingMode::Qso ||
        !m_catRotatorController->isTrackingQsoTarget()) {
        return;
    }
    m_catRotatorController->trackQsoTargetNow(QStringLiteral("QSO signal peak resume after local TX"));
}

void MainWindow::updateQsoSignalPeakTracking()
{
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    constexpr qint64 kControlTickMs = 50;
    if (m_qsoPeakLastControlTickMs > 0 && nowMs - m_qsoPeakLastControlTickMs < kControlTickMs) return;
    m_qsoPeakLastControlTickMs = nowMs;

    if (m_catRotatorController == nullptr || !m_catRotatorController->isConnected() ||
        !m_catRotatorController->config().trackSelectedQso ||
        m_catRotatorController->trackingMode() != mm::CatRotatorController::TrackingMode::Qso ||
        !m_catRotatorController->isTrackingQsoTarget() || m_txRunning || !m_rxRunning || m_offlineAnalysisActive) {
        configureQsoSignalPeakMetric(false);
        return;
    }

    const mm::CatRotatorController::QsoTarget target = m_catRotatorController->qsoTarget();
    if (target.callsign.trimmed().isEmpty() || target.bearingDeg < 0.0 ||
        (m_catRotatorController->config().trackOnlyWhenQsoActive && !target.qsoActive)) {
        configureQsoSignalPeakMetric(false);
        return;
    }

    const int profileIndex = qBound(0, m_catRotatorController->config().profileIndex, 2);
    const AppSettings::RotatorProfileSettings &profile = m_settings.rotatorProfiles[profileIndex];
    QString band = bandFromFrequencyHz(m_lastRigFrequencyHz);
    if (band.trimmed().isEmpty()) {
        if (QsoFormWidgets *form = activeQsoForm(); form != nullptr && form->band != nullptr) band = form->band->text().trimmed();
    }
    auto normBand = [](QString b) { return b.trimmed().toLower().remove(QChar(' ')); };
    const QString wantedBand = normBand(band);
    const AppSettings::RotatorBandSettings *bandRow = nullptr;
    for (const auto &row : profile.bandSettings) {
        if (normBand(row.band) == wantedBand) {
            bandRow = &row;
            break;
        }
    }
    if (bandRow == nullptr || !bandRow->enabled || !bandRow->autoPeakEnabled || bandRow->azimuthSearchSpanDeg <= 0.0) {
        configureQsoSignalPeakMetric(false);
        return;
    }

    const QString key = QStringLiteral("%1|%2|%3")
                            .arg(target.callsign.trimmed().toUpper(), target.grid.trimmed().toUpper(), band.trimmed().toUpper());
    if (m_qsoPeakTargetKey != key) {
        resetQsoSignalPeakTracking(QStringLiteral("QSO target/band changed"), false);
        m_qsoPeakTargetKey = key;
        // target.bearingDeg may include an old correction only when the keys
        // match, so a genuinely new key starts from its geometric bearing.
        m_qsoPeakTheoreticalAzDeg = target.bearingDeg;
        m_qsoPeakTheoreticalElDeg = target.elevationDeg;
    }

    constexpr qint64 kMinimumCycleIntervalMs = 90000; // no continuous conical motion
    const double beam = qBound(1.0, profile.antennaBeamWidthDeg, 120.0);
    const double safeAzSpan = qMin(qAbs(bandRow->azimuthSearchSpanDeg), qMax(0.5, beam * 0.25));
    const bool useElevation = profile.useElevation && bandRow->elevationSearchSpanDeg > 0.0;
    const double safeElSpan = useElevation
                                  ? qMin(qAbs(bandRow->elevationSearchSpanDeg), qMax(0.5, beam * 0.25))
                                  : 0.0;
    if (safeAzSpan < 0.10) {
        configureQsoSignalPeakMetric(false);
        return;
    }

    if (!m_qsoPeakSearchActive) {
        configureQsoSignalPeakMetric(false);
        if (m_qsoPeakLastCompletedMs > 0 && nowMs - m_qsoPeakLastCompletedMs < kMinimumCycleIntervalMs) return;
        if (m_catRotatorController->isMoving()) return;

        mm::RotatorPeakSearch::SearchLimits limits;
        limits.centerAzimuthDeg = target.bearingDeg;
        limits.centerElevationDeg = useElevation ? target.elevationDeg : 0.0;
        limits.azimuthSpanDeg = safeAzSpan;
        limits.elevationSpanDeg = safeElSpan;
        limits.axisMode = useElevation ? mm::RotatorPeakSearch::AxisMode::AzimuthElevation
                                       : mm::RotatorPeakSearch::AxisMode::AzimuthOnly;
        // Do not ask a mechanical rotator for unrealistic sub-resolution moves.
        limits.toleranceDeg = qBound(0.25, beam * 0.03, 1.0);
        const QString algorithm = mm::RotatorPeakSearch::normalizeAlgorithmId(profile.peakSearchAlgorithm, limits.axisMode);
        mm::RotatorPeakSearch::reset(&m_qsoPeakSearchSession, algorithm, limits);
        const auto rec = mm::RotatorPeakSearch::advance(&m_qsoPeakSearchSession, nullptr);
        if (!rec.valid || rec.finished) return;

        m_qsoPeakSearchActive = true;
        m_qsoPeakProbeSettled = false;
        m_qsoPeakSettleUntilMs = 0;
        m_qsoPeakDwellUntilMs = 0;
        m_qsoPeakDwellMetricsDb.clear();
        m_qsoPeakProbeCommandMs = nowMs;
        configureQsoSignalPeakMetric(true);
        m_catRotatorController->setAzEl(rec.nextAzimuthDeg, rec.nextElevationDeg,
                                        QStringLiteral("QSO signal peak probe"));
        appendLog(QStringLiteral("QSO signal peak %1: start %2 around %3, local span ±%4°%5.")
                      .arg(target.callsign,
                           algorithm,
                           band,
                           QString::number(safeAzSpan, 'f', 1),
                           useElevation ? QStringLiteral(" / ±%1° El").arg(QString::number(safeElSpan, 'f', 1)) : QString()));
        return;
    }

    configureQsoSignalPeakMetric(true);
    const auto pending = mm::RotatorPeakSearch::advance(&m_qsoPeakSearchSession, nullptr);
    if (!pending.valid) {
        resetQsoSignalPeakTracking(QStringLiteral("optimiser state rejected pending point"), false);
        return;
    }
    if (pending.finished) {
        resetQsoSignalPeakTracking(QStringLiteral("optimiser already complete"), false);
        return;
    }

    double azDelta = qAbs(m_catRotatorController->currentAzimuth() - pending.nextAzimuthDeg);
    azDelta = qMin(azDelta, 360.0 - azDelta);
    const double elDelta = qAbs(m_catRotatorController->currentElevation() - pending.nextElevationDeg);
    const double arrivalTolerance = qBound(0.40, m_qsoPeakSearchSession.limits.toleranceDeg * 1.5, 1.25);
    if (azDelta > arrivalTolerance || (useElevation && elDelta > arrivalTolerance)) {
        const int estimatedMs = m_catRotatorController->estimatePointingTimeMs(pending.nextAzimuthDeg, pending.nextElevationDeg);
        const qint64 timeoutMs = qMax<qint64>(qint64{5000}, static_cast<qint64>(estimatedMs) + qint64{5000});
        if (m_qsoPeakProbeCommandMs > 0 && nowMs - m_qsoPeakProbeCommandMs > timeoutMs) {
            appendLog(QStringLiteral("QSO signal peak %1: rotator did not reach probe within %2 ms; aborting search and returning to QSO target.")
                          .arg(target.callsign, QString::number(timeoutMs)));
            m_qsoPeakLastCompletedMs = nowMs;
            resetQsoSignalPeakTracking(QString(), false);
            m_catRotatorController->trackQsoTargetNow(QStringLiteral("QSO signal peak probe timeout"));
        }
        return;
    }
    if (m_catRotatorController->isMoving()) return;

    if (!m_qsoPeakProbeSettled) {
        m_qsoPeakProbeSettled = true;
        m_qsoPeakSettleUntilMs = nowMs + qMax(500, profile.settleDelayMs);
        m_qsoPeakDwellUntilMs = m_qsoPeakSettleUntilMs + 900;
        m_qsoPeakDwellMetricsDb.clear();
        return;
    }
    if (nowMs < m_qsoPeakSettleUntilMs) return;

    // Metric samples arrive from DspEngine's worker thread and reuse its
    // existing waterfall FFT. Consume at most ~5 Hz so QSO peak tracking can
    // never become a high-rate UI or decoder-side workload.
    constexpr qint64 kMetricConsumeIntervalMs = 180;
    const bool freshMetric = m_qsoPeakLatestMetricValid &&
                             std::isfinite(m_qsoPeakLatestMetricDb) &&
                             m_qsoPeakLatestMetricMs >= m_qsoPeakSettleUntilMs &&
                             nowMs - m_qsoPeakLatestMetricMs <= 750 &&
                             (m_qsoPeakLastMetricConsumedMs == 0 ||
                              m_qsoPeakLatestMetricMs - m_qsoPeakLastMetricConsumedMs >= kMetricConsumeIntervalMs);
    if (freshMetric) {
        m_qsoPeakDwellMetricsDb.append(m_qsoPeakLatestMetricDb);
        m_qsoPeakLastMetricConsumedMs = m_qsoPeakLatestMetricMs;
    }
    if (nowMs < m_qsoPeakDwellUntilMs) return;

    if (m_qsoPeakDwellMetricsDb.size() < 3) {
        // Weak/keyed signals may leave a short silence, but a mechanical probe
        // has a hard lifetime: never park the rotator indefinitely waiting for
        // a CW key-down or intermittent digital burst.
        const int estimatedMs = m_catRotatorController->estimatePointingTimeMs(
            pending.nextAzimuthDeg, pending.nextElevationDeg);
        const qint64 hardProbeLifetimeMs = qMax<qint64>(
            qint64{8000}, static_cast<qint64>(estimatedMs) + qint64{8000});
        if (m_qsoPeakProbeCommandMs > 0 &&
            nowMs - m_qsoPeakProbeCommandMs >= hardProbeLifetimeMs) {
            appendLog(QStringLiteral("QSO signal peak %1: insufficient valid signal samples at probe; aborting this cycle and returning to the QSO target.")
                          .arg(target.callsign));
            m_qsoPeakLastCompletedMs = nowMs;
            resetQsoSignalPeakTracking(QString(), false);
            m_catRotatorController->trackQsoTargetNow(QStringLiteral("QSO signal peak insufficient samples"));
            return;
        }
        m_qsoPeakDwellUntilMs = nowMs + 500;
        return;
    }

    std::sort(m_qsoPeakDwellMetricsDb.begin(), m_qsoPeakDwellMetricsDb.end());
    const int p75Index = qBound(0, (m_qsoPeakDwellMetricsDb.size() * 3) / 4, m_qsoPeakDwellMetricsDb.size() - 1);
    const double dwellMetricDb = m_qsoPeakDwellMetricsDb.at(p75Index);
    if (m_qsoPeakSearchSession.evaluations == 0 && dwellMetricDb < 1.5) {
        appendLog(QStringLiteral("QSO signal peak %1: centre metric %2 dB is too weak for safe mechanical search; holding current QSO bearing.")
                      .arg(target.callsign, QString::number(dwellMetricDb, 'f', 1)));
        m_qsoPeakLastCompletedMs = nowMs;
        resetQsoSignalPeakTracking(QString(), false);
        m_catRotatorController->trackQsoTargetNow(QStringLiteral("QSO signal peak weak-signal hold"));
        return;
    }

    mm::RotatorPeakSearch::Sample sample;
    sample.azimuthDeg = pending.nextAzimuthDeg;
    sample.elevationDeg = pending.nextElevationDeg;
    sample.metricDb = dwellMetricDb;
    auto rec = mm::RotatorPeakSearch::advance(&m_qsoPeakSearchSession, &sample);

    constexpr int kMaxAzEvaluations = 5;
    constexpr int kMaxAltAzEvaluations = 7;
    const int maxEvaluations = useElevation ? kMaxAltAzEvaluations : kMaxAzEvaluations;
    if (!rec.valid || rec.finished || rec.evaluations >= maxEvaluations) {
        if (rec.valid && rec.bestMetricDb > -900.0) {
            auto signedDelta = [](double a, double b) {
                double d = a - b;
                while (d > 180.0) d -= 360.0;
                while (d < -180.0) d += 360.0;
                return d;
            };
            m_qsoPeakCorrectionAzDeg = signedDelta(rec.bestAzimuthDeg, m_qsoPeakTheoreticalAzDeg);
            m_qsoPeakCorrectionElDeg = useElevation ? rec.bestElevationDeg - m_qsoPeakTheoreticalElDeg : 0.0;
            m_qsoPeakCorrectionKey = key;
            m_qsoPeakCorrectionValid = true;

            auto held = target;
            held.bearingDeg = rec.bestAzimuthDeg;
            held.elevationDeg = useElevation ? rec.bestElevationDeg : 0.0;
            held.reason = QStringLiteral("QSO signal peak best hold");
            held.updatedUtc = QDateTime::currentDateTimeUtc();
            m_catRotatorController->setQsoTarget(held);
            if (m_catRotatorSidePanel != nullptr) m_catRotatorSidePanel->updateQsoTarget(held);
            appendLog(QStringLiteral("QSO signal peak %1 complete: best az %2°, el %3°, metric %4 dB, correction %5°/%6°, %7 evaluation(s).")
                          .arg(target.callsign,
                               QString::number(rec.bestAzimuthDeg, 'f', 1),
                               QString::number(useElevation ? rec.bestElevationDeg : 0.0, 'f', 1),
                               QString::number(rec.bestMetricDb, 'f', 1),
                               QString::number(m_qsoPeakCorrectionAzDeg, 'f', 1),
                               QString::number(m_qsoPeakCorrectionElDeg, 'f', 1),
                               QString::number(rec.evaluations)));
        }
        m_qsoPeakLastCompletedMs = nowMs;
        resetQsoSignalPeakTracking(QString(), false);
        return;
    }

    m_qsoPeakProbeSettled = false;
    m_qsoPeakSettleUntilMs = 0;
    m_qsoPeakDwellUntilMs = 0;
    m_qsoPeakDwellMetricsDb.clear();
    m_qsoPeakLastMetricConsumedMs = 0;
    m_qsoPeakProbeCommandMs = nowMs;
    m_catRotatorController->setAzEl(rec.nextAzimuthDeg, rec.nextElevationDeg,
                                    QStringLiteral("QSO signal peak probe"));
}
