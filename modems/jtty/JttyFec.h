// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "JttyCodec.h"

#include <complex>
#include <memory>

namespace M3Jtty {

using ToneSet = std::array<std::complex<float>, 4>;           // correlation of one symbol with the four tones
using DataCorrelations = std::array<ToneSet, kDataSymbols>;

// List decoder for the tail-biting code of a JTTY frame (wrap-around Viterbi, four paths per state, two turns), as
// jtty_tbcc_decoder/jtty_tbcc_list_decoder of WSJT-X 3.3.0-beta14. Tried one after the other: phase-coherent sums over
// 1, 2 and 4 symbols, then the energies of half symbols. A word counts only if its CRC and the reserved bit are right
// and it is among the best four. One object per thread.
class FecDecoder
{
public:
    FecDecoder();
    ~FecDecoder();
    // @p half: per tone the root of the summed half-symbol energies, as a real number.
    bool decode(const DataCorrelations &full, const DataCorrelations &half, Frame *frame);

private:
    struct Trellis;
    bool decodeWith(Trellis &trellis, const DataCorrelations &correlations, Frame *frame);
    std::array<std::unique_ptr<Trellis>, 3> m_trellis;
};

} // namespace M3Jtty
