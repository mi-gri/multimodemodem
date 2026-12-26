// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "../../audio/AudioBlock.h"
#include "../../dsp/text/LinearResampler.h"
#include "JttyReceiver.h"

#include <QObject>
#include <QString>

#include <atomic>

struct JttyMessage
{
    quint64 id = 0;               // the same for all updates of a message
    QString text;                 // everything received so far
    double frequencyHz = 0.0;     // lowest tone
    int snrDb = 0;
    qint64 startUtcMs = 0;
    qint64 latestUtcMs = 0;       // start of the last frame
    bool ended = false;
};
Q_DECLARE_METATYPE(JttyMessage)

// Live JTTY receiver: resamples the capture to 12 kHz and feeds M3Jtty::Receiver. Lives in a thread of its own.
class JttyDecoder : public QObject
{
    Q_OBJECT
public:
    explicit JttyDecoder(QObject *parent = nullptr);

    static QString modeName() { return QStringLiteral("JTTY"); }

    void setLiveInputEnabled(bool enabled) { m_liveInputEnabled.store(enabled, std::memory_order_release); }
    bool liveInputEnabled() const { return m_liveInputEnabled.load(std::memory_order_acquire); }
    void setFocusHz(double hz);
    void processAudioBlock(const AudioBlock &block);

public slots:
    void reset();

signals:
    void messageUpdated(const JttyMessage &message);
    void statusChanged(const QString &status);

private:
    std::atomic<bool> m_liveInputEnabled{false};
    M3Jtty::Receiver::Settings m_settings;
    M3Jtty::Receiver m_receiver;
    LinearResampler m_resampler;
    qint64 m_firstSampleUtcMs = 0;
    qint64 m_nextInputUtcNs = 0;
    quint64 m_captureGeneration = 0;
    bool m_behind = false;
};
