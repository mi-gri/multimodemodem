// SPDX-License-Identifier: GPL-3.0-or-later
#include "JttyTransmitter.h"

#include <QColor>
#include <QPainter>
#include <algorithm>
#include <cmath>

namespace {
constexpr double kTwoPi = 6.283185307179586476925;
constexpr double kRamp = 0.125;           // rise and fall of a transmission, in symbols
constexpr double kAmplitude = 0.95;       // as the other digital modes of m³

// Share of the neighbouring tone at the distance s (symbols) from the edge between them: Gaussian filter with BT = 2.
double neighbourShare(double s)
{
    static const double scale = kTwoPi * std::sqrt(2.0 / std::log(2.0));
    return s >= 0.4 ? 0.0 : 0.5 * std::erfc(scale * s);
}
} // namespace

bool JttyTransmitter::Queue::append(const std::vector<M3Jtty::Frame> &frames)
{
    const std::lock_guard<std::mutex> lock(m_mutex);
    if (m_status.ended || m_frames.size() + frames.size() > std::size_t(kMaxQueuedFrames)) return false;
    m_frames.insert(m_frames.end(), frames.begin(), frames.end());
    return true;
}

void JttyTransmitter::Queue::close()
{
    const std::lock_guard<std::mutex> lock(m_mutex);
    m_status.open = false;
}

JttyTransmitter::Queue::Status JttyTransmitter::Queue::status() const
{
    const std::lock_guard<std::mutex> lock(m_mutex);
    Status s = m_status;
    s.queued = int(m_frames.size());
    return s;
}

bool JttyTransmitter::Queue::take(M3Jtty::Frame *frame)
{
    const std::lock_guard<std::mutex> lock(m_mutex);
    m_status.filler = false;
    const auto count = [this](M3Jtty::Frame f) {
        const M3Jtty::UnpackedFrame u = M3Jtty::unpackFrame(f);
        m_status.messageLength = u.lastOfMessage ? 0 : m_status.messageLength + int(u.text.size()) + (u.structured ? 1 : 0);
    };
    if (!m_frames.empty()) {
        *frame = m_frames.front();
        m_frames.pop_front();
        count(*frame);
        ++m_status.begun;
        m_fillerRun = 0;
        return true;
    }
    if (m_status.open && m_fillerRun >= kMaxFillerFrames) {
        m_status.open = false;   // from here on append() refuses text, so none can be lost
        m_status.idleLimit = true;
    }
    if (!m_status.open) { m_status.ended = true; return false; }
    *frame = M3Jtty::fillerFrame();
    if (m_status.messageLength >= kFillerEndsMessageAt) *frame |= 1;   // end of message: the next text starts a new one
    count(*frame);
    m_status.filler = true;
    ++m_fillerRun;
    return true;
}

void JttyTransmitter::Queue::setFinished()
{
    const std::lock_guard<std::mutex> lock(m_mutex);
    m_status.finished = m_status.ended = true;
    m_status.open = false;
    m_status.filler = false;
}

JttyTransmitter::JttyTransmitter(const std::vector<M3Jtty::Frame> &frames, bool open, int sampleRate, double txFrequencyHz)
    : m_sampleRate(sampleRate), m_txFrequencyHz(txFrequencyHz)
{
    if (sampleRate < 8000 || !(lowEdgeHz(txFrequencyHz) >= 100.0) || highEdgeHz(txFrequencyHz) >= 0.45 * sampleRate)
        m_error = QStringLiteral("JTTY TX frequency outside the audio passband; TX was inhibited.");
    else if (frames.empty() && !open)
        m_error = QStringLiteral("Empty JTTY message.");
    else if (frames.size() > std::size_t(kMaxQueuedFrames))
        m_error = QStringLiteral("JTTY message too long.");
    if (!m_error.isEmpty()) {
        m_finished = true;
        m_queue->setFinished();
        return;
    }
    m_queue->m_frames.assign(frames.begin(), frames.end());
    m_queue->m_status.open = open;
}

double JttyTransmitter::lowEdgeHz(double hz) { return hz + 1.5 * M3Jtty::kToneSpacingHz - 0.5 * M3Jtty::kOccupiedBandwidthHz; }
double JttyTransmitter::highEdgeHz(double hz) { return hz + 1.5 * M3Jtty::kToneSpacingHz + 0.5 * M3Jtty::kOccupiedBandwidthHz; }

// Sets the tones around the symbol that begins. What follows the frame is decided at the start of its last symbol.
void JttyTransmitter::beginSymbol()
{
    if (!m_started) {
        M3Jtty::Frame frame = 0;
        if (!m_queue->take(&frame)) { m_finished = true; m_queue->setFinished(); return; }
        m_tones = M3Jtty::frameTones(frame);
        m_started = true;
        m_symbol = 0;
        m_previousTone = m_tones[0];
    } else {
        m_firstSymbol = false;
        m_previousTone = m_currentTone;
        if (++m_symbol == M3Jtty::kFrameSymbols) {
            if (!m_haveNext) { m_finished = true; m_queue->setFinished(); return; }
            m_tones = m_nextTones;
            m_haveNext = false;
            m_symbol = 0;
        }
    }
    m_currentTone = m_tones[std::size_t(m_symbol)];
    if (m_symbol + 1 < M3Jtty::kFrameSymbols) {
        m_nextTone = m_tones[std::size_t(m_symbol + 1)];
        return;
    }
    M3Jtty::Frame frame = 0;
    m_haveNext = m_queue->take(&frame);
    if (m_haveNext) m_nextTones = M3Jtty::frameTones(frame);
    m_lastSymbol = !m_haveNext;
    m_nextTone = m_haveNext ? m_nextTones[0] : m_currentTone;
}

int JttyTransmitter::generate(float *output, int sampleCount)
{
    if (output == nullptr) return 0;
    const double step = M3Jtty::kBaud / m_sampleRate;
    int n = 0;
    for (; n < sampleCount && !m_finished; ++n) {
        if (!m_started || m_symbolPosition >= 1.0 - 0.5 * step) {
            if (m_started) m_symbolPosition -= 1.0;
            beginSymbol();
            if (m_finished) break;
        }
        const double x = m_symbolPosition;
        double gain = kAmplitude;
        if (m_firstSymbol && x < kRamp) gain *= 0.5 - 0.5 * std::cos(kTwoPi * x / (2.0 * kRamp));
        else if (m_lastSymbol && x > 1.0 - kRamp) gain *= 0.5 - 0.5 * std::cos(kTwoPi * (1.0 - x) / (2.0 * kRamp));
        output[n] = float(gain * std::sin(m_phase));
        m_symbolPosition += step;
        const double tone = m_currentTone + (m_previousTone - m_currentTone) * neighbourShare(m_symbolPosition) +
                            (m_nextTone - m_currentTone) * neighbourShare(1.0 - m_symbolPosition);
        m_phase += kTwoPi * (m_txFrequencyHz + tone * M3Jtty::kToneSpacingHz) / m_sampleRate;
        if (m_phase >= kTwoPi) m_phase -= kTwoPi;
    }
    return n;
}

int JttyTransmitter::sampleRate() const { return m_sampleRate; }
bool JttyTransmitter::isFinished() const { return m_finished; }

double JttyTransmitter::progress() const
{
    const Queue::Status s = m_queue->status();
    const int all = s.begun + s.queued;
    return s.finished ? 1.0 : all == 0 ? 0.0 : std::min(0.99, double(s.begun) / all);   // 1.0 = all sent
}

QImage JttyTransmitter::previewImage() const
{
    QImage image(480, 64, QImage::Format_RGB32);
    image.fill(QColor(20, 24, 32));
    QPainter painter(&image);
    painter.setPen(QColor(120, 220, 160));
    painter.drawText(image.rect().adjusted(8, 4, -8, -4), Qt::AlignLeft | Qt::AlignVCenter, description());
    return image;
}

QString JttyTransmitter::description() const { return QStringLiteral("JTTY TX (%1 Hz)").arg(qRound(m_txFrequencyHz)); }

bool JttyTransmitter::occupiedAudioRange(double *lowHz, double *highHz) const
{
    *lowHz = lowEdgeHz(m_txFrequencyHz);
    *highHz = highEdgeHz(m_txFrequencyHz);
    return true;
}

bool JttyTransmitter::lowLatencyTx() const { return true; }
int JttyTransmitter::trailingSilenceSamples() const { return 0; }
