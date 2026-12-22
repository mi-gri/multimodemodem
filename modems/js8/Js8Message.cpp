// SPDX-License-Identifier: GPL-3.0-or-later
#include "Js8Message.h"
#include "../../utils/OperatingProfile.h"

#include "../../third_party/js8call_gpl/DecodedFrame.h"
#include "../../third_party/js8call_gpl/Jsc.h"
#include "../../third_party/js8call_gpl/Varicode.h"

#include <QMutex>
#include <QMutexLocker>
#include <QRegularExpression>
#include <atomic>
#include <utility>

namespace {
QMutex &varicodeMutex()
{
    static QMutex mutex;
    return mutex;
}
} // namespace

QVector<Js8Message::Frame> Js8Message::buildFrames(const QString &myCall, const QString &myGrid,
                                                   const QString &selectedCall, const QString &text,
                                                   Js8Mode::Submode submode, bool forceIdentify, bool forceData)
{
    QVector<Frame> frames;
    const QString clean = normalizeText(text);
    if (clean.isEmpty() || myCall.trimmed().isEmpty()) return frames;
    QMutexLocker locker(&varicodeMutex());
    const auto built = js8::Varicode::buildMessageFrames(myCall.trimmed().toUpper(), myGrid.trimmed().left(4).toUpper(),
                                                         selectedCall.trimmed().toUpper(), clean, forceIdentify,
                                                         forceData, int(submode));
    for (const auto &pair : built) {
        if (pair.first.size() != 12) continue;
        frames.append({pair.first, pair.second});
    }
    return frames;
}

QString Js8Message::preview(const QVector<Frame> &frames, Js8Mode::Submode submode)
{
    QString out;
    for (const Frame &f : frames) out += unpack(f.frame, f.bits, submode).text;
    return out;
}

Js8Message::Unpacked Js8Message::unpack(const QString &frame, int bits, Js8Mode::Submode submode)
{
    Unpacked u;
    u.first = (bits & First) != 0;
    u.last = (bits & Last) != 0;
    QMutexLocker locker(&varicodeMutex());
    js8::DecodedFrame d(frame, bits, int(submode));
    u.text = d.message();
    u.frameType = d.frameType();
    u.heartbeat = d.isHeartbeat();
    u.cq = d.isHeartbeat() && d.isAlt();
    u.compound = d.isCompound();
    if (d.isHeartbeat()) {
        u.from = d.compoundCall();
        u.grid = d.extra().trimmed();
    } else if (d.frameType() == js8::Varicode::FrameCompound) {
        u.from = d.compoundCall();
        u.grid = d.extra().trimmed();
    } else if (d.frameType() == js8::Varicode::FrameCompoundDirected) {
        const QStringList parts = d.directedMessage();
        u.directed = true;
        u.from = parts.value(0);   // "<....>": the call follows in a compound frame
        u.to = parts.value(1);
        u.command = parts.value(2);
        u.extra = parts.value(3);
    } else if (d.isDirectedMessage()) {
        const QStringList parts = d.directedMessage();
        u.directed = true;
        u.from = parts.value(0);
        u.to = parts.value(1);
        u.command = parts.value(2);
        u.extra = parts.value(3);
    }
    return u;
}

QString Js8Message::heartbeatText(const QString &myGrid)
{
    return QStringLiteral("HEARTBEAT %1").arg(myGrid.trimmed().left(4).toUpper()).trimmed();
}

QString Js8Message::cqText(const QString &myGrid)
{
    return QStringLiteral("CQ CQ CQ %1").arg(myGrid.trimmed().left(4).toUpper()).trimmed();
}

bool Js8Message::isValidCallsign(const QString &call)
{
    QMutexLocker locker(&varicodeMutex());
    return js8::Varicode::isValidCallsign(call.trimmed().toUpper(), nullptr);
}

static std::atomic<Js8Message::DxccPrefixLookup> dxccPrefixLookup{nullptr};

bool Js8Message::isPlausibleAmateurCall(const QString &call)
{
    static const QRegularExpression base(QStringLiteral("^(?:[A-Z]{1,2}|[0-9][A-Z]{1,2}|[A-Z][0-9])[0-9]{1,4}[A-Z]{1,5}$"));
    static const QRegularExpression modifier(QStringLiteral("^[A-Z0-9]{1,4}$"));
    const QString c = call.trimmed().toUpper();
    if (c.isEmpty() || c.size() > 16) return false;
    const QStringList parts = c.split(QLatin1Char('/'));
    if (parts.size() == 1) return base.match(c).hasMatch();
    // A compound call: one part is the callsign, every other part a short prefix or suffix (DL1ABC/P, DL1A/P,
    // VK2/DL1ABC, PA/DO3BOX/MM). No empty part ("C7P/YA199/", "/DL1ABC", "DL1ABC//P"): false decodes (P-50).
    if (parts.size() > 3) return false;
    QStringList candidates;
    for (const QString &part : parts) {
        if (base.match(part).hasMatch()) candidates << part;
        else if (!modifier.match(part).hasMatch()) return false;
    }
    if (candidates.size() <= 1) return candidates.size() == 1;
    // Several parts look like a callsign (B 21.12.): all but one must be known DXCC prefixes (VP2E/DL1ABC, not
    // DL1A/DL2XYZ). Without country data none is known and the call is refused.
    const DxccPrefixLookup lookup = dxccPrefixLookup.load();
    int calls = 0;
    for (const QString &part : std::as_const(candidates))
        if (lookup == nullptr || !modifier.match(part).hasMatch() || !lookup(part)) ++calls;
    return calls == 1;
}

bool Js8Message::isCbFrequency(double dialHz)
{
    if (M3Profile::isCb()) return M3Profile::inCbRange(dialHz);
    return dialHz >= 26565000.0 && dialHz <= 27405000.0;
}

bool Js8Message::isCbCallsign(const QString &call)
{
    static const QRegularExpression cb(QStringLiteral("^[0-9]{1,3}[A-Z]{1,4}[0-9]{1,4}$"));
    return cb.match(call.trimmed().toUpper()).hasMatch();
}

bool Js8Message::isAcceptedCall(const QString &call)
{
    if (isPlausibleAmateurCall(call)) return true;
    if (M3Profile::isCb()) return isCbCallsign(call);
    if (!M3Profile::isEmcomm()) return false;
    static const QRegularExpression any(QStringLiteral("^[A-Z0-9]+(?:/[A-Z0-9]+)*$"));
    const QString c = call.trimmed().toUpper();
    return c.size() >= 2 && c.size() <= 16 && any.match(c).hasMatch();
}

void Js8Message::setDxccPrefixLookup(DxccPrefixLookup lookup)
{
    dxccPrefixLookup.store(lookup);
}

bool Js8Message::dictionaryAvailable()
{
    return js8::JSC::tablesLoaded();
}

QString Js8Message::normalizeText(const QString &text)
{
    QString t = text.toUpper();
    t.replace(QRegularExpression(QStringLiteral("[\\r\\n\\t]+")), QStringLiteral(" "));
    return t.trimmed();
}

QString Js8Message::formatSnr(int snrDb)
{
    return js8::Varicode::formatSNR(snrDb);
}

bool Js8Message::isCommandBuffered(const QString &command)
{
    QMutexLocker locker(&varicodeMutex());
    return js8::Varicode::isCommandBuffered(command);
}

int Js8Message::commandChecksumBits(const QString &command)
{
    QMutexLocker locker(&varicodeMutex());
    return js8::Varicode::isCommandChecksumed(command);
}

bool Js8Message::checksumValid(const QString &checksum, const QString &text, int bits)
{
    if (bits == 32) return js8::Varicode::checksum32Valid(checksum, text);
    if (bits == 16) return js8::Varicode::checksum16Valid(checksum, text);
    return true;
}

QString Js8Message::checksum(const QString &text, int bits)
{
    if (bits == 32) return js8::Varicode::checksum32(text);
    if (bits == 16) return js8::Varicode::checksum16(text);
    return QString();
}

QString Js8Message::rstrip(const QString &text) { return js8::Varicode::rstrip(text); }
QString Js8Message::lstrip(const QString &text) { return js8::Varicode::lstrip(text); }

QStringList Js8Message::parseCallsigns(const QString &text)
{
    QMutexLocker locker(&varicodeMutex());
    return js8::Varicode::parseCallsigns(text);
}

QString Js8Message::baseCallsign(const QString &call)
{
    QString c = call.trimmed().toUpper();
    const int slash = c.indexOf(QLatin1Char('/'));
    if (slash >= 0) {
        const int right = c.size() - slash - 1;
        c = right >= slash ? c.mid(slash + 1) : c.left(slash);
    }
    return c;
}
