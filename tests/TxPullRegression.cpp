#include "audio/TxOutputDevice.h"
#include "audio/TxLevel.h"
#include <QCoreApplication>
#include <algorithm>
#include <cstdlib>
#include <iostream>

class Tone final : public TxModulator {
public:
    explicit Tone(int tail) : tail(tail) {}
    int sampleRate() const override { return 48000; }
    int generate(float *out, int count) override {
        const int n = std::min(remaining, count);
        std::fill_n(out, n, 0.5f); remaining -= n; return n;
    }
    bool isFinished() const override { return remaining == 0; }
    double progress() const override { return isFinished() ? 1.0 : 0.0; }
    QImage previewImage() const override { return {}; }
    QString description() const override { return "test"; }
    int trailingSilenceSamples() const override { return tail; }
    int remaining = 4096, tail;
};
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    bool ok = true;
    for (int tail : {0, 17, 16000}) {
        Tone tone(tail);
        TxOutputDevice source(&tone, 48000, 1.0);
        source.start();
        bool availableBeforeRead = source.bytesAvailable() > 0 && !source.atEnd();
        QByteArray pcm;
        char buffer[8192];
        for (int i = 0; i < 20; ++i) {
            // Emulate a backend that will not call read() on an empty source.
            if (source.bytesAvailable() <= 0) break;
            const auto n = source.read(buffer, sizeof buffer);
            if (n <= 0) break;
            pcm.append(buffer, static_cast<int>(n));
        }
        bool pass = availableBeforeRead && source.exhausted() && source.atEnd() && source.bytesAvailable()==0 && pcm.size() == (4096 + tail) * 2;
        for (int i = 4096 * 2; i < pcm.size(); ++i) pass &= pcm.at(i) == '\0';
        pass &= source.read(buffer, sizeof buffer) == 0;
        std::cout << (pass ? "PASS " : "FAIL ") << "finite TX source, tail=" << tail << ", bytes=" << pcm.size() << '\n';
        ok &= pass;
    }
    {
        Tone tone(0); TxOutputDevice source(&tone,48000,1.0);
        source.setStartGuard(1, {}); source.start(); char pcm[512];
        const bool pass = source.read(pcm,sizeof pcm)==0 && source.aborted() && tone.remaining==4096;
        std::cout << (pass?"PASS ":"FAIL ") << "expired first pull produces no PCM\n"; ok &= pass;
    }
    {
        Tone tone(0); TxOutputDevice source(&tone,48000,1.0); bool authorized=true;
        source.setStartGuard(0,[&](){return authorized;}); source.start(); char pcm[512];
        const bool began=source.read(pcm,sizeof pcm)>0; const int remaining=tone.remaining;
        authorized=false;
        const bool pass=began && source.read(pcm,sizeof pcm)==0 && source.aborted() && tone.remaining==remaining;
        std::cout << (pass?"PASS ":"FAIL ") << "STOP revokes subsequent PCM pulls\n"; ok &= pass;
    }
    {
        // TX level: -6.0 dB scales the 0.5 tone to 0.5 * 0.501 of full scale.
        Tone tone(0); TxOutputDevice source(&tone,48000,1.0);
        source.setGain(TxLevel::gainFromUnits(TxLevel::unitsFromDb(-6.0))); source.start(); char pcm[512];
        const bool pass=source.read(pcm,sizeof pcm)>0 && std::abs(source.peakPcm()-qRound(0.5*0.501187*32767.0))<=1;
        std::cout << (pass?"PASS ":"FAIL ") << "TX level gain scales PCM, peak=" << source.peakPcm() << '\n'; ok &= pass;
    }
    // P-55: a gap in the playback shows as a lasting lag of the pulls; jitter, clock drift and the start do not.
    const auto gapRun = [](double periodMs, double stallAtMs, double stallMs, double jitterMs, double driftPpm, int *count) {
        TxGapMeter meter; meter.reset(); double total = 0.0; *count = 0;
        qint64 samples = 8192; unsigned seed = 1;
        meter.pull(0.0, samples, 48000);
        for (double t = periodMs; t < 12640.0; t += periodMs) {
            samples += qRound(periodMs * 48.0);
            seed = seed * 1103515245u + 12345u;
            const double late = jitterMs * ((seed >> 16) % 1000) / 1000.0;
            const double gap = meter.pull(t * (1.0 + driftPpm * 1e-6) + (t >= stallAtMs ? stallMs : 0.0) + late, samples, 48000);
            if (gap > 0.0) { ++*count; total += gap; }
        }
        if (const double gap = meter.finish(); gap > 0.0) { ++*count; total += gap; }
        return total;
    };
    for (double period : {16.0 / 3.0, 64.0 / 3.0}) {
        int count = 0;
        const bool quiet = gapRun(period, 1e9, 0.0, 12.0, 200.0, &count) == 0.0 && count == 0;
        const double small = gapRun(period, 760.0, 16.0, 1.0, 0.0, &count); const bool one = count == 1 && std::abs(small - 16.0) < 2.0;
        const double brief = gapRun(period, 5000.0, 5.33, 0.5, 100.0, &count); const bool two = count == 1 && std::abs(brief - 5.33) < 1.5;
        const double late = gapRun(period, 12300.0, 16.0, 0.5, 0.0, &count);   // closed by finish()
        const bool end = count == 1 && std::abs(late - 16.0) < 1.5;
        ok &= end; if (!end) std::cout << "FAIL gap meter: gap near the end, " << late << " ms\n";
        std::cout << (quiet && one && two ? "PASS " : "FAIL ") << "gap meter, period " << period << " ms: jitter quiet, 16 ms -> "
                  << small << ", 5.3 ms -> " << brief << '\n';
        ok &= quiet && one && two;
    }
    return ok ? 0 : 1;
}
