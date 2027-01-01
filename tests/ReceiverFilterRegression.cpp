#include "dsp/WaterfallLeveler.h"
#include "rig/Ts890FilterQuery.h"
#include "rig/Ftx1Width.h"
#include "dsp/DspEngine.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>
#include <random>

int main()
{
    bool ok = true;
    auto check = [&](bool condition, const char *name) {
        std::cout << (condition ? "PASS " : "FAIL ") << name << '\n';
        ok = condition && ok;
    };
    // FTX-1 CAT Table 5: DATA 19 = 3200 Hz, 21 = 4000 Hz; SSB 23 = 4000 Hz.
    check(Ftx1Width::parseAnswer("SH0019;") == 19 && Ftx1Width::hzForIndex("PKTUSB", 19) == 3200,
          "FTX-1 DATA SH0019 is 3200 Hz");
    check(Ftx1Width::indexForHz("PKTUSB", 4000) == 21 && Ftx1Width::setCommand(21) == "SH0021;",
          "FTX-1 DATA 4000 Hz -> SH0021;");
    check(Ftx1Width::indexForHz("PKTUSB", 3000) == 18 && Ftx1Width::indexForHz("PKTUSB", 5000) == 21,
          "FTX-1 DATA 3000 Hz exact, 5000 Hz capped at 4000");
    check(Ftx1Width::indexForHz("USB", 4000) == 23 && Ftx1Width::indexForHz("USB", 3000) == 20 &&
          Ftx1Width::hzForIndex("USB", 23) == 4000, "FTX-1 SSB table");
    check(Ftx1Width::indexForHz("FM", 4000) == 0 && Ftx1Width::parseAnswer("SH024;") == -1 &&
          Ftx1Width::parseAnswer("?;") == -1 && Ftx1Width::hzForIndex("PKTUSB", 0) == 0,
          "FTX-1 rejects FM, malformed answers and default index");
    check(Ftx1Width::dataShiftForWidth(4000) == 2000 && Ftx1Width::dataShiftForWidth(3200) == 1600 &&
          Ftx1Width::dataShiftForWidth(3000) == 1500 && Ftx1Width::dataShiftForWidth(8000) == 3000,
          "FTX-1 DATA SHIFT is half the width (0 Hz to upper edge)");
    check(Ftx1Width::dataShiftSetCommand(2000) == "EX0104182000;" &&
          Ftx1Width::parseDataShiftAnswer("EX0104181500;") == 1500 &&
          Ftx1Width::parseDataShiftAnswer("EX010418;") == -1 && Ftx1Width::parseDataShiftAnswer("?;") == -1,
          "FTX-1 DATA SHIFT command and answer");
    Ts890FilterQuery query;
    bool complete = false;
    check(query.command("RTTY") == "SL0;" && query.accept("RTTY", "SL000;", complete) && complete && query.widthHz() == 250,
          "FSK actual 250 Hz, not backend nominal 500 Hz");
    query.reset();
    check(query.accept("CW", "SL002;", complete) && complete && query.widthHz() == 100, "CW width table");
    query.reset();
    check(query.command("PKTUSB") == "EX00612;" && query.accept("PKTUSB", "EX00612 001;", complete) && !complete,
          "DATA shift/width configuration");
    check(query.accept("PKTUSB", "SL005;", complete) && complete && query.widthHz() == 250, "DATA narrow width");
    query.reset();
    check(query.accept("PKTLSB", "EX00612 000;", complete) && !complete &&
          query.accept("PKTLSB", "SL012;", complete) && !complete && query.command("PKTLSB") == "SH0;" &&
          query.accept("PKTLSB", "SH0010;", complete) && complete && query.widthHz() == 500,
          "DATA high/low 1100..1600 Hz gives 500 Hz");
    query.reset();
    check(query.command("USB") == "EX00611;", "SSB uses separate menu from DATA");
    check(!query.accept("USB", "EX00612 001;", complete) && query.widthHz() == 0, "reject unrelated/stale reply");
    check(!query.accept("RTTY", "SL099;", complete) && query.widthHz() == 0, "reject preset sentinel");
    check(!query.accept("RTTY", "SL0+1;", complete) && !query.accept("CW", "SL002", complete), "reject malformed or truncated frame");
    check(query.command("FM").isEmpty(), "unsupported mode has no extra CAT traffic");
    for (int width : {100,250,500}) for (int center : {700,1500,2210}) for (bool cat : {false,true}) {
        constexpr std::size_t bins = 1024;
        const double binHz = 2900.0 / (bins - 1);
        std::vector<double> line(bins), inside;
        for (std::size_t i = 0; i < bins; ++i) {
            const double hz = 100.0 + i * binHz;
            const double skirt = std::max(0.0, std::abs(hz - center) - width / 2.0);
            line[i] = -85.0 - std::min(55.0, skirt * 0.8) +
                      1.35 * std::sin(.173*i) + .45 * std::cos(.071*i);
        }
        // One CW tone or the two RTTY tones: never make those peaks part of
        // the floor. +/-85 Hz matches the 170-Hz RTTY shift.
        const int tone = static_cast<int>((center - 100) / binHz);
        auto withSignal = line;
        withSignal[tone] += 32;
        if (width >= 250) {
            withSignal[tone - 30] += 24;
            withSignal[tone + 30] += 28;
        }
        WaterfallLeveler leveler;
        const auto result = leveler.update(withSignal, .05, binHz, cat ? width : 0);
        for (std::size_t i = 0; i < bins; ++i)
            if (std::abs(100.0 + i*binHz - center) < width*.3 && withSignal[i] == line[i])
                inside.push_back(withSignal[i] - result.baselineDb[i]);
        std::sort(inside.begin(), inside.end());
        const double median = inside[inside.size()/2];
        std::cout << "width=" << width << " center=" << center << " CAT=" << cat << " noise=" << median << '\n';
        check(result.narrowBandCorrected && median < 5 && median > -2 &&
              withSignal[tone] - result.baselineDb[tone] > 28 && !result.partialBand,
              "narrow filter: dark noise, preserved tone and frequency axis");
        for (double &x : withSignal) x += 17;
        const auto step = leveler.update(withSignal, .05, binHz, cat ? width : 0);
        double delta = 0;
        for (std::size_t i = 0; i < bins; ++i)
            delta = std::max(delta, std::abs(step.baselineDb[i] - result.baselineDb[i] - 17));
        check(delta < .01, "AGC step does not change colours");
    }
    // A single strong FFT-shaped tone on an unfiltered noise floor is not a
    // receiver passband, even when a stale/nominal narrow CAT hint is supplied.
    std::vector<double> carrier(1024, -90);
    for (std::size_t i = 0; i < carrier.size(); ++i)
        carrier[i] += 55 * std::exp(-std::pow((static_cast<double>(i)-400)/4, 2));
    WaterfallLeveler leveler;
    const auto result = leveler.update(carrier,.05,2.83,100);
    check(!result.narrowBandCorrected && carrier[400] - result.baselineDb[400] > 50, "strong carrier is not flattened");
    // Exercise the production FFT/interpolation/colour mapping with PCM, not
    // only idealized dB lines. Random independent quadratures model band noise.
    for (int width : {100,250,500}) for (bool cat : {false,true}) {
        DspEngine dsp;
        dsp.setNarrowBandDisplay(true);
        dsp.configureReceiverFilter("CW", cat ? width : 0, cat ? 2 : 0);
        std::vector<int> noiseColours;
        int signalColour = 0;
        QObject::connect(&dsp, &DspEngine::waterfallLineReady, [&](const QVector<quint8> &colours, double lo, double hi) {
            for (int i = 0; i < colours.size(); ++i) {
                const double hz = lo + (hi-lo)*i/(colours.size()-1);
                if (std::abs(hz-1500) < width*.35 && std::abs(hz-1500) > 22) noiseColours.push_back(colours[i]);
                if (std::abs(hz-1500) < 3) signalColour = std::max(signalColour, int(colours[i]));
            }
        });
        std::mt19937 random(890);
        std::normal_distribution<double> gaussian(0,1);
        AudioBlock block;
        block.samples.resize(8192);
        for (int i = 0; i < block.samples.size(); ++i) block.samples[i] = static_cast<float>(gaussian(random)*1e-6);
        for (int k = 1; k < 4096; ++k) {
            const double hz = k*48000.0/8192;
            if (std::abs(hz-1500) > width/2.0) continue;
            const double re = gaussian(random)*.0002, im = gaussian(random)*.0002;
            for (int i = 0; i < block.samples.size(); ++i) {
                const double phase = 6.283185307179586*k*i/8192;
                block.samples[i] += static_cast<float>(re*std::cos(phase)+im*std::sin(phase));
            }
        }
        for (int i = 0; i < block.samples.size(); ++i)
            block.samples[i] += static_cast<float>(.01*std::sin(6.283185307179586*1500*i/48000));
        dsp.processAudioBlock(block);
        std::sort(noiseColours.begin(),noiseColours.end());
        const int medianColour = noiseColours.empty() ? 255 : noiseColours[noiseColours.size()/2];
        std::cout << "PCM width=" << width << " CAT=" << cat << " noise colour=" << medianColour << " tone=" << signalColour << '\n';
        check(medianColour < 140 && signalColour > 200, "production FFT: narrow noise not saturated, carrier visible");
    }
    {
        // Zoom with real resolution: rows cover only the zoomed part, the FFT
        // grows up to the limit, and a signal filling half the zoom is not
        // taken for background by the flattening.
        DspEngine dsp;
        dsp.setTargetBinHz(1.5);
        dsp.setTargetRowSeconds(0.2);
        dsp.setColumns(1000);
        dsp.setMaxFftSize(65536);
        dsp.setZoomRange(1420.0, 1520.0);
        double rowMin = 0.0, rowMax = 0.0;
        QVector<quint8> last;
        QObject::connect(&dsp, &DspEngine::waterfallLineReady, [&](const QVector<quint8> &line, double a, double b) {
            last = line; rowMin = a; rowMax = b;
        });
        std::mt19937 rng(7);
        std::normal_distribution<float> noise(0.0f, 0.05f);
        double phase = 0.0;
        int tone = 0;
        for (int b = 0; b < 20 * 48000 / 1024; ++b) {
            AudioBlock block;
            block.sampleRate = 48000;
            block.captureGeneration = 1;
            block.firstSampleIndex = qint64(b) * 1024;
            block.firstSampleUtcNs = 1700000000000000000LL + qint64(b) * 1024 * 1000000000LL / 48000;
            block.samples.resize(1024);
            for (int i = 0; i < 1024; ++i) {
                const int n = b * 1024 + i;
                if (n % 7680 == 0) tone = (tone * 5 + 3) % 8;
                block.samples[i] = noise(rng) + 0.02f * static_cast<float>(std::sin(phase));
                phase += 6.283185307179586 * (1450.0 + 6.25 * tone) / 48000.0;
            }
            dsp.processAudioBlock(block);
        }
        int inside = 0, outside = 0;
        for (int x = 0; x < last.size(); ++x) {
            const double f = rowMin + (rowMax - rowMin) * x / (last.size() - 1);
            if (f > 1455.0 && f < 1490.0) inside = std::max(inside, int(last[x]));
            if (f < 1440.0 || f > 1505.0) outside += last[x];
        }
        const int outsideMean = outside / std::max(1, static_cast<int>(last.size() / 2));
        std::cout << "zoom rows " << rowMin << "-" << rowMax << " fft " << dsp.m_fftSize << " signal " << inside << " noise " << outsideMean << '\n';
        check(std::abs(rowMin - 1420.0) < 0.5 && std::abs(rowMax - 1520.0) < 0.5 && dsp.m_fftSize == 65536,
              "zoom: rows cover the zoomed part with a longer FFT");
        check(inside > 150 && inside > 2 * outsideMean, "zoom: signal filling the view stays visible");
    }
    {
        // TX monitor: the generated TX audio has no noise; it must not show
        // saturated skirts (RX flattening put the baseline near -240 dB).
        auto run = [](bool txMonitor, int &saturated, int &peak) {
            DspEngine dsp;
            dsp.setColumns(1000);
            QVector<quint8> last;
            QObject::connect(&dsp, &DspEngine::waterfallLineReady, [&](const QVector<quint8> &line, double, double) { last = line; });
            double phase = 0.0;
            for (int b = 0; b < 4 * 48000 / 1024; ++b) {
                AudioBlock block;
                block.sampleRate = 48000;
                block.captureGeneration = 2;
                block.firstSampleIndex = qint64(b) * 1024;
                block.firstSampleUtcNs = 1700000000000000000LL + qint64(b) * 1024 * 1000000000LL / 48000;
                block.samples.resize(1024);
                for (float &v : block.samples) { v = 0.5f * static_cast<float>(std::sin(phase)); phase += 6.283185307179586 * 1500.0 / 48000.0; }
                if (txMonitor) dsp.processTxMonitorBlock(block); else dsp.processAudioBlock(block);
            }
            saturated = 0;
            peak = 0;
            for (quint8 v : last) { if (v >= 250) ++saturated; peak = std::max(peak, int(v)); }
        };
        int satRx = 0, peakRx = 0, satTx = 0, peakTx = 0;
        run(false, satRx, peakRx);
        run(true, satTx, peakTx);
        std::cout << "clean tone: RX path saturated columns " << satRx << ", TX monitor " << satTx << " (peak " << peakTx << ")\n";
        check(satTx == 0 && peakTx >= 180 && satRx > satTx, "TX monitor: clean TX tone visible without saturated skirts");
    }
    {
        // P-70-W: own TX that fills most of the display (MSK144: 2000 baud, +-500 Hz) is shown; pauses stay black.
        DspEngine dsp;
        dsp.setColumns(1000);
        dsp.setDisplayRange(0, 3000);
        QVector<int> lit;
        QVector<quint8> middle;
        QObject::connect(&dsp, &DspEngine::waterfallLineReady, [&](const QVector<quint8> &line, double, double) {
            lit.append(int(std::count_if(line.cbegin(), line.cend(), [](quint8 v) { return v > 60; })));
            if (lit.size() == 30 && middle.isEmpty()) middle = line;   // of the first, strong transmission
        });
        double phase = 0.0;
        unsigned bits = 1;
        qint64 index = 0;
        auto send = [&](double seconds, double amplitude, bool pause) {
            lit.clear();
            for (int b = 0; b < seconds * 48000 / 1024; ++b) {
                AudioBlock block;
                block.sampleRate = 48000;
                block.firstSampleIndex = index;
                block.samples.resize(1024);
                for (float &v : block.samples) {
                    if (index % 24 == 0) bits = index / 24 % 144 == 0 ? 1u : bits * 1664525u + 1013904223u;   // one 72 ms frame, repeated
                    phase += 6.283185307179586 * ((bits >> 30 & 1) ? 2000.0 : 1000.0) / 48000.0;
                    v = pause ? 1.0e-6f * float(int(bits >> 16 & 255) - 128) : float(amplitude * std::sin(phase));
                    ++index;
                }
                dsp.processTxMonitorBlock(block);
            }
        };
        send(4, 0.5, false);
        const int strong = lit.value(lit.size() / 2);
        send(4, 0.0, true);
        const int pause = lit.value(lit.size() - 2);
        std::cout << "MSK144-like TX: lit columns " << strong << " of 1000, pause " << pause << "\n";
        check(strong > 150 && strong < 900, "TX monitor: a broad signal (MSK144) is visible");
        // The repeated frame is a comb of lines; shown is an even band, strongest in the middle, no bar code.
        int step = 0, weakest = 255;
        for (int x = 334; x < 667; ++x) { step = std::max(step, std::abs(int(middle.value(x)) - int(middle.value(x - 1)))); weakest = std::min(weakest, int(middle.value(x))); }
        std::cout << "MSK144-like TX: largest step between columns " << step << ", weakest column 1000-2000 Hz " << weakest << "\n";
        check(step <= 8 && weakest > 100 && middle.value(20) == 0 && middle.value(980) == 0, "TX monitor: a repeated broad frame is an even band");
        check(pause == 0, "TX monitor: residue in a pause stays black");
    }
    return ok ? 0 : 1;
}
