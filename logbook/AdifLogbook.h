#ifndef ADIFLOGBOOK_H
#define ADIFLOGBOOK_H

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QMap>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

/**
 * @brief One QSO log entry stored in ADIF form.
 *
 * MultiModeModem exposes the common fields directly, but keeps every ADIF tag found
 * in the original record.  This is important for real logbooks produced by
 * WSJT-X, MSHV, Logger32, N1MM, DXKeeper, Log4OM, etc.: unsupported fields must
 * not be destroyed just because MM does not show them in a primary column.
 */
struct LogbookEntry
{
    QString callsign;
    QString rstSent;
    QString rstReceived;
    QString band;
    QString mode;
    QString grid;
    QString comment;
    QString freq;
    QString name;
    QString qth;
    QString country;
    QString operatorCall;
    QString stationCallsign;
    QDateTime utc;
    QDateTime utcEnd;

    // Complete ADIF payload for preservation/export. Keys are upper-case ADIF
    // field names. fieldOrder preserves the original order when possible.
    QMap<QString, QString> adifFields;
    QStringList adifFieldOrder;
};

/**
 * @brief Structured search filters for the ADIF-backed logbook.
 *
 * Empty string fields are ignored.  Valid from/to dates are inclusive and are
 * evaluated against the QSO UTC date.
 */
struct LogbookSearchCriteria
{
    QString anyText;
    QString callsign;
    QString rstSent;
    QString rstReceived;
    QString band;
    QString mode;
    QString grid;
    QDate fromDateUtc;
    QDate toDateUtc;
};

/**
 * @brief ADIF-backed logbook store.
 *
 * Load/save is conservative and ADIF-preserving: the common columns are parsed
 * for UI/filtering, while all tags are kept for round-trip export.  MultiModeModem no
 * longer rewrites a user-provided 60+ MB ADIF file on shutdown just to normalize
 * the small subset of fields it understands.
 */
class AdifLogbook
{
public:
    static QString defaultPath();

    explicit AdifLogbook(const QString &fileName = defaultPath());

    QString fileName() const;
    void setFileName(const QString &fileName);

    bool load(QString *errorMessage = nullptr);
    bool save(QString *errorMessage = nullptr) const;

    bool append(const LogbookEntry &entry, QString *errorMessage = nullptr);
    int removeEntries(const QVector<LogbookEntry> &entries, QString *errorMessage = nullptr);
    bool importAdif(const QString &fileName, int *importedCount = nullptr, QString *errorMessage = nullptr);
    bool exportAdif(const QString &fileName, QString *errorMessage = nullptr) const;
    bool exportRecordsAdif(const QString &fileName,
                           const QVector<LogbookEntry> &records,
                           QString *errorMessage = nullptr) const;

    QVector<LogbookEntry> records() const;
    QStringList allAdifFieldNames() const;
    QVector<LogbookEntry> filteredRecords(const QString &needle) const;
    QVector<LogbookEntry> filteredRecords(const LogbookSearchCriteria &criteria) const;

    bool containsCallsign(const QString &callsign) const;
    int count() const;

    static QString normalizeCallsign(const QString &callsign);
    static QString entryToAdif(const LogbookEntry &entry);
    static QVector<LogbookEntry> parseAdif(const QString &text);
    static QString recordsToAdif(const QVector<LogbookEntry> &records, const QString &headerText = QString());
    static QString extraFieldSummary(const LogbookEntry &entry, int maxFields = 12);
    // Non-empty while m³ must not write to the file (a short write or an incomplete last record): the reason.
    QString writeBlockReason() const { return m_writeBlockReason; }
    // Tests only: called right before and right after the logbook file is replaced (save, delete, import).
    static void (*replaceTestHook)(const QString &fileName, bool afterReplace);
    // After the last delete or import (or save): what the replacement of the file could not carry over cleanly
    // (English; translated in logbook/LogbookMessages). Empty when all went well.
    QString lastWarning() const { return m_lastWarning; }
    // Why another program may write to this logbook as well. Delete and import replace the file, so they ask first.
    struct SharedWriters {
        QString linkTarget;        // the logbook is a link (e.g. to the WSJT-X log)
        QStringList processes;     // other processes that have the file open now (Linux)
        int foreignRecords = 0;    // records without m³ fields (written by another program)
        bool any() const { return !linkTarget.isEmpty() || !processes.isEmpty() || foreignRecords > 0; }
    };
    SharedWriters sharedWriters() const;
    // After a replacement the old file is watched this long (ms) for a QSO another program still writes into it; such
    // QSOs are appended to the new file, an unfinished record is saved aside. Not on Windows.
    static int replacedWatchMs;
    enum class ReplacedNotice { CarriedOver, SavedAside, Lost };
    // Called from a background thread for each such event; set by the application (thread-safe on its side).
    static void (*replacedNotice)(ReplacedNotice kind, const QString &fileName, const QString &savedAs);
    // The same, for a translated message (logbook/LogbookMessages): what blocks, where, and the error or field.
    enum class WriteBlock { None, ShortWrite, IncompleteEnd, Fragment, Merged };
    WriteBlock writeBlock() const { return m_writeBlockReason.isEmpty() ? WriteBlock::None : m_writeBlock; }
    qint64 writeBlockPosition() const { return m_writeBlockPosition; }
    QString writeBlockDetail() const { return m_writeBlockDetail; }
    // A reload keeps knowing the bytes a short write left in the file (AsyncLogbook builds a new object).
    void adoptIncompleteWrite(const AdifLogbook &previous) { m_incompleteOffset = previous.m_incompleteOffset;
                                                            m_incompleteBytes = previous.m_incompleteBytes; }

private:
    void rebuildCallsignIndex();
    bool refuseWhileBlocked(QString *errorMessage) const;
    QString incompleteMarkerPath() const { return m_fileName + QStringLiteral(".m3-incomplete"); }
    void rememberIncompleteWrite(qint64 offset, const QByteArray &bytes);
    void readIncompleteMarker();
    QString m_writeBlockReason;   // cleared only by load() of a file without the problem that caused it
    mutable QString m_lastWarning;
    WriteBlock m_writeBlock = WriteBlock::None;
    qint64 m_writeBlockPosition = -1;
    QString m_writeBlockDetail;
    // Where a short write of m³ left part of a record, and those bytes. The block stays while they are in the file,
    // also when another program appended a complete record after them. Kept in <logbook>.m3-incomplete for a restart.
    qint64 m_incompleteOffset = -1;
    QByteArray m_incompleteBytes;

    QString m_fileName;
    mutable QByteArray m_fileDigest;
    mutable qint64 m_fileSize = 0;   // file size belonging to m_fileDigest
    QString m_headerText;
    QVector<LogbookEntry> m_records;
    QSet<QString> m_callsignIndex;
};

#endif // ADIFLOGBOOK_H
