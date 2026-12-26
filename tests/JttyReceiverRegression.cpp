// SPDX-License-Identifier: GPL-3.0-or-later
// JTTY receiver on synthetic signals. Sensitivity and busy bands were compared with WSJT-X 3.3.0-beta14 on the same
// recordings (m3-testtools/jtty-ref).
#include "modems/jtty/JttyReceiver.h"
#include "modems/jtty/tx/JttyTransmitter.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>

using namespace M3Jtty;
static int failures = 0;
#define CHECK(c) do { if (!(c)) { ++failures; std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); } } while (0)

struct Band
{
    explicit Band(double seconds) : x(std::size_t(seconds * 12000), 0.0f) {}
    void add(const std::vector<Frame> &frames, double at, double hz, double snr, int lostFrame = -1)
    {
        JttyTransmitter tx(frames, false, 12000, hz);
        std::vector<float> w(frames.size() * std::size_t(kFrameSymbols * 384));
        tx.generate(w.data(), int(w.size()));
        const double amplitude = noise * std::sqrt(2.0 * 2500.0 / 6000.0) * std::pow(10.0, snr / 20.0) / 0.95;
        for (std::size_t i = 0; i < w.size(); ++i)
            if (int(i / std::size_t(kFrameSymbols * 384)) != lostFrame) x.at(std::size_t(at * 12000) + i) += float(amplitude * double(w[i]));
    }
    void addNoise(unsigned seed)
    {
        std::mt19937 r(seed);
        for (float &v : x) { double g = -6.0; for (int k = 0; k < 12; ++k) g += double(r()) / 4294967296.0; v += float(noise * g); }
    }
    static constexpr double noise = 0.03;
    std::vector<float> x;
};

static std::map<std::uint64_t, Receiver::Message> receive(const std::vector<float> &x, int *updates = nullptr)
{
    std::map<std::uint64_t, Receiver::Message> all;
    Receiver rx([&](const Receiver::Message &m) {
        if (updates) ++*updates;
        CHECK(!all.count(m.id) || !all[m.id].ended);                                 // nothing after the end
        CHECK(!all.count(m.id) || m.text.size() >= all[m.id].text.size());           // it only grows
        all[m.id] = m;
    });
    rx.process(nullptr, 100);
    for (std::size_t i = 0; i < x.size(); i += 1000) rx.process(x.data() + i, std::min<std::size_t>(1000, x.size() - i));
    rx.finish();
    for (const auto &m : all) CHECK(m.second.ended);
    return all;
}
static const Receiver::Message *find(const std::map<std::uint64_t, Receiver::Message> &all, const std::string &text)
{
    for (const auto &m : all) if (m.second.text == text) return &m.second;
    return nullptr;
}

int main()
{
    {   // the code alone: right for a clean frame, silent for noise
        FecDecoder fec;
        DataCorrelations full{}, half{};
        const Frame sent = packText("HELLO").frames[0];
        const auto tones = encodeData(sent);
        for (std::size_t s = 0; s < full.size(); ++s) { full[s][std::size_t(tones[s])] = 1.0f; half[s][std::size_t(tones[s])] = 1.0f; }
        Frame got = 0;
        CHECK(fec.decode(full, half, &got) && got == sent);
        for (int s : {3, 17, 30, 44}) std::swap(full[std::size_t(s)][0], full[std::size_t(s)][std::size_t(tones[std::size_t(s)] ? tones[std::size_t(s)] : 1)]);
        got = 0;
        CHECK(fec.decode(full, half, &got) && got == sent);
        CHECK(!fec.decode(DataCorrelations{}, DataCorrelations{}, &got));
        full[0][0] = half[0][0] = NAN;
        CHECK(!fec.decode(full, half, &got));
    }
    {   // several stations at once, one weak and close to a strong one, growing text, SNR and times
        Band b(16);
        b.add(packText("CQ DO3BOX CQ HELLO WORLD").frames, 1.0, 1500.0, 0.0);
        b.add(packText("K1ABC DE W9XYZ").frames, 2.3, 700.0, -10.0);
        b.add(packText("NAME IS PETER").frames, 1.4, 1700.0, -8.0);
        b.addNoise(1);
        int updates = 0;
        const auto all = receive(b.x, &updates);
        const auto *a = find(all, "CQ DO3BOX CQ HELLO WORLD");
        CHECK(a && std::fabs(a->frequencyHz - 1500.0) < 1.5 && std::fabs(a->startSeconds - 1.0) < 0.02 && std::fabs(a->snrDb) < 3.0 && a->complete);
        CHECK(find(all, "K1ABC DE W9XYZ") && find(all, "NAME IS PETER") && all.size() == 3 && updates > 5);
    }
    {   // text typed while sending: filler in front, between and behind is not shown
        std::vector<Frame> f{fillerFrame()};
        for (Frame x : packText("GOOD EVENING ", false).frames) f.push_back(x);
        f.push_back(fillerFrame()); f.push_back(fillerFrame());
        for (Frame x : packText("PETER HW?", true).frames) f.push_back(x);
        Band b(20);
        b.add(f, 0.5, 1000.0, 0.0);
        b.addNoise(2);
        const auto all = receive(b.x);
        CHECK(all.size() == 1 && find(all, "GOOD EVENING PETER HW?"));
    }
    {   // a lost frame is marked, the message goes on
        Band b(14);
        const auto m = packText("ABCDEFGHIJKLMNOPQRSTUVWXY");
        CHECK(m.frames.size() == 5);
        b.add(m.frames, 1.0, 2000.0, 0.0, 2);
        b.addNoise(3);
        CHECK(find(receive(b.x), "ABCDEFGHIJ ... PQRSTUVWXY"));
    }
    {   // noise, silence and broken samples: nothing
        Band b(20);
        b.addNoise(4);
        CHECK(receive(b.x).empty());
        CHECK(receive(std::vector<float>(60000, 0.0f)).empty() && receive(std::vector<float>(60000, NAN)).empty());
    }
    {   // reset forgets a message in progress
        Band b(12);
        b.add(packText("CQ DO3BOX CQ HELLO WORLD").frames, 0.5, 1500.0, 3.0);
        int updates = 0;
        Receiver rx([&](const Receiver::Message &) { ++updates; });
        rx.process(b.x.data(), 40000);
        CHECK(updates > 0);
        rx.reset(); updates = 0;
        rx.finish();
        CHECK(updates == 0 && rx.lagSeconds() == 0.0);
        rx.setSettings({3000, 200, NAN, NAN});   // nonsense is limited, not used
        rx.process(b.x.data(), b.x.size());
    }
    if (failures == 0) std::puts("JTTY receiver regression OK");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
