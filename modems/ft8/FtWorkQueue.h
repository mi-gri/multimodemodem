// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// One queue for everything the FT automation may work next: stations that called
// me, CQs of Auto mode and CQs the operator added. Policy order (what the automation
// takes next):
//   1. the entry the operator marked "Next" (pinned), if it is ready
//   2. stations that called me, first come first served
//   3. all others by value (new country, grid, band, mode, distance, SNR)
//   4. entries that gave no reply, at the end (grey, until their pause is over)
//   5. entries for a manual choice only (two automatic attempts failed) and kept stations already worked
// Keeping: the operator keeps any number of stations ("Keep"); valuable CQs (new DXCC, new DXCC on this band) are
// kept automatically for longer. Kept entries survive their no-reply pause and the normal age limit.
// The table the operator sees may be sorted any way; that never changes this order.
#include "Ft8RxDecoder.h"
#include "FtDecodedText.h"

#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QVector>

#include <algorithm>
#include <utility>
/**
 * @brief One decoded CQ waiting for Auto QSO priority selection.
 *
 * Auto QSO must not answer the first CQ that happens to be emitted by the
 * decoder.  A full FT pass can contain many simultaneous CQs; MM buffers them
 * briefly, ranks them by worked-needed value and distance, then starts exactly
 * one QSO.
 */
struct Ft8FullAutoCqCandidate
{
    Ft8RxDecoder::Decode decode;
    QString call;
    QString grid;
    QString distanceGrid;
    QString country;
    QString dxcc;
    QString band;
    QString mode;
    bool valid = false;
    bool cq = true;
    bool workedCall = false;
    bool newCountry = false;
    bool newGrid = false;
    bool newBand = false;
    bool newMode = false;
    bool newCountryBand = false;   // DXCC not worked on this band yet
    double distanceKm = -1.0;
    QDateTime queuedUtc;
    QString priorityText;
    static bool higherPriority(const Ft8FullAutoCqCandidate &a, const Ft8FullAutoCqCandidate &b) {
        if (a.newCountry != b.newCountry) return a.newCountry;
        if (a.newGrid != b.newGrid) return a.newGrid;
        if (a.newBand != b.newBand) return a.newBand;
        if (a.newMode != b.newMode) return a.newMode;
        if (a.workedCall != b.workedCall) return !a.workedCall;
        if (qAbs(a.distanceKm - b.distanceKm) > 1.0) return a.distanceKm > b.distanceKm;
        if (a.decode.snrDb != b.decode.snrDb) return a.decode.snrDb > b.decode.snrDb;
        return a.decode.frequencyHz < b.decode.frequencyHz;
    }
};


namespace M3 {

// P-61: a strong or mirrored station is often decoded more than once in a slot, on several frequencies. The strongest
// copy counts for the QSO, the report and the queue, whatever the order of the decodes.
inline bool sameFtTransmission(const Ft8RxDecoder::Decode &a, const Ft8RxDecoder::Decode &b)
{
    return a.slotStartUtcMs > 0 && a.slotStartUtcMs == b.slotStartUtcMs &&
           a.message.trimmed().compare(b.message.trimmed(), Qt::CaseInsensitive) == 0;
}
// An a-priori (AP) decode never replaces another copy.
inline bool strongerFtCopy(const Ft8RxDecoder::Decode &copy, const Ft8RxDecoder::Decode &than)
{
    return !copy.apDecode && copy.snrDb > than.snrDb && sameFtTransmission(copy, than);
}

enum class QueueSource { Caller, AutoCq, Manual };

struct FtQueueEntry : Ft8FullAutoCqCandidate
{
    QueueSource source = QueueSource::AutoCq;
    QDateTime firstSeenUtc;
    QDateTime lastSeenUtc;
    bool pinned = false;            // "Next"
    bool calledDuringActivity = false;   // a caller who called while my QSO or CQ ran: not a call out of the blue
    QDateTime noReplyUntilUtc;      // valid and in the future: gave no reply, at the end of the list
    bool kept = false;              // "Keep": the operator keeps this station until he removes it
    bool autoKept = false;          // valuable (new DXCC, new DXCC on this band): kept longer than other CQs
    bool busyOther = false;         // answered another station after my call: waits for a fresh CQ
    bool autoBlocked = false;       // automatic attempts used up: only the operator's manual choice (kept with the entry)
    QDateTime pauseEndedUtc;        // end of the last no-reply pause: a CQ from a slot before it does not count
    QDateTime workedUtc;            // a kept station that was worked: stays visible until removed, never called again

    bool noReply(const QDateTime &now) const { return noReplyUntilUtc.isValid() && noReplyUntilUtc > now; }
    bool worked() const { return workedUtc.isValid(); }
    bool held() const { return kept || autoKept; }
};

class FtWorkQueue
{
public:
    static constexpr int MaxEntries = 50;

    // A call to me may end the no-reply pause of a station only this often within the window: a station that does
    // not hear me must not be worked again and again.
    static constexpr int MaxNoReplyLifts = 2;
    static constexpr qint64 NoReplyLiftWindowSecs = 15 * 60;

    // Automatic QSO attempts per station (band and mode): after this many attempts without a reply the station is
    // left to the operator's manual choice. New CQs, sorting and "Next" do not reset the count.
    static constexpr int MaxAutoAttempts = 2;
    static constexpr qint64 AttemptMemorySecs = 6 * 60 * 60;

    qint64 valuableKeepSecs = 60 * 60;   // how long a valuable CQ stays after it was last heard

    QVector<FtQueueEntry> entries;

    int indexOf(const QString &call) const
    {
        for (int i = 0; i < entries.size(); ++i)
            if (FtDecodedText::callMatches(entries.at(i).call, call)) return i;
        return -1;
    }
    bool contains(const QString &call) const { return indexOf(call) >= 0; }
    int size() const { return entries.size(); }
    bool isEmpty() const { return entries.isEmpty(); }

    int count(QueueSource source) const
    {
        int n = 0;
        for (const auto &e : entries) n += e.source == source ? 1 : 0;
        return n;
    }

    static QString attemptKey(const QString &call, const QString &band, const QString &mode)
    {
        return call.trimmed().toUpper() + QLatin1Char('|') + band.trimmed().toLower() + QLatin1Char('|') + mode.trimmed().toUpper();
    }
    int attempts(const QString &call, const QString &band, const QString &mode, const QDateTime &now) const
    {
        const QString key = attemptKey(call, band, mode);
        for (const Attempt &a : m_attempts)
            if (a.key == key && a.lastUtc.secsTo(now) <= AttemptMemorySecs) return a.count;
        return 0;
    }
    bool manualOnly(const FtQueueEntry &e, const QDateTime &now) const
    {
        return e.autoBlocked || attempts(e.call, e.band, e.mode, now) >= MaxAutoAttempts;
    }
    // An automatic QSO attempt with @p call ended without a reply.
    int noteFailedAttempt(const QString &call, const QString &band, const QString &mode, const QDateTime &now)
    {
        for (int i = m_attempts.size() - 1; i >= 0; --i)
            if (m_attempts.at(i).lastUtc.secsTo(now) > AttemptMemorySecs) m_attempts.removeAt(i);
        const QString key = attemptKey(call, band, mode);
        for (Attempt &a : m_attempts)
            if (a.key == key) { a.lastUtc = now; return ++a.count; }
        m_attempts.append({key, 1, now});
        return 1;
    }
    // A completed QSO ends the count for that station.
    void clearAttempts(const QString &call)
    {
        const QString prefix = call.trimmed().toUpper() + QLatin1Char('|');
        for (int i = m_attempts.size() - 1; i >= 0; --i)
            if (m_attempts.at(i).key.startsWith(prefix)) m_attempts.removeAt(i);
    }

    // A call to me heard after the stored decode is a reply: it ends the no-reply pause of that station.
    static bool endsNoReplyPause(const FtQueueEntry &old, const FtQueueEntry &heard)
    {
        return heard.source == QueueSource::Caller && old.noReplyUntilUtc.isValid() &&
               heard.decode.slotStartUtcMs > old.decode.slotStartUtcMs;
    }

    // True when a decode of @p call heard in the slot @p slotUtcMs may end its no-reply pause (the same decode
    // asks more than once on its way through the program and counts once).
    bool canLiftNoReply(const QString &call, qint64 slotUtcMs, const QDateTime &now) const
    {
        int used = 0;
        for (const Lift &lift : m_lifts) {
            if (lift.utc.secsTo(now) > NoReplyLiftWindowSecs || !FtDecodedText::callMatches(lift.call, call)) continue;
            if (lift.slotUtcMs == slotUtcMs) return true;
            ++used;
        }
        return used < MaxNoReplyLifts;
    }
    // Like canLiftNoReply, and counts the lift.
    bool allowNoReplyLift(const QString &call, qint64 slotUtcMs, const QDateTime &now)
    {
        for (int i = m_lifts.size() - 1; i >= 0; --i)
            if (m_lifts.at(i).utc.secsTo(now) > NoReplyLiftWindowSecs) m_lifts.removeAt(i);
        if (!canLiftNoReply(call, slotUtcMs, now)) return false;
        for (const Lift &lift : std::as_const(m_lifts))
            if (lift.slotUtcMs == slotUtcMs && FtDecodedText::callMatches(lift.call, call)) return true;
        m_lifts.append({call.trimmed().toUpper(), slotUtcMs, now});
        return true;
    }

    // Calls of the stations that may be served now: callers without a no-reply pause and not too old. Only these
    // have priority over a new CQ series; any other caller entry must not hold the automation back.
    QStringList readyCallers(const QDateTime &now, qint64 maxAgeSecs) const
    {
        QStringList calls;
        for (const auto &e : entries) {
            if (e.source != QueueSource::Caller || e.noReply(now)) continue;
            if (!e.pinned && e.lastSeenUtc.isValid() && e.lastSeenUtc.secsTo(now) > maxAgeSecs) continue;
            calls << e.call;
        }
        return calls;
    }

    // Adds or refreshes an entry. A newer entry keeps what the operator did (pinned, no-reply pause - unless the
    // station now calls me, see endsNoReplyPause) and the first-seen time; a caller stays a caller; a manual entry stays manual. Returns false when the queue is
    // full and nothing could be dropped for it.
    bool upsert(FtQueueEntry entry, const QDateTime &now)
    {
        if (entry.call.trimmed().isEmpty()) return false;
        if (!entry.firstSeenUtc.isValid()) entry.firstSeenUtc = now;
        entry.lastSeenUtc = now;
        const int idx = indexOf(entry.call);
        if (idx >= 0) {
            const FtQueueEntry &old = entries.at(idx);
            if (entry.decode.slotStartUtcMs > 0 && old.decode.slotStartUtcMs > entry.decode.slotStartUtcMs && old.source == entry.source)
                return true;                                  // never replace by an older decode
            entry.pinned = old.pinned || entry.pinned;
            entry.kept = old.kept || entry.kept;
            entry.autoKept = old.autoKept || entry.autoKept;
            entry.autoBlocked = old.autoBlocked || entry.autoBlocked;
            if (!entry.workedUtc.isValid()) entry.workedUtc = old.workedUtc;
            entry.calledDuringActivity = old.calledDuringActivity || entry.calledDuringActivity;
            if (endsNoReplyPause(old, entry) && allowNoReplyLift(entry.call, entry.decode.slotStartUtcMs, now)) {
                entry.noReplyUntilUtc = QDateTime();
                entry.firstSeenUtc = now;                     // first come first served counts from this call
            } else if (old.noReplyUntilUtc.isValid() && old.noReplyUntilUtc <= now) {
                // The pause is over: this decode counts if it was heard after its end (else wait for the next CQ).
                entry.noReplyUntilUtc = QDateTime();
                entry.pauseEndedUtc = old.noReplyUntilUtc;
                entry.firstSeenUtc = old.firstSeenUtc.isValid() ? old.firstSeenUtc : entry.firstSeenUtc;
            } else {
                entry.noReplyUntilUtc = old.noReplyUntilUtc;
                entry.firstSeenUtc = old.firstSeenUtc.isValid() ? old.firstSeenUtc : entry.firstSeenUtc;
            }
            if (!entry.pauseEndedUtc.isValid() || (old.pauseEndedUtc.isValid() && old.pauseEndedUtc > entry.pauseEndedUtc))
                entry.pauseEndedUtc = old.pauseEndedUtc;
            // Whatever the order of expiry and late decodes: a CQ from a slot before the end of the pause does not count.
            if (entry.pauseEndedUtc.isValid() && entry.decode.slotStartUtcMs < entry.pauseEndedUtc.toMSecsSinceEpoch()) entry.cq = false;
            if (old.source == QueueSource::Caller) entry.source = QueueSource::Caller;
            else if (old.source == QueueSource::Manual && entry.source == QueueSource::AutoCq) entry.source = QueueSource::Manual;
            entries[idx] = entry;
            return true;
        }
        if (entries.size() >= MaxEntries && !dropOne(now)) return false;
        entries.append(entry);
        return true;
    }

    void removeCall(const QString &call)
    {
        for (int i = entries.size() - 1; i >= 0; --i)
            if (FtDecodedText::callMatches(entries.at(i).call, call)) entries.removeAt(i);
    }
    void clear() { entries.clear(); }
    void removeSource(QueueSource source)
    {
        for (int i = entries.size() - 1; i >= 0; --i)
            if (entries.at(i).source == source) entries.removeAt(i);
    }

    // "Keep" for any number of stations; returns the new state.
    bool toggleKept(const QString &call)
    {
        const int idx = indexOf(call);
        if (idx < 0) return false;
        entries[idx].kept = !entries.at(idx).kept;
        if (!entries.at(idx).kept) entries[idx].workedUtc = QDateTime();
        return entries.at(idx).kept;
    }

    // Only one entry can be "Next"; pinning it again lifts the mark.
    void togglePinned(const QString &call)
    {
        const int idx = indexOf(call);
        if (idx < 0) return;
        const bool wasPinned = entries.at(idx).pinned;
        for (auto &e : entries) e.pinned = false;
        entries[idx].pinned = !wasPinned;
    }

    // Gave no reply: grey, at the end, for @p until.
    void markNoReply(FtQueueEntry entry, const QDateTime &until, const QDateTime &now)
    {
        entry.noReplyUntilUtc = until;
        entry.pinned = false;
        const int idx = indexOf(entry.call);
        if (idx >= 0) {
            entries[idx].noReplyUntilUtc = until;
            entries[idx].pinned = false;
            return;
        }
        entry.busyOther = false;
        entry.firstSeenUtc = entry.firstSeenUtc.isValid() ? entry.firstSeenUtc : now;
        entry.lastSeenUtc = now;
        if (entries.size() >= MaxEntries && !dropOne(now)) return;
        entries.append(entry);
    }

    // Removes entries that are too old; the no-reply pause also ends an entry once it is over.
    // maxAgeSecs applies to callers and CQs alike (a CQ or call older than that is not interesting any more).
    // Kept by the operator: never by age; valuable: valuableKeepSecs after it was last heard. A kept entry whose
    // no-reply pause is over stays and waits for a fresh CQ.
    void expire(const QDateTime &now, qint64 maxAgeSecs)
    {
        for (int i = entries.size() - 1; i >= 0; --i) {
            FtQueueEntry &e = entries[i];
            if (e.kept || e.worked()) {
                // The pause is over: only a CQ heard after it counts.
                if (e.noReplyUntilUtc.isValid() && e.noReplyUntilUtc <= now) {
                    if (e.decode.slotStartUtcMs < e.noReplyUntilUtc.toMSecsSinceEpoch()) e.cq = false;   // heard before its end
                    e.pauseEndedUtc = e.noReplyUntilUtc;   // kept for decodes that arrive later
                    e.noReplyUntilUtc = QDateTime();
                }
                continue;
            }
            const qint64 limit = e.autoKept ? qMax(maxAgeSecs, valuableKeepSecs) : maxAgeSecs;
            const bool tooOld = e.lastSeenUtc.isValid() && e.lastSeenUtc.secsTo(now) > limit;
            if (e.noReplyUntilUtc.isValid()) {
                if (e.noReplyUntilUtc > now) continue;
                if (!e.autoKept || tooOld) { entries.removeAt(i); continue; }
                if (e.decode.slotStartUtcMs < e.noReplyUntilUtc.toMSecsSinceEpoch()) e.cq = false;
                e.pauseEndedUtc = e.noReplyUntilUtc;
                e.noReplyUntilUtc = QDateTime();
                continue;
            }
            if (e.pinned) continue;
            if (tooOld) entries.removeAt(i);
        }
    }

    // Indices in policy order (see the top of the file).
    QVector<int> order(const QDateTime &now) const
    {
        QVector<int> idx;
        idx.reserve(entries.size());
        for (int i = 0; i < entries.size(); ++i) idx.append(i);
        const auto group = [&](const FtQueueEntry &e) {
            if (e.worked()) return 4;
            if (e.noReply(now)) return 3;
            if (e.source != QueueSource::Caller && manualOnly(e, now)) return 4;
            if (e.pinned) return 0;
            if (e.source == QueueSource::Caller) return 1;
            return 2;
        };
        std::stable_sort(idx.begin(), idx.end(), [&](int a, int b) {
            const FtQueueEntry &ea = entries.at(a);
            const FtQueueEntry &eb = entries.at(b);
            const int ga = group(ea), gb = group(eb);
            if (ga != gb) return ga < gb;
            if (ga == 1) return ea.firstSeenUtc < eb.firstSeenUtc;                       // callers: first come first served
            if (ga == 3) return ea.noReplyUntilUtc < eb.noReplyUntilUtc;                 // longest ago first
            return Ft8FullAutoCqCandidate::higherPriority(ea, eb);
        });
        return idx;
    }

private:
    struct Lift {
        QString call;
        qint64 slotUtcMs = 0;
        QDateTime utc;
    };
    QVector<Lift> m_lifts;
    struct Attempt {
        QString key;
        int count = 0;
        QDateTime lastUtc;
    };
    QVector<Attempt> m_attempts;

    // Makes room: the least valuable entry that is neither pinned, a caller nor kept by the operator (no-reply
    // entries first); valuable entries only when nothing else is left.
    bool dropOne(const QDateTime &now)
    {
        const QVector<int> o = order(now);
        for (int pass = 0; pass < 2; ++pass) {
            for (int k = o.size() - 1; k >= 0; --k) {
                const FtQueueEntry &e = entries.at(o.at(k));
                if (e.pinned || e.source == QueueSource::Caller || e.kept || e.worked()) continue;
                if (pass == 0 && e.autoKept) continue;
                entries.removeAt(o.at(k));
                return true;
            }
        }
        return false;
    }
};

} // namespace M3
