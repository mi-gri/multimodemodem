#pragma once
// Logbook state of the stations in the FT decode table: query keys, the answers of the logbook index worker
// (cache with generations) and the keys asked but not answered yet. GUI thread only.

#include <QHash>
#include <QSet>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

class FtLogbookLookup
{
public:
    static constexpr int kCacheLimit = 5000;   // entries of about 1 KB; far above what the decode table shows

    QVariantMap makeQuery(const QString &call, const QString &band, const QString &mode, const QString &dxcc,
                          const QString &grid, int recentHours, int recentBandModeMinutes) const;
    // The cached answer of the current generation with the "recent" flags of this query; empty if none.
    QVariantMap cached(const QVariantMap &query) const;
    // The queries neither answered nor asked yet, marked as asked (with the current generation).
    QVariantList takeUnasked(const QVariantList &queries);
    quint64 nextRequestId() { return ++m_requestCounter; }
    // Takes an answer of the current generation into the cache; its key, or empty for a stale or keyless answer.
    QString accept(const QVariantMap &status);
    // After a logged QSO, a logbook reload or a band/mode change: all answers are asked again.
    void invalidate();

    static QString callOfKey(const QString &key) { return key.section(QLatin1Char('|'), 0, 0); }

private:
    quint64 m_requestCounter = 0;
    quint64 m_generation = 1;
    QHash<QString, QVariantMap> m_cache;
    QSet<QString> m_pending;
};
