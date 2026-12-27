// SPDX-License-Identifier: GPL-3.0-or-later
// JTTY of MainWindow: page, receiver, one terminal line per station, and transmitting while the text is typed.
#include "mainwindow.h"
#include "utils/QsoReport.h"
#include "ui_mainwindow.h"

#include "audio/AudioEngine.h"
#include "audio/BoundedAudioDispatcher.h"
#include "runtime/SessionDiagnostics.h"
#include "dsp/text/TextCallSpotter.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QShortcut>
#include <QSpinBox>
#include <QTextBlock>
#include <QThread>
#include <QVBoxLayout>
#include <cmath>

namespace {

constexpr int kToneMiddleHz = 47;              // from the lowest tone to the middle of the signal
constexpr int kChunkCharacters = 30;           // typed text handed over at once; the rest can still be changed
constexpr int kMessageCharacters = 45;         // then the message ends: other receivers show 80 characters, filler included
constexpr int kWordPauseMs = 1500;             // a last word without a space is sent after this pause
constexpr int kTickMs = 100;

// The JTTY alphabet has no accents: AE for Ä, SS for ß, E for É.
QString plainText(const QString &text)
{
    QString out;
    for (QChar c : text.toUpper()) {
        if (c == QChar(0x00C4)) out += QLatin1String("AE");
        else if (c == QChar(0x00D6) || c == QChar(0x00D8)) out += QLatin1String("OE");
        else if (c == QChar(0x00DC)) out += QLatin1String("UE");
        else if (c == QChar(0x00C6)) out += QLatin1String("AE");
        else if (c == QChar(0x00C5)) out += QLatin1String("AA");
        else if (c == QChar(0x00DF) || c == QChar(0x1E9E)) out += QLatin1String("SS");
        else if (c.isSpace()) out += QLatin1Char(' ');
        else out += c;
    }
    out = out.normalized(QString::NormalizationForm_D);
    out.removeIf([](QChar c) { return c.category() == QChar::Mark_NonSpacing; });
    return out;
}

// SNR of a received line ("19:31:07 1500  -5  DL1ABC DE K1XYZ") as a report ("-05"), if @p call is the station sending it.
QString reportFromLine(const QString &line, const QString &call)
{
    const QStringList words = line.toUpper().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    bool ok = false;
    const int snr = words.value(2).toInt(&ok);
    if (!ok || call.isEmpty() || words.value(0).count(QLatin1Char(':')) != 2) return QString();
    bool named = false, sender = false;
    for (int i = 3; i < words.size(); ++i) {
        if (words.at(i - 1) == QLatin1String("DE")) { named = true; sender = sender || words.at(i) == call; }
    }
    if (!named) sender = words.mid(3).contains(call);   // "CQ W9XYZ CQ"
    return sender ? M3QsoReport::format(snr) : QString();
}

// The report @p call sends to me in a received line ("... DO3BOX DE K1XYZ UR SNR -05"); empty without one.
QString reportToMe(const QString &line, const QString &call, const QString &myCall)
{
    if (myCall.isEmpty() || reportFromLine(line, call).isEmpty()) return QString();
    const QString text = line.toUpper().split(QLatin1Char(' '), Qt::SkipEmptyParts).mid(3).join(QLatin1Char(' '));
    return text.split(QLatin1Char(' ')).contains(myCall) ? M3QsoReport::inText(text) : QString();
}

// A new line at the end of the terminal.
QTextBlock newLine(QPlainTextEdit *terminal, const QString &start)
{
    QScrollBar *bar = terminal->verticalScrollBar();
    const bool atEnd = bar == nullptr || bar->value() >= bar->maximum() - 1;
    QTextCursor end(terminal->document());
    end.movePosition(QTextCursor::End);
    if (!end.block().text().isEmpty()) end.insertBlock();
    end.insertText(start);
    if (atEnd && bar != nullptr) bar->setValue(bar->maximum());
    return end.block();
}

} // namespace

void MainWindow::setupJttyPage()
{
    if (ui->stkModeSettings == nullptr) return;
    m_pageJttySettings = new QWidget(ui->stkModeSettings);
    auto *outer = new QVBoxLayout(m_pageJttySettings);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(8);
    installModeFrequencyGroup(QStringLiteral("JTTY"));

    auto *group = new QGroupBox(QStringLiteral("JTTY"), m_pageJttySettings);
    auto *grid = new QGridLayout(group);
    grid->setContentsMargins(8, 8, 8, 8);
    grid->setHorizontalSpacing(6);
    grid->setVerticalSpacing(6);
    const auto toneBox = [this, group](const QString &name, int hz, const QString &tip) {
        auto *box = new QSpinBox(group);
        box->setObjectName(name);
        box->setRange(200, 2900);
        box->setSingleStep(10);
        box->setSuffix(QStringLiteral(" Hz"));
        box->setValue(hz);
        box->setToolTip(tip);
        return box;
    };
    m_spinJttyToneHz = toneBox(QStringLiteral("jttyTone"), m_settings.jttyToneHz, uiText("jtty_tone_tip", "Lowest tone of the station you listen to most closely. All other JTTY signals in the passband are decoded as well. Left-click the waterfall or click a callsign in the received text to set it; your TX frequency stays."));
    m_spinJttyTxToneHz = toneBox(QStringLiteral("jttyTxTone"), m_settings.jttyTxToneHz, uiText("jtty_tx_tone_tip", "Lowest tone of your transmission. Right-click the waterfall to set it."));
    grid->addWidget(new QLabel(QStringLiteral("RX"), group), 0, 0);
    grid->addWidget(m_spinJttyToneHz, 0, 1);
    grid->addWidget(new QLabel(QStringLiteral("TX"), group), 1, 0);
    grid->addWidget(m_spinJttyTxToneHz, 1, 1);
    grid->setColumnStretch(1, 1);
    outer->addWidget(group);
    placeQsoFormInModePanel(outer, m_jttyQsoForm);
    outer->addStretch(1);
    ui->stkModeSettings->addWidget(m_pageJttySettings);

    // Under the text field: what is on air. The place is kept so that nothing moves when a transmission begins.
    if (m_btnJttySend != nullptr && m_btnJttySend->parentWidget() != nullptr) {
        m_lblJttyStatus = new QLabel(QStringLiteral(" "), m_btnJttySend->parentWidget());
        m_lblJttyStatus->setObjectName(QStringLiteral("jttyStatus"));
        m_lblJttyStatus->setWordWrap(true);
        if (auto *page = qobject_cast<QVBoxLayout *>(m_btnJttySend->parentWidget()->layout())) page->addWidget(m_lblJttyStatus);
    }

    for (QSpinBox *box : {m_spinJttyToneHz, m_spinJttyTxToneHz})
        connect(box, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) { applyJttySettings(); });
    connect(m_btnJttyClearRx, &QPushButton::clicked, this, &MainWindow::clearJttyRxText);
    connect(m_btnJttyClearTx, &QPushButton::clicked, m_txtJttyTx, &QPlainTextEdit::clear);
    connect(m_txtJttyTx, &QPlainTextEdit::textChanged, this, [this]() { m_jttyLastKey.start(); });
    connect(m_btnJttySend, &QPushButton::clicked, this, [this]() {
        if (m_jttyTxActive) endJttyTx();
        else startJttyTx(QString(), true);
    });
    for (int i = 0; i < m_jttyMacroButtons.size(); ++i)
        connect(m_jttyMacroButtons.at(i), &QPushButton::clicked, this, [this, i]() { sendTextMacro(i); });
    if (m_jttyQsoForm != nullptr) {
        // Another station: its report comes from its newest received line; the reports of the last one must not remain.
        connect(m_jttyQsoForm->callsign, &QLineEdit::textChanged, this, [this](const QString &text) {
            const QString call = text.trimmed().toUpper();
            const QString myCall = stationCallsign().trimmed().toUpper();
            QString sent, received;
            for (QTextBlock line = m_txtJttyRx->document()->lastBlock(); line.isValid() && call.size() >= 3; line = line.previous()) {
                if (sent.isEmpty()) sent = reportFromLine(line.text(), call);
                if (received.isEmpty()) received = reportToMe(line.text(), call, myCall);
                if (!sent.isEmpty() && !received.isEmpty()) break;
            }
            M3QsoReport::reset(m_jttyQsoForm->rstSent, sent);
            M3QsoReport::reset(m_jttyQsoForm->rstReceived, received);
        });
    }
    m_jttyTxTimer.setInterval(kTickMs);
    connect(&m_jttyTxTimer, &QTimer::timeout, this, &MainWindow::jttyTxTick);
    m_jttyLastKey.start();
    setupTextMacroShortcuts();

    m_jttyDecoder = new JttyDecoder();
    m_jttyThread = new QThread(this);
    m_jttyDecoder->moveToThread(m_jttyThread);
    auto *queue = new BoundedAudioDispatcher(256);   // several seconds: one busy window takes a moment
    queue->moveToThread(m_jttyThread);
    connect(m_jttyThread, &QThread::finished, queue, &QObject::deleteLater);
    connect(m_jttyThread, &QThread::finished, m_jttyDecoder, &QObject::deleteLater);
    connect(m_audioEngine, &AudioEngine::audioBlockReady, queue, [queue, decoder = m_jttyDecoder](const AudioBlock &block) {
        if (decoder->liveInputEnabled()) queue->enqueue(block);
    }, Qt::DirectConnection);
    connect(queue, &BoundedAudioDispatcher::blocksAvailable, m_jttyDecoder, [queue, decoder = m_jttyDecoder]() {
        int dropped = 0;
        const auto blocks = queue->takePending(32, &dropped);
        if (!decoder->liveInputEnabled()) return;
        if (dropped) {
            decoder->reset();
            emit decoder->statusChanged(QStringLiteral("JTTY audio queue overflow: %1 block(s) lost.").arg(dropped));
        }
        for (const auto &block : blocks) decoder->processAudioBlock(block);
    }, Qt::QueuedConnection);
    connect(m_jttyDecoder, &JttyDecoder::statusChanged, m_jttyDecoder, [](const QString &text) {
        SessionDiagnostics::instance().record("rx.status", {{"mode", "JTTY"}, {"message", text}});
    }, Qt::DirectConnection);
    connect(m_jttyDecoder, &JttyDecoder::statusChanged, this, [this](const QString &text) { appendLog(text); }, Qt::QueuedConnection);
    connect(m_jttyDecoder, &JttyDecoder::messageUpdated, this, &MainWindow::handleJttyMessage, Qt::QueuedConnection);
    m_jttyThread->start();
    applyJttySettings();
    refreshTextMacroButtons();
}

// The six macro buttons of the text modes by key; a disabled button (another transmission, WAV analysis) does nothing.
void MainWindow::setupTextMacroShortcuts()
{
    for (int i = 0; i < 6; ++i) {
        auto *key = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key(Qt::Key_F1 + i)), this);
        key->setAutoRepeat(false);
        connect(key, &QShortcut::activated, this, [this, i]() {
            const QString mode = ui->cmbMode->currentText();
            const QList<QPushButton *> buttons = mode == RttyDecoder::modeName() ? m_rttyMacroButtons
                : mode == Bpsk31Decoder::modeName() ? m_bpsk31MacroButtons : mode == MfskDecoder::modeName() ? m_mfskMacroButtons
                : mode == JttyDecoder::modeName() ? m_jttyMacroButtons : mode == CwDecoder::modeName() ? m_cwMacroButtons
                : mode == HellschreiberDecoder::modeName() ? m_hellMacroButtons : QList<QPushButton *>();
            if (QPushButton *button = buttons.value(i, nullptr)) button->click();
        });
    }
}

void MainWindow::applyJttySettings()
{
    if (m_spinJttyToneHz == nullptr || m_spinJttyTxToneHz == nullptr || m_jttyDecoder == nullptr) return;
    const int tone = m_spinJttyToneHz->value();
    const int txTone = m_spinJttyTxToneHz->value();
    QMetaObject::invokeMethod(m_jttyDecoder, [decoder = m_jttyDecoder, tone]() { decoder->setFocusHz(tone); }, Qt::QueuedConnection);
    if (m_settings.jttyToneHz != tone || m_settings.jttyTxToneHz != txTone) {
        m_settings.jttyToneHz = tone;
        m_settings.jttyTxToneHz = txTone;
        savePersistentSettings();
    }
    updateWaterfallMarkers();
    updateTxPreview();
}

int MainWindow::jttyCenterHz(bool tx) const
{
    const QSpinBox *box = tx ? m_spinJttyTxToneHz : m_spinJttyToneHz;
    return (box != nullptr ? box->value() : 1500) + kToneMiddleHz;
}

void MainWindow::jttySetCenterHz(int hz, bool tx)
{
    if (QSpinBox *box = tx ? m_spinJttyTxToneHz : m_spinJttyToneHz) box->setValue(hz - kToneMiddleHz);
}

// ---- receiving -------------------------------------------------------------------------------------------------------

void MainWindow::clearJttyRxText()
{
    m_jttyLines.clear();
    if (m_txtJttyRx != nullptr) m_txtJttyRx->clear();
}

void MainWindow::handleJttyMessage(const JttyMessage &m)
{
    if (m_txtJttyRx == nullptr || m_shutdownInProgress || m.text.isEmpty()) return;
    for (auto it = m_jttyLines.begin(); it != m_jttyLines.end();)
        it = m.latestUtcMs - it->latestUtcMs > 60000 ? m_jttyLines.erase(it) : std::next(it);

    auto line = m_jttyLines.find(m.id);
    if (line == m_jttyLines.end()) {
        JttyLine fresh;
        // A long transmission consists of several messages. The next one of the same station begins exactly one or two
        // frames after the last; anybody else would hit that moment and frequency only by chance.
        for (auto it = m_jttyLines.begin(); it != m_jttyLines.end(); ++it) {
            const double frames = double(m.startUtcMs - it->latestUtcMs) / (1000.0 * M3Jtty::kFrameSeconds);
            if (!it->ended || std::fabs(it->frequencyHz - m.frequencyHz) > 3.0 || frames < 0.9 || frames > 2.1 ||
                std::fabs(frames - std::round(frames)) * M3Jtty::kFrameSeconds > 0.03 || !it->block.isValid()) continue;
            fresh = *it;
            fresh.before = it->before + it->shown + QLatin1Char(' ');
            fresh.shown.clear();
            m_jttyLines.erase(it);
            break;
        }
        if (!fresh.block.isValid()) {
            fresh.block = newLine(m_txtJttyRx, QStringLiteral("%1 %2 %3  ")
                                                   .arg(QDateTime::fromMSecsSinceEpoch(m.startUtcMs).toUTC().toString(QStringLiteral("HH:mm:ss")))
                                                   .arg(qRound(m.frequencyHz), 4)
                                                   .arg(m.snrDb, 3));
        }
        line = m_jttyLines.insert(m.id, fresh);
    }
    line->frequencyHz = m.frequencyHz;
    line->latestUtcMs = m.latestUtcMs;
    line->ended = m.ended;

    if (line->block.isValid() && m.text != line->shown) {
        QScrollBar *bar = m_txtJttyRx->verticalScrollBar();
        const bool atEnd = bar == nullptr || bar->value() >= bar->maximum() - 1;
        QTextCursor cursor(line->block);
        cursor.movePosition(QTextCursor::EndOfBlock);
        QString added = m.text;
        if (m.text.startsWith(line->shown)) added = m.text.mid(line->shown.size());
        else cursor.movePosition(QTextCursor::Left, QTextCursor::KeepAnchor, int(line->shown.size()));
        if (line->shown.isEmpty() && !line->before.isEmpty()) added.prepend(QLatin1Char(' '));
        cursor.insertText(added);
        line->shown = m.text;
        if (atEnd && bar != nullptr) bar->setValue(bar->maximum());
        scheduleTerminalHighlight(m_txtJttyRx);
        if (m_jttyQsoForm != nullptr) {   // the station of my QSO: its SNR and the report it sends me
            const QString call = m_jttyQsoForm->callsign->text().trimmed().toUpper();
            M3QsoReport::offer(m_jttyQsoForm->rstSent, reportFromLine(line->block.text(), call));
        }
    }
    // Complete text only: "-1" may still become "-12".
    if (m.ended && m_jttyQsoForm != nullptr && line->block.isValid())
        M3QsoReport::offer(m_jttyQsoForm->rstReceived, reportToMe(line->block.text(), m_jttyQsoForm->callsign->text().trimmed().toUpper(),
                                                                  stationCallsign().trimmed().toUpper()));
    if (m.ended) {
        SessionDiagnostics::instance().record("rx.text", {{"mode", "JTTY"}, {"text", m.text}, {"frequency", m.frequencyHz}, {"snr", m.snrDb}});
        if (m_settings.pskReporterEnabled && !m_offlineAnalysisActive) {
            TextCallSpotter spotter;   // one station per message
            for (const QString &call : spotter.append(m.text + QLatin1Char(' ')))
                reportPskSpot(call, QString(), m.frequencyHz, JttyDecoder::modeName(), m.snrDb, true, false);
        }
    }
}

void MainWindow::jttyTuneToLine(const QTextBlock &line)
{
    if (m_jttyQsoForm != nullptr) {   // the same station clicked again: its SNR in this line
        M3QsoReport::offer(m_jttyQsoForm->rstSent, reportFromLine(line.text(), m_jttyQsoForm->callsign->text().trimmed().toUpper()));
    }
    if (m_spinJttyToneHz == nullptr || m_txRunning || m_txPreparationPending) return;
    const QStringList words = line.text().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    bool ok = false;
    const int hz = words.value(1).toInt(&ok);
    if (ok && words.value(0).count(QLatin1Char(':')) == 2) m_spinJttyToneHz->setValue(hz);
}

// ---- transmitting ----------------------------------------------------------------------------------------------------

// Hands text to the transmission, one piece per frame for the terminal and for text that has to be given back.
bool MainWindow::jttySend(const QString &text, bool endOfMessage, bool typed)
{
    const std::string plain = plainText(text).toStdString();
    const bool separate = m_jttyTxNeedsSpace;
    int length = m_jttyTxLength;
    if (m_jttyTxQueue) {
        const auto status = m_jttyTxQueue->status();
        length = status.messageLength + 5 * status.queued;
    }
    if (length + int(plain.size()) > kMessageCharacters) endOfMessage = true;
    const M3Jtty::PackedMessage packed = M3Jtty::packText(plain, endOfMessage, separate);
    if (!packed.ok) return packed.text.empty();   // nothing but spaces: done with it
    if (m_jttyTxQueue) {
        if (!m_jttyTxQueue->append(packed.frames)) return false;
    } else {
        m_jttyTxFrames.insert(m_jttyTxFrames.end(), packed.frames.begin(), packed.frames.end());
    }
    for (std::size_t i = 0; i < packed.starts.size(); ++i) {
        const std::size_t from = std::size_t(packed.starts[i]), to = i + 1 < packed.starts.size() ? std::size_t(packed.starts[i + 1]) : packed.text.size();
        JttyPiece piece;
        piece.text = QString::fromStdString(packed.text.substr(from, to - from));
        if (i + 1 == packed.starts.size()) piece.text += QLatin1Char(' ');
        piece.typed = typed;
        m_jttyTxPieces.append(piece);
    }
    m_jttyTxLength = endOfMessage ? 0 : length + 5 * int(packed.frames.size());
    const int lastPiece = int(packed.text.size()) - packed.starts.back();
    m_jttyTxNeedsSpace = !endOfMessage && lastPiece == 5 && !M3Jtty::unpackFrame(packed.frames.back()).structured;
    return true;
}

// Moves the next words from the text field to the transmission; @p all: everything, for the end.
void MainWindow::jttyTakeText(bool all)
{
    if (m_txtJttyTx == nullptr) return;
    for (;;) {
        const QString text = m_txtJttyTx->toPlainText();
        int from = 0;
        while (from < text.size() && text.at(from).isSpace()) ++from;
        if (from == text.size()) break;
        const int newLine = int(text.indexOf(QLatin1Char('\n'), from));
        const int lineEnd = newLine < 0 ? int(text.size()) : newLine;
        int to = lineEnd;
        if (lineEnd - from > kChunkCharacters) {
            const int space = int(text.lastIndexOf(QLatin1Char(' '), from + kChunkCharacters));
            to = space > from ? space : from + kChunkCharacters;
        } else if (newLine < 0 && !all && m_jttyLastKey.elapsed() < kWordPauseMs) {
            const int space = int(text.lastIndexOf(QLatin1Char(' ')));   // the last word is still being typed
            if (space <= from) return;
            to = space;
        }
        const bool wholeLine = to == lineEnd && newLine >= 0;
        const bool lastText = all && text.mid(to).trimmed().isEmpty();
        if (!jttySend(text.mid(from, to - from), wholeLine || lastText, true)) return;
        QTextCursor cursor(m_txtJttyTx->document());
        cursor.setPosition(0);
        cursor.setPosition(to < text.size() ? to + 1 : to, QTextCursor::KeepAnchor);
        if (to < text.size() && !text.at(to).isSpace()) { cursor.setPosition(0); cursor.setPosition(to, QTextCursor::KeepAnchor); }
        {
            const QSignalBlocker block(m_txtJttyTx);   // not a key of the operator
            cursor.removeSelectedText();
        }
        m_txtJttyTx->document()->clearUndoRedoStacks();   // undo must not bring back text that has been sent
        if (!all) break;
    }
}

bool MainWindow::startJttyTx(const QString &text, bool open)
{
    const auto addMacro = [this](const QString &macro) {
        bool any = false;
        for (const QString &raw : macro.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            QString line = raw.simplified();
            while (!line.isEmpty()) {   // at most 75 characters, cut between words
                int cut = int(line.size());
                if (cut > 75) { cut = int(line.lastIndexOf(QLatin1Char(' '), 75)); if (cut <= 0) cut = 75; }
                if (!jttySend(line.left(cut), true, false)) return any;
                any = true;
                line = line.mid(cut).trimmed();
            }
        }
        return any;
    };
    if (m_jttyTxActive) {   // a macro during the transmission joins the text
        if (text.trimmed().isEmpty() || (!m_txRunning && !m_txPreparationPending)) return false;
        const bool added = addMacro(text);
        if (!added) appendLog(QStringLiteral("JTTY: the transmission is ending, text not added."));
        return added;
    }
    if (m_txRunning || m_txPreparationPending) {
        appendLog(QStringLiteral("Text TX blocked: another TX is active."));
        return false;
    }
    if (m_offlineAnalysisActive) {
        appendLog(QStringLiteral("Text TX blocked: WAV analysis is active."));
        return false;
    }
    if (!ensureStationIdentityForTx(JttyDecoder::modeName())) return false;

    m_jttyTxFrames.clear();
    m_jttyTxQueue.reset();
    m_jttyTxPieces.clear();
    m_jttyTxShown = m_jttyTxLength = 0;
    m_jttyTxNeedsSpace = false;
    m_jttyTxOpen = open;
    if (!text.trimmed().isEmpty()) addMacro(text);
    if (open) {
        const QString typed = m_txtJttyTx != nullptr ? m_txtJttyTx->toPlainText().trimmed() : QString();
        // The first word is sent although no space follows it: the operator pressed the button.
        if (!typed.contains(QLatin1Char(' ')) && !typed.contains(QLatin1Char('\n')) && !typed.isEmpty() && typed.size() <= kChunkCharacters) {
            if (jttySend(typed, false, true)) { m_txtJttyTx->clear(); m_txtJttyTx->document()->clearUndoRedoStacks(); }
        } else {
            jttyTakeText(false);
        }
    }
    if (!open && m_jttyTxFrames.empty()) {
        appendLog(QStringLiteral("Text TX blocked: empty text."));
        return false;
    }
    m_jttyTxActive = true;
    startImageTx();
    if (!m_txRunning && !m_txPreparationPending) {
        jttyFinishTx();
        return false;
    }
    m_jttyTxTimer.start();
    updateTxControlState();
    return true;
}

void MainWindow::endJttyTx()
{
    if (!m_jttyTxActive || !m_jttyTxOpen) return;
    jttyTakeText(true);
    m_jttyTxOpen = false;
    if (!m_jttyTxQueue) {   // not on air yet: goes out as a finished text, or not at all
        if (m_jttyTxFrames.empty()) stopImageTx();
    } else {
        const auto status = m_jttyTxQueue->status();
        m_jttyTxQueue->close();
        if (status.queued == 0 && status.filler) stopImageTx();   // only filler: nothing to wait for
    }
    updateTxControlState();
}

void MainWindow::jttyTxTick()
{
    if (!m_jttyTxActive) { m_jttyTxTimer.stop(); return; }
    if (m_jttyTxQueue) {
        const auto status = m_jttyTxQueue->status();
        for (; m_jttyTxShown < status.begun && m_jttyTxShown < m_jttyTxPieces.size(); ++m_jttyTxShown) {
            // The TX line grows with the text on air; received lines may have been added below it meanwhile.
            JttyLine &tx = m_jttyLines[0];
            if (m_jttyTxShown == 0) {
                tx = JttyLine();
                tx.block = newLine(m_txtJttyRx, QStringLiteral("TX> "));
            }
            tx.latestUtcMs = QDateTime::currentMSecsSinceEpoch();
            const QString &piece = m_jttyTxPieces.at(m_jttyTxShown).text;
            if (tx.block.isValid()) {
                QTextCursor cursor(tx.block);
                cursor.movePosition(QTextCursor::EndOfBlock);
                cursor.insertText(piece);
            }
            SessionDiagnostics::instance().record("tx.text", {{"mode", "JTTY"}, {"text", piece}});
        }
        if (status.idleLimit && m_jttyTxOpen) {
            m_jttyTxOpen = false;
            appendLog(uiText("jtty_idle_log", "JTTY: nothing typed for a minute; transmission ended."), M3::LogLevel::Safety);
        }
        if (m_jttyTxOpen && status.queued == 0) jttyTakeText(false);
    }
    if (!m_txRunning && !m_txPreparationPending) jttyFinishTx();
    else updateJttyTxControls(true);
}

void MainWindow::jttyFinishTx()
{
    m_jttyTxTimer.stop();
    m_jttyTxActive = m_jttyTxOpen = false;
    m_jttyTxQueue.reset();
    m_jttyTxFrames.clear();
    m_jttyLines.remove(0);
    // Stop, a refused PTT or an audio error: typed text that did not go out is back in front of the rest.
    QString unsent;
    for (int i = m_jttyTxShown; i < m_jttyTxPieces.size(); ++i) if (m_jttyTxPieces.at(i).typed) unsent += m_jttyTxPieces.at(i).text;
    m_jttyTxPieces.clear();
    m_jttyTxShown = 0;
    if (!unsent.trimmed().isEmpty() && m_txtJttyTx != nullptr) {
        QTextCursor cursor(m_txtJttyTx->document());
        cursor.insertText(unsent.trimmed() + (m_txtJttyTx->toPlainText().isEmpty() ? QString() : QStringLiteral(" ")));
    }
    updateTxControlState();
}

void MainWindow::updateJttyTxControls(bool txBusy)
{
    if (m_btnJttySend == nullptr) return;
    const bool mode = ui->cmbMode->currentText() == JttyDecoder::modeName();
    const bool ending = m_jttyTxActive && !m_jttyTxOpen;
    const QString text = m_jttyTxActive ? QStringLiteral("RX") : QString::fromUtf8("➤");
    const QString tip = m_jttyTxActive ? uiText("jtty_end_tip", "Send the rest of the text, then receive again. Stop ends the transmission at once.")
                                       : uiText("jtty_send_tip", "Go on air. What you type is sent word by word; the RX button ends the transmission. Text that has not been sent yet can still be changed.");
    if (m_btnJttySend->text() != text) m_btnJttySend->setText(text);
    if (m_btnJttySend->toolTip() != tip) m_btnJttySend->setToolTip(tip);
    m_btnJttySend->setEnabled(mode && !m_offlineAnalysisActive && !ending && (!txBusy || m_jttyTxActive));
    for (QPushButton *button : m_jttyMacroButtons) button->setEnabled(mode && !m_offlineAnalysisActive && (!txBusy || m_jttyTxActive));
    if (m_lblJttyStatus != nullptr) {
        QString state = QStringLiteral(" ");
        if (ending) state = uiText("jtty_state_end", "On air: sending the rest of the text, then RX.");
        else if (m_jttyTxActive && m_jttyTxQueue && m_jttyTxQueue->status().filler) state = uiText("jtty_state_wait", "On air: waiting for text. Without text the transmission ends after a minute.");
        else if (m_jttyTxActive) state = uiText("jtty_state_text", "On air: sending text.");
        if (m_lblJttyStatus->text() != state) m_lblJttyStatus->setText(state);
    }
}
