// SPDX-License-Identifier: GPL-3.0-or-later
#include "JttyFec.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace M3Jtty {
namespace {

constexpr int kStates = 512;
constexpr int kWidth = 4;            // paths kept per state
constexpr int kTurns = 2;
constexpr int kHypotheses = 4;       // best words that may pass the CRC
constexpr int kReservedBit = 32;     // counted from 0
constexpr double kNoMetric = -std::numeric_limits<double>::infinity();

// The low 46 bits hold the information bits decided so far (first bit highest), above them the state the path began in.
struct Path
{
    double metric = kNoMetric;
    std::uint64_t key = 0;
    bool valid() const { return metric != kNoMetric; }
};
bool before(const Path &a, const Path &b) { return a.metric > b.metric || (a.metric == b.metric && a.key < b.key); }

std::uint64_t originKey(int state) { return std::uint64_t(state) << kDataSymbols; }

} // namespace

struct FecDecoder::Trellis
{
    explicit Trellis(int blockLength) : length(blockLength), previous(kStates), current(kStates)
    {
        // Tones sent from every state for every input word, for the usual and for the shorter last block.
        for (int n = 1; n <= length; ++n) {
            auto &table = tones[std::size_t(n)];
            table.resize(std::size_t(kStates) << n);
            for (int state = 0; state < kStates; ++state) for (int word = 0; word < (1 << n); ++word) {
                unsigned reg = unsigned(state);
                int sequence = 0;
                for (int i = n - 1; i >= 0; --i) {
                    reg = ((reg << 1) | unsigned((word >> i) & 1)) & 0x3FF;
                    const int a = parity(reg & 01167), b = parity(reg & 01545);
                    sequence = 4 * sequence + 2 * a + (a ^ b);
                    reg &= 0x1FF;
                }
                table[(std::size_t(state) << n) + std::size_t(word)] = std::uint8_t(sequence);
            }
        }
    }
    static int parity(unsigned v) { int p = 0; for (; v; v &= v - 1) p ^= 1; return p; }

    const int length;
    std::array<std::vector<std::uint8_t>, 5> tones;
    std::vector<std::array<Path, kWidth>> previous, current;
    std::vector<std::array<double, 256>> energies;
};

FecDecoder::FecDecoder() : m_trellis{std::make_unique<Trellis>(1), std::make_unique<Trellis>(2), std::make_unique<Trellis>(4)} {}
FecDecoder::~FecDecoder() = default;

bool FecDecoder::decode(const DataCorrelations &full, const DataCorrelations &half, Frame *frame)
{
    for (const auto &trellis : m_trellis) if (decodeWith(*trellis, full, frame)) return true;
    return decodeWith(*m_trellis[0], half, frame);
}

bool FecDecoder::decodeWith(Trellis &t, const DataCorrelations &correlations, Frame *frame)
{
    const int blocks = (kDataSymbols + t.length - 1) / t.length;
    const auto lengthOf = [&](int block) { return std::min(t.length, kDataSymbols - block * t.length); };
    t.energies.resize(std::size_t(blocks));
    for (int block = 0; block < blocks; ++block) {
        const int n = lengthOf(block);
        for (int sequence = 0; sequence < (1 << (2 * n)); ++sequence) {
            std::complex<float> sum(0.0f, 0.0f);
            for (int i = 0; i < n; ++i) sum += correlations[std::size_t(block * t.length + i)][std::size_t((sequence >> (2 * (n - 1 - i))) & 3)];
            const double energy = double(std::norm(sum)) / n;
            if (!std::isfinite(energy)) return false;
            t.energies[std::size_t(block)][std::size_t(sequence)] = energy;
        }
    }
    for (int state = 0; state < kStates; ++state) {
        t.previous[std::size_t(state)].fill(Path());
        t.previous[std::size_t(state)][0] = {0.0, originKey(state)};
    }
    for (int turn = 0; turn < kTurns; ++turn) {
        for (int state = 0; state < kStates; ++state)
            for (Path &p : t.previous[std::size_t(state)]) if (p.valid()) p.key = originKey(state);
        for (int block = 0; block < blocks; ++block) {
            const int n = lengthOf(block), first = block * t.length, shift = kDataSymbols - first - n;
            const auto &energy = t.energies[std::size_t(block)];
            const auto &tones = t.tones[std::size_t(n)];
            const bool holdsReserved = first <= kReservedBit && kReservedBit < first + n;
            for (int end = 0; end < kStates; ++end) {
                auto &best = t.current[std::size_t(end)];
                best.fill(Path());
                const int word = end & ((1 << n) - 1);
                const std::uint64_t bits = std::uint64_t(word) << shift;
                if (holdsReserved && ((bits >> (kDataSymbols - 1 - kReservedBit)) & 1)) continue;
                for (int state = end >> n; state < kStates; state += kStates >> n) {
                    const double gain = energy[tones[(std::size_t(state) << n) + std::size_t(word)]];
                    for (const Path &p : t.previous[std::size_t(state)]) {
                        if (!p.valid()) break;
                        const Path next{p.metric + gain, p.key | bits};
                        if (!before(next, best[kWidth - 1])) { if (next.metric < best[kWidth - 1].metric) break; continue; }
                        if (block == 0) {   // the new turn may have made paths of a state equal
                            bool known = false;
                            for (Path &b : best) if (b.valid() && b.key == next.key) { known = true; b.metric = std::max(b.metric, next.metric); }
                            if (known) { std::sort(best.begin(), best.end(), before); continue; }
                        }
                        int slot = kWidth - 1;
                        for (; slot > 0 && before(next, best[std::size_t(slot - 1)]); --slot) best[std::size_t(slot)] = best[std::size_t(slot - 1)];
                        best[std::size_t(slot)] = next;
                    }
                }
            }
            std::swap(t.previous, t.current);
        }
    }

    // Closed paths, scored again over one frame only.
    std::vector<Path> words;
    constexpr std::uint64_t kInformation = (std::uint64_t(1) << kDataSymbols) - 1;
    for (int state = 0; state < kStates; ++state) for (const Path &p : t.previous[std::size_t(state)]) {
        if (!p.valid() || int(p.key >> kDataSymbols) != state) continue;
        const std::uint64_t info = p.key & kInformation;
        double metric = 0.0;
        int at = state;   // the last nine bits, as the path is closed
        for (int block = 0; block < blocks; ++block) {
            const int n = lengthOf(block);
            const int word = int((info >> (kDataSymbols - block * t.length - n)) & ((1u << n) - 1));
            metric += t.energies[std::size_t(block)][t.tones[std::size_t(n)][(std::size_t(at) << n) + std::size_t(word)]];
            at = ((at << n) | word) & (kStates - 1);
        }
        words.push_back({metric, info});
    }
    std::sort(words.begin(), words.end(), before);
    words.erase(std::unique(words.begin(), words.end(), [](const Path &a, const Path &b) { return a.key == b.key; }), words.end());
    for (std::size_t i = 0; i < words.size() && i < kHypotheses; ++i) {
        std::array<int, kDataSymbols> bits{};
        for (int b = 0; b < kDataSymbols; ++b) bits[std::size_t(b)] = int((words[i].key >> (kDataSymbols - 1 - b)) & 1);
        if (!crcMatches(bits)) continue;
        *frame = words[i].key >> 12;
        return *frame != 0;
    }
    return false;
}

} // namespace M3Jtty
