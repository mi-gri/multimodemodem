// SPDX-License-Identifier: GPL-3.0-or-later
#include "JttyCodec.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace M3Jtty {
namespace {

constexpr char kAlphabet[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ +-./?!\"#$%,&*()_'=[]{}<>|:;";
static_assert(sizeof(kAlphabet) == 65, "64 characters");

constexpr int kSpecialCalls = 2063592;    // 28-bit call field: special tokens and
constexpr int kHashedCalls = 4194304;     // hashed calls come first; JTTY uses neither
constexpr int kMaxNumber = 131071;        // 17 bits
constexpr char kFillerCharacter = '<';    // five of them: nothing to send

const char *const kControl[] = {"AGN?", "CALL?", "AGN CALL", "NR?", "AGN NR", "EXCH?", "STATE?", "SECTION?", "ZONE?",
                                "GRID?", "RPRT?", "QSL TU", "TU", "QRZ?", "QSO B4", "WAIT", "NIL?", "OK?"};
constexpr int kControls = 18;

const char *const kSections[] = {
    "AB", "AK", "AL", "AR", "AZ", "BC", "CO", "CT", "DE", "EB", "EMA", "ENY", "EPA", "EWA", "GA", "GH", "IA", "ID", "IL", "IN",
    "KS", "KY", "LA", "LAX", "NS", "MB", "MDC", "ME", "MI", "MN", "MO", "MS", "MT", "NC", "ND", "NE", "NFL", "NH", "NL", "NLI",
    "NM", "NNJ", "NNY", "TER", "NTX", "NV", "OH", "OK", "ONE", "ONN", "ONS", "OR", "ORG", "PAC", "PR", "QC", "RI", "SB", "SC", "SCV",
    "SD", "SDG", "SF", "SFL", "SJV", "SK", "SNJ", "STX", "SV", "TN", "UT", "VA", "VI", "VT", "WCF", "WI", "WMA", "WNY", "WPA", "WTX",
    "WV", "WWA", "WY", "DX", "PE", "NB"};
constexpr int kSectionCount = 86;
static_assert(sizeof(kSections) / sizeof(kSections[0]) == kSectionCount, "ARRL sections");

// The numbers are part of the choice between equally short encodings.
enum Kind { None = -1, Call = 0, Number = 1, Location = 2, Pair = 3, NumberTime = 4, Control = 5, Grid = 6, Text = 7 };
enum NumberKind { Serial = 0, CqZone = 1, ItuZone = 2, Check = 5, LicenseYear = 6, Generic = 7 };
enum { LocationQth = 3, PairZoneLocation = 0, PairClassSection = 1 };

struct Atom
{
    int kind = None;
    int subtype = 0;
    int role = 0;       // 1: "599 " in front
    int value = 0;
    int value2 = 0;
    std::string text;
};

bool digit(char c) { return c >= '0' && c <= '9'; }
bool letter(char c) { return c >= 'A' && c <= 'Z'; }

int alphabetIndex(char c)
{
    const void *p = c == '\0' ? nullptr : std::memchr(kAlphabet, c, 64);
    return p == nullptr ? -1 : int(static_cast<const char *>(p) - kAlphabet);
}

// Calls the 28-bit field carries unchanged: one or two characters with a letter, a digit, one to three letters.
bool standardCall(const std::string &c)
{
    const int n = int(c.size());
    if (n < 3 || n > 6 || c[0] == 'Q') return false;
    const int area = digit(c[2]) ? 2 : digit(c[1]) ? 1 : -1;
    if (area < 0 || n - area - 1 < 1 || n - area - 1 > 3) return false;
    bool anyLetter = false;
    for (int i = 0; i < area; ++i) {
        if (!digit(c[i]) && !letter(c[i])) return false;
        anyLetter = anyLetter || letter(c[i]);
    }
    return anyLetter && std::all_of(c.begin() + area + 1, c.end(), letter);
}

int callToNumber(const std::string &call)
{
    std::string c = digit(call[2]) ? call : ' ' + call;
    c.resize(6, ' ');
    const auto suffix = [](char x) { return x == ' ' ? 0 : x - 'A' + 1; };
    const auto prefix = [](char x) { return x == ' ' ? 0 : digit(x) ? x - '0' + 1 : x - 'A' + 11; };
    int n = prefix(c[0]);
    n = 36 * n + prefix(c[1]) - 1;
    n = 10 * n + (c[2] - '0');
    for (int i = 3; i < 6; ++i) n = 27 * n + suffix(c[i]);
    return n + kSpecialCalls + kHashedCalls;
}

std::string numberToCall(int n)
{
    n -= kSpecialCalls + kHashedCalls;
    if (n < 0) return {};
    char c[6];
    for (int i = 5; i >= 3; --i) { const int d = n % 27; n /= 27; c[i] = d == 0 ? ' ' : char('A' + d - 1); }
    c[2] = char('0' + n % 10); n /= 10;
    c[1] = kAlphabet[n % 36]; n /= 36;
    if (n > 36) return {};
    c[0] = n == 0 ? ' ' : kAlphabet[n - 1];
    std::string call(c, 6);
    call.erase(call.find_last_not_of(' ') + 1);
    if (call[0] == ' ') call.erase(0, 1);
    return standardCall(call) ? call : std::string();
}

bool tokenToNumber(const std::string &t, std::uint32_t *value)
{
    if (t.size() != 2 && t.size() != 3) return false;
    std::uint32_t v = 0;
    for (char c : t) {
        if (!digit(c) && !letter(c)) return false;
        v = 36 * v + std::uint32_t(alphabetIndex(c));
    }
    *value = v;
    return t.size() == 2 || v >= 36 * 36;
}

bool numberToToken(std::uint32_t v, int n, std::string *token)
{
    if (v >= (n == 2 ? 36u * 36u : 36u * 36u * 36u) || (n == 3 && v < 36u * 36u)) return false;
    token->assign(std::size_t(n), '0');
    for (int i = n - 1; i >= 0; --i) { (*token)[std::size_t(i)] = kAlphabet[v % 36]; v /= 36; }
    return true;
}

bool validNumber(int kind, int value)
{
    if (kind < 0 || kind > 7 || value < 0 || value > kMaxNumber) return false;
    if (kind == CqZone) return value >= 1 && value <= 40;
    if (kind == ItuZone) return value >= 1 && value <= 90;
    return kind != LicenseYear || value <= 9999;
}

std::string padded(int value, int digits)
{
    char b[16];
    std::snprintf(b, sizeof b, "%0*d", digits, value);
    return b;
}

std::string renderNumber(int kind, int value)
{
    return padded(value, kind == Serial ? 3 : kind == CqZone || kind == ItuZone || kind == Check ? 2 : kind == LicenseYear ? 4 : 1);
}

bool packAtom(const Atom &a, bool last, Frame *frame)
{
    std::uint64_t word = 0;
    const auto structured = [&word](std::uint64_t body, int family) { word = 4 * (8 * body + std::uint64_t(family)) + 2; };
    const std::uint64_t role = std::uint64_t(a.role) << 26, subtype = std::uint64_t(a.subtype);
    std::uint32_t token = 0;
    switch (a.kind) {
    case Call:
        if (!standardCall(a.text)) return false;
        word = (std::uint64_t(callToNumber(a.text)) << 4) + 4 * (subtype % 4) + subtype / 4;
        break;
    case Number:
        if (!validNumber(a.subtype, a.value)) return false;
        structured(role + (subtype << 22) + (std::uint64_t(a.value) << 5), 0);
        break;
    case Location:
        if (!tokenToNumber(a.text, &token)) return false;
        structured(role + (subtype << 22) + (std::uint64_t(a.text.size() - 2) << 21) + (std::uint64_t(token) << 5), 1);
        break;
    case Pair:   // only class and section are sent
        if (a.subtype != PairClassSection || a.value < 1 || a.value > 32 || a.value2 < 1 || a.value2 > kSectionCount ||
            a.text.size() != 1 || a.text[0] < 'A' || a.text[0] > 'F') return false;
        structured((subtype << 24) + (((std::uint64_t(a.value) << 17) + (std::uint64_t(a.text[0] - 'A') << 14) + (std::uint64_t(a.value2) << 7)) << 1), 2);
        break;
    case Control:
        structured(subtype << 16, 4);
        break;
    case Grid: {
        const std::string &g = a.text;
        if (g.size() != 4 || g[0] < 'A' || g[0] > 'R' || g[1] < 'A' || g[1] > 'R' || !digit(g[2]) || !digit(g[3])) return false;
        const int index = (((g[0] - 'A') * 18 + g[1] - 'A') * 10 + g[2] - '0') * 10 + g[3] - '0';
        structured((std::uint64_t(1) << 23) + (std::uint64_t(a.role) << 22) + (std::uint64_t(index) << 7), 4);
        break;
    }
    case Text:
        for (std::size_t i = 0; i < 5; ++i) {
            const int c = alphabetIndex(i < a.text.size() ? a.text[i] : ' ');
            if (c < 0) return false;
            word = 64 * word + std::uint64_t(c);
        }
        word = 4 * word + 3;
        break;
    default:
        return false;
    }
    *frame = 4 * word + (last ? 1 : 0);
    return true;
}

bool unpackAtom(Frame frame, Atom *out)
{
    const std::uint64_t word = frame >> 2;
    if (frame >> 34 || (frame & 2) || word == 0) return false;
    const auto field = [](std::uint64_t v, int position, int bits) { return int((v >> position) & ((std::uint64_t(1) << bits) - 1)); };
    Atom a;
    const int type = int(word & 3);
    if (type <= 1) {
        const int n = field(word, 2, 2);
        if (type == 1 && n > 1) return false;
        a.kind = Call;
        a.subtype = n + 4 * type;
        a.text = numberToCall(field(word, 4, 28));
        if (a.text.empty()) return false;
        *out = a;
        return true;
    }
    if (type == 3) {
        a.kind = Text;
        for (int i = 4; i >= 0; --i) a.text += kAlphabet[field(word, 2 + 6 * i, 6)];
        *out = a;
        return true;
    }
    const std::uint64_t body = word >> 5;
    a.role = field(body, 26, 1);
    switch (field(word, 2, 3)) {
    case 0:
        a.kind = Number;
        a.subtype = field(body, 22, 4);
        a.value = field(body, 5, 17);
        if (field(body, 0, 5) != 0 || !validNumber(a.subtype, a.value)) return false;
        break;
    case 1:
        a.kind = Location;
        a.subtype = field(body, 22, 4);
        if (field(body, 0, 5) != 0 || a.subtype > 4 || !numberToToken(std::uint32_t(field(body, 5, 16)), field(body, 21, 1) + 2, &a.text)) return false;
        break;
    case 2: {
        a.kind = Pair;
        a.role = 0;
        a.subtype = field(body, 24, 3);
        const std::uint64_t pair = std::uint64_t(field(body, 1, 23));
        a.value = field(pair, 17, 6);
        if (body & 1) return false;
        if (a.subtype == PairZoneLocation) {
            if (a.value < 1 || a.value > 40 || !numberToToken(std::uint32_t(field(pair, 0, 16)), field(pair, 16, 1) + 2, &a.text)) return false;
        } else if (a.subtype == PairClassSection) {
            a.value2 = field(pair, 7, 7);
            if (a.value < 1 || a.value > 32 || field(pair, 14, 3) > 5 || a.value2 < 1 || a.value2 > kSectionCount || field(pair, 0, 7) != 0) return false;
            a.text = std::string(1, char('A' + field(pair, 14, 3)));
        } else {
            return false;
        }
        break;
    }
    case 3:
        a.kind = NumberTime;
        a.value = field(body, 12, 14);
        a.value2 = field(body, 1, 11);
        if ((body & 1) || a.value2 > 1439) return false;
        break;
    case 4: {
        const int subtype = field(body, 23, 4);
        if (subtype == 0) {
            a.kind = Control;
            a.role = 0;
            a.subtype = field(body, 16, 7);
            if (field(body, 0, 16) != 0 || a.subtype >= kControls) return false;
        } else if (subtype == 1) {
            int index = field(body, 7, 15);
            a.kind = Grid;
            a.role = field(body, 22, 1);
            if (field(body, 0, 7) != 0 || index >= 32400) return false;
            a.text = "AA00";
            a.text[3] = char('0' + index % 10); index /= 10;
            a.text[2] = char('0' + index % 10); index /= 10;
            a.text[1] = char('A' + index % 18);
            a.text[0] = char('A' + index / 18);
        } else {
            return false;
        }
        break;
    }
    default:
        return false;
    }
    *out = a;
    return true;
}

std::string render(const Atom &a)
{
    const std::string report = a.role == 1 ? "599 " : "";
    switch (a.kind) {
    case Call:
        switch (a.subtype) {
        case 0: return "CQ " + a.text + " CQ";
        case 1: return a.text;
        case 2: return "TU " + a.text + " CQ";
        case 3: return a.text + " TU";
        case 4: return a.text + " AGN?";
        default: return "TU NOW " + a.text;
        }
    case Number: return report + renderNumber(a.subtype, a.value);
    case Location: return report + a.text;
    case Pair:
        if (a.subtype == PairZoneLocation) return "599 " + padded(a.value, 2) + ' ' + a.text;
        return std::to_string(a.value) + a.text + ' ' + kSections[a.value2 - 1];
    case NumberTime: return report + padded(a.value, 3) + ' ' + padded(a.value2 / 60, 2) + padded(a.value2 % 60, 2);
    case Control: return kControl[a.subtype];
    case Grid: return report + a.text;
    default: return a.text;
    }
}

bool decimalValue(const std::string &t, int *value)
{
    if (t.empty() || t.size() > 6 || !std::all_of(t.begin(), t.end(), digit)) return false;
    *value = std::stoi(t);
    return *value <= kMaxNumber;
}

// Fewest frames for a normalized text: a dynamic program from its end over all fields that render exactly as written.
class Packer
{
public:
    explicit Packer(const std::string &text) : m_text(text), m_size(int(text.size())), m_cost(text.size() + 1, kNoCost), m_next(text.size() + 1, 0), m_choice(text.size() + 1)
    {
        m_cost[text.size()] = 0;
        for (m_at = m_size - 1; m_at >= 0; --m_at) {
            Atom a;
            a.kind = Text;
            a.text = m_text.substr(std::size_t(m_at), 5);
            consider(a, std::min(m_size, m_at + 5));
            if (m_at == 0 || m_text[std::size_t(m_at - 1)] == ' ') tryFields();
        }
    }
    bool fits() const { return m_cost[0] <= kMaxFrames; }
    int next(int at) const { return m_next[std::size_t(at)]; }
    const Atom &choice(int at) const { return m_choice[std::size_t(at)]; }

private:
    static constexpr int kNoCost = 999;

    void consider(const Atom &a, int next)
    {
        const std::size_t at = std::size_t(m_at);
        const int cost = 1 + m_cost[std::size_t(next)];
        if (cost > kMaxFrames || cost > m_cost[at]) return;
        if (cost == m_cost[at]) {   // equally short: a field before text, then the longer one, then the lower kind
            const Atom &best = m_choice[at];
            const bool text = a.kind == Text, bestText = best.kind == Text;
            const auto key = [](const Atom &x) { return 100 * x.kind + 2 * x.subtype + x.role; };
            if (text && !bestText) return;
            if (text == bestText && (next < m_next[at] || (next == m_next[at] && key(a) >= key(best)))) return;
        }
        m_cost[at] = cost;
        m_next[at] = next;
        m_choice[at] = a;
    }

    void offer(int kind, int subtype, int role, const std::string &text, int value = 0, int value2 = 0)
    {
        Atom a;
        a.kind = kind; a.subtype = subtype; a.role = role; a.text = text; a.value = value; a.value2 = value2;
        Frame frame = 0;
        if (!packAtom(a, false, &frame)) return;
        const std::string shown = render(a);
        if (m_text.compare(std::size_t(m_at), shown.size(), shown) != 0) return;
        const int end = m_at + int(shown.size());
        if (end < m_size && m_text[std::size_t(end)] != ' ') return;
        consider(a, end < m_size ? end + 1 : m_size);   // the receiver adds the space after a field
    }

    void tryFields()
    {
        std::vector<std::string> words;
        for (int from = m_at; from < m_size && words.size() < 3;) {
            const std::size_t space = m_text.find(' ', std::size_t(from));
            const int to = space == std::string::npos ? m_size : int(space);
            words.push_back(m_text.substr(std::size_t(from), std::size_t(to - from)));
            from = to + 1;
        }
        for (const std::string &w : words)
            for (int action = 0; action <= 5; ++action) offer(Call, action, 0, w);
        for (int i = 0; i < kControls; ++i) offer(Control, i, 0, {});
        for (int role = 0; role <= 1; ++role) {
            if (role == 1 && (words[0] != "599" || words.size() < 2)) continue;
            const std::string &field = words[std::size_t(role)];
            int value = 0;
            if (decimalValue(field, &value)) offer(Number, Generic, role, {}, value);
            if (field.size() == 4) offer(Grid, 0, role, field);
            if (role == 1 && std::any_of(field.begin(), field.end(), letter)) offer(Location, LocationQth, role, field);
        }
        const std::string &first = words[0];
        int count = 0;
        if (words.size() < 2 || first.size() < 2 || first.size() > 3 || !decimalValue(first.substr(0, first.size() - 1), &count)) return;
        for (int i = 0; i < kSectionCount; ++i)
            if (words[1] == kSections[i]) offer(Pair, PairClassSection, 0, first.substr(first.size() - 1), count, i + 1);
    }

    const std::string &m_text;
    int m_size = 0;
    int m_at = 0;
    std::vector<int> m_cost;
    std::vector<int> m_next;
    std::vector<Atom> m_choice;
};

unsigned crc12(Frame payload)
{
    unsigned r = 0;
    for (int i = 33; i >= 0; --i) {
        r ^= unsigned((payload >> i) & 1) << 11;
        r = ((r & 0x800) ? (r << 1) ^ 0x80F : r << 1) & 0xFFF;
    }
    return r;
}

int parity(unsigned v)
{
    int p = 0;
    for (; v; v &= v - 1) p ^= 1;
    return p;
}

} // namespace

std::string normalizeText(const std::string &raw)
{
    std::string text;
    for (char c : raw.substr(0, kMaxMessageLength)) {
        if (c == '\0' || c == '~') c = ' ';   // '~' marks a space on WSJT-X displays
        if (c >= 'a' && c <= 'z') c = char(c - 'a' + 'A');
        if (alphabetIndex(c) < 0) c = '#';
        if (c == ' ' && (text.empty() || text.back() == ' ')) continue;
        text += c;
    }
    if (!text.empty() && text.back() == ' ') text.pop_back();
    return text;
}

PackedMessage packText(const std::string &raw, bool endOfMessage, bool separate)
{
    PackedMessage m;
    m.text = normalizeText(raw);
    if (m.text.empty()) return m;
    if (separate) m.text.insert(m.text.begin(), ' ');
    const Packer packer(m.text);
    if (!packer.fits()) return m;
    const int size = int(m.text.size());
    for (int at = 0; at < size; at = packer.next(at)) {
        Frame frame = 0;
        if (!packAtom(packer.choice(at), endOfMessage && packer.next(at) >= size, &frame)) return m;
        m.frames.push_back(frame);
        m.starts.push_back(at);
    }
    m.ok = true;
    return m;
}

UnpackedFrame unpackFrame(Frame frame)
{
    UnpackedFrame u;
    Atom a;
    if (!unpackAtom(frame, &a)) return u;
    u.ok = true;
    u.lastOfMessage = frame & 1;
    u.structured = a.kind != Text;
    u.text = render(a);
    return u;
}

std::array<int, kDataSymbols> encodeData(Frame frame)
{
    // Rate 1/2, constraint length 10, generators 1167 and 1545 (octal); the register starts with the last nine bits.
    const std::uint64_t info = (frame << 12) | crc12(frame);
    unsigned reg = unsigned(info & 0x1FF);
    std::array<int, kDataSymbols> tones{};
    for (int i = 0; i < kDataSymbols; ++i) {
        reg = ((reg << 1) | unsigned((info >> (kDataSymbols - 1 - i)) & 1)) & 0x3FF;
        const int a = parity(reg & 01167), b = parity(reg & 01545);
        tones[std::size_t(i)] = a ? (b ? 2 : 3) : b;   // Gray code
    }
    return tones;
}

FrameTones frameTones(Frame frame)
{
    FrameTones tones{};
    std::copy(kSyncTones.begin(), kSyncTones.end(), tones.begin());
    const auto data = encodeData(frame);
    std::copy(data.begin(), data.end(), tones.begin() + kSyncSymbols);
    return tones;
}

bool crcMatches(const std::array<int, kDataSymbols> &bits)
{
    Frame payload = 0;
    unsigned crc = 0;
    for (int i = 0; i < 34; ++i) payload = (payload << 1) | std::uint64_t(bits[std::size_t(i)] & 1);
    for (int i = 34; i < kDataSymbols; ++i) crc = (crc << 1) | unsigned(bits[std::size_t(i)] & 1);
    return crc == crc12(payload);
}

Frame fillerFrame()
{
    Atom a;
    a.kind = Text;
    a.text.assign(5, kFillerCharacter);
    Frame frame = 0;
    packAtom(a, false, &frame);
    return frame;
}

bool isFillerText(const std::string &text) { return text == std::string(5, kFillerCharacter); }

} // namespace M3Jtty
