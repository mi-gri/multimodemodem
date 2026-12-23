#pragma once
#include <QtGlobal>

// Finds short interruptions of the playback (P-55). The sound server keeps only a few tens of milliseconds; when the
// thread that feeds it is delayed longer, a few milliseconds of silence go out in the middle of the tone. Qt reports
// nothing. The source sees it: from then on it is asked for its samples later by the length of the gap. The smallest
// lag per window is compared with that of the window before, so scheduling jitter of single pulls does not count and
// the drift between sound card and system clock (well below 1 ms per window) does not either.
class TxGapMeter {
public:
    static constexpr double kWindowMs = 500.0;
    static constexpr double kSettleMs = 100.0;   // the first pulls only fill the buffers
    static constexpr double kMinGapMs = 3.0;
    static constexpr int kMinPulls = 4;
    void reset() { *this = TxGapMeter(); }
    // Called at every pull with the time since the first pull and the samples delivered so far (this pull included).
    // Returns the length of a gap found in the window that just ended, else 0.
    double pull(double elapsedMs, qint64 samples, int sampleRate) {
        if (sampleRate <= 0 || elapsedMs < kSettleMs) return 0.0;
        double gap = 0.0;
        if (m_windowStart < 0.0) m_windowStart = elapsedMs;
        if (elapsedMs - m_windowStart >= kWindowMs) {
            gap = finish();
            m_windowStart = elapsedMs;
        }
        const double lag = elapsedMs - samples * 1000.0 / sampleRate;
        m_lowest = m_pulls == 0 ? lag : qMin(m_lowest, lag);
        ++m_pulls;
        return gap;
    }
    // Closes the current window; also called at the end of the signal.
    double finish() {
        if (m_pulls < kMinPulls) return 0.0;
        const double gap = m_haveReference && m_lowest - m_reference >= kMinGapMs ? m_lowest - m_reference : 0.0;
        m_reference = m_lowest;
        m_haveReference = true;
        m_pulls = 0;
        return gap;
    }
private:
    double m_windowStart = -1.0, m_lowest = 0.0, m_reference = 0.0;
    int m_pulls = 0;
    bool m_haveReference = false;
};
