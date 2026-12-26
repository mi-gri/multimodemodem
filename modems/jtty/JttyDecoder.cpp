// SPDX-License-Identifier: GPL-3.0-or-later
#include "JttyDecoder.h"

#include <QDateTime>

JttyDecoder::JttyDecoder(QObject *parent)
    : QObject(parent), m_receiver([this](const M3Jtty::Receiver::Message &m) {
          JttyMessage out;
          out.id = m.id;
          out.text = QString::fromLatin1(m.text.data(), qsizetype(m.text.size()));
          out.frequencyHz = m.frequencyHz;
          out.snrDb = qRound(m.snrDb);
          out.startUtcMs = m_firstSampleUtcMs + qRound64(m.startSeconds * 1000.0);
          out.latestUtcMs = m_firstSampleUtcMs + qRound64(m.latestSeconds * 1000.0);
          out.ended = m.ended;
          emit messageUpdated(out);
      })
{
    qRegisterMetaType<JttyMessage>("JttyMessage");
    m_resampler.configure(12000);
    m_settings.highHz = 3000;
    m_receiver.setSettings(m_settings);
}

void JttyDecoder::setFocusHz(double hz)
{
    m_settings.focusHz = hz;
    m_receiver.setSettings(m_settings);
}

void JttyDecoder::reset()
{
    m_receiver.reset();
    m_resampler.reset();
    m_firstSampleUtcMs = m_nextInputUtcNs = 0;
    m_captureGeneration = 0;
    m_behind = false;
}

void JttyDecoder::processAudioBlock(const AudioBlock &block)
{
    if (block.samples.isEmpty() || block.sampleRate <= 0) return;
    const qint64 durationNs = qint64(block.samples.size()) * 1000000000LL / block.sampleRate;
    const qint64 startNs = block.firstSampleUtcNs > 0 ? block.firstSampleUtcNs : QDateTime::currentMSecsSinceEpoch() * 1000000LL - durationNs;
    // Frames follow each other without a mark: after a gap in the audio the messages cannot be continued.
    if ((m_captureGeneration != 0 && block.captureGeneration != 0 && block.captureGeneration != m_captureGeneration) ||
        (m_nextInputUtcNs > 0 && qAbs(startNs - m_nextInputUtcNs) > 20000000LL)) reset();
    if (block.captureGeneration != 0) m_captureGeneration = block.captureGeneration;
    m_nextInputUtcNs = startNs + durationNs;
    const QVector<double> resampled = m_resampler.process(block.samples, block.sampleRate);
    if (m_firstSampleUtcMs == 0) m_firstSampleUtcMs = (startNs - m_resampler.delayNanoseconds()) / 1000000LL;
    std::vector<float> samples(resampled.cbegin(), resampled.cend());
    m_receiver.process(samples.data(), samples.size());
    const bool behind = m_receiver.lagSeconds() > 4.0;
    if (behind && !m_behind) emit statusChanged(QStringLiteral("JTTY decoder is %1 s behind (CPU load).").arg(m_receiver.lagSeconds(), 0, 'f', 1));
    m_behind = behind;
}
