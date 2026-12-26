// SPDX-License-Identifier: GPL-3.0-or-later
#include "JttyReceiver.h"

#include "../../dsp/FftwPlannerLock.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <deque>
#include <fftw3.h>
#include <stdexcept>

namespace M3Jtty {
namespace {

using Complex = std::complex<float>;

constexpr double kPi = 3.14159265358979323846;
constexpr double kRate = 6000.0;               // complex samples per second after the conversion
constexpr int kSymbol = 192;                   // samples per symbol at that rate
constexpr int kSync = kSyncSymbols * kSymbol;
constexpr int kFrame = kFrameSymbols * kSymbol;
constexpr int kStep = kFrame / 4;              // distance of the windows
constexpr int kWindow = kFrame + kStep;
constexpr int kHop = 12;                       // 2 ms: time grid of the sync search
constexpr int kColumns = kStep / kHop + 1;
constexpr int kSyncFft = 8192;
constexpr double kBin = kRate / kSyncFft;      // 0.73 Hz
constexpr int kAudioFft = 32768;
constexpr double kFramePeriod = kFrame / kRate;

constexpr double kFocusSnr = 4.6;              // sync thresholds: operator's frequency / other channels
constexpr double kChannelSnr = 5.0;
constexpr int kMaskBins = 14;                  // +-10 Hz and +-16 ms belong to one sync peak
constexpr int kMaskColumns = 8;
constexpr double kChannelWidth = 300.0;
constexpr int kMaxChannels = 16;
constexpr int kMaxCandidates = 100;
constexpr int kMaxSubtracted = 16;
constexpr int kRetroSteps = 3;
constexpr std::size_t kMaxActive = 30;
constexpr std::size_t kMaxRecent = kMaxActive * kMaxFrames;
constexpr std::size_t kMaxReferences = 32;
constexpr int kMaxGap = 3;                     // missing frames bridged within a message
constexpr std::size_t kMaxText = 4000;

constexpr double kBehindSkipRetro = 6.0;       // seconds of waiting audio: without the repeated searches
constexpr double kBehindSkip = 20.0;           // ... older audio is given up

double decibel(double x) { return x > 1.259e-10 ? 10.0 * std::log10(x) : -99.0; }

class Fft
{
public:
    Fft(int size, int sign) : m_size(size), m_data(fftw_alloc_complex(std::size_t(size)))
    {
        if (m_data == nullptr) throw std::bad_alloc();
        const std::lock_guard<std::mutex> lock(M3Dsp::fftwPlannerMutex);
        m_plan = fftw_plan_dft_1d(size, m_data, m_data, sign, FFTW_ESTIMATE);
        if (m_plan == nullptr) { fftw_free(m_data); throw std::runtime_error("JTTY FFT plan"); }
    }
    ~Fft()
    {
        const std::lock_guard<std::mutex> lock(M3Dsp::fftwPlannerMutex);
        fftw_destroy_plan(m_plan);
        fftw_free(m_data);
    }
    Fft(const Fft &) = delete;
    Fft &operator=(const Fft &) = delete;
    std::complex<double> *data() { return reinterpret_cast<std::complex<double> *>(m_data); }
    void clear() { std::memset(static_cast<void *>(m_data), 0, sizeof(fftw_complex) * std::size_t(m_size)); }
    void run() { fftw_execute(m_plan); }

private:
    int m_size;
    fftw_complex *m_data;
    fftw_plan m_plan = nullptr;
};

struct Candidate
{
    double frequency = 0.0;
    double offset = 0.0;       // seconds from the window start
    double time = 0.0;         // seconds from the first sample
    double snr = 0.0;
    UnpackedFrame content;
};

struct ActiveMessage
{
    Receiver::Message message;
    std::string text;
    bool separator = false;    // a space follows before the next text
    double time = 0.0;         // start of the last frame
};

struct Fingerprint { double frequency; double time; };
struct Reference { double frequency; double time; FrameTones tones; };
struct Subtracted { double frequency; double time; Frame frame; };

struct Surface                 // power of the sync correlation: frequency bin x time column
{
    int firstBin = 0;
    int bins = 0;
    std::vector<float> power;
    float *column(int c) { return power.data() + std::size_t(c) * std::size_t(bins); }
};

struct Window                  // kept for the repeated searches: the converted audio and its untouched surface
{
    std::int64_t start = -1;   // first sample at 12 kHz
    std::vector<Complex> signal;
    Surface surface;
    bool haveSurface = false;
};

} // namespace

struct Receiver::Engine
{
    explicit Engine(Callback cb) : callback(std::move(cb)), audioForward(kAudioFft, FFTW_FORWARD), audioBackward(kAudioFft / 2, FFTW_BACKWARD),
        syncFft(kSyncFft, FFTW_FORWARD), gainForward(kAudioFft / 2, FFTW_FORWARD), gainBackward(kAudioFft / 2, FFTW_BACKWARD)
    {
        // Sync sequence as phase-continuous tones without filter, as the search of WSJT-X uses it.
        double phase = 0.0;
        for (int i = 0; i < kSync; ++i) {
            syncWave[std::size_t(i)] = Complex(float(std::cos(phase)), float(std::sin(phase)));
            phase = std::fmod(phase + 2.0 * kPi * kSyncTones[std::size_t(i / kSymbol)] / kSymbol, 2.0 * kPi);
        }
        for (int t = 0; t < 4; ++t) for (int i = 0; i < kSymbol; ++i) {
            const double p = 2.0 * kPi * t * i / kSymbol;
            tone[std::size_t(t)][std::size_t(i)] = Complex(float(std::cos(p)), float(-std::sin(p)));   // conjugate
        }
        // Low pass for the channel gain of a subtracted signal: cos^2 over two symbols.
        const int width = 2 * kSymbol, n = kAudioFft / 2;
        gainForward.clear();
        double sum = 0.0;
        for (int i = -width / 2; i <= width / 2; ++i) sum += std::pow(std::cos(kPi * i / width), 2);
        for (int i = -width / 2; i <= width / 2; ++i) gainForward.data()[(i + n) % n] = std::pow(std::cos(kPi * i / width), 2) / sum;
        gainForward.run();
        gainFilter.resize(std::size_t(n));
        for (int i = 0; i < n; ++i) gainFilter[std::size_t(i)] = gainForward.data()[i] / double(n);
        clear();
    }

    void clear()
    {
        audio.clear();
        audioStart = next = 0;
        for (Window &w : windows) w.start = -1;
        active.clear(); recent.clear(); references.clear();
    }

    // ---- audio -----------------------------------------------------------------------------------------------------
    static constexpr std::int64_t kStep12 = 2 * kStep, kWindow12 = 2 * kWindow;
    std::int64_t audioEnd() const { return audioStart + std::int64_t(audio.size()); }
    double lag() const { return double(std::max<std::int64_t>(0, audioEnd() - next - kWindow12)) / 12000.0; }

    void run()
    {
        while (next + kWindow12 <= audioEnd()) {
            if (lag() > kBehindSkip) {   // the computer is too slow: rather lose audio than fall behind for good
                const std::int64_t steps = std::int64_t((lag() - 1.0) * 12000.0) / kStep12;
                next += steps * kStep12;
            }
            prune();
            search(next, nullptr);
            const std::vector<Subtracted> found = subtracted;
            for (const Subtracted &s : found)
                for (int k = 1; k <= kRetroSteps && lag() < kBehindSkipRetro; ++k)
                    if (next - k * kStep12 >= audioStart) search(next - k * kStep12, &s);
            next += kStep12;
            const std::int64_t keep = next - kRetroSteps * kStep12;
            if (keep > audioStart) {
                audio.erase(audio.begin(), audio.begin() + std::ptrdiff_t(keep - audioStart));
                audioStart = keep;
            }
        }
    }

    // The window as complex signal at 6 kHz.
    Window &window(std::int64_t start)
    {
        Window *oldest = &windows[0];
        for (Window &w : windows) {
            if (w.start == start) return w;
            if (w.start < oldest->start) oldest = &w;
        }
        Window &w = *oldest;
        w.start = start;
        w.haveSurface = false;
        audioForward.clear();
        const float *in = audio.data() + (start - audioStart);
        for (int i = 0; i < 2 * kWindow; ++i) audioForward.data()[i] = double(in[i]);
        audioForward.run();
        const int half = kAudioFft / 2;
        audioBackward.clear();
        for (int i = 0; i <= half / 2; ++i) audioBackward.data()[i] = audioForward.data()[i] * (i == 0 ? 0.5 : 1.0);
        audioBackward.run();
        w.signal.resize(kWindow);
        for (int i = 0; i < kWindow; ++i) w.signal[std::size_t(i)] = Complex(audioBackward.data()[i] * (2.0 / kAudioFft));
        return w;
    }

    // ---- sync search -----------------------------------------------------------------------------------------------
    // Correlation with the sync sequence for all frequencies at once, columns [first, last).
    void correlate(Surface &s, int first, int last)
    {
        std::vector<float> line(std::size_t(s.bins + 4));
        for (int c = std::max(0, first); c < std::min(kColumns, last); ++c) {
            syncFft.clear();
            const Complex *x = signal.data() + c * kHop;
            for (int i = 0; i < kSync; ++i) syncFft.data()[i] = std::complex<double>(x[i] * std::conj(syncWave[std::size_t(i)]));
            syncFft.run();
            for (int b = 0; b < s.bins + 4; ++b) line[std::size_t(b)] = float(std::norm(syncFft.data()[s.firstBin - 2 + b]));
            float *out = s.column(c);
            for (int b = 0; b < s.bins; ++b) {
                const float *l = line.data() + b;
                out[b] = l[0] + 2 * l[1] + 3 * l[2] + 2 * l[3] + l[4];
            }
        }
    }

    // Samples of this window were changed from @p from on, for one frame.
    void markChanged(int from)
    {
        dirtyFirst = std::min(dirtyFirst, from <= kSync ? 0 : (from - kSync) / kHop + 1);
        dirtyLast = std::max(dirtyLast, std::min(kColumns, (from + kFrame + kHop - 1) / kHop));
        surfaceValid = false;
    }
    void updateSurface()
    {
        if (surfaceValid) return;
        if (dirtyFirst < dirtyLast) correlate(clean, dirtyFirst, dirtyLast);
        dirtyFirst = kColumns; dirtyLast = 0;
        surfaceValid = true;
    }

    struct Channel { double centre; double width; int low; int high; bool usable; };
    Channel channel(int index, int count) const
    {
        Channel c{};
        double low, high;
        if (index == 0) {
            c.centre = settings.focusHz; c.width = settings.focusToleranceHz;
            low = c.centre - c.width; high = c.centre + c.width;
        } else {
            c.width = 0.5 * (settings.highHz - settings.lowHz) / count;
            c.centre = settings.lowHz + (2 * index - 1) * c.width;
            c.width += 10.0;   // a signal at the edge is found at its peak
            low = std::max(double(settings.lowHz), c.centre - c.width); high = std::min(double(settings.highHz), c.centre + c.width);
        }
        c.low = std::max(3, int(std::ceil(low / kBin)));
        c.high = std::min(kSyncFft / 2 - 2, int(std::floor(high / kBin)));
        c.usable = c.low <= c.high;
        return c;
    }

    // One window; @p known: a signal decoded in a later window, taken out before the search.
    void search(std::int64_t start, const Subtracted *known)
    {
        subtracted.clear();
        candidates.clear();
        Window &w = window(start);
        startSeconds = double(start) / 12000.0;
        signal = w.signal;
        if (std::all_of(signal.begin(), signal.end(), [](const Complex &z) { return std::norm(z) < 1e-20f; })) return;

        const int channels = std::max(2, std::min(kMaxChannels, int(std::lround((settings.highHz - settings.lowHz) / kChannelWidth))));
        int low = kSyncFft, high = 0;
        for (int i = 0; i <= channels; ++i) {
            const Channel c = channel(i, channels);
            if (c.usable) { low = std::min(low, c.low); high = std::max(high, c.high); }
        }
        if (low > high) return;
        if (!w.haveSurface || w.surface.firstBin != low || w.surface.bins != high - low + 1) {
            w.surface.firstBin = low;
            w.surface.bins = high - low + 1;
            w.surface.power.resize(std::size_t(kColumns) * std::size_t(w.surface.bins));
            correlate(w.surface, 0, kColumns);
            w.haveSurface = true;
        }
        clean = w.surface;
        surfaceValid = true;
        dirtyFirst = kColumns; dirtyLast = 0;
        if (known != nullptr) subtract(frameTones(known->frame), known->frequency, known->time - startSeconds);

        focusFound.clear();
        anySubtracted = false;
        for (int pass = 0; pass < 2 && (pass == 0 || anySubtracted); ++pass) {
            updateSurface();
            work = clean;
            searchChannel(channel(0, channels), true);
        }
        anySubtracted = false;
        for (int pass = 0; pass < 2 && (pass == 0 || anySubtracted); ++pass) {
            updateSurface();
            work = clean;
            for (int i = 1; i <= channels; ++i) searchChannel(channel(i, channels), false);
        }
    }

    void findPeak(int column, const Channel &c)
    {
        const float *p = work.column(column) - work.firstBin;
        const float *top = std::max_element(p + c.low, p + c.high + 1);
        peakBin[std::size_t(column)] = int(top - p);
        peakPower[std::size_t(column)] = *top;
    }

    void searchChannel(const Channel &c, bool focus)
    {
        if (!c.usable) return;
        if (!focus) for (const Candidate &f : focusFound) {   // what the focus channel decoded is not found again
            const int bin = int(std::lround(f.frequency / kBin)), a = std::max(c.low, bin - kMaskBins), b = std::min(c.high, bin + kMaskBins);
            for (int col = 0; col < kColumns && a <= b; ++col) std::fill(work.column(col) - work.firstBin + a, work.column(col) - work.firstBin + b + 1, 0.0f);
        }
        for (int col = 0; col < kColumns; ++col) findPeak(col, c);
        const int tries = focus ? std::max(2, std::min(8, int(std::lround(c.width / (kMaskBins * kBin))))) : 2;
        bool decoded = false;
        for (int k = 0; k < tries; ++k) {
            const int col = int(std::max_element(peakPower.begin(), peakPower.end()) - peakPower.begin());
            const int bin = peakBin[std::size_t(col)];
            const int a = std::max(c.low, bin - kMaskBins), b = std::min(c.high, bin + kMaskBins);
            for (int i = std::max(0, col - kMaskColumns); i <= std::min(kColumns - 1, col + kMaskColumns); ++i) {
                std::fill(work.column(i) - work.firstBin + a, work.column(i) - work.firstBin + b + 1, focus ? -1.0f : 0.0f);
                if (peakBin[std::size_t(i)] >= a && peakBin[std::size_t(i)] <= b) findPeak(i, c);
            }
            Candidate cand;
            cand.frequency = bin * kBin;
            cand.offset = col * kHop / kRate;
            if (focus && !refine(&cand)) continue;
            if (int(candidates.size()) >= kMaxCandidates) return;
            if (!syncPresent(&cand, focus)) continue;
            if (decode(&cand, focus, true)) decoded = true;
        }
        if (decoded) return;
        // Nothing found, but the next frame of a running message is due here: decode at that place without a sync peak.
        for (std::size_t i = 0; i < active.size(); ++i) {
            const double f = active[i].message.frequencyHz, offset = active[i].time + kFramePeriod - startSeconds;
            if (f < c.centre - c.width || f > c.centre + c.width || offset < 0.0 || offset > 0.1) continue;
            Candidate cand;
            cand.frequency = f;
            cand.offset = offset;
            if (int(candidates.size()) < kMaxCandidates) decode(&cand, focus, false);
            return;
        }
    }

    // Shifts @p count samples from @p first so that the lowest tone is at 0 Hz.
    void mix(int first, int count, double frequency)
    {
        mixed.assign(std::size_t(count), Complex());
        const std::complex<double> step = std::polar(1.0, -2.0 * kPi * frequency / kRate);
        std::complex<double> osc(1.0, 0.0);
        for (int i = 0; i < count; ++i) {
            const int at = first + i;
            if (at >= 0 && at < kWindow) mixed[std::size_t(i)] = signal[std::size_t(at)] * Complex(osc);
            osc *= step;
        }
    }

    // Better frequency and time: a finer grid around the peak, then the phase drift over the 13 sync symbols.
    bool refine(Candidate *cand)
    {
        const int centre = int(std::lround(cand->offset * kRate));
        const int first = std::max(0, centre - 24), last = std::min(kWindow - kSync, centre + 24);
        double best = 0.0, bestFrequency = 0.0;
        int bestAt = -1;
        std::vector<std::array<std::complex<double>, 4>> running(std::size_t(last - first + kSync + 1));
        std::array<std::complex<double>, kSyncSymbols> bestSums{};
        for (int k = -5; k <= 5; ++k) {
            const double frequency = cand->frequency - 0.5 * k;
            mix(first, last - first + kSync, frequency);
            // Running sums for the four tones: every symbol sum at any start is then one difference.
            for (std::size_t i = 0; i < mixed.size(); ++i) for (std::size_t t = 0; t < 4; ++t)
                running[i + 1][t] = running[i][t] + std::complex<double>(mixed[i] * tone[t][i % kSymbol]);
            for (int at = first; at <= last; at += 4) {
                std::array<std::complex<double>, kSyncSymbols> sums{};
                double power = 0.0;
                for (int s = 0; s < kSyncSymbols; ++s) {
                    const std::size_t t = std::size_t(kSyncTones[std::size_t(s)]), from = std::size_t(at - first + s * kSymbol);
                    sums[std::size_t(s)] = (running[from + kSymbol][t] - running[from][t]) * std::conj(std::complex<double>(tone[t][from % kSymbol]));
                    power += std::norm(sums[std::size_t(s)]);
                }
                if (power > best) { best = power; bestFrequency = frequency; bestAt = at; bestSums = sums; }
            }
        }
        if (bestAt < 0) return false;
        std::array<double, kSyncSymbols> phase{};
        for (std::size_t s = 0; s < bestSums.size(); ++s) {
            phase[s] = std::arg(bestSums[s]);
            if (s > 0) phase[s] = phase[s - 1] + std::remainder(phase[s] - phase[s - 1], 2.0 * kPi);
        }
        double mean = 0.0, slope = 0.0, rms = 0.0;
        for (double p : phase) mean += p / kSyncSymbols;
        for (int s = 0; s < kSyncSymbols; ++s) slope += (s - 6) * (phase[std::size_t(s)] - mean) / 182.0;   // 182 = sum of (s-6)^2
        for (int s = 0; s < kSyncSymbols; ++s) rms += std::pow(phase[std::size_t(s)] - mean - slope * (s - 6), 2) / kSyncSymbols;
        const double correction = slope / (2.0 * kPi * kSymbol / kRate);
        if (std::sqrt(rms) < 1.0 && std::fabs(correction) <= 0.5) bestFrequency += correction;
        cand->frequency = bestFrequency;
        cand->offset = bestAt / kRate;
        return true;
    }

    std::complex<float> toneSum(const Complex *x, int t, int from, int to) const
    {
        Complex sum;
        for (int i = from; i < to; ++i) sum += x[i] * tone[std::size_t(t)][std::size_t(i)];
        return sum;
    }

    bool syncPresent(Candidate *cand, bool focus)
    {
        const int first = int(std::lround(cand->offset * kRate));
        mix(first, kSync, cand->frequency);
        signalPower = totalPower = 0.0;
        syncRight = 0;
        for (int s = 0; s < kSyncSymbols; ++s) {
            std::array<double, 4> p{};
            for (int t = 0; t < 4; ++t) p[std::size_t(t)] = std::norm(toneSum(mixed.data() + s * kSymbol, t, 0, kSymbol));
            received[std::size_t(s)] = int(std::max_element(p.begin(), p.end()) - p.begin());
            if (received[std::size_t(s)] == kSyncTones[std::size_t(s)]) ++syncRight;
            signalPower += p[std::size_t(kSyncTones[std::size_t(s)])];
            totalPower += p[0] + p[1] + p[2] + p[3];
        }
        const double noise = (totalPower - signalPower) / 3.0;
        const double snr = noise > 0.0 ? decibel(signalPower / noise) : -99.9;
        return focus ? syncRight > 6 && snr >= kFocusSnr : syncRight > 8 && snr >= kChannelSnr;
    }

    // ---- frames ----------------------------------------------------------------------------------------------------
    bool decode(Candidate *cand, bool focus, bool withSync)
    {
        const int first = int(std::lround(cand->offset * kRate));
        mix(first + kSync, kDataSymbols * kSymbol, cand->frequency);
        DataCorrelations full{}, half{};
        std::array<std::array<double, 4>, kDataSymbols> power{};
        for (int s = 0; s < kDataSymbols; ++s) for (int t = 0; t < 4; ++t) {
            const Complex *x = mixed.data() + s * kSymbol;
            const Complex a = toneSum(x, t, 0, kSymbol / 2), b = toneSum(x, t, kSymbol / 2, kSymbol);
            full[std::size_t(s)][std::size_t(t)] = a + b;
            half[std::size_t(s)][std::size_t(t)] = std::sqrt(std::norm(a) + std::norm(b));
            power[std::size_t(s)][std::size_t(t)] = std::norm(a + b);
        }
        candidates.push_back(*cand);
        Frame frame = 0;
        if (!fec.decode(full, half, &frame)) return false;
        cand->content = unpackFrame(frame);
        if (!cand->content.ok) return false;

        const FrameTones tones = frameTones(frame);
        if (!withSync) signalPower = totalPower = 0.0;
        for (int s = 0; s < kDataSymbols; ++s) {
            const auto &p = power[std::size_t(s)];
            received[std::size_t(kSyncSymbols + s)] = int(std::max_element(p.begin(), p.end()) - p.begin());
            signalPower += p[std::size_t(tones[std::size_t(kSyncSymbols + s)])];
            totalPower += p[0] + p[1] + p[2] + p[3];
        }
        const double noise = (totalPower - signalPower) / 3.0;
        cand->snr = noise > 0.0 ? std::max(decibel((signalPower - noise) / noise) - decibel(2500.0 / kBaud), -17.0) : 99.0;
        cand->time = startSeconds + cand->offset;
        if (withSync && isAlias(*cand)) return false;

        bool known = false;
        for (std::size_t i = 0; i + 1 < candidates.size(); ++i)
            known = known || (candidates[i].content.ok && candidates[i].content.text == cand->content.text && std::fabs(candidates[i].time - cand->time) < 0.032);
        if (!focus) for (const Candidate &f : focusFound)
            known = known || (std::fabs(f.frequency - cand->frequency) < 3.0 && std::fabs(f.time - cand->time) < 0.05);
        candidates.back() = *cand;
        if (focus && focusFound.size() < 16) focusFound.push_back(*cand);
        if (known) return true;

        subtract(tones, cand->frequency, cand->offset);
        anySubtracted = true;
        rememberReference(*cand, tones);
        if (subtracted.size() < std::size_t(kMaxSubtracted)) subtracted.push_back({cand->frequency, cand->time, frame});
        merge(*cand);
        return true;
    }

    // Takes a decoded signal out of this window: its waveform times the slowly varying gain measured in the signal.
    void subtract(const FrameTones &tones, double frequency, double offset)
    {
        static const double scale = 2.0 * kPi * std::sqrt(2.0 / std::log(2.0));
        static const std::array<double, kSymbol + 1> share = [] {
            std::array<double, kSymbol + 1> v{};
            for (int i = 0; i <= kSymbol; ++i) v[std::size_t(i)] = i >= 0.4 * kSymbol ? 0.0 : 0.5 * std::erfc(scale * i / kSymbol);
            return v;
        }();
        const int first = int(std::lround(offset * kRate));
        reference.resize(kFrame);
        double phase = 0.0;
        for (int i = 0; i < kFrame; ++i) {
            const int s = i / kSymbol, r = i % kSymbol + 1;
            reference[std::size_t(i)] = Complex(float(std::cos(phase)), float(std::sin(phase)));
            const double t = tones[std::size_t(s)], before = tones[std::size_t(std::max(0, s - 1))], after = tones[std::size_t(std::min(kFrameSymbols - 1, s + 1))];
            const double f = t + (before - t) * share[std::size_t(r)] + (after - t) * share[std::size_t(kSymbol - r)];
            phase = std::fmod(phase + 2.0 * kPi * (frequency + f * kToneSpacingHz) / kRate, 2.0 * kPi);
        }
        const int n = kAudioFft / 2;
        gainForward.clear();
        for (int i = std::max(0, -first); i < kFrame && first + i < kWindow; ++i)
            gainForward.data()[i] = std::complex<double>(signal[std::size_t(first + i)] * std::conj(reference[std::size_t(i)]));
        gainForward.run();
        for (int i = 0; i < n; ++i) gainBackward.data()[i] = gainForward.data()[i] * gainFilter[std::size_t(i)];
        gainBackward.run();
        for (int i = std::max(0, -first); i < kFrame && first + i < kWindow; ++i)
            signal[std::size_t(first + i)] -= reference[std::size_t(i)] * Complex(gainBackward.data()[i]);
        markChanged(first);
    }

    // A sync peak some symbols beside a known frame can decode to a plausible but wrong text: its tones are then those
    // of the known frame, shifted. Frames already subtracted in this window cannot be the cause.
    bool isAlias(const Candidate &c) const
    {
        for (const Reference &r : references) {
            const double df = c.frequency - r.frequency, dt = c.time - r.time;
            if (std::fabs(df) >= 2.5 * kToneSpacingHz || std::fabs(dt) >= kFramePeriod) continue;
            if (std::any_of(subtracted.begin(), subtracted.end(), [&](const Subtracted &s) { return std::fabs(s.time - r.time) < 0.001 && std::fabs(s.frequency - r.frequency) < 0.1; })) continue;
            const double symbols = dt * kBaud;
            const int shift = int(std::lround(symbols)), toneShift = -int(std::lround(df / kToneSpacingHz));
            if (std::fabs(symbols - shift) > 0.25 || shift == 0) continue;
            int overlap = 0, agree = 0;
            for (int s = 0; s < kFrameSymbols; ++s) {
                if (s + shift < 0 || s + shift >= kFrameSymbols) continue;
                const int expected = r.tones[std::size_t(s + shift)] + toneShift;
                if (expected < 0 || expected > 3) continue;
                ++overlap;
                if (received[std::size_t(s)] == expected) ++agree;
            }
            if (overlap >= 9 && agree >= 0.8 * overlap) return true;
        }
        return false;
    }

    void rememberReference(const Candidate &c, const FrameTones &tones)
    {
        for (const Reference &r : references) if (std::fabs(r.time - c.time) < 0.01 && std::fabs(r.frequency - c.frequency) < 3.0) return;
        references.push_back({c.frequency, c.time, tones});
        if (references.size() > kMaxReferences) references.pop_front();
    }

    // ---- messages --------------------------------------------------------------------------------------------------
    void merge(const Candidate &c)
    {
        for (const Fingerprint &f : recent) if (std::fabs(f.frequency - c.frequency) < 12.0 && std::fabs(f.time - c.time) < 0.05) return;
        std::size_t best = active.size();
        double bestDistance = 1e30;
        int gap = 1;
        for (std::size_t i = 0; i < active.size(); ++i) {
            const double df = std::fabs(c.frequency - active[i].message.frequencyHz), dt = c.time - active[i].time;
            const int frames = int(std::lround(dt / kFramePeriod));
            if (frames >= 1 && frames <= kMaxGap && std::fabs(dt - frames * kFramePeriod) < 0.1 && df < 10.0 + 3.0 * (frames - 1)) {
                if (df < bestDistance) { bestDistance = df; best = i; gap = frames; }
                continue;
            }
            // The same frame seen from a window a quarter frame away.
            const double quarter = kFramePeriod / 4.0;
            const int steps = int(std::lround(dt / quarter));
            if (std::abs(steps) <= kRetroSteps && df < 10.0 && std::fabs(dt - steps * quarter) < 0.003) return;
        }
        recent.push_back({c.frequency, c.time});
        if (recent.size() > kMaxRecent) recent.pop_front();

        const bool filler = isFillerText(c.content.text);
        const std::string fragment = filler ? std::string() : c.content.text;
        const bool last = c.content.lastOfMessage;
        if (best == active.size()) {
            if (!last && active.size() >= kMaxActive) return;
            ActiveMessage m;
            m.message.id = ++lastId;
            m.message.startSeconds = c.time;
            m.message.snrDb = c.snr;
            m.text = fragment;
            active.push_back(m);
        } else {
            ActiveMessage &m = active[best];
            if (gap > 1 && !m.text.empty()) m.text = trimmed(m.text) + " ... " + leftTrimmed(fragment);
            else m.text += (m.separator ? " " : "") + fragment;
        }
        ActiveMessage &m = active[best];
        m.separator = c.content.structured || filler;
        m.time = c.time;
        m.message.frequencyHz = c.frequency;
        m.message.latestSeconds = c.time;
        m.message.complete = last;
        m.message.ended = last || m.text.size() > kMaxText;
        publish(m);
        if (m.message.ended) active.erase(active.begin() + std::ptrdiff_t(best));
    }

    static std::string leftTrimmed(const std::string &s) { const std::size_t a = s.find_first_not_of(' '); return a == std::string::npos ? std::string() : s.substr(a); }
    static std::string trimmed(const std::string &s) { return s.substr(0, s.find_last_not_of(' ') + 1); }

    void publish(ActiveMessage &m)
    {
        // Single spaces only, as every sender normalizes its text; more come from the filling of a five-character frame.
        std::string text;
        for (char c : m.text) if (c != ' ' || (!text.empty() && text.back() != ' ')) text += c;
        text = trimmed(text);
        if (text == m.message.text && !m.message.ended) return;   // only filler so far
        m.message.text = text;
        if (!text.empty() && callback) callback(m.message);
    }

    void prune()
    {
        const double oldest = double(next) / 12000.0 - kRetroSteps * kFramePeriod / 4.0;
        recent.erase(std::remove_if(recent.begin(), recent.end(), [&](const Fingerprint &f) { return f.time < oldest - 0.05; }), recent.end());
        for (std::size_t i = active.size(); i-- > 0;) if (oldest - active[i].time > kMaxGap * kFramePeriod + 0.1) end(i);
    }
    void end(std::size_t i)
    {
        active[i].message.ended = true;
        publish(active[i]);
        active.erase(active.begin() + std::ptrdiff_t(i));
    }

    Callback callback;
    Settings settings;
    FecDecoder fec;
    Fft audioForward, audioBackward, syncFft, gainForward, gainBackward;
    std::vector<std::complex<double>> gainFilter;
    std::array<Complex, kSync> syncWave{};
    std::array<std::array<Complex, kSymbol>, 4> tone{};

    std::vector<float> audio;
    std::int64_t audioStart = 0, next = 0;
    std::array<Window, kRetroSteps + 1> windows;

    // the window being searched
    double startSeconds = 0.0;
    std::vector<Complex> signal, mixed, reference;
    Surface clean, work;
    bool surfaceValid = false, anySubtracted = false;
    int dirtyFirst = kColumns, dirtyLast = 0;
    std::array<int, kColumns> peakBin{};
    std::array<float, kColumns> peakPower{};
    std::vector<Candidate> candidates, focusFound;
    std::vector<Subtracted> subtracted;
    FrameTones received{};
    int syncRight = 0;
    double signalPower = 0.0, totalPower = 0.0;

    std::vector<ActiveMessage> active;
    std::deque<Fingerprint> recent;
    std::deque<Reference> references;
    std::uint64_t lastId = 0;
};

Receiver::Receiver(Callback callback) : m_engine(std::make_unique<Engine>(std::move(callback))) {}
Receiver::~Receiver() = default;

void Receiver::setSettings(const Settings &settings)
{
    Settings s = settings;
    s.lowHz = std::max(100, std::min(4000, s.lowHz));
    s.highHz = std::max(s.lowHz + 100, std::min(5000, s.highHz));
    if (!std::isfinite(s.focusHz)) s.focusHz = 1500.0;
    s.focusHz = std::max(double(s.lowHz), std::min(double(s.highHz), s.focusHz));
    if (!std::isfinite(s.focusToleranceHz)) s.focusToleranceHz = 50.0;
    s.focusToleranceHz = std::max(5.0, std::min(500.0, s.focusToleranceHz));
    m_engine->settings = s;
}

void Receiver::process(const float *samples, std::size_t count)
{
    if (samples == nullptr) return;
    for (std::size_t i = 0; i < count; ++i) m_engine->audio.push_back(std::isfinite(samples[i]) ? samples[i] : 0.0f);
    m_engine->run();
}

void Receiver::finish()
{
    m_engine->audio.resize(m_engine->audio.size() + std::size_t(Engine::kWindow12), 0.0f);
    m_engine->run();
    while (!m_engine->active.empty()) m_engine->end(0);
}

void Receiver::reset() { m_engine->clear(); }
double Receiver::lagSeconds() const { return m_engine->lag(); }

} // namespace M3Jtty
