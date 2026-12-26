// SPDX-License-Identifier: GPL-3.0-or-later
#include "Js8Transmitter.h"

#include "../Js8Ldpc.h"

#include <QColor>
#include <QPainter>
#include <QtGlobal>

#include <algorithm>
#include <cmath>

// M_PI is not defined by MinGW with -std=c++17 (no GNU extensions).
namespace { constexpr double kJs8Pi = 3.14159265358979323846; }

namespace {
constexpr double kTwoPi = 6.283185307179586476925286766559;
}

Js8Transmitter::Js8Transmitter(const QVector<Js8Message::Frame> &frames, Js8Mode::Submode submode,
                               int sampleRate, double txFrequencyHz, std::function<bool()> cancelled)
    : m_frames(frames),
      m_submode(submode),
      m_sampleRate(qBound(8000, sampleRate, 96000)),
      m_txFrequencyHz(txFrequencyHz)
{
    m_text = Js8Message::preview(m_frames, m_submode);
    m_live->sampleRate = m_sampleRate;
    m_live->submode = m_submode;
    m_live->txFrequencyHz = m_txFrequencyHz;
    m_live->frames = m_frames;
    buildWaveform(cancelled);
}

QVector<int> Js8Transmitter::tones(const Js8Message::Frame &frame, Js8Mode::Submode submode)
{
    Js8Ldpc::Message bits{};
    if (!Js8Ldpc::packFrame(frame.frame, frame.bits & 7, &bits)) return {};
    const Js8Ldpc::Codeword cw = Js8Ldpc::encode(bits);
    const Js8Mode::Costas costas = Js8Mode::costas(Js8Mode::parameters(submode).costas);
    QVector<int> t(Js8Mode::kSymbols, 0);
    for (int k = 0; k < 7; ++k) {
        t[k] = costas[0][size_t(k)];
        t[36 + k] = costas[1][size_t(k)];
        t[72 + k] = costas[2][size_t(k)];
    }
    int pos = 7;
    for (int j = 0; j < Js8Mode::kDataSymbols; ++j) {
        if (j == 29) pos += 7;
        t[pos++] = cw[size_t(3 * j)] * 4 + cw[size_t(3 * j + 1)] * 2 + cw[size_t(3 * j + 2)];
    }
    return t;
}

double Js8Transmitter::durationSeconds() const
{
    const Js8Mode::Parameters p = Js8Mode::parameters(m_submode);
    if (m_frames.isEmpty()) return 0.0;
    return (m_frames.size() - 1) * p.periodSeconds + p.startSeconds() + p.durationSeconds();
}

int Js8Transmitter::totalSamples(int frameCount, Js8Mode::Submode submode, int sampleRate)
{
    if (frameCount <= 0) return 0;
    const Js8Mode::Parameters p = Js8Mode::parameters(submode);
    const double seconds = (frameCount - 1) * p.periodSeconds + p.startSeconds() + p.durationSeconds();
    return int(std::ceil(seconds * sampleRate)) + sampleRate / 50;
}

bool Js8Transmitter::synthesize(QVector<float> &samples, const QVector<Js8Message::Frame> &frames, int from,
                                Js8Mode::Submode submode, int sampleRate, double txFrequencyHz,
                                const std::function<bool()> &cancelled, QString *error)
{
    const Js8Mode::Parameters p = Js8Mode::parameters(submode);
    const double samplesPerSymbol = double(p.nsps) * sampleRate / 12000.0;
    const int total = samples.size();
    const int ramp = qMax(1, int(0.004 * sampleRate));   // 4 ms edges
    const double baud = p.baud();
    for (int f = from; f < frames.size(); ++f) {
        if (cancelled && cancelled()) { if (error) *error = QStringLiteral("Cancelled"); return false; }
        const QVector<int> t = tones(frames.at(f), submode);
        if (t.size() != Js8Mode::kSymbols) {
            if (error) *error = QStringLiteral("Invalid JS8 frame \"%1\".").arg(frames.at(f).frame);
            return false;
        }
        const double start = (double(f) * p.periodSeconds + p.startSeconds()) * sampleRate;
        const int first = int(std::lround(start));
        const int count = int(std::lround(Js8Mode::kSymbols * samplesPerSymbol));
        double phase = 0.0;
        for (int n = 0; n < count && first + n < total; ++n) {
            const int sym = qMin(Js8Mode::kSymbols - 1, int(n / samplesPerSymbol));
            const double freq = txFrequencyHz + t[sym] * baud;
            phase += kTwoPi * freq / sampleRate;
            if (phase > kTwoPi) phase -= kTwoPi;
            double gain = 1.0;
            const int edge = qMin(n + 1, count - n);
            if (edge < ramp) gain = 0.5 - 0.5 * std::cos(kJs8Pi * edge / ramp);
            samples[first + n] = float(0.95 * gain * std::sin(phase));
        }
    }
    return true;
}

void Js8Transmitter::buildWaveform(const std::function<bool()> &cancelled)
{
    m_ok = false;
    if (m_frames.isEmpty()) { m_error = QStringLiteral("Empty JS8 message."); return; }
    const Js8Mode::Parameters p = Js8Mode::parameters(m_submode);
    if (m_txFrequencyHz < Js8Mode::minimumFrequencyHz() ||
        m_txFrequencyHz + p.bandwidthHz() >= 0.48 * m_sampleRate) {
        m_error = QStringLiteral("JS8 TX frequency outside the audio passband; TX was inhibited.");
        return;
    }
    QVector<float> samples(totalSamples(m_frames.size(), m_submode, m_sampleRate), 0.0f);
    if (!synthesize(samples, m_frames, 0, m_submode, m_sampleRate, m_txFrequencyHz, cancelled, &m_error)) return;
    const std::lock_guard<std::mutex> lock(m_live->mutex);
    m_live->samples = std::move(samples);
    m_live->position = 0;
    m_ok = true;
}

int Js8Transmitter::LiveState::frameStartSample(int frame) const
{
    const Js8Mode::Parameters p = Js8Mode::parameters(submode);
    return int(std::lround((double(frame) * p.periodSeconds + p.startSeconds()) * sampleRate));
}

int Js8Transmitter::LiveState::fixedFrames(int leadSamples) const
{
    const std::lock_guard<std::mutex> lock(mutex);
    int fixed = 0;
    while (fixed < frames.size() && frameStartSample(fixed) <= position + leadSamples) ++fixed;
    return fixed;
}

bool Js8Transmitter::LiveState::replaceFrames(const QVector<Js8Message::Frame> &newFrames, int leadSamples, QString *why)
{
    if (newFrames.isEmpty()) { if (why) *why = QStringLiteral("empty"); return false; }
    QVector<Js8Message::Frame> oldFrames;
    QVector<float> oldSamples;
    int pos = 0;
    {
        const std::lock_guard<std::mutex> lock(mutex);
        oldFrames = frames;
        oldSamples = samples;
        pos = position;
    }
    int fixed = 0;
    while (fixed < oldFrames.size() && frameStartSample(fixed) <= pos + leadSamples) ++fixed;
    if (fixed > newFrames.size()) { if (why) *why = QStringLiteral("sent"); return false; }
    for (int i = 0; i < fixed; ++i)
        if (newFrames.at(i).frame != oldFrames.at(i).frame || newFrames.at(i).bits != oldFrames.at(i).bits) {
            if (why) *why = QStringLiteral("sent");   // the text already on air was changed
            return false;
        }
    // Audio of the fixed frames is kept as it is; the rest is made new (outside the lock).
    QVector<float> next(totalSamples(newFrames.size(), submode, sampleRate), 0.0f);
    const int keep = qMin(fixed < oldFrames.size() ? frameStartSample(fixed) : oldSamples.size(), qMin(oldSamples.size(), next.size()));
    std::copy(oldSamples.constBegin(), oldSamples.constBegin() + keep, next.begin());
    QString error;
    if (!synthesize(next, newFrames, fixed, submode, sampleRate, txFrequencyHz, {}, &error)) { if (why) *why = error; return false; }
    const std::lock_guard<std::mutex> lock(mutex);
    // Playback moved on meanwhile: a frame that has started since is not replaced.
    int fixedNow = 0;
    while (fixedNow < oldFrames.size() && frameStartSample(fixedNow) <= position + leadSamples / 2) ++fixedNow;
    if (fixedNow > fixed) { if (why) *why = QStringLiteral("late"); return false; }
    samples = std::move(next);
    frames = newFrames;
    return true;
}

int Js8Transmitter::sampleRate() const { return m_sampleRate; }

bool Js8Transmitter::prepareForPlayback(qint64 utcMs)
{
    const Js8Mode::Parameters p = Js8Mode::parameters(m_submode);
    const qint64 periodMs = qint64(p.periodSeconds) * 1000;
    const qint64 boundary = ((utcMs + periodMs / 2) / periodMs) * periodMs;
    const qint64 offsetMs = utcMs - boundary;
    if (offsetMs < 0) {
        m_leadingSamples = int(qMin<qint64>(-offsetMs, qint64{2000}) * m_sampleRate / 1000);
    } else {
        // Never cut into the first frame: skip at most the start delay.
        const std::lock_guard<std::mutex> lock(m_live->mutex);
        m_live->position = int(qMin<qint64>(offsetMs, qint64(p.startDelayMs)) * m_sampleRate / 1000);
    }
    return true;
}

int Js8Transmitter::generate(float *output, int sampleCount)
{
    if (output == nullptr || sampleCount <= 0 || isFinished()) return 0;
    int written = 0;
    if (m_leadingSamples > 0) {
        const int lead = qMin(sampleCount, m_leadingSamples);
        std::fill(output, output + lead, 0.0f);
        m_leadingSamples -= lead;
        written = lead;
    }
    const std::lock_guard<std::mutex> lock(m_live->mutex);
    const int n = qMin(sampleCount - written, m_live->samples.size() - m_live->position);
    if (n > 0) {
        std::copy(m_live->samples.constData() + m_live->position, m_live->samples.constData() + m_live->position + n, output + written);
        m_live->position += n;
        written += n;
    }
    return written;
}

bool Js8Transmitter::isFinished() const
{
    if (m_leadingSamples > 0) return false;
    const std::lock_guard<std::mutex> lock(m_live->mutex);
    return m_live->position >= m_live->samples.size();
}

double Js8Transmitter::progress() const
{
    const std::lock_guard<std::mutex> lock(m_live->mutex);
    if (m_live->samples.isEmpty()) return 1.0;
    return qBound(0.0, double(m_live->position) / m_live->samples.size(), 1.0);
}

QImage Js8Transmitter::previewImage() const
{
    QImage image(480, 64, QImage::Format_RGB32);
    image.fill(QColor(20, 24, 32));
    QPainter painter(&image);
    painter.setPen(QColor(120, 220, 160));
    painter.drawText(image.rect().adjusted(8, 4, -8, -4), Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap,
                     QStringLiteral("JS8 %1, %2 frame(s): %3")
                         .arg(Js8Mode::submodeName(m_submode))
                         .arg(m_frames.size())
                         .arg(m_text.trimmed()));
    return image;
}

QString Js8Transmitter::description() const
{
    return QStringLiteral("JS8 %1 TX: %2 (%3 frame(s), %4 Hz)")
        .arg(Js8Mode::submodeName(m_submode), m_text.trimmed())
        .arg(m_frames.size())
        .arg(qRound(m_txFrequencyHz));
}

// Same widths as the band edge check of the controls (MainWindow::txAudioSpan).
bool Js8Transmitter::occupiedAudioRange(double *lowHz, double *highHz) const
{
    *lowHz = m_txFrequencyHz;
    *highHz = m_txFrequencyHz + Js8Mode::parameters(m_submode).bandwidthHz();
    return true;
}

bool Js8Transmitter::lowLatencyTx() const { return true; }
int Js8Transmitter::trailingSilenceSamples() const { return 0; }
