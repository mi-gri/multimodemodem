#pragma once

#include "AdifLogbook.h"
#include "../runtime/BackgroundQueue.h"
#include <QCoreApplication>
#include <QEvent>
#include <QHash>
#include <QTimer>
#include <atomic>
#include <functional>
#include <memory>
#include <vector>

// The store is touched exclusively by the serial queue. The GUI receives a
// committed, implicitly shared snapshot, never speculative records. All write
// paths (including the editor dialog) must use this service.
class AsyncLogbook final : public QObject
{
public:
    using Completion = std::function<void(int, const QString &)>;
    explicit AsyncLogbook(AdifLogbook *mirror, QObject *parent = nullptr)
        : QObject(parent), m_mirror(mirror), m_store(*mirror) {}
    ~AsyncLogbook() override { m_queue.stop(); }

    void setResetHandler(std::function<void()> handler) { m_resetHandler = std::move(handler); }

    // Called on the GUI thread, before the completion: true when a QSO could not be saved, false once it is in the file.
    void setUnsavedHandler(std::function<void(const LogbookEntry &, bool)> handler) { m_unsavedHandler = std::move(handler); }

    // @p rescued: from the emergency copy of an earlier session; the logbook may have been completed by hand since.
    void append(const LogbookEntry &entry, Completion done, bool recentFtDuplicate = false, bool rescued = false) {
        const quint64 request = ++m_sequence;
        // Reload count at the first attempt (worker side): a later attempt after a reload may meet a hand-repaired record.
        const auto firstAttemptReloads = std::make_shared<quint64>(~quint64{0});
        Operation operation = [this, entry, recentFtDuplicate, rescued, firstAttemptReloads](AdifLogbook &store, QString &error) {
            ensureIndexes(store);
            const auto id = entry.adifFields.value(QStringLiteral("APP_M3_QSO_ID"));
            if (!id.isEmpty() && m_recordIds.contains(id)) return 0;
            const bool first = *firstAttemptReloads == ~quint64{0};
            if (first) *firstAttemptReloads = m_reloads;
            if (rescued || m_reloads != *firstAttemptReloads) {
                // Retried after a reload: a record completed by hand carries no m³ id. Only such records count, and only
                // the same call, band and mode within 2 min (an own record of a second QSO has its own id).
                for (const auto &date : m_noIdDates.value(ftKey(entry)))
                    if (date.isValid() && qAbs(date.secsTo(entry.utc)) <= 120) return 0;
            }
            if (recentFtDuplicate) {
                const auto dates = m_ftDates.value(ftKey(entry));
                for (const auto &date : dates)
                    if (date.isValid() && qAbs(date.secsTo(entry.utc)) < 600) return 0;
            }
            const int before = store.count();
            if (!store.append(entry, &error)) return -1;
            // QSOs another program appended meanwhile were taken over too.
            if (store.count() == before + 1) indexEntry(entry);
            else m_indexesValid = false;
            return 1;
        };
        submit(request, operation, std::move(done), true, false, entry);
    }
    void importFile(const QString &path, Completion done) {
        submit(++m_sequence, [this, path](AdifLogbook &store, QString &error) {
            m_indexesValid = false;
            int count = 0;
            return store.importAdif(path, &count, &error) ? count : -1;
        }, std::move(done), false, true);
    }
    void remove(const QVector<LogbookEntry> &records, Completion done) {
        submit(++m_sequence, [this, records](AdifLogbook &store, QString &error) {
            m_indexesValid = false;
            return store.removeEntries(records, &error);
        }, std::move(done), false, true);
    }
    void reload(const QString &path, Completion done) {
        submit(++m_sequence, [this, path](AdifLogbook &store, QString &error) {
            ++m_reloads;
            AdifLogbook next(path);
            if (path == store.fileName()) next.adoptIncompleteWrite(store);
            if (!next.load(&error)) return -1;
            store = std::move(next);
            m_indexesValid = false;
            return store.count();
        }, std::move(done), false, true);
    }
    bool busy() const { return m_pending != 0; }
    bool hasUnsaved() const { return !m_failed.isEmpty(); }
    void retryFailed() {
        const auto failed = m_failed;
        for (auto it = failed.cbegin(); it != failed.cend(); ++it)
            submit(it.key(), it->operation, it->done, true, false, it->entry);
    }
    QVector<LogbookEntry> unsavedEntries() const {
        QVector<LogbookEntry> entries;
        for (const auto &failed : m_failed) entries << failed.entry;
        return entries;
    }
    void whenIdle(std::function<void()> done) {
        m_idle.push_back(std::move(done));
        notifyIdle();
    }
    // Destruction fallback. Normal Close uses whenIdle and keeps the event loop
    // alive, allowing completion/error handling before deciding whether to exit.
    void drain() {
        while (m_pending) {
            m_queue.drain();
            QCoreApplication::sendPostedEvents(this, QEvent::MetaCall);
        }
    }
private:
    using Operation = std::function<int(AdifLogbook &, QString &)>;
    struct Failed { Operation operation; Completion done; LogbookEntry entry; };
    void submit(quint64 request, Operation operation, Completion done, bool retainFailure = false, bool reset = false,
                const LogbookEntry &entry = LogbookEntry()) {
        ++m_pending;
        m_queue.post([this, request, operation, done, retainFailure, reset, entry] {
            QString error;
            const int result = operation(m_store, error);
            const auto snapshot = std::make_shared<AdifLogbook>(m_store);
            QMetaObject::invokeMethod(this, [this, request, operation, done, retainFailure, reset, entry, result, error, snapshot] {
                *m_mirror = *snapshot;
                if (retainFailure && result < 0) m_failed.insert(request, {operation, done, entry});
                else m_failed.remove(request);
                if (retainFailure && m_unsavedHandler) m_unsavedHandler(entry, result < 0);
                // Keep pending true through the callback: Close can be requested
                // from a modal error box nested inside that callback.
                if (reset && result >= 0 && m_resetHandler) m_resetHandler();
                if (done) done(result, error);
                // After a reload the pending QSOs are saved again; one already in the file (same APP_M3_QSO_ID) is skipped.
                if (reset && result >= 0 && !m_failed.isEmpty()) retryFailed();
                --m_pending;
                notifyIdle();
            }, Qt::QueuedConnection);
        });
    }
    void notifyIdle() {
        if (m_pending || m_idle.empty()) return;
        auto callbacks = std::move(m_idle);
        m_idle.clear();
        QTimer::singleShot(0, this, [callbacks] { for (const auto &done : callbacks) done(); });
    }
    static QString ftKey(const LogbookEntry &entry) {
        return entry.callsign.trimmed().toUpper() + QLatin1Char('|') +
            entry.band.trimmed().toUpper() + QLatin1Char('|') + entry.mode.trimmed().toUpper();
    }
    void indexEntry(const LogbookEntry &entry) {
        const auto id = entry.adifFields.value(QStringLiteral("APP_M3_QSO_ID"));
        if (!id.isEmpty()) m_recordIds.insert(id);
        else m_noIdDates[ftKey(entry)].append(entry.utc);
        m_ftDates[ftKey(entry)].append(entry.utc);
    }
    void ensureIndexes(const AdifLogbook &store) {
        if (m_indexesValid) return;
        m_recordIds.clear(); m_ftDates.clear(); m_noIdDates.clear();
        for (const auto &entry : store.records()) indexEntry(entry);
        m_indexesValid = true;
    }
    quint64 m_reloads = 0;   // worker-only: counted by the reload operation itself
    QHash<QString, QVector<QDateTime>> m_noIdDates;   // worker-only: records without APP_M3_QSO_ID
    bool m_indexesValid = false; // worker-only, including indexes below
    QSet<QString> m_recordIds;
    QHash<QString, QVector<QDateTime>> m_ftDates;
    std::function<void()> m_resetHandler; // GUI-only
    std::function<void(const LogbookEntry &, bool)> m_unsavedHandler; // GUI-only
    AdifLogbook *m_mirror;
    AdifLogbook m_store;
    quint64 m_sequence = 0;
    int m_pending = 0;
    QHash<quint64, Failed> m_failed;
    std::vector<std::function<void()>> m_idle;
    BackgroundQueue m_queue;
};
