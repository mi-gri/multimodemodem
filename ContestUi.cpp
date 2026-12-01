// RTTY/CW contest support of MainWindow: rules, profiles, exchange fields, serials, score, contest macros.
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
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QAudioDevice>
#include <QMediaDevices>
#else
#include <QAudio>
#include <QAudioDeviceInfo>
#endif
#include "widgets/LedVuMeterWidget.h"
#include "MainWindowDetail.h"   // after all includes: its helpers use them

using namespace m3mw;

bool MainWindow::contestContextIsCw() const
{
    return ui != nullptr && ui->cmbMode != nullptr && ui->cmbMode->currentText() == CwDecoder::modeName();
}

QString MainWindow::contestSettingsRoot() const
{
    return contestContextIsCw() ? QStringLiteral("CWContest") : QStringLiteral("RTTYContest");
}

QString MainWindow::contestAdifRuleKey() const
{
    return contestContextIsCw() ? QStringLiteral("APP_M3_CW_RULE") : QStringLiteral("APP_M3_RTTY_RULE");
}

QString MainWindow::contestAdifSessionKey() const
{
    return contestContextIsCw() ? QStringLiteral("APP_M3_CW_SESSION") : QStringLiteral("APP_M3_RTTY_SESSION");
}

QString MainWindow::contestFieldAdifKey(const QString &direction, const QString &fieldId) const
{
    const QString family = contestContextIsCw() ? QStringLiteral("CW") : QStringLiteral("RTTY");
    return QStringLiteral("APP_M3_%1_%2_%3")
        .arg(family, direction.trimmed().toUpper(), fieldId.trimmed().toUpper());
}

QString MainWindow::contestModeForLog() const
{
    return contestContextIsCw() ? QStringLiteral("CW") : QStringLiteral("RTTY");
}

MainWindow::QsoFormWidgets *MainWindow::contestQsoForm() const
{
    return contestContextIsCw() ? m_cwQsoForm : m_rttyQsoForm;
}

RttyContestRules *MainWindow::activeContestRules()
{
    return contestContextIsCw() ? &m_cwContestRules : &m_rttyContestRules;
}

const RttyContestRules *MainWindow::activeContestRules() const
{
    return contestContextIsCw() ? &m_cwContestRules : &m_rttyContestRules;
}

void MainWindow::populateActiveContestProfiles()
{
    if (m_cmbRttyContest == nullptr) return;
    const RttyContestRules *rules = activeContestRules();
    const QString root = contestSettingsRoot();
    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    const QString requestedId = settings.value(root + QStringLiteral("/profileId")).toString();
    const QSignalBlocker blocker(m_cmbRttyContest);
    m_cmbRttyContest->clear();
    for (const RttyContestProfile &profile : rules->profiles()) {
        if (profile.status == QStringLiteral("active")) m_cmbRttyContest->addItem(profile.name, profile.id);
    }
    int index = m_cmbRttyContest->findData(requestedId);
    if (index < 0 && m_cmbRttyContest->count() > 0) index = 0;
    if (index >= 0) m_cmbRttyContest->setCurrentIndex(index);
}

void MainWindow::syncContestQsoMirrorFromActiveForm()
{
    QsoFormWidgets *form = contestQsoForm();
    if (form == nullptr) return;
    auto sync = [](QLineEdit *src, QLineEdit *dst) {
        if (src == nullptr || dst == nullptr || src->text() == dst->text()) return;
        const QSignalBlocker blocker(dst);
        dst->setText(src->text());
    };
    sync(form->callsign, m_editRttyContestQsoCall);
    sync(form->band, m_editRttyContestQsoBand);
    sync(form->rstSent, m_editRttyContestQsoRstSent);
    sync(form->rstReceived, m_editRttyContestQsoRstReceived);
    sync(form->mode, m_editRttyContestQsoMode);
    sync(form->grid, m_editRttyContestQsoGrid);
    sync(form->utc, m_editRttyContestQsoUtc);
}

void MainWindow::updateRttyContestTabVisibility(const QString &modeName)
{
    if (ui == nullptr || ui->sideTabWidget == nullptr || m_tabRttyContest == nullptr ||
        ui->sideTabWidget->tabBar() == nullptr) {
        return;
    }

    const bool show = modeName == RttyDecoder::modeName() || modeName == CwDecoder::modeName();
    const int contestIndex = ui->sideTabWidget->indexOf(m_tabRttyContest);
    if (contestIndex < 0) {
        return;
    }
    ui->sideTabWidget->tabBar()->setTabVisible(contestIndex, show);
    if (show) {
        populateActiveContestProfiles();
        QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
        if (m_chkRttyContestMode != nullptr) {
            const QSignalBlocker blocker(m_chkRttyContestMode);
            m_chkRttyContestMode->setChecked(settings.value(contestSettingsRoot() + QStringLiteral("/enabled"), false).toBool());
            m_chkRttyContestMode->setEnabled(!activeContestRules()->profiles().isEmpty());
        }
        if (m_lblRttyContestRuleStatus != nullptr) {
            const RttyContestRules *rules = activeContestRules();
            const QString file = contestContextIsCw() ? QStringLiteral("cw_rules") : QStringLiteral("rtty_rules");
            m_lblRttyContestRuleStatus->setText(uiText("contest_rules_status", "%1 · %2 profiles · rules %3")
                                                    .arg(file)
                                                    .arg(activeContestProfileCount(*rules))
                                                    .arg(rules->updatedUtc().left(10)));
            m_lblRttyContestRuleStatus->setToolTip(contestContextIsCw() ? cwContestRulesPath() : rttyContestRulesPath());
        }
        syncContestQsoMirrorFromActiveForm();
        refreshRttyContestUi();
    }
    if (!show && ui->sideTabWidget->currentIndex() == contestIndex) {
        const int modeIndex = ui->tabModeSettings != nullptr
                                  ? ui->sideTabWidget->indexOf(ui->tabModeSettings)
                                  : -1;
        ui->sideTabWidget->setCurrentIndex(modeIndex >= 0 ? modeIndex : 0);
    }
}

QString MainWindow::rttyContestRulesPath() const
{
    return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("rtty_rules"));
}

QString MainWindow::cwContestRulesPath() const
{
    return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("cw_rules"));
}

bool MainWindow::loadRttyContestRules(bool userRequested)
{
    QString error;
    const QString path = rttyContestRulesPath();
    const bool ok = m_rttyContestRules.load(path, &error);
    if (!ok) {
        appendLog(QStringLiteral("RTTY contest rules load failed: %1").arg(error));
        if (!contestContextIsCw() && userRequested) {
            QMessageBox::warning(this, uiText("rtty_contest_mode", "Contest mode"),
                                 uiText("rtty_rules_missing", "rtty_rules unavailable: %1").arg(error));
        }
    } else {
        appendLog(QStringLiteral("RTTY contest rules loaded: %1 active profile(s), %2")
                      .arg(activeContestProfileCount(m_rttyContestRules)).arg(path));
    }
    if (!contestContextIsCw()) {
        populateActiveContestProfiles();
        refreshRttyContestUi();
    }
    return ok;
}

bool MainWindow::loadCwContestRules(bool userRequested)
{
    QString error;
    const QString path = cwContestRulesPath();
    const bool ok = m_cwContestRules.load(path, &error);
    if (!ok) {
        appendLog(QStringLiteral("CW contest rules load failed: %1").arg(error));
        if (contestContextIsCw() && userRequested) {
            QMessageBox::warning(this, uiText("rtty_contest_mode", "Contest mode"),
                                 QStringLiteral("cw_rules unavailable: %1").arg(error));
        }
    } else {
        appendLog(QStringLiteral("CW contest rules loaded: %1 active profile(s), %2")
                      .arg(activeContestProfileCount(m_cwContestRules)).arg(path));
    }
    if (contestContextIsCw()) {
        populateActiveContestProfiles();
        refreshRttyContestUi();
    }
    return ok;
}

const RttyContestProfile *MainWindow::currentRttyContestProfile() const
{
    if (m_cmbRttyContest == nullptr || m_cmbRttyContest->currentIndex() < 0) {
        return nullptr;
    }
    return activeContestRules()->profileById(m_cmbRttyContest->currentData().toString());
}

void MainWindow::refreshRttyContestUi()
{
    const RttyContestProfile *profile = currentRttyContestProfile();
    const bool contestEnabled = m_chkRttyContestMode != nullptr && m_chkRttyContestMode->isChecked() && profile != nullptr;
    if (contestEnabled) {
        ensureRttyContestSession(false);
    }

    if (m_cmbRttyContest != nullptr) {
        m_cmbRttyContest->setEnabled(activeContestRules()->profiles().size() > 0);
    }
    if (m_lblRttyContestSerial != nullptr) {
        m_lblRttyContestSerial->setVisible(profile != nullptr && profile->serialEnabled);
    }
    if (m_spinRttyContestSerial != nullptr) {
        m_spinRttyContestSerial->setVisible(profile != nullptr && profile->serialEnabled);
        m_spinRttyContestSerial->setEnabled(contestEnabled && profile != nullptr && profile->serialEnabled);
        if (profile != nullptr && profile->serialEnabled) {
            QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
            const QString key = contestSettingsRoot() + QStringLiteral("/serial/%1").arg(profile->id);
            int serial = settings.value(key, 0).toInt();
            if (serial <= 0) {
                serial = nextRttyContestSerialFromLog(*profile);
            }
            const QSignalBlocker blocker(m_spinRttyContestSerial);
            m_spinRttyContestSerial->setValue(qMax(profile->serialStart, serial));
        }
    }
    if (m_rttyContestFieldsHost != nullptr) {
        m_rttyContestFieldsHost->setVisible(contestEnabled);
    }

    rebuildRttyContestFieldEditors();
    if (m_lblRttyContestExchange != nullptr) {
        const QString exchange = contestEnabled ? rttyContestExchange(true) : QString();
        m_lblRttyContestExchange->setText(exchange.isEmpty()
                                              ? uiText("rtty_contest_exchange_empty", "Exchange: —")
                                              : uiText("rtty_contest_exchange_value", "Exchange: %1").arg(exchange));
    }
    updateRttyContestBandFromCat();
    refreshRttyContestScore();
    if (m_txtRttyQuickReply != nullptr) m_txtRttyQuickReply->setVisible(contestEnabled && !contestContextIsCw());
    if (m_btnRttyQuickReplySend != nullptr) m_btnRttyQuickReplySend->setVisible(contestEnabled && !contestContextIsCw());
    refreshTextMacroButtons();
    queueContestIndexRebuild();
    if (m_txtRttyRx != nullptr) {
        highlightCallsignsInTerminal(m_txtRttyRx);
    }
    if (m_txtCwRx != nullptr) highlightCallsignsInTerminal(m_txtCwRx);
    if (m_txtCwRxB != nullptr) highlightCallsignsInTerminal(m_txtCwRxB);
}

void MainWindow::rebuildRttyContestFieldEditors()
{
    if (m_rttyContestFieldsLayout == nullptr) {
        return;
    }
    while (QLayoutItem *item = m_rttyContestFieldsLayout->takeAt(0)) {
        if (item->widget() != nullptr) {
            item->widget()->deleteLater();
        }
        delete item;
    }
    m_rttyContestSentFieldEdits.clear();
    m_rttyContestReceivedFieldEdits.clear();

    const RttyContestProfile *profile = currentRttyContestProfile();
    const bool contestEnabled = m_chkRttyContestMode != nullptr && m_chkRttyContestMode->isChecked() && profile != nullptr;
    if (!contestEnabled) {
        return;
    }

    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    int row = 0;
    auto addField = [&](const RttyContestFieldRule &field, bool sent) {
        if ((field.type == QStringLiteral("rst")) || (field.type == QStringLiteral("call")) ||
            (field.type == QStringLiteral("locator") && !sent)) {
            return;
        }
        if (sent && (field.source.compare(QStringLiteral("serial"), Qt::CaseInsensitive) == 0 ||
                     field.source.compare(QStringLiteral("my_name"), Qt::CaseInsensitive) == 0 ||
                     field.source.compare(QStringLiteral("my_grid4"), Qt::CaseInsensitive) == 0 ||
                     field.source.compare(QStringLiteral("my_cq_zone"), Qt::CaseInsensitive) == 0 ||
                     field.source.compare(QStringLiteral("utc_hhmm"), Qt::CaseInsensitive) == 0 ||
                     field.source.compare(QStringLiteral("my_call"), Qt::CaseInsensitive) == 0 ||
                     field.source.compare(QStringLiteral("dx_call"), Qt::CaseInsensitive) == 0)) {
            return;
        }
        if (sent && !rttyContestConditionMatches(field.when, nullptr, contestQsoForm() != nullptr && contestQsoForm()->callsign != nullptr
                                                                       ? contestQsoForm()->callsign->text()
                                                                       : QString())) {
            return;
        }
        auto *label = new QLabel(QStringLiteral("%1 %2").arg(sent ? QStringLiteral("TX") : QStringLiteral("RX"), field.label),
                                 m_rttyContestFieldsHost);
        auto *edit = new QLineEdit(m_rttyContestFieldsHost);
        label->setMinimumWidth(0);
        label->setWordWrap(true);
        edit->setMinimumWidth(0);
        edit->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        edit->setMaxLength(32);
        const QString settingPrefix = contestSettingsRoot() + QStringLiteral("/station/%1/").arg(profile->id);
        if (sent && field.source.startsWith(QStringLiteral("station_setting:"), Qt::CaseInsensitive)) {
            const QString settingName = field.source.section(QLatin1Char(':'), 1).trimmed().toUpper();
            edit->setText(settings.value(settingPrefix + settingName).toString().trimmed().toUpper());
            connect(edit, &QLineEdit::textChanged, this, [this, profileId = profile->id, settingName](const QString &value) {
                QSettings s(AppSettings::settingsFilePath(), QSettings::IniFormat);
                s.setValue(contestSettingsRoot() + QStringLiteral("/station/%1/%2").arg(profileId, settingName), value.trimmed().toUpper());
                if (m_lblRttyContestExchange != nullptr) {
                    m_lblRttyContestExchange->setText(uiText("rtty_contest_exchange_value", "Exchange: %1").arg(rttyContestExchange(true)));
                }
            });
        } else if (!sent) {
            connect(edit, &QLineEdit::textChanged, this, [this]() {
                if (m_txtRttyRx != nullptr) {
                    scheduleTerminalHighlight(m_txtRttyRx);
                }
            });
        }
        m_rttyContestFieldsLayout->addWidget(label, row, 0);
        m_rttyContestFieldsLayout->addWidget(edit, row, 1);
        if (sent) {
            m_rttyContestSentFieldEdits.insert(field.id, edit);
        } else {
            m_rttyContestReceivedFieldEdits.insert(field.id, edit);
        }
        ++row;
    };

    for (const RttyContestFieldRule &field : profile->sentFields) {
        addField(field, true);
    }
    for (const RttyContestFieldRule &field : profile->receivedFields) {
        addField(field, false);
    }
}

void MainWindow::updateRttyContestBandFromCat()
{
    if (contestQsoForm() == nullptr || contestQsoForm()->band == nullptr) {
        return;
    }
    const bool haveCat = m_rigController != nullptr && m_rigController->isConnected() && m_lastRigFrequencyHz > 0.0;
    const QString catBand = haveCat ? bandFromFrequencyHz(m_lastRigFrequencyHz) : QString();
    if (!catBand.isEmpty()) {
        contestQsoForm()->band->setText(catBand);
        contestQsoForm()->band->setReadOnly(true);
        if (m_lblRttyContestBandSource != nullptr) {
            m_lblRttyContestBandSource->setText(uiText("rtty_band_source_cat", "Band: %1 · CAT").arg(catBand));
        }
    } else {
        contestQsoForm()->band->setReadOnly(false);
        if (m_lblRttyContestBandSource != nullptr) {
            const QString manualBand = contestQsoForm()->band->text().trimmed();
            m_lblRttyContestBandSource->setText(uiText("rtty_band_source_manual", "Band: %1 · Manual")
                                                    .arg(manualBand.isEmpty() ? QStringLiteral("—") : manualBand));
        }
    }
}

bool MainWindow::rttyContestConditionMatches(const QJsonObject &condition,
                                             const LogbookEntry *entry,
                                             const QString &dxCall) const
{
    if (condition.isEmpty()) {
        return true;
    }

    const QString call = !dxCall.trimmed().isEmpty()
                             ? AdifLogbook::normalizeCallsign(dxCall)
                             : (entry != nullptr ? AdifLogbook::normalizeCallsign(entry->callsign)
                                                 : (contestQsoForm() != nullptr && contestQsoForm()->callsign != nullptr
                                                        ? AdifLogbook::normalizeCallsign(contestQsoForm()->callsign->text())
                                                        : QString()));
    const auto own = CtyCountryFile::instance().lookupCallsign(stationCallsign());
    const auto dx = CtyCountryFile::instance().lookupCallsign(call);
    const QString band = entry != nullptr
                             ? entry->band.trimmed().toLower()
                             : (contestQsoForm() != nullptr && contestQsoForm()->band != nullptr
                                    ? contestQsoForm()->band->text().trimmed().toLower()
                                    : QString());

    auto jsonList = [](const QJsonValue &value) {
        QStringList out;
        for (const QJsonValue &item : value.toArray()) {
            out.push_back(item.toString().trimmed().toUpper());
        }
        return out;
    };
    auto inList = [](const QString &value, const QStringList &list) {
        for (const QString &item : list) {
            if (value.compare(item, Qt::CaseInsensitive) == 0) {
                return true;
            }
        }
        return false;
    };
    auto regexCondition = [](const QString &pattern, const QString &value) {
        if (pattern.isEmpty() || value.isEmpty()) {
            return false;
        }
        const QRegularExpression re(pattern, QRegularExpression::CaseInsensitiveOption);
        return re.isValid() && re.match(value).hasMatch();
    };

    const QJsonValue anyValue = condition.value(QStringLiteral("any"));
    if (anyValue.isArray()) {
        bool anyMatched = false;
        for (const QJsonValue &candidate : anyValue.toArray()) {
            if (candidate.isObject() && rttyContestConditionMatches(candidate.toObject(), entry, call)) {
                anyMatched = true;
                break;
            }
        }
        if (!anyMatched) return false;
    }
    const QJsonValue allValue = condition.value(QStringLiteral("all"));
    if (allValue.isArray()) {
        for (const QJsonValue &candidate : allValue.toArray()) {
            if (!candidate.isObject() || !rttyContestConditionMatches(candidate.toObject(), entry, call)) {
                return false;
            }
        }
    }
    const QJsonValue notValue = condition.value(QStringLiteral("not"));
    if (notValue.isObject() && rttyContestConditionMatches(notValue.toObject(), entry, call)) {
        return false;
    }

    for (auto it = condition.begin(); it != condition.end(); ++it) {
        const QString key = it.key();
        if (key == QStringLiteral("any") || key == QStringLiteral("all") || key == QStringLiteral("not")) {
            continue;
        }
        const QJsonValue value = it.value();
        bool matched = false;
        if (key == QStringLiteral("same_country")) {
            if (!own.valid || !dx.valid) return false;
            matched = !own.entity.dxcc.isEmpty() && own.entity.dxcc == dx.entity.dxcc;
            if (currentRttyContestProfile() && currentRttyContestProfile()->id == QStringLiteral("cq_ww_rtty"))
                matched = own.entity.primaryPrefix == dx.entity.primaryPrefix;
            if (matched != value.toBool()) return false;
            continue;
        }
        if (key == QStringLiteral("same_continent")) {
            if (!own.valid || !dx.valid) return false;
            matched = !own.entity.continent.isEmpty() && own.entity.continent == dx.entity.continent;
            if (matched != value.toBool()) return false;
            continue;
        }
        if (key == QStringLiteral("band_in")) {
            if (!inList(band.toUpper(), jsonList(value))) return false;
            continue;
        }
        if (key == QStringLiteral("own_primary_prefix_in") || key == QStringLiteral("not_own_primary_prefix_in")) {
            if (!own.valid) return false;
            matched = inList(own.entity.primaryPrefix.toUpper(), jsonList(value));
            if ((key.startsWith(QStringLiteral("not_")) ? matched : !matched)) return false;
            continue;
        }
        if (key == QStringLiteral("dx_primary_prefix_in") || key == QStringLiteral("not_dx_primary_prefix_in")) {
            if (call.endsWith(QStringLiteral("/MM")) && currentRttyContestProfile() && currentRttyContestProfile()->id == QStringLiteral("cq_ww_rtty")) return false;
            if (!dx.valid) return false;
            matched = inList(dx.entity.primaryPrefix.toUpper(), jsonList(value));
            if ((key.startsWith(QStringLiteral("not_")) ? matched : !matched)) return false;
            continue;
        }
        if (key == QStringLiteral("own_continent_in")) {
            if (!own.valid || !inList(own.entity.continent.toUpper(), jsonList(value))) return false;
            continue;
        }
        if (key == QStringLiteral("dx_continent_in")) {
            if (!dx.valid || !inList(dx.entity.continent.toUpper(), jsonList(value))) return false;
            continue;
        }
        if (key == QStringLiteral("own_country_name_regex") || key == QStringLiteral("not_own_country_name_regex")) {
            if (!own.valid) return false;
            matched = regexCondition(value.toString(), own.entity.name);
            if ((key.startsWith(QStringLiteral("not_")) ? matched : !matched)) return false;
            continue;
        }
        if (key == QStringLiteral("dx_country_name_regex") || key == QStringLiteral("not_dx_country_name_regex")) {
            if (!dx.valid) return false;
            matched = regexCondition(value.toString(), dx.entity.name);
            if ((key.startsWith(QStringLiteral("not_")) ? matched : !matched)) return false;
            continue;
        }
        if (key == QStringLiteral("own_call_regex") || key == QStringLiteral("not_own_call_regex")) {
            const QString ownCall = AdifLogbook::normalizeCallsign(stationCallsign());
            if (ownCall.isEmpty()) return false;
            matched = regexCondition(value.toString(), ownCall);
            if ((key.startsWith(QStringLiteral("not_")) ? matched : !matched)) return false;
            continue;
        }
        if (key == QStringLiteral("dx_call_regex") || key == QStringLiteral("not_dx_call_regex")) {
            if (call.isEmpty()) return false;
            matched = regexCondition(value.toString(), call);
            if ((key.startsWith(QStringLiteral("not_")) ? matched : !matched)) return false;
            continue;
        }
        if (key == QStringLiteral("field_equals_own")) {
            const RttyContestProfile *profile = currentRttyContestProfile();
            if (profile == nullptr) return false;
            const QString fieldId = value.toString().trimmed().toUpper();
            QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
            const QString ownValue = settings.value(contestSettingsRoot() + QStringLiteral("/station/%1/%2").arg(profile->id, fieldId)).toString().trimmed().toUpper();
            QString dxValue;
            if (entry != nullptr) {
                dxValue = entry->adifFields.value(contestFieldAdifKey(QStringLiteral("RX"), fieldId)).trimmed().toUpper();
            } else if (m_rttyContestReceivedFieldEdits.contains(fieldId) && m_rttyContestReceivedFieldEdits.value(fieldId) != nullptr) {
                dxValue = m_rttyContestReceivedFieldEdits.value(fieldId)->text().trimmed().toUpper();
            }
            if (ownValue.isEmpty() || dxValue.isEmpty() || ownValue != dxValue) return false;
            continue;
        }
        if (key == QStringLiteral("field_own_regex") || key == QStringLiteral("field_rx_regex")) {
            const RttyContestProfile *profile = currentRttyContestProfile();
            if (profile == nullptr || !value.isObject()) return false;
            const QJsonObject spec = value.toObject();
            const QString fieldId = spec.value(QStringLiteral("id")).toString().trimmed().toUpper();
            const QString pattern = spec.value(QStringLiteral("pattern")).toString();
            if (fieldId.isEmpty() || pattern.isEmpty()) return false;

            QString fieldValue;
            if (key == QStringLiteral("field_own_regex")) {
                // The rule file owns the meaning of this station setting. C++ only
                // provides a generic predicate so future contest rule changes can
                // be reloaded without rebuilding MultiModeModem.
                QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
                fieldValue = settings.value(contestSettingsRoot() + QStringLiteral("/station/%1/%2")
                                                 .arg(profile->id, fieldId))
                                 .toString()
                                 .trimmed()
                                 .toUpper();
            } else if (entry != nullptr) {
                fieldValue = entry->adifFields.value(contestFieldAdifKey(QStringLiteral("RX"), fieldId))
                                 .trimmed()
                                 .toUpper();
                if (fieldValue.isEmpty() && fieldId == QStringLiteral("SERIAL")) {
                    fieldValue = entry->adifFields.value(QStringLiteral("SRX")).trimmed().toUpper();
                }
                if (fieldValue.isEmpty() && fieldId == QStringLiteral("GRID")) {
                    fieldValue = entry->grid.trimmed().toUpper();
                }
            } else if (m_rttyContestReceivedFieldEdits.contains(fieldId) &&
                       m_rttyContestReceivedFieldEdits.value(fieldId) != nullptr) {
                fieldValue = m_rttyContestReceivedFieldEdits.value(fieldId)->text().trimmed().toUpper();
            }
            if (!regexCondition(pattern, fieldValue)) return false;
            continue;
        }
        // Unknown condition keys invalidate the rule rather than silently
        // broadening it. A future contest-rules update therefore fails safe.
        return false;
    }
    return true;
}

int MainWindow::nextRttyContestSerialFromLog(const RttyContestProfile &profile) const
{
    int maxSerial = profile.serialStart - 1;
    for (const LogbookEntry &entry : m_logbook.records()) {
        const QString ruleId = entry.adifFields.value(contestAdifRuleKey()).trimmed().toLower();
        const QString contestId = entry.adifFields.value(QStringLiteral("CONTEST_ID")).trimmed().toUpper();
        const QString sessionId = entry.adifFields.value(contestAdifSessionKey()).trimmed();
        if (ruleId != profile.id && (profile.cabrilloId.isEmpty() || contestId != profile.cabrilloId)) {
            continue;
        }
        if (!m_rttyContestActiveSessionId.isEmpty() && sessionId != m_rttyContestActiveSessionId) {
            continue;
        }
        bool ok = false;
        int serial = entry.adifFields.value(QStringLiteral("STX")).toInt(&ok);
        if (!ok) {
            serial = entry.adifFields.value(contestFieldAdifKey(QStringLiteral("TX"), QStringLiteral("SERIAL"))).toInt(&ok);
        }
        if (ok) {
            maxSerial = qMax(maxSerial, serial);
        }
    }
    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    const int persisted = settings.value(contestSettingsRoot() + QStringLiteral("/serial/%1").arg(profile.id), 0).toInt();
    return qMax(qMax(profile.serialStart, maxSerial + 1), persisted);
}

QString MainWindow::rttyContestFieldValue(const RttyContestFieldRule &field, bool sent) const
{
    const RttyContestProfile *profile = currentRttyContestProfile();
    if (profile == nullptr) {
        return QString();
    }
    const QString dxCall = contestQsoForm() != nullptr && contestQsoForm()->callsign != nullptr
                               ? contestQsoForm()->callsign->text().trimmed().toUpper()
                               : QString();
    if (!rttyContestConditionMatches(field.when, nullptr, dxCall)) {
        return QString();
    }

    const QString source = field.source.trimmed();
    if (sent) {
        if (source.compare(QStringLiteral("rst_sent"), Qt::CaseInsensitive) == 0) {
            return (contestQsoForm() != nullptr && contestQsoForm()->rstSent != nullptr) ? contestQsoForm()->rstSent->text().trimmed().toUpper() : QStringLiteral("599");
        }
        if (source.compare(QStringLiteral("serial"), Qt::CaseInsensitive) == 0) {
            const int value = m_spinRttyContestSerial != nullptr ? m_spinRttyContestSerial->value() : profile->serialStart;
            return QStringLiteral("%1").arg(value, profile->serialWidth, 10, QLatin1Char('0'));
        }
        if (source.compare(QStringLiteral("my_name"), Qt::CaseInsensitive) == 0) return m_settings.textMyName.trimmed().toUpper();
        if (source.compare(QStringLiteral("my_grid4"), Qt::CaseInsensitive) == 0) return stationLocator().left(4);
        if (source.compare(QStringLiteral("my_call"), Qt::CaseInsensitive) == 0) return stationCallsign();
        if (source.compare(QStringLiteral("dx_call"), Qt::CaseInsensitive) == 0) return dxCall;
        if (source.compare(QStringLiteral("utc_hhmm"), Qt::CaseInsensitive) == 0) return QDateTime::currentDateTimeUtc().toString(QStringLiteral("hhmm"));
        if (source.compare(QStringLiteral("my_cq_zone"), Qt::CaseInsensitive) == 0) {
            const auto own = CtyCountryFile::instance().lookupCallsign(stationCallsign());
            return own.valid && own.entity.cqZone > 0 ? QString::number(own.entity.cqZone) : QString();
        }
        if (source.startsWith(QStringLiteral("station_setting:"), Qt::CaseInsensitive)) {
            const QString key = source.section(QLatin1Char(':'), 1).trimmed().toUpper();
            QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
            return settings.value(contestSettingsRoot() + QStringLiteral("/station/%1/%2").arg(profile->id, key)).toString().trimmed().toUpper();
        }
        if (m_rttyContestSentFieldEdits.contains(field.id) && m_rttyContestSentFieldEdits.value(field.id) != nullptr) {
            return m_rttyContestSentFieldEdits.value(field.id)->text().trimmed().toUpper();
        }
        return QString();
    }

    if (field.type == QStringLiteral("call")) return dxCall;
    if (field.type == QStringLiteral("rst")) return (contestQsoForm() != nullptr && contestQsoForm()->rstReceived != nullptr) ? contestQsoForm()->rstReceived->text().trimmed().toUpper() : QString();
    if (field.type == QStringLiteral("locator")) return (contestQsoForm() != nullptr && contestQsoForm()->grid != nullptr) ? contestQsoForm()->grid->text().trimmed().toUpper() : QString();
    if (m_rttyContestReceivedFieldEdits.contains(field.id) && m_rttyContestReceivedFieldEdits.value(field.id) != nullptr) {
        return m_rttyContestReceivedFieldEdits.value(field.id)->text().trimmed().toUpper();
    }
    return QString();
}

QString MainWindow::rttyContestExchange(bool sent) const
{
    const RttyContestProfile *profile = currentRttyContestProfile();
    if (profile == nullptr) {
        return QString();
    }
    QStringList parts;
    const QList<RttyContestFieldRule> &fields = sent ? profile->sentFields : profile->receivedFields;
    for (const RttyContestFieldRule &field : fields) {
        const QString value = rttyContestFieldValue(field, sent);
        if (!value.isEmpty()) {
            parts.push_back(value);
        }
    }
    return parts.join(QLatin1Char(' '));
}

QString MainWindow::expandRttyContestTemplate(const QString &source) const
{
    QString expanded = expandTextTemplate(source);
    auto replace = [&expanded](const QString &token, const QString &value) {
        expanded.replace(QStringLiteral("{%1}").arg(token), value, Qt::CaseInsensitive);
    };
    const RttyContestProfile *profile = currentRttyContestProfile();
    if (profile == nullptr) {
        return expanded;
    }
    replace(QStringLiteral("EXCHANGE_SENT"), rttyContestExchange(true));
    replace(QStringLiteral("EXCHANGE_RX"), rttyContestExchange(false));
    replace(QStringLiteral("SERIAL"), profile->serialEnabled ? rttyContestFieldValue(RttyContestFieldRule{QStringLiteral("SERIAL"), QString(), QString(), QStringLiteral("serial"), QString(), true, QJsonObject()}, true) : QString());
    replace(QStringLiteral("SERIAL_RX"), m_rttyContestReceivedFieldEdits.contains(QStringLiteral("SERIAL")) ? m_rttyContestReceivedFieldEdits.value(QStringLiteral("SERIAL"))->text().trimmed().toUpper() : QString());
    replace(QStringLiteral("GRID"), contestQsoForm() != nullptr && contestQsoForm()->grid != nullptr ? contestQsoForm()->grid->text().trimmed().toUpper() : QString());
    for (const RttyContestFieldRule &field : profile->sentFields) {
        replace(field.id, rttyContestFieldValue(field, true));
    }
    for (const RttyContestFieldRule &field : profile->receivedFields) {
        replace(field.id + QStringLiteral("_RX"), rttyContestFieldValue(field, false));
    }
    return expanded;
}

bool MainWindow::fillRttyContestFieldFromClick(QPlainTextEdit *terminal, int clickPos, const QString &text)
{
    const RttyContestProfile *profile = currentRttyContestProfile();
    const bool validTerminal = contestContextIsCw()
                                   ? (terminal == m_txtCwRx || terminal == m_txtCwRxB)
                                   : (terminal == m_txtRttyRx);
    if (!validTerminal || profile == nullptr || m_chkRttyContestMode == nullptr || !m_chkRttyContestMode->isChecked()) {
        return false;
    }
    const QRegularExpression tokenRe(QStringLiteral("[A-Z0-9+\\-]{1,16}"), QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatchIterator it = tokenRe.globalMatch(text.toUpper());
    QString token;
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        if (clickPos >= match.capturedStart() && clickPos < match.capturedEnd()) {
            token = rttyContestCleanToken(match.captured(0));
            break;
        }
    }
    if (token.isEmpty()) return false;

    auto matchesField = [&](const RttyContestFieldRule &field) {
        if (!field.regex.isEmpty()) return rttyContestRegexMatches(field.regex, token);
        if (field.type == QStringLiteral("locator")) return kRegexContestLocator.match(token).hasMatch();
        if (field.type == QStringLiteral("rst")) return kRegexContestRst.match(token).hasMatch();
        if (field.type == QStringLiteral("serial")) return kRegexContestSerial.match(token).hasMatch();
        if (field.type == QStringLiteral("zone")) return kRegexContestZone.match(token).hasMatch();
        if (field.type == QStringLiteral("year")) return kRegexContestYear.match(token).hasMatch();
        if (field.type == QStringLiteral("time")) return kRegexContestTime.match(token).hasMatch();
        if (field.type == QStringLiteral("age")) return kRegexContestAge.match(token).hasMatch();
        if (field.type == QStringLiteral("name")) return kRegexContestName.match(token).hasMatch();
        return false;
    };

    for (const RttyContestFieldRule &field : profile->receivedFields) {
        if (!matchesField(field)) continue;
        if (field.type == QStringLiteral("rst") && contestQsoForm()->rstReceived != nullptr) {
            contestQsoForm()->rstReceived->setText(token);
        } else if (field.type == QStringLiteral("locator") && contestQsoForm()->grid != nullptr) {
            contestQsoForm()->grid->setText(token);
        } else if (m_rttyContestReceivedFieldEdits.contains(field.id) && m_rttyContestReceivedFieldEdits.value(field.id) != nullptr) {
            m_rttyContestReceivedFieldEdits.value(field.id)->setText(token);
        } else {
            continue;
        }
        appendLog(QStringLiteral("%1 contest field autofill: %2=%3").arg(contestModeForLog(), field.id, token));
        return true;
    }
    return false;
}

void MainWindow::ensureRttyContestSession(bool forceNew)
{
    const RttyContestProfile *profile = currentRttyContestProfile();
    if (profile == nullptr) {
        m_rttyContestActiveSessionId.clear();
        m_rttyContestActiveSessionStartedUtc = QDateTime();
        if (m_lblRttyContestSessionStatus != nullptr) m_lblRttyContestSessionStatus->clear();
        return;
    }
    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    const QString base = contestSettingsRoot() + QStringLiteral("/session/%1/").arg(profile->id);
    QString id = settings.value(base + QStringLiteral("id")).toString().trimmed();
    QDateTime started = QDateTime::fromString(settings.value(base + QStringLiteral("startedUtc")).toString(), Qt::ISODate);
    const auto now = QDateTime::currentDateTimeUtc();
    const bool newEdition = profile->id == QStringLiteral("cq_ww_rtty") &&
        (started.date().year() != now.date().year() || CqWwRtty::inPeriod(started) != CqWwRtty::inPeriod(now));
    if (forceNew || newEdition || id.isEmpty() || !started.isValid()) {
        id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        started = QDateTime::currentDateTimeUtc();
        settings.setValue(base + QStringLiteral("id"), id);
        settings.setValue(base + QStringLiteral("startedUtc"), started.toUTC().toString(Qt::ISODate));
        settings.setValue(contestSettingsRoot() + QStringLiteral("/serial/%1").arg(profile->id), profile->serialStart);
        if (m_spinRttyContestSerial != nullptr && profile->serialEnabled) {
            const QSignalBlocker blocker(m_spinRttyContestSerial);
            m_spinRttyContestSerial->setValue(profile->serialStart);
        }
        appendLog(QStringLiteral("%1 contest session started: %2 (%3)").arg(contestModeForLog(), profile->id, id.left(8)));
    }
    m_rttyContestActiveSessionId = id;
    m_rttyContestActiveSessionStartedUtc = started.toUTC();
    if (m_lblRttyContestSessionStatus != nullptr) {
        m_lblRttyContestSessionStatus->setText(uiText("rtty_contest_session_started", "Contest session: %1 UTC")
                                                   .arg(m_rttyContestActiveSessionStartedUtc.toString(QStringLiteral("yyyy-MM-dd HH:mm"))));
    }
}

void MainWindow::refreshRttyContestScore()
{
    if (m_lblRttyContestSessionQsoCount == nullptr || m_lblRttyContestQsoCount == nullptr || m_lblRttyContestMultiplierCount == nullptr ||
        m_lblRttyContestPoints == nullptr || m_lblRttyContestTotal == nullptr) {
        return;
    }
    const RttyContestProfile *profile = currentRttyContestProfile();
    if (profile == nullptr) {
        m_lblRttyContestQsoCount->setText(QStringLiteral("0"));
        m_lblRttyContestMultiplierCount->setText(QStringLiteral("0"));
        m_lblRttyContestPoints->setText(QStringLiteral("0"));
        m_lblRttyContestTotal->setText(QStringLiteral("0"));
        return;
    }

    QVector<LogbookEntry> entries;
    for (const LogbookEntry &entry : m_logbook.records()) {
        if (entry.mode.compare(contestModeForLog(), Qt::CaseInsensitive) != 0) continue;
        const QString ruleId = entry.adifFields.value(contestAdifRuleKey()).trimmed().toLower();
        const QString contestId = entry.adifFields.value(QStringLiteral("CONTEST_ID")).trimmed().toUpper();
        const QString sessionId = entry.adifFields.value(contestAdifSessionKey()).trimmed();
        const bool sameProfile = ruleId == profile->id || (!profile->cabrilloId.isEmpty() && contestId == profile->cabrilloId);
        if (sameProfile && !m_rttyContestActiveSessionId.isEmpty() && sessionId == m_rttyContestActiveSessionId) {
            entries.push_back(entry);
        }
    }
    std::sort(entries.begin(), entries.end(), [](const LogbookEntry &a, const LogbookEntry &b) { return a.utc < b.utc; });
    m_rttyContestSessionQsoCount = entries.size();
    m_lblRttyContestSessionQsoCount->setText(QString::number(m_rttyContestSessionQsoCount));

    QSet<QString> dupes;
    QSet<QString> multKeys;
    QSet<QString> continentKeys;
    qint64 points = 0;
    int validQso = 0;
    bool scoreScopeComplete = true;

    if (profile->id == QStringLiteral("cq_ww_rtty")) {
        const auto score = CqWwRtty::score(entries, m_rttyContestActiveSessionStartedUtc.date().year());
        validQso = score.qsos;
        points = score.points;
        multKeys = score.multipliers;
    } else for (const LogbookEntry &entry : entries) {
        if (!profile->bands.isEmpty() && !profile->bands.contains(entry.band.toLower())) continue;
        bool exchangeValid = true;
        for (const auto &field : profile->receivedFields) {
            if (!rttyContestConditionMatches(field.when, &entry, entry.callsign)) continue;
            const QString value = field.type == QStringLiteral("rst") ? entry.rstReceived :
                field.type == QStringLiteral("call") ? entry.callsign :
                field.type == QStringLiteral("locator") ? entry.grid : entry.adifFields.value(contestFieldAdifKey(QStringLiteral("RX"), field.id));
            if ((field.required && value.isEmpty()) || (!value.isEmpty() && !field.regex.isEmpty() && !QRegularExpression(field.regex, QRegularExpression::CaseInsensitiveOption).match(value).hasMatch())) exchangeValid = false;
        }
        if (!exchangeValid) continue;
        if (profile->id == QStringLiteral("cq_ww_rtty") &&
            (!CqWwRtty::validate(entry).isEmpty() || !CqWwRtty::inPeriod(entry.utc) ||
             entry.utc.toUTC().date().year() != m_rttyContestActiveSessionStartedUtc.date().year())) continue;
        QString dupeKey = AdifLogbook::normalizeCallsign(entry.callsign);
        const QString periodId = rttyContestPeriodId(*profile, entry.utc);
        if (profile->dupeScope == QStringLiteral("band")) {
            dupeKey += QStringLiteral("|") + entry.band.toLower();
        } else if (profile->dupeScope == QStringLiteral("period")) {
            if (periodId.isEmpty()) {
                scoreScopeComplete = false;
                continue;
            }
            dupeKey += QStringLiteral("|") + periodId;
        } else if (profile->dupeScope == QStringLiteral("band_period")) {
            if (periodId.isEmpty()) {
                scoreScopeComplete = false;
                continue;
            }
            dupeKey += QStringLiteral("|") + entry.band.toLower() + QStringLiteral("|") + periodId;
        }
        if (dupes.contains(dupeKey)) continue;
        dupes.insert(dupeKey);
        ++validQso;

        int qsoPoints = 0;
        for (const QJsonObject &rule : profile->scoring.qsoPointRules) {
            if (!rttyContestConditionMatches(rule.value(QStringLiteral("when")).toObject(), &entry, entry.callsign)) continue;
            if (rule.value(QStringLiteral("method")).toString() == QStringLiteral("distance_km")) {
                const QString homeGrid = stationLocator();
                const QString dxGrid = !entry.grid.isEmpty() ? entry.grid : entry.adifFields.value(contestFieldAdifKey(QStringLiteral("RX"), QStringLiteral("GRID")));
                const int sameGridPoints = rule.value(QStringLiteral("same_grid_points")).toInt(100);
                if (homeGrid.left(4).compare(dxGrid.left(4), Qt::CaseInsensitive) == 0 && !homeGrid.isEmpty() && !dxGrid.isEmpty()) {
                    qsoPoints = sameGridPoints;
                } else {
                    QPointF a, b;
                    if (ft8MaidenheadToLonLat(homeGrid, &a) && ft8MaidenheadToLonLat(dxGrid, &b)) {
                        const double factor = rule.value(QStringLiteral("band_factors")).toObject().value(entry.band.toLower()).toDouble(1.0);
                        qsoPoints = qMax(1, static_cast<int>(qRound(ft8DistanceKm(a, b) * factor)));
                    }
                }
            } else {
                qsoPoints = rule.value(QStringLiteral("points")).toInt(0);
            }
            break;
        }
        if (profile->id == QStringLiteral("cq_ww_rtty")) qsoPoints = CqWwRtty::points(entry);
        points += qsoPoints;

        const auto dx = CtyCountryFile::instance().lookupCallsign(entry.callsign);
        for (const RttyContestMultiplierRule &mult : profile->scoring.multipliers) {
            if (!rttyContestConditionMatches(mult.when, &entry, entry.callsign)) continue;
            QString value;
            if (mult.source == QStringLiteral("contest_country") && dx.valid && !entry.callsign.endsWith(QStringLiteral("/MM"))) value = dx.entity.primaryPrefix;
            else if (mult.source == QStringLiteral("dxcc") && dx.valid) value = dx.entity.dxcc;
            else if (mult.source == QStringLiteral("continent") && dx.valid) value = dx.entity.continent;
            else if (mult.source == QStringLiteral("cq_zone") && dx.valid && dx.entity.cqZone > 0) value = QString::number(dx.entity.cqZone);
            else if (mult.source == QStringLiteral("call")) value = AdifLogbook::normalizeCallsign(entry.callsign);
            else if (mult.source == QStringLiteral("call_area")) value = rttyContestCallArea(entry.callsign);
            else if (mult.source == QStringLiteral("wpx_prefix")) value = rttyContestWpxPrefix(entry.callsign);
            else if (mult.source == QStringLiteral("call_regex_capture")) {
                const QString pattern = mult.options.value(QStringLiteral("pattern")).toString();
                const int group = qMax(0, mult.options.value(QStringLiteral("group")).toInt(1));
                const QRegularExpression re(pattern, QRegularExpression::CaseInsensitiveOption);
                const QRegularExpressionMatch match = re.match(AdifLogbook::normalizeCallsign(entry.callsign));
                if (re.isValid() && match.hasMatch() && group <= match.lastCapturedIndex()) {
                    value = match.captured(group).trimmed().toUpper();
                }
            }
            else if (mult.source.startsWith(QStringLiteral("field:"))) {
                const QString fieldId = mult.source.section(QLatin1Char(':'), 1).trimmed().toUpper();
                value = entry.adifFields.value(contestFieldAdifKey(QStringLiteral("RX"), fieldId)).trimmed().toUpper();
                if (value.isEmpty() && fieldId == QStringLiteral("SERIAL")) value = entry.adifFields.value(QStringLiteral("SRX")).trimmed().toUpper();
            } else if (mult.source == QStringLiteral("dxcc_or_call_area") && dx.valid) {
                QStringList callAreaPrefixes;
                for (const QJsonValue &item : mult.options.value(QStringLiteral("call_area_primary_prefixes")).toArray()) {
                    callAreaPrefixes.push_back(item.toString().trimmed().toUpper());
                }
                const bool useCallArea = callAreaPrefixes.contains(dx.entity.primaryPrefix.toUpper(), Qt::CaseInsensitive);
                value = useCallArea ? rttyContestCallArea(entry.callsign) : dx.entity.dxcc;
            }
            if (value.isEmpty()) continue;
            if (profile->id == QStringLiteral("cq_ww_rtty") && mult.source == QStringLiteral("field:CQZONE")) value = CqWwRtty::zoneKey(value);
            QString key = mult.id + QStringLiteral(":") + value.toUpper();
            if (mult.scope == QStringLiteral("band")) {
                key += QStringLiteral("@") + entry.band.toLower();
            } else if (mult.scope == QStringLiteral("period")) {
                if (periodId.isEmpty()) {
                    scoreScopeComplete = false;
                    continue;
                }
                key += QStringLiteral("#") + periodId;
            } else if (mult.scope == QStringLiteral("band_period")) {
                if (periodId.isEmpty()) {
                    scoreScopeComplete = false;
                    continue;
                }
                key += QStringLiteral("@") + entry.band.toLower() + QStringLiteral("#") + periodId;
            }
            QSet<QString> &bucket = mult.aggregate == QStringLiteral("continents") ? continentKeys : multKeys;
            if (!bucket.contains(key)) {
                int weight = 1;
                if (!mult.bandWeights.isEmpty()) {
                    weight = qMax(0, mult.bandWeights.value(entry.band.toLower()).toInt(1));
                }
                if (weight > 0) {
                    bucket.insert(key);
                    for (int i = 1; i < weight; ++i) {
                        bucket.insert(key + QStringLiteral("#%1").arg(i));
                    }
                }
            }
        }
    }

    const int multCount = multKeys.size();
    const int continentCount = continentKeys.size();
    QHash<QString, double> variables;
    variables.insert(QStringLiteral("QSO"), validQso);
    variables.insert(QStringLiteral("POINTS"), static_cast<double>(points));
    variables.insert(QStringLiteral("MULTS"), multCount);
    variables.insert(QStringLiteral("CONTINENTS"), continentCount);
    bool formulaOk = false;
    const double rawScore = RttyScoreExpression(profile->scoring.formula, variables).evaluate(&formulaOk);
    const qint64 total = formulaOk
                             ? qMax<qint64>(qint64{0}, static_cast<qint64>(std::llround(rawScore)))
                             : qint64{0};

    m_lblRttyContestQsoCount->setText(QString::number(validQso));
    m_lblRttyContestMultiplierCount->setText(continentCount > 0
                                                  ? QStringLiteral("%1 + %2C").arg(multCount).arg(continentCount)
                                                  : QString::number(multCount));
    m_lblRttyContestPoints->setText(QString::number(points));
    if (profile->scoring.supported && formulaOk && scoreScopeComplete) {
        m_lblRttyContestTotal->setText(QLocale().toString(total));
        m_lblRttyContestTotal->setToolTip(profile->scoring.note);
    } else {
        m_lblRttyContestTotal->setText(uiText("rtty_score_not_available", "N/A"));
        m_lblRttyContestTotal->setToolTip(profile->scoring.note.isEmpty()
                                              ? uiText("rtty_score_partial", "The score cannot be fully calculated with this rules profile.")
                                              : profile->scoring.note);
    }
}

void MainWindow::sendRttyContestMacro(int index)
{
    const QString mode = ui != nullptr && ui->cmbMode != nullptr ? ui->cmbMode->currentText() : QString();
    const bool contestTextMode = mode == RttyDecoder::modeName() || mode == CwDecoder::modeName();
    const RttyContestProfile *profile = currentRttyContestProfile();
    if (!contestTextMode || m_chkRttyContestMode == nullptr || !m_chkRttyContestMode->isChecked() || profile == nullptr) {
        return;
    }
    if (index < 0 || index >= profile->macros.size()) return;
    if (profile->id == QStringLiteral("cq_ww_rtty")) {
        for (const auto &field : profile->sentFields) {
            if (!rttyContestConditionMatches(field.when)) continue;
            const QString value = rttyContestFieldValue(field, true);
            if ((field.required && value.isEmpty()) || (!field.regex.isEmpty() && !rttyContestRegexMatches(field.regex, value))) {
                QMessageBox::warning(this, QStringLiteral("CQ WW RTTY"), uiText("contest_invalid_tx", "Check TX exchange: %1").arg(field.label));
                return;
            }
        }
    }
    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    const QString base = contestSettingsRoot() + QStringLiteral("/macroOverrides/%1/%2/").arg(profile->id).arg(index);
    const QString macroText = settings.value(base + QStringLiteral("text"), profile->macros.at(index).text).toString();
    startTextModeTx(expandRttyContestTemplate(macroText));
}
