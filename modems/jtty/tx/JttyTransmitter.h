// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "../../../core/tx/TxModulator.h"
#include "../JttyCodec.h"

#include <QtGlobal>
#include <deque>
#include <memory>
#include <mutex>

/**
 * @brief JTTY transmitter for open keyboard operation: the text may grow while it is sent.
 *
 * The audio thread takes one frame after the other from a queue; the phase runs on across frames. While the
 * transmission is open and no text waits it sends filler frames, as WSJT-X does, but never more than
 * kMaxFillerFrames in a row: then it ends by itself, so that PTT does not stay on for an operator who left.
 */
class JttyTransmitter final : public TxModulator
{
public:
    static constexpr int kMaxFillerFrames = 32;    // about 60 s, the limit of WSJT-X
    static constexpr int kMaxQueuedFrames = 512;   // about 16 minutes

    // Shared with the user interface; every call is safe from any thread.
    class Queue
    {
    public:
        // Also after close(), as long as the end is not decided. False: ended (or the queue is full), text not taken.
        bool append(const std::vector<M3Jtty::Frame> &frames);
        void close();                     // send what waits, then end; filler ends with the running frame
        struct Status
        {
            int queued = 0;               // text frames that have not begun
            int begun = 0;                // text frames begun since the start
            int messageLength = 0;        // characters since the last end of message, as other receivers count them
            bool filler = false;          // a filler frame is on air
            bool open = false;
            bool idleLimit = false;       // ended because nothing was typed
            bool ended = false;           // no further frame follows
            bool finished = false;
        };
        Status status() const;

    private:
        friend class JttyTransmitter;
        // The next frame to send; false: the transmission ends here.
        bool take(M3Jtty::Frame *frame);
        void setFinished();

        mutable std::mutex m_mutex;
        std::deque<M3Jtty::Frame> m_frames;
        Status m_status;
        int m_fillerRun = 0;
        static constexpr int kFillerEndsMessageAt = 50;   // WSJT-X shows 80 characters of a message, filler included
    };

    // @p open: stays on air (filler) until close(); otherwise it ends after the frames given.
    JttyTransmitter(const std::vector<M3Jtty::Frame> &frames, bool open, int sampleRate, double txFrequencyHz);

    std::shared_ptr<Queue> queue() const { return m_queue; }
    bool generationSucceeded() const { return m_error.isEmpty(); }
    QString errorString() const { return m_error; }

    static double lowEdgeHz(double txFrequencyHz);    // occupied range (99 %) for the lowest tone
    static double highEdgeHz(double txFrequencyHz);

    int sampleRate() const override;
    int generate(float *output, int sampleCount) override;
    bool isFinished() const override;
    double progress() const override;
    QImage previewImage() const override;
    QString description() const override;
    bool occupiedAudioRange(double *lowHz, double *highHz) const override;
    bool lowLatencyTx() const override;
    int trailingSilenceSamples() const override;

private:
    void beginSymbol();

    std::shared_ptr<Queue> m_queue = std::make_shared<Queue>();
    int m_sampleRate = 48000;
    double m_txFrequencyHz = 1500.0;
    QString m_error;

    // Audio thread only.
    M3Jtty::FrameTones m_tones{};
    M3Jtty::FrameTones m_nextTones{};
    bool m_haveNext = false;
    bool m_started = false;
    bool m_finished = false;
    int m_symbol = 0;
    int m_previousTone = 0;
    int m_currentTone = 0;
    int m_nextTone = 0;
    double m_symbolPosition = 0.0;        // 0..1 within the symbol
    double m_phase = 0.0;
    bool m_firstSymbol = true;
    bool m_lastSymbol = false;
};
