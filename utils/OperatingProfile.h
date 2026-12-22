// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Operating profile chosen at the program start (B 22.12.2026, P-51). Set once in main() before anything reads the
// settings; never stored as a setting of a normal configuration.
//   Standard  amateur radio (no parameter)
//   Cb        --cb: CB callsigns, own configurations and logbook; transmits only within the CB range
//   Emcomm    --emcomm: emergency traffic; no band limits, no automatic transmissions, settings are not saved

#include <QString>

namespace M3Profile {

enum class Kind { Standard, Cb, Emcomm };

inline Kind &active()
{
    static Kind kind = Kind::Standard;
    return kind;
}
inline bool isStandard() { return active() == Kind::Standard; }
inline bool isCb() { return active() == Kind::Cb; }
inline bool isEmcomm() { return active() == Kind::Emcomm; }

/// International CB range (no rules per country): 26.330-27.410 MHz (New Zealand, Germany, CEPT, USA) and
/// 27.595-27.997 MHz (United Kingdom).
inline bool inCbRange(double hz)
{
    return (hz >= 26330000.0 && hz <= 27410000.0) || (hz >= 27595000.0 && hz <= 27997000.0);
}
inline QString cbBand() { return QStringLiteral("11m"); }

} // namespace M3Profile
