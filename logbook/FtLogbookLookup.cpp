#include "FtLogbookLookup.h"

#include "AdifLogbook.h"
#include "../widgets/QsoMapWidget.h"

#include <QDateTime>
#include <QtGlobal>

QVariantMap FtLogbookLookup::makeQuery(const QString &call,
                                       const QString &band,
                                       const QString &mode,
                                       const QString &dxcc,
                                       const QString &grid,
                                       int recentHours,
                                       int recentBandModeMinutes) const
{
    QVariantMap query;
    const QString normalizedCall = AdifLogbook::normalizeCallsign(call);
    const QString normalizedBand = band.trimmed().toLower();
    const QString normalizedMode = mode.trimmed().toUpper();
    const QString normalizedDxcc = dxcc.trimmed();
    const QString normalizedGrid = QsoMapWidget::maidenheadGrid4(grid);
    const int boundedRecentHours = qBound(0, recentHours, 24 * 365);
    const int boundedRecentBandModeMinutes = qBound(0, recentBandModeMinutes, 24 * 60 * 30);
    const QString cacheKey = QStringLiteral("%1|%2|%3|%4|%5|%6|%7")
                                 .arg(normalizedCall,
                                      normalizedBand,
                                      normalizedMode,
                                      normalizedDxcc,
                                      normalizedGrid,
                                      QString::number(boundedRecentHours),
                                      QString::number(boundedRecentBandModeMinutes));
    query.insert(QStringLiteral("cacheKey"), cacheKey);
    query.insert(QStringLiteral("generation"), QVariant::fromValue<qulonglong>(m_generation));
    query.insert(QStringLiteral("call"), normalizedCall);
    query.insert(QStringLiteral("band"), normalizedBand);
    query.insert(QStringLiteral("mode"), normalizedMode);
    query.insert(QStringLiteral("dxcc"), normalizedDxcc);
    query.insert(QStringLiteral("grid4"), normalizedGrid);
    query.insert(QStringLiteral("recentHours"), boundedRecentHours);
    query.insert(QStringLiteral("recentBandModeMinutes"), boundedRecentBandModeMinutes);
    return query;
}

QVariantMap FtLogbookLookup::cached(const QVariantMap &query) const
{
    const QString key = query.value(QStringLiteral("cacheKey")).toString();
    if (key.isEmpty()) return QVariantMap();
    QVariantMap status = m_cache.value(key);
    if (status.isEmpty() || status.value(QStringLiteral("generation")).toULongLong() != m_generation) return QVariantMap();
    const QDateTime now = QDateTime::currentDateTimeUtc();
    const auto recent = [&now](const QDateTime &latest, qint64 seconds) {
        return seconds > 0 && latest.isValid() && qAbs(latest.secsTo(now)) <= seconds;
    };
    status.insert(QStringLiteral("recentWorked"), recent(status.value(QStringLiteral("latestCallUtc")).toDateTime(),
        query.value(QStringLiteral("recentHours")).toLongLong() * 3600));
    status.insert(QStringLiteral("recentBandMode"), recent(status.value(QStringLiteral("latestBandModeUtc")).toDateTime(),
        query.value(QStringLiteral("recentBandModeMinutes")).toLongLong() * 60));
    return status;
}

QVariantList FtLogbookLookup::takeUnasked(const QVariantList &queries)
{
    QVariantList pending;
    pending.reserve(queries.size());
    for (const QVariant &item : queries) {
        QVariantMap query = item.toMap();
        const QString key = query.value(QStringLiteral("cacheKey")).toString();
        if (key.isEmpty() || m_cache.contains(key) || m_pending.contains(key)) continue;
        query.insert(QStringLiteral("generation"), QVariant::fromValue<qulonglong>(m_generation));
        m_pending.insert(key);
        pending.push_back(query);
    }
    return pending;
}

QString FtLogbookLookup::accept(const QVariantMap &status)
{
    const QString key = status.value(QStringLiteral("cacheKey")).toString();
    if (key.isEmpty()) return QString();
    if (status.value(QStringLiteral("generation")).toULongLong() != m_generation) return QString();
    m_pending.remove(key);
    // Days of receiving without a logged QSO add one entry per station heard: start over at the limit. A missing
    // entry is asked for again, as after a logged QSO.
    if (m_cache.size() >= kCacheLimit && !m_cache.contains(key))
        m_cache.clear();
    m_cache.insert(key, status);
    return key;
}

void FtLogbookLookup::invalidate()
{
    ++m_generation;
    if (m_generation == 0) m_generation = 1;
    m_cache.clear();
    m_pending.clear();
}
