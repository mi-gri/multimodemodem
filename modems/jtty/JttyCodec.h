// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

// JTTY source encoding, CRC-12 and tail-biting convolutional code. C++ port of lib/jtty of WSJT-X 3.3.0-beta14
// (GPL-3.0-or-later); the wire format is described there in jtty_source_encoding.txt. Plain ASCII, no Qt.
//
// A frame carries 34 bits: 32 bits of source (one "atom": a call action, a structured field or five characters), a
// reserved zero and the end-of-message flag. It is sent as 13 sync and 46 data symbols of 4-GFSK.
namespace M3Jtty {

constexpr int kSyncSymbols = 13;
constexpr int kDataSymbols = 46;
constexpr int kFrameSymbols = kSyncSymbols + kDataSymbols;
constexpr double kBaud = 31.25;
constexpr double kFrameSeconds = kFrameSymbols / kBaud;   // 1.888 s
constexpr double kToneSpacingHz = kBaud;
constexpr double kOccupiedBandwidthHz = 127.0;            // 99 % of the power, centred on the four tones
constexpr int kMaxFrames = 16;                            // frames of one message
constexpr int kMaxMessageLength = 80;                     // characters of one message

constexpr std::array<int, kSyncSymbols> kSyncTones{0, 2, 2, 3, 0, 0, 3, 2, 1, 3, 1, 2, 0};

using Frame = std::uint64_t;                              // 34 bits, bit 1 of the format is the most significant
using FrameTones = std::array<int, kFrameSymbols>;

struct PackedMessage
{
    bool ok = false;                 // false: nothing to send or more than kMaxFrames frames
    std::string text;                // the text as sent: upper case, single spaces, '#' for unknown characters
    std::vector<Frame> frames;
    std::vector<int> starts;         // first character of each frame in text
};

struct UnpackedFrame
{
    bool ok = false;                 // false: not a valid source word, never to be shown
    bool lastOfMessage = false;
    bool structured = false;         // one space follows before the next frame's text
    std::string text;                // five characters (with their spaces) or the rendered field
};

std::string normalizeText(const std::string &raw);        // first kMaxMessageLength characters
// @p separate: starts with a space, because the frame sent before it ended with a full word.
PackedMessage packText(const std::string &raw, bool endOfMessage = true, bool separate = false);
UnpackedFrame unpackFrame(Frame frame);

std::array<int, kDataSymbols> encodeData(Frame frame);    // CRC and convolutional code, tones 0..3
FrameTones frameTones(Frame frame);                       // sync and data
bool crcMatches(const std::array<int, kDataSymbols> &bits);   // 34 payload bits and 12 CRC bits

Frame fillerFrame();                                      // "<<<<<": sent while there is nothing to send
bool isFillerText(const std::string &text);

} // namespace M3Jtty
