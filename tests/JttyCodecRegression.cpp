// SPDX-License-Identifier: GPL-3.0-or-later
// JTTY codec and transmitter. The frame values are the published vectors of the format, the tones and the signal
// checks were compared with WSJT-X 3.3.0-beta14.
#include "modems/jtty/JttyCodec.h"
#include "modems/jtty/tx/JttyTransmitter.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace M3Jtty;
static int failures = 0;
#define CHECK(c) do { if (!(c)) { ++failures; std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static std::string decodeTones(const std::vector<float> &x, int fs, double f0)   // strongest tone per symbol
{
    std::string s;
    const int n = int(std::lround(fs / kBaud));
    for (std::size_t at = 0; at + std::size_t(n) <= x.size(); at += std::size_t(n)) {
        int best = 0; double top = -1;
        for (int t = 0; t < 4; ++t) {
            double re = 0, im = 0;
            for (int i = n / 8; i < n - n / 8; ++i) {
                const double p = 6.283185307179586 * (f0 + t * kToneSpacingHz) * i / fs;
                re += double(x[at + std::size_t(i)]) * std::cos(p); im += double(x[at + std::size_t(i)]) * std::sin(p);
            }
            if (re * re + im * im > top) { top = re * re + im * im; best = t; }
        }
        s += char('0' + best);
    }
    return s;
}
static std::string expected(const std::vector<Frame> &frames)
{
    std::string s;
    for (Frame f : frames) for (int t : frameTones(f)) s += char('0' + t);
    return s;
}
static std::vector<float> run(JttyTransmitter &tx, int samples)   // in uneven blocks, as an audio device asks
{
    std::vector<float> x(static_cast<std::size_t>(samples));
    int n = 0;
    for (int k = 0; n < samples && !tx.isFinished(); ++k) n += tx.generate(x.data() + n, std::min(samples - n, 100 + (k * 977) % 3000));
    x.resize(std::size_t(n));
    return x;
}

int main()
{
    const auto one = [](const char *t) { const PackedMessage m = packText(t); return m.ok && m.frames.size() == 1 ? m.frames[0] : Frame(0); };
    CHECK(one("CQ K1ABC CQ") == 0x026F78D41);
    CHECK(one("1D EMA") == 0x082C58029);
    CHECK(one("AGN?") == 0x000000049);
    CHECK(one("fn42") == 0x04A198049);
    CHECK(one("HELLO") == 0x11395558D);
    CHECK(unpackFrame(0x20007B009).text == "599 123" && unpackFrame(0x20007B009).lastOfMessage);
    CHECK(unpackFrame(0x20007B008).text == "599 123" && !unpackFrame(0x20007B008).lastOfMessage);
    CHECK(unpackFrame(0x2001BA019).text == "599 CA");
    CHECK(unpackFrame(0x00B790D29).text == "599 05 NWT");
    CHECK(unpackFrame(0x204E42D39).text == "599 156 1749");
    CHECK(!unpackFrame(0).ok && !unpackFrame(0x11395558F).ok && !unpackFrame(0x20007B089).ok);   // empty, reserved bits
    CHECK(packText("  cq   do3box cq  ").text == "CQ DO3BOX CQ" && packText("cq do3box cq").frames.size() == 1);
    CHECK(packText("Grüße").text.find('#') != std::string::npos && !packText("   ").ok);
    CHECK(packText("DO3BOX DE K1ABC GOOD EVENING", false).ok && !(packText("K1ABC HELLO", false).frames.back() & 1));
    {   // words handed over one after the other stay apart
        const PackedMessage a = packText("HELLO", false), b = packText("K1ABC", true, true);
        CHECK(a.ok && b.ok && b.text == " K1ABC" && a.frames.size() == 1 && b.frames.size() == 2);
        CHECK((unpackFrame(a.frames[0]).text + unpackFrame(b.frames[0]).text + unpackFrame(b.frames[1]).text).substr(0, 11) == "HELLO K1ABC");
    }
    {   // what is sent is what is read
        const PackedMessage m = packText("K1ABC DE DO3BOX UR 599 IN JO31 NAME IS MICHAEL, HW? QSL TU");
        std::string text;
        for (Frame f : m.frames) { const UnpackedFrame u = unpackFrame(f); CHECK(u.ok); text += u.text + (u.structured ? " " : ""); }
        CHECK(m.ok && text.substr(0, m.text.size()) == m.text);
    }
    {   // one bit error is seen by the CRC
        std::array<int, kDataSymbols> bits{};
        CHECK(crcMatches(bits)); bits[5] = 1; CHECK(!crcMatches(bits));
    }
    for (int fs : {48000, 12000}) {   // finished text: tones, length, level, continuous signal
        const PackedMessage m = packText("CQ DO3BOX CQ HELLO");
        JttyTransmitter tx(m.frames, false, fs, 1500.0);
        const auto x = run(tx, fs * 10);
        CHECK(tx.generationSucceeded() && tx.isFinished() && tx.queue()->status().finished);
        CHECK(int(x.size()) == int(m.frames.size()) * kFrameSymbols * fs * 4 / 125);
        CHECK(decodeTones(x, fs, 1500.0) == expected(m.frames));
        float peak = 0, step = 0;
        for (std::size_t i = 1; i < x.size(); ++i) { peak = std::max(peak, std::fabs(x[i])); step = std::max(step, std::fabs(x[i] - x[i - 1])); }
        CHECK(peak <= 0.9501f && std::fabs(x.front()) < 1e-6f && std::fabs(x.back()) < 0.01f);
        CHECK(step <= 0.95f * 2.0f * float(std::sin(3.14159265 * 1600.0 / fs)) + 1e-4f);   // no jump, also between frames
        CHECK(!tx.queue()->append(m.frames));   // over: nothing is taken any more
    }
    {   // open transmission: filler, text while sending, end
        const int fs = 12000, frame = kFrameSymbols * 384;
        JttyTransmitter tx({}, true, fs, 1000.0);
        auto q = tx.queue();
        auto x = run(tx, frame + frame / 2);
        CHECK(q->status().filler && q->status().open && q->status().begun == 0);
        const PackedMessage a = packText("K1ABC", false), b = packText("TU", true);
        CHECK(q->append(a.frames) && q->status().queued == 1);
        const auto y = run(tx, frame);
        CHECK(q->status().begun == 1 && !q->status().filler);
        CHECK(q->append(b.frames)); q->close();
        const auto z = run(tx, frame * 9);
        x.insert(x.end(), y.begin(), y.end()); x.insert(x.end(), z.begin(), z.end());
        CHECK(tx.isFinished() && q->status().begun == 2 && !q->status().idleLimit && !q->append(a.frames));
        CHECK(decodeTones(x, fs, 1000.0) == expected({fillerFrame(), fillerFrame(), a.frames[0], b.frames[0]}));
    }
    {   // nobody types: ends by itself after the limit
        const int fs = 12000, frame = kFrameSymbols * 384;
        JttyTransmitter tx({}, true, fs, 1000.0);
        const auto x = run(tx, frame * (JttyTransmitter::kMaxFillerFrames + 5));
        CHECK(tx.isFinished() && int(x.size()) == frame * JttyTransmitter::kMaxFillerFrames && tx.queue()->status().idleLimit);
        // Long filler is cut into messages, so that no receiver runs out of characters.
        CHECK(tx.queue()->status().messageLength < 60 && decodeTones(x, fs, 1000.0).find(expected({fillerFrame() | 1})) != std::string::npos);
    }
    CHECK(!JttyTransmitter({}, false, 48000, 1500.0).generationSucceeded() && !JttyTransmitter({}, true, 48000, 20.0).generationSucceeded());
    CHECK(JttyTransmitter({}, true, 48000, 20.0).isFinished() && !JttyTransmitter({}, true, 48000, NAN).generationSucceeded());
    double low = 0, high = 0;
    CHECK(JttyTransmitter({}, true, 48000, 1500.0).occupiedAudioRange(&low, &high) && low < 1500.0 && high > 1593.75 && std::fabs(high - low - 127.0) < 1e-9);
    if (failures == 0) std::puts("JTTY codec regression OK");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
