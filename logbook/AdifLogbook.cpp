#include "../utils/InstallationPaths.h"
#include "AdifLogbook.h"

#include <QByteArray>
#include <QCryptographicHash>
#include <QLockFile>
#include <QStandardPaths>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStorageInfo>
#include <QTextStream>
#include <QTime>
#include <QThread>
#ifdef Q_OS_LINUX
#include <cerrno>
#include <fcntl.h>
#endif
#ifndef Q_OS_WIN
#include <QDirIterator>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>
#include <sys/stat.h>
#include <unistd.h>
#endif

// Compiled once instead of on every call (several run per decode).
namespace {
const QRegularExpression kRegexNotCallsignChar(QStringLiteral("[^A-Z0-9/]"));
}

namespace {

QString cleanAdifValue(QString value)
{
    return value;
}

// ADIF forbids ',', ':', '<', '>', '{', '}' in field names. '%' and whitespace
// are refused as well so a name can never alter the tag written around it.
bool validFieldKey(const QString &key)
{
    static const QRegularExpression forbidden(QStringLiteral("[,:<>{}%\\s]"));
    return !key.isEmpty() && key.size() <= 128 && !forbidden.match(key).hasMatch();
}

QString fieldKey(QString name)
{
    QString key = name.trimmed().toUpper();
    // Logs written before the rename carry APP_M3_* fields; they are
    // read as APP_M3_* (and written that way on the next full rewrite).
    static const QString legacyPrefix = QStringLiteral("APP_MADMODEM_");   // m3-compat
    if (key.startsWith(legacyPrefix)) key.replace(0, legacyPrefix.size(), QStringLiteral("APP_M3_"));
    return key;
}

void putField(LogbookEntry *entry, const QString &name, const QString &value)
{
    if (entry == nullptr) {
        return;
    }
    const QString key = fieldKey(name);
    if (key.isEmpty()) {
        return;
    }
    if (entry->adifFields.contains(key) && entry->adifFields.value(key).trimmed() == value.trimmed()) return;
    if (!entry->adifFields.contains(key)) {
        entry->adifFieldOrder.append(key);
    }
    entry->adifFields.insert(key, cleanAdifValue(value));
}

QString adifTag(const QString &name, const QString &value)
{
    const QString cleaned = cleanAdifValue(value);
    const QString key = fieldKey(name);
    if (cleaned.isEmpty() || !validFieldKey(key)) {
        return QString();
    }

    // ADIF field lengths are byte counts, not QString character counts.  Use
    // UTF-8 byte size so non-ASCII names/comments round-trip correctly.
    // Single-pass arg(): a '%N' inside the name or value is never re-expanded.
    return QStringLiteral("<%1:%2>%3 ").arg(key, QString::number(cleaned.toUtf8().size()), cleaned);
}

QString valueFromMap(const LogbookEntry &entry, const QString &name)
{
    return entry.adifFields.value(fieldKey(name)).trimmed();
}

QString firstValue(const LogbookEntry &entry, std::initializer_list<const char *> names)
{
    for (const char *name : names) {
        const QString v = valueFromMap(entry, QString::fromLatin1(name));
        if (!v.isEmpty()) {
            return v;
        }
    }
    return QString();
}

QDateTime utcFromAdif(const QString &date, const QString &time)
{
    if (date.size() != 8) {
        return QDateTime();
    }

    QString paddedTime = time;
    while (paddedTime.size() < 6) {
        paddedTime.append('0');
    }
    paddedTime = paddedTime.left(6);

    const QDate qdate = QDate::fromString(date, "yyyyMMdd");
    const QTime qtime = QTime::fromString(paddedTime, "hhmmss");
    if (!qdate.isValid() || !qtime.isValid()) {
        return QDateTime();
    }

    return QDateTime(qdate, qtime, Qt::UTC);
}

int endOfEohBytes(const QByteArray &bytes)
{
    int cursor = 0;
    while (cursor < bytes.size()) {
        const int lt = bytes.indexOf('<', cursor);
        if (lt < 0) break;
        const int gt = bytes.indexOf('>', lt + 1);
        if (gt < 0) break;
        const auto descriptor = bytes.mid(lt + 1, gt - lt - 1).trimmed().split(':');
        const auto name = descriptor.value(0).trimmed().toUpper();
        if (name == "EOH" && descriptor.size() == 1) return gt + 1;
        if (name == "EOR" || name == "CALL") return -1; // headerless records
        cursor = gt + 1;
        if (descriptor.size() >= 2) {
            bool ok = false;
            const int length = descriptor.at(1).toInt(&ok);
            if (!ok || length < 0 || length > bytes.size() - cursor) return -1;
            cursor += length;
        }
    }
    return -1;
}

struct ParsedRecord
{
    QMap<QString, QString> fields;
    QStringList order;
};

ParsedRecord parseRecordFieldsBytes(const QByteArray &record)
{
    ParsedRecord parsed;
    int i = 0;
    const int n = record.size();
    while (i < n) {
        const int lt = record.indexOf('<', i);
        if (lt < 0 || lt + 1 >= n) {
            break;
        }
        const int gt = record.indexOf('>', lt + 1);
        if (gt < 0) {
            break;
        }

        const QByteArray descriptorBytes = record.mid(lt + 1, gt - lt - 1).trimmed();
        const QList<QByteArray> parts = descriptorBytes.split(':');
        if (parts.isEmpty()) {
            i = gt + 1;
            continue;
        }

        const QString name = fieldKey(QString::fromLatin1(parts.at(0)));
        if (name == QStringLiteral("EOR") || name == QStringLiteral("EOH")) {
            i = gt + 1;
            continue;
        }
        if (parts.size() < 2) {
            i = gt + 1;
            continue;
        }

        bool ok = false;
        const int byteLength = QString::fromLatin1(parts.at(1)).toInt(&ok);
        if (!ok || byteLength < 0) {
            i = gt + 1;
            continue;
        }

        const int valueStart = gt + 1;
        if (valueStart > n || byteLength > n - valueStart) {
            break;
        }
        if (!validFieldKey(name)) {   // skip the declared value of a malformed name
            i = valueStart + byteLength;
            continue;
        }
        const QByteArray valueBytes = record.mid(valueStart, qMin(byteLength, n - valueStart));
        const QString value = QString::fromUtf8(valueBytes);
        if (!parsed.fields.contains(name)) {
            parsed.order.append(name);
        }
        parsed.fields.insert(name, value);
        i = valueStart + byteLength;
    }
    return parsed;
}

QVector<QByteArray> splitAdifRecordsBytes(const QByteArray &body)
{
    QVector<QByteArray> result;
    int start = 0;
    int cursor = 0;
    while (cursor < body.size()) {
        const int lt = body.indexOf('<', cursor);
        if (lt < 0) {
            break;
        }
        const int gt = body.indexOf('>', lt + 1);
        if (gt < 0) {
            break;
        }
        const QList<QByteArray> descriptor = body.mid(lt + 1, gt - lt - 1).trimmed().split(':');
        const QByteArray name = descriptor.value(0).trimmed().toUpper();
        if (name == QByteArrayLiteral("EOR")) {
            const QByteArray record = body.mid(start, gt + 1 - start);
            if (!record.trimmed().isEmpty()) {
                result.append(record);
            }
            start = gt + 1;
            cursor = start;
            continue;
        }

        // ADIF lengths are byte counts.  Skip the declared value so a literal
        // "<EOR>" inside COMMENT/NOTES cannot terminate the record.
        if (descriptor.size() >= 2) {
            bool ok = false;
            const int valueLength = descriptor.at(1).trimmed().toInt(&ok);
            if (ok && valueLength >= 0 && valueLength <= body.size() - (gt + 1)) {
                cursor = gt + 1 + valueLength;
                continue;
            }
        }
        cursor = gt + 1;
    }
    const QByteArray tail = body.mid(start);
    if (!tail.trimmed().isEmpty()) {
        result.append(tail);
    }
    return result;
}

void syncCommonFieldsToAdif(LogbookEntry *entry)
{
    if (entry == nullptr) {
        return;
    }

    if (!entry->callsign.trimmed().isEmpty()) putField(entry, "CALL", AdifLogbook::normalizeCallsign(entry->callsign));
    if (!entry->rstSent.trimmed().isEmpty()) putField(entry, "RST_SENT", entry->rstSent.trimmed().toUpper());
    if (!entry->rstReceived.trimmed().isEmpty()) putField(entry, "RST_RCVD", entry->rstReceived.trimmed().toUpper());
    if (!entry->band.trimmed().isEmpty()) putField(entry, "BAND", entry->band.trimmed().toLower());
    if (!entry->mode.trimmed().isEmpty()) putField(entry, "MODE", entry->mode.trimmed().toUpper());
    if (!entry->grid.trimmed().isEmpty()) putField(entry, "GRIDSQUARE", entry->grid.trimmed().toUpper());
    if (!entry->comment.trimmed().isEmpty()) putField(entry, "COMMENT", entry->comment.trimmed());
    if (!entry->freq.trimmed().isEmpty()) putField(entry, "FREQ", entry->freq.trimmed());
    if (!entry->name.trimmed().isEmpty()) putField(entry, "NAME", entry->name.trimmed());
    if (!entry->qth.trimmed().isEmpty()) putField(entry, "QTH", entry->qth.trimmed());
    if (!entry->country.trimmed().isEmpty()) putField(entry, "COUNTRY", entry->country.trimmed());
    if (!entry->operatorCall.trimmed().isEmpty()) putField(entry, "OPERATOR", entry->operatorCall.trimmed().toUpper());
    if (!entry->stationCallsign.trimmed().isEmpty()) putField(entry, "STATION_CALLSIGN", entry->stationCallsign.trimmed().toUpper());

    if (entry->utc.isValid()) {
        const QDateTime utc = entry->utc.toUTC();
        putField(entry, "QSO_DATE", utc.date().toString("yyyyMMdd"));
        putField(entry, "TIME_ON", utc.time().toString("hhmmss"));
    }
    if (entry->utcEnd.isValid()) {
        const QDateTime endUtc = entry->utcEnd.toUTC();
        putField(entry, "QSO_DATE_OFF", endUtc.date().toString("yyyyMMdd"));
        putField(entry, "TIME_OFF", endUtc.time().toString("hhmmss"));
    }
}

LogbookEntry entryFromParsed(const ParsedRecord &parsed)
{
    LogbookEntry entry;
    entry.adifFields = parsed.fields;
    entry.adifFieldOrder = parsed.order;

    entry.callsign = AdifLogbook::normalizeCallsign(valueFromMap(entry, "CALL"));
    entry.rstSent = firstValue(entry, {"RST_SENT", "STX_STRING"});
    entry.rstReceived = firstValue(entry, {"RST_RCVD", "SRX_STRING"});
    entry.band = valueFromMap(entry, "BAND");
    entry.mode = valueFromMap(entry, "MODE").toUpper();
    entry.grid = firstValue(entry, {"GRIDSQUARE", "VUCC_GRIDS"}).toUpper();
    entry.comment = firstValue(entry, {"COMMENT", "NOTES"});
    entry.freq = valueFromMap(entry, "FREQ");
    entry.name = valueFromMap(entry, "NAME");
    entry.qth = valueFromMap(entry, "QTH");
    entry.country = valueFromMap(entry, "COUNTRY");
    entry.operatorCall = valueFromMap(entry, "OPERATOR").toUpper();
    entry.stationCallsign = valueFromMap(entry, "STATION_CALLSIGN").toUpper();
    entry.utc = utcFromAdif(valueFromMap(entry, "QSO_DATE"), valueFromMap(entry, "TIME_ON"));
    entry.utcEnd = utcFromAdif(valueFromMap(entry, "QSO_DATE_OFF"), valueFromMap(entry, "TIME_OFF"));

    return entry;
}

QVector<LogbookEntry> parseAdifBytes(const QByteArray &bytes, QString *headerText = nullptr)
{
    QVector<LogbookEntry> result;
    const int eoh = endOfEohBytes(bytes);
    if (headerText != nullptr) {
        if (eoh >= 0) {
            *headerText = QString::fromUtf8(bytes.left(eoh)).trimmed() + QStringLiteral("\n");
        } else {
            *headerText = QStringLiteral("Generated by MultiModeModem (based on MadModem)\n<PROGRAMID:14>MultiModeModem <EOH>\n");
        }
    }

    const QByteArray body = (eoh >= 0) ? bytes.mid(eoh) : bytes;
    const QVector<QByteArray> records = splitAdifRecordsBytes(body);
    for (const QByteArray &rawRecord : records) {
        const ParsedRecord parsed = parseRecordFieldsBytes(rawRecord);
        if (parsed.fields.isEmpty()) {
            continue;
        }
        // Preserve records even when CALL is missing.  They may be non-standard
        // or ancillary ADIF records; dropping them would break round-trip safety.
        result.append(entryFromParsed(parsed));
    }
    return result;
}

QByteArray headerBytesForFile(const QString &headerText)
{
    const QString header = headerText.trimmed().isEmpty()
                           ? QStringLiteral("Generated by MultiModeModem (based on MadModem)\n<PROGRAMID:14>MultiModeModem <EOH>\n")
                           : (headerText.endsWith('\n') ? headerText : headerText + '\n');
    return header.toUtf8();
}

// Defined further down (ADIF read by field lengths).
bool adifEndsCompleteByLength(const QByteArray &b, qint64 from);
qint64 adifFirstDefect(const QByteArray &b, qint64 from, QString *what);

// A record another program left unfinished in a replaced file: saved next to the logbook, never dropped silently.
QString saveForeignBytesAside(const QString &fileName, const QByteArray &bytes)
{
    if (bytes.isEmpty()) return QString();
    const QString path = fileName + QStringLiteral(".m3-foreign-") +
                         QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd-HHmmss-zzz")) + QStringLiteral(".adi");
    QFile out(path);
    if (!out.open(QIODevice::WriteOnly | QIODevice::NewOnly) || out.write(bytes) != bytes.size()) return QString();
    return out.flush() ? path : QString();
}

#ifndef Q_OS_WIN
// The old file after a replacement: a writer that opened it just before (WSJT-X opens, appends and closes) may still
// write into it. For AdifLogbook::replacedWatchMs its growth is appended to the new file (complete, sound records
// only, under the m³ lock, only behind a complete record); what stays unfinished is saved aside. One thread per
// replacement; all end and are joined at exit.
class ReplacedFileWatch
{
public:
    static ReplacedFileWatch &instance()
    {
        static ReplacedFileWatch watch;
        return watch;
    }
    void start(const QString &fileName, int fd, qint64 offset, int ms)
    {
        std::lock_guard<std::mutex> guard(m_mutex);
        if (m_stop) { ::close(fd); return; }
        m_threads.emplace_back([this, fileName, fd, offset, ms] { run(fileName, fd, offset, ms); });
    }
    ~ReplacedFileWatch()
    {
        { std::lock_guard<std::mutex> guard(m_mutex); m_stop = true; }
        m_wake.notify_all();
        for (std::thread &t : m_threads) if (t.joinable()) t.join();
    }

private:
    static void notify(AdifLogbook::ReplacedNotice kind, const QString &fileName, const QString &savedAs = QString())
    {
        if (AdifLogbook::replacedNotice) AdifLogbook::replacedNotice(kind, fileName, savedAs);
    }
    static QByteArray readFrom(int fd, qint64 offset, qint64 size)
    {
        QByteArray bytes(int(size - offset), Qt::Uninitialized);
        qint64 done = 0;
        while (done < bytes.size()) {
            const ssize_t n = ::pread(fd, bytes.data() + done, size_t(bytes.size() - done), off_t(offset + done));
            if (n <= 0) break;
            done += n;
        }
        bytes.truncate(int(done));
        return bytes;
    }
    // Appends @p growth to the current logbook file when it is complete and sound and the file ends with a complete record.
    static bool carryOver(const QString &fileName, const QByteArray &growth)
    {
        QString defect;
        if (!adifEndsCompleteByLength(growth, 0) || adifFirstDefect(growth, 0, &defect) >= 0) return false;
        QLockFile lock(fileName + QStringLiteral(".lock"));
        if (!lock.tryLock(3000)) return false;
        QFile current(fileName);
        if (!current.open(QIODevice::ReadWrite | QIODevice::Append | QIODevice::Unbuffered)) return false;
        if (current.size() > 0) {
            QFile reader(fileName);
            if (!reader.open(QIODevice::ReadOnly) || !adifEndsCompleteByLength(reader.readAll(), 0)) return false;
        }
        return current.write(growth) == growth.size();
    }
    void run(const QString &fileName, int fd, qint64 offset, int ms)
    {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
        for (;;) {
            bool last = false;
            {
                std::unique_lock<std::mutex> guard(m_mutex);
                m_wake.wait_for(guard, std::chrono::milliseconds(250));
                last = m_stop || std::chrono::steady_clock::now() >= deadline;
            }
            struct stat st {};
            if (::fstat(fd, &st) != 0) break;
            const qint64 size = qint64(st.st_size);
            if (size < offset) break;   // shortened: not ours to guess about
            if (size > offset) {
                const QByteArray growth = readFrom(fd, offset, size);
                if (carryOver(fileName, growth)) {
                    offset += growth.size();
                    notify(AdifLogbook::ReplacedNotice::CarriedOver, fileName);
                } else if (last) {
                    const QString saved = saveForeignBytesAside(fileName, growth);
                    notify(saved.isEmpty() ? AdifLogbook::ReplacedNotice::Lost : AdifLogbook::ReplacedNotice::SavedAside, fileName, saved);
                    offset += growth.size();
                }
            }
            if (last) break;
        }
        ::close(fd);
    }
    std::mutex m_mutex;
    std::condition_variable m_wake;
    bool m_stop = false;
    std::vector<std::thread> m_threads;
};
#endif

// Another program (WSJT-X appends without the m³ lock) may append while the new file is written or even while it
// replaces the old one. Whatever it appended is carried over into the new file: up to the replacement from the
// still open old file, and once more shortly after it (a writer that opened the old file just before the replacement
// writes into the old one). The appended part must be complete records; *foreignTail receives it.
bool writeLogbookAtomically(const QString &fileName,
                            const QString &headerText,
                            const QVector<LogbookEntry> &records,
                            QString *errorMessage, QByteArray *expectedDigest, qint64 *expectedSize = nullptr,
                            QByteArray *foreignTail = nullptr, QString *warning = nullptr)
{
    if (warning) warning->clear();
    QDir dir(QFileInfo(fileName).absolutePath());
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        if (errorMessage != nullptr) {
            *errorMessage = QStringLiteral("Cannot create logbook directory.");
        }
        return false;
    }

    QLockFile lock(fileName + QStringLiteral(".lock"));
    if (!lock.tryLock(0)) {
        if (errorMessage) *errorMessage = QStringLiteral("Logbook is being modified by another process. Retry after it finishes.");
        return false;
    }
    QFile existing(fileName);
    QByteArray currentBytes;
    if (existing.exists()) {
        if (!existing.open(QIODevice::ReadOnly)) {
            if (errorMessage) *errorMessage = existing.errorString();
            return false;
        }
        currentBytes = existing.readAll();
        if (existing.error() != QFile::NoError) {
            if (errorMessage) *errorMessage = existing.errorString();
            return false;
        }
    }
    if (expectedDigest && QCryptographicHash::hash(currentBytes, QCryptographicHash::Sha256) != *expectedDigest) {
        if (errorMessage) *errorMessage = QStringLiteral("Logbook changed externally. Reload it before saving; no data was overwritten.");
        return false;
    }
    QCryptographicHash digest(QCryptographicHash::Sha256);
    QSaveFile file(fileName);
    if (!file.open(QIODevice::WriteOnly)) {
        if (errorMessage != nullptr) {
            *errorMessage = file.errorString();
        }
        return false;
    }
    const QByteArray header = headerBytesForFile(headerText);
    digest.addData(header);
    qint64 written = header.size();
    if (file.write(header) != header.size()) {
        if (errorMessage != nullptr) {
            *errorMessage = file.errorString();
        }
        file.cancelWriting();
        return false;
    }
    for (const LogbookEntry &entry : records) {
        const QByteArray record = AdifLogbook::entryToAdif(entry).toUtf8() + '\n';
        digest.addData(record);
        written += record.size();
        if (file.write(record) != record.size()) {
            if (errorMessage != nullptr) {
                *errorMessage = file.errorString();
            }
            file.cancelWriting();
            return false;
        }
    }

    // What another program appended to the old file since it was read (complete records only; a record still
    // being written gets up to a second).
    QByteArray tail;
    qint64 copied = currentBytes.size();
    const auto takeGrowth = [&](QIODevice *target, int attempts = 20) -> bool {
        for (int attempt = 0; attempt < attempts; ++attempt) {
            if (!existing.isOpen()) return true;
            const qint64 size = existing.size();
            if (size < copied) return false;   // shortened meanwhile: not ours to guess about
            if (size == copied) return true;
            if (!existing.seek(copied)) return false;
            const QByteArray growth = existing.read(size - copied);
            if (adifEndsCompleteByLength(growth, 0)) {
                QString defect;
                if (adifFirstDefect(growth, 0, &defect) >= 0) return false;
                // (the new file ends with a line break: the records are written one per line)
                if (target->write(growth) != growth.size()) return false;
                digest.addData(growth);
                written += growth.size();
                tail += growth;
                copied = size;
                continue;
            }
            QThread::msleep(50);
        }
        return false;
    };
    const auto changedMeanwhile = [&] {
        if (errorMessage) *errorMessage = QStringLiteral("Logbook changed externally. Reload it before saving; no data was overwritten.");
    };
    if (AdifLogbook::replaceTestHook) AdifLogbook::replaceTestHook(fileName, false);
    if (!takeGrowth(&file)) { file.cancelWriting(); changedMeanwhile(); return false; }
#ifdef Q_OS_WIN
    existing.close();   // Windows replaces only a file nobody has open: from here on no carry-over is possible
#endif
    if (file.error() != QFile::NoError || !file.commit()) {
        if (errorMessage != nullptr) {
            *errorMessage = file.errorString();
        }
        return false;
    }
#ifndef Q_OS_WIN
    // The new file is in place: from here on the operation has happened and is reported as done. A writer that opened
    // the old file just before the replacement writes into it: carry that over too (a record still being written gets
    // up to 2 s); what cannot be carried over is saved aside, and the old file is watched a while longer.
    if (AdifLogbook::replaceTestHook) AdifLogbook::replaceTestHook(fileName, true);
    bool carried = true;
    for (int pass = 0; pass < 2 && carried && existing.isOpen(); ++pass) {
        if (pass > 0) QThread::msleep(300);
        if (existing.size() == copied) continue;
        QFile replaced(fileName);
        carried = replaced.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Unbuffered) && takeGrowth(&replaced, 40);
    }
    if (!carried) {
        QByteArray rest;
        if (existing.size() > copied && existing.seek(copied)) rest = existing.read(existing.size() - copied);
        const QString saved = saveForeignBytesAside(fileName, rest);
        if (warning)
            *warning = saved.isEmpty()
                ? QStringLiteral("The logbook was replaced, but a record another program wrote into the old file at the same time "
                                 "could not be carried over. Check the last QSO of the other program.")
                : QStringLiteral("The logbook was replaced, but a record another program wrote into the old file at the same time "
                                 "was incomplete. It was saved to %1; check the last QSO of the other program.").arg(QDir::toNativeSeparators(saved));
        existing.close();
    } else if (existing.isOpen()) {
        const int fd = ::dup(existing.handle());
        existing.close();
        if (fd >= 0 && AdifLogbook::replacedWatchMs > 0)
            ReplacedFileWatch::instance().start(QFileInfo(fileName).absoluteFilePath(), fd, copied, AdifLogbook::replacedWatchMs);
        else if (fd >= 0)
            ::close(fd);
    }
#endif
    if (expectedDigest) *expectedDigest = digest.result();
    if (expectedSize) *expectedSize = written;
    if (foreignTail) *foreignTail = tail;
    return true;
}

} // namespace

QString AdifLogbook::defaultPath()
{
    const QDir executable(QCoreApplication::applicationDirPath());
    const QString legacy = executable.filePath(QStringLiteral("logbook.adi"));
    if (M3Installation::isManaged()) {
        return M3Installation::userFile(executable.absolutePath(),
            QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation),
            QStringLiteral("logbook.adi"));
    }
    if (QFileInfo::exists(legacy) || QFileInfo::exists(executable.filePath(QStringLiteral("portable.flag")))) return legacy;
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)).filePath(QStringLiteral("logbook.adi"));
}

AdifLogbook::AdifLogbook(const QString &fileName)
    : m_fileName(fileName), m_fileDigest(QCryptographicHash::hash(QByteArray(), QCryptographicHash::Sha256))
{
}

void (*AdifLogbook::replaceTestHook)(const QString &, bool) = nullptr;
int AdifLogbook::replacedWatchMs = 30000;
void (*AdifLogbook::replacedNotice)(AdifLogbook::ReplacedNotice, const QString &, const QString &) = nullptr;

AdifLogbook::SharedWriters AdifLogbook::sharedWriters() const
{
    SharedWriters shared;
    const QFileInfo info(m_fileName);
    if (info.isSymLink()) shared.linkTarget = QDir::toNativeSeparators(info.symLinkTarget());
    for (const LogbookEntry &entry : m_records) {
        bool own = false;
        for (auto it = entry.adifFields.constBegin(); it != entry.adifFields.constEnd() && !own; ++it)
            own = it.key().startsWith(QLatin1String("APP_M3_"), Qt::CaseInsensitive);
        if (!own) ++shared.foreignRecords;
    }
#ifdef Q_OS_LINUX
    // Other processes of this user that have the file open right now (WSJT-X keeps it open only while it writes).
    const QString target = info.canonicalFilePath();
    if (!target.isEmpty()) {
        const QString self = QString::number(::getpid());
        QDirIterator pids(QStringLiteral("/proc"), QDir::Dirs | QDir::NoDotAndDotDot);
        while (pids.hasNext()) {
            pids.next();
            const QString pid = pids.fileName();
            bool numeric = false;
            pid.toInt(&numeric);
            if (!numeric || pid == self) continue;
            QDirIterator fds(pids.filePath() + QStringLiteral("/fd"), QDir::Files | QDir::System | QDir::NoDotAndDotDot);
            while (fds.hasNext()) {
                fds.next();
                if (QFileInfo(fds.filePath()).symLinkTarget() != target) continue;
                QFile comm(pids.filePath() + QStringLiteral("/comm"));
                QString name = comm.open(QIODevice::ReadOnly) ? QString::fromLocal8Bit(comm.readAll()).trimmed() : QString();
                if (name.isEmpty()) name = pid;
                if (!shared.processes.contains(name)) shared.processes << name;
                break;
            }
        }
    }
#endif
    return shared;
}

QString AdifLogbook::fileName() const
{
    return m_fileName;
}

void AdifLogbook::setFileName(const QString &fileName)
{
    m_fileName = fileName;
}

namespace {
// ADIF read by its field lengths (never by searching text: a comment may contain "<CALL:5>").
// adifTagAt: at bytes[pos] == '<'; the tag name, the value length (-1 for <EOR>/<EOH> style tags without one) and
// the position after the tag. False if no tag starts here; *cut is set when it looks like a tag that was cut off
// (a name, maybe ":<digits>", and then another '<' or the end of the file).
bool adifTagAt(const QByteArray &b, qint64 pos, QByteArray *name, qint64 *length, qint64 *after, bool *cut)
{
    *cut = false;
    const char *d = b.constData();
    qint64 i = pos + 1;
    const qint64 n = b.size();
    const auto isName = [](char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; };
    while (i < n && isName(d[i])) ++i;
    if (i == pos + 1) { *cut = i >= n; return false; }   // "<" in text, or the start of a tag cut off by the end
    *name = b.mid(int(pos + 1), int(i - pos - 1)).toUpper();
    if (i >= n || d[i] == '<') { *cut = true; return false; }
    if (d[i] == '>') { *length = -1; *after = i + 1; return true; }
    if (d[i] != ':') return false;
    qint64 j = ++i;
    while (j < n && d[j] >= '0' && d[j] <= '9') ++j;
    if (j == i) { *cut = j >= n || d[j] == '<'; return false; }
    bool ok = false;
    *length = j - i <= 9 ? b.mid(int(i), int(j - i)).toLongLong(&ok) : -1;   // at most 999999999 characters
    if (!ok) { *cut = true; return false; }   // a length no file of this size can hold: broken
    if (j < n && d[j] == ':') { ++j; while (j < n && isName(d[j])) ++j; }   // data type
    if (j >= n || d[j] == '<') { *cut = true; return false; }
    if (d[j] != '>') return false;
    *after = j + 1;
    return true;
}

// After a value: the rest of a tag whose '<' the value swallowed ("FT<call:5>" with <MODE:3>), i.e. a record cut
// off inside a value and continued by another one.
bool adifTagTailAt(const QByteArray &b, qint64 pos)
{
    static const QRegularExpression tail(QStringLiteral("^[A-Za-z_][A-Za-z0-9_]*:\\d+(?::[A-Za-z]+)?>"));
    if (pos <= 0 || pos >= b.size() || b.at(int(pos)) == '<' || QChar(b.at(int(pos))).isSpace()) return false;
    return tail.match(QString::fromLatin1(b.mid(int(pos), 40))).hasMatch();
}

// A value that ends with '<' and name characters: it swallowed the start of the next record's first tag
// ("<CALL:8>DL1<call" when a write broke off after "DL1" and another program appended "<call:5>...").
bool adifValueSwallowedTag(const QByteArray &b, qint64 valueStart, qint64 valueEnd)
{
    const int lt = b.lastIndexOf('<', int(valueEnd - 1));
    if (lt < valueStart || lt + 1 >= valueEnd) return false;
    for (int k = lt + 1; k < valueEnd; ++k) {
        const char c = b.at(k);
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return false;
    }
    return true;
}

// The first defect after the header: a record in which CALL, QSO_DATE or TIME_ON appears twice (two records grown
// together), or a tag cut off by a following tag ("<CA<call:5>"). -1 if none. *what names it.
qint64 adifFirstDefect(const QByteArray &b, qint64 from, QString *what)
{
    qint64 pos = from;
    qint64 recordStart = from;
    QSet<QByteArray> seen;
    while ((pos = b.indexOf('<', int(pos))) >= 0) {
        QByteArray name; qint64 length = 0, after = 0; bool cut = false;
        if (!adifTagAt(b, pos, &name, &length, &after, &cut)) {
            if (cut || (pos + 1 < b.size() && b.at(int(pos + 1)) == '<')) {   // cut off, or "<<CALL:5>"
                if (what) *what = QString::fromLatin1(b.mid(int(pos), 12));
                return pos;
            }
            ++pos;
            continue;
        }
        if (length < 0) {
            if (name == "EOR" || name == "EOH") { seen.clear(); recordStart = after; }
            pos = after;
            continue;
        }
        if ((name == "CALL" || name == "QSO_DATE" || name == "TIME_ON") && seen.contains(name)) {
            if (what) *what = QString::fromLatin1(name);
            return recordStart;
        }
        seen.insert(name);
        if (length > b.size() - after) break;   // cut off by the end of the file: the end check reports it
        pos = after + length;   // the value is skipped, whatever it contains
        if (adifTagTailAt(b, pos) || adifValueSwallowedTag(b, after, pos)) {
            if (what) *what = QString::fromLatin1(b.mid(int(pos), 12));
            return recordStart;
        }
    }
    return -1;
}

// Whether a proper record starts at pos: only well-formed tags up to its <EOR>, no field twice.
bool adifRecordWellFormedAt(const QByteArray &b, qint64 pos)
{
    QSet<QByteArray> seen;
    while ((pos = b.indexOf('<', int(pos))) >= 0) {
        QByteArray name; qint64 length = 0, after = 0; bool cut = false;
        if (!adifTagAt(b, pos, &name, &length, &after, &cut)) return false;
        if (length < 0) return name == "EOR";
        if (seen.contains(name) || length > b.size() - after) return false;
        seen.insert(name);
        pos = after + length;
        if (adifTagTailAt(b, pos) || adifValueSwallowedTag(b, after, pos)) return false;
    }
    return false;
}

// Whether the records from `from` on end properly, read by the field lengths: no value runs past the end of the
// file and no field follows the last <EOR> (an <EOR> inside a comment value does not count).
bool adifEndsCompleteByLength(const QByteArray &b, qint64 from)
{
    qint64 pos = from;
    bool fieldsOpen = false;
    while ((pos = b.indexOf('<', int(pos))) >= 0) {
        QByteArray name; qint64 length = 0, after = 0; bool cut = false;
        if (!adifTagAt(b, pos, &name, &length, &after, &cut)) {
            if (cut) return false;
            ++pos;
            continue;
        }
        if (length < 0) {
            if (name == "EOR" || name == "EOH") fieldsOpen = false;   // a header alone is complete
            pos = after;
            continue;
        }
        if (length > b.size() - after) return false;   // the value is cut off by the end of the file
        fieldsOpen = true;
        pos = after + length;
    }
    return !fieldsOpen;
}

// Where the records begin. ADIF: a file whose first character is '<' has no header; otherwise the header ends
// with the first <EOH> tag, read by the field lengths (an <EOH> inside a value does not count).
qint64 adifRecordsStart(const QByteArray &b)
{
    if (b.isEmpty() || b.at(0) == '<') return 0;
    qint64 pos = 0;
    while ((pos = b.indexOf('<', int(pos))) >= 0) {
        QByteArray name; qint64 length = 0, after = 0; bool cut = false;
        if (!adifTagAt(b, pos, &name, &length, &after, &cut)) {
            if (cut) return 0;
            ++pos;
            continue;
        }
        if (length < 0) {
            if (name == "EOH") return after;
            if (name == "EOR") return 0;   // records without a header
            pos = after;
            continue;
        }
        if (length > b.size() - after) return 0;
        pos = after + length;
    }
    return 0;
}
}

void AdifLogbook::rememberIncompleteWrite(qint64 offset, const QByteArray &bytes)
{
    m_incompleteOffset = offset;
    m_incompleteBytes = bytes;
    QFile marker(incompleteMarkerPath());   // may fail on a full disk: the copy in memory still holds for this run
    if (marker.open(QIODevice::WriteOnly | QIODevice::Truncate))
        marker.write("M3-INCOMPLETE 1\n" + QByteArray::number(offset) + '\n' + bytes.toHex() + '\n');
}

void AdifLogbook::readIncompleteMarker()
{
    QFile marker(incompleteMarkerPath());
    if (m_incompleteOffset >= 0 || !marker.open(QIODevice::ReadOnly)) return;
    const QList<QByteArray> lines = marker.readAll().split('\n');
    bool ok = false;
    const qint64 offset = lines.size() >= 3 && lines.at(0) == "M3-INCOMPLETE 1" ? lines.at(1).toLongLong(&ok) : -1;
    const QByteArray bytes = ok ? QByteArray::fromHex(lines.at(2)) : QByteArray();
    if (ok && offset >= 0 && !bytes.isEmpty()) {
        m_incompleteOffset = offset;
        m_incompleteBytes = bytes;
    }
}

bool AdifLogbook::refuseWhileBlocked(QString *errorMessage) const
{
    if (m_writeBlockReason.isEmpty()) return false;
    if (errorMessage) *errorMessage = m_writeBlockReason;
    return true;
}

bool AdifLogbook::load(QString *errorMessage)
{
    m_writeBlockReason.clear();
    QFile file(m_fileName);
    if (!file.exists()) {
        m_headerText = QStringLiteral("Generated by MultiModeModem (based on MadModem)\n<PROGRAMID:14>MultiModeModem <EOH>\n");
        m_records.clear();
        m_fileDigest = QCryptographicHash::hash(QByteArray(), QCryptographicHash::Sha256);
        m_fileSize = 0;
        rebuildCallsignIndex();
        return true;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        if (errorMessage != nullptr) {
            *errorMessage = file.errorString();
        }
        return false;
    }

    const QByteArray bytes = file.readAll();
    if (file.error() != QFile::NoError) {
        if (errorMessage) *errorMessage = file.errorString();
        return false;
    }
    m_fileDigest = QCryptographicHash::hash(bytes, QCryptographicHash::Sha256);
    m_fileSize = bytes.size();
    readIncompleteMarker();
    QString mergedField;
    const qint64 merged = adifFirstDefect(bytes, adifRecordsStart(bytes), &mergedField);
    // The bytes of the failed write are still there, and no proper record starts with them (completed by hand to
    // one, read by the field lengths, counts as repaired; a complete record of another program after a cut-off
    // tag does not).
    const bool fragmentLeft = m_incompleteOffset >= 0 &&
        bytes.mid(m_incompleteOffset, m_incompleteBytes.size()) == m_incompleteBytes &&
        !adifRecordWellFormedAt(bytes, bytes.indexOf('<', int(m_incompleteOffset)));
    m_writeBlock = WriteBlock::None;
    if (fragmentLeft) {
        m_writeBlock = WriteBlock::Fragment;
        m_writeBlockPosition = m_incompleteOffset;
        // The part of a record that a failed write of m³ left is still there (perhaps with a complete record of
        // another program after it, which hides it from the end-of-file check).
        m_writeBlockReason = QStringLiteral("The logbook %1 still contains the incomplete record of a failed write at byte %2. "
                                            "m³ writes nothing to it until it is removed: back up the file, stop WSJT-X, delete that "
                                            "incomplete record (it ends where the next record begins), then reload the logbook "
                                            "(Logbook window: Refresh). QSOs not saved meanwhile are kept and saved then, unless they are already in the file.")
                                 .arg(QDir::toNativeSeparators(m_fileName)).arg(m_incompleteOffset);
    } else if (merged >= 0) {
        m_writeBlock = WriteBlock::Merged;
        m_writeBlockPosition = merged;
        m_writeBlockDetail = mergedField;
        m_writeBlockReason = QStringLiteral("The logbook %1 contains a broken record near byte %2 (%3), usually an incomplete record followed by another one. m³ writes nothing to it until "
                                            "it is repaired: back up the file, stop WSJT-X, remove the incomplete part, then reload the "
                                            "logbook (Logbook window: Refresh).")
                                 .arg(QDir::toNativeSeparators(m_fileName)).arg(merged).arg(mergedField);
    } else if (!adifEndsCompleteByLength(bytes, adifRecordsStart(bytes))) {
        m_writeBlock = WriteBlock::IncompleteEnd;
        m_writeBlockReason = QStringLiteral("The logbook %1 ends with an incomplete record. m³ writes nothing to it until it is repaired: "
                                            "back up the file, stop WSJT-X, remove the incomplete last record, then reload the logbook "
                                            "(Logbook window: Refresh). QSOs not saved meanwhile are kept and saved then, unless they are already in the file. "
                                            "If another program was just writing, Refresh again is enough.")
                                 .arg(QDir::toNativeSeparators(m_fileName));
    }
    if (m_incompleteOffset >= 0 && m_writeBlockReason.isEmpty()) {
        // repaired: the bytes of the failed write are gone
        m_incompleteOffset = -1;
        m_incompleteBytes.clear();
        QFile::remove(incompleteMarkerPath());
    }
    m_records = parseAdifBytes(bytes, &m_headerText);
    rebuildCallsignIndex();
    return true;
}

bool AdifLogbook::save(QString *errorMessage) const
{
    if (refuseWhileBlocked(errorMessage)) return false;
    return writeLogbookAtomically(m_fileName, m_headerText, m_records, errorMessage, &m_fileDigest, &m_fileSize);   // foreign QSOs: in the file, in memory after a reload
}

bool AdifLogbook::append(const LogbookEntry &entry, QString *errorMessage)
{
    if (normalizeCallsign(entry.callsign).isEmpty()) {
        if (errorMessage != nullptr) {
            *errorMessage = "Callsign is empty.";
        }
        return false;
    }

    if (refuseWhileBlocked(errorMessage)) return false;
    LogbookEntry normalized = entry;
    normalized.callsign = normalizeCallsign(entry.callsign);
    if (!normalized.utc.isValid()) {
        normalized.utc = QDateTime::currentDateTimeUtc();
    }
    normalized.utc = normalized.utc.toUTC();
    syncCommonFieldsToAdif(&normalized);

    // A new QSO is appended to the end of the file instead of rewriting the
    // whole log. A full rewrite remains for a new/empty file.
    QFile probe(m_fileName);
    if (!probe.exists() || probe.size() == 0) {
        QVector<LogbookEntry> nextRecords = m_records;
        nextRecords.append(normalized);
        QByteArray foreign;
        if (!writeLogbookAtomically(m_fileName, m_headerText, nextRecords, errorMessage, &m_fileDigest, &m_fileSize, &foreign)) {
            return false;
        }
        nextRecords += parseAdifBytes(foreign);
        m_records.swap(nextRecords);
        m_callsignIndex.insert(normalized.callsign);
        return true;
    }

    QLockFile lock(m_fileName + QStringLiteral(".lock"));
    if (!lock.tryLock(0)) {
        if (errorMessage) *errorMessage = QStringLiteral("Logbook is being modified by another process. Retry after it finishes.");
        return false;
    }
    QFile file(m_fileName);
    // Append: every write lands at the current end of the file, also when another program (WSJT-X appends to the
    // same file without the m³ lock) wrote in the meantime; nothing of it is overwritten.
    // Unbuffered: write() returns what reached the file, and closing cannot write a failed rest later.
    if (!file.open(QIODevice::ReadWrite | QIODevice::Append | QIODevice::Unbuffered) || !file.seek(0)) {
        if (errorMessage) *errorMessage = file.errorString();
        return false;
    }
    const qint64 currentSize = file.size();
    const auto changedExternally = [&] {
        if (errorMessage) *errorMessage = QStringLiteral("Logbook changed externally. Reload it before saving; no data was overwritten.");
        return false;
    };
    if (m_fileSize <= 0 || currentSize < m_fileSize) return changedExternally();

    constexpr qint64 blockSize = 64 * 1024;
    // Feeds bytes [from, to) into the digest; false on a read error.
    const auto hashRange = [&](QCryptographicHash &digest, qint64 from, qint64 to, char *lastByte) {
        if (!file.seek(from)) return false;
        while (file.pos() < to) {
            const QByteArray block = file.read(qMin(blockSize, to - file.pos()));
            if (block.isEmpty()) return false;
            digest.addData(block);
            if (lastByte != nullptr) *lastByte = block.back();
        }
        return true;
    };
    QCryptographicHash digest(QCryptographicHash::Sha256);
    char lastByte = '\0';
    if (!hashRange(digest, 0, m_fileSize, &lastByte)) {
        if (errorMessage) *errorMessage = file.errorString();
        return false;
    }
    if (digest.result() != m_fileDigest) return changedExternally();

    QVector<LogbookEntry> external;
    const qint64 appendedSize = currentSize - m_fileSize;
    if (appendedSize > 0) {
        const QByteArray appended = file.read(appendedSize);
        if (appended.size() != appendedSize || file.error() != QFile::NoError) {
            if (errorMessage) *errorMessage = file.errorString();
            return false;
        }
        digest.addData(appended);
        lastByte = appended.back();
        // A record another program is still writing (or broke off) would merge with ours: wait for a complete end.
        QString defect;
        if (!adifEndsCompleteByLength(appended, 0) || adifFirstDefect(appended, 0, &defect) >= 0) {
            if (errorMessage) *errorMessage = QStringLiteral("The logbook %1 ends with a record another program has not finished; "
                                                             "the QSO is kept and saved with the next attempt (Logbook window: Refresh).")
                                                  .arg(QDir::toNativeSeparators(m_fileName));
            return false;
        }
        external = parseAdifBytes(appended);
    }

    QByteArray record = entryToAdif(normalized).toUtf8() + '\n';
    if (lastByte != '\n') record.prepend('\n');
    // A short write (full disk) leaves half a record, and cutting it again has a window in which WSJT-X may append.
    // So the space must be there before the first byte is written: free space with a margin, and on Linux the blocks
    // reserved beyond the end of the file (the size stays; an append mode write uses them).
    const auto noSpace = [&] {
        if (errorMessage) *errorMessage = QStringLiteral("Not enough free disk space for the logbook; the QSO was not written.");
        return false;
    };
    constexpr qint64 kFreeSpaceMargin = 1024 * 1024;
    const QStorageInfo storage(QFileInfo(m_fileName).absolutePath());
    if (storage.isValid() && storage.isReady() && storage.bytesAvailable() >= 0 &&
        storage.bytesAvailable() < record.size() + kFreeSpaceMargin) return noSpace();
#ifdef Q_OS_LINUX
    if (::fallocate(file.handle(), FALLOC_FL_KEEP_SIZE, currentSize, record.size()) != 0 &&
        (errno == ENOSPC || errno == EDQUOT)) return noSpace();
#endif
    const qint64 written = file.write(record);
    if (written != record.size()) {
        const QString error = file.errorString();
        // Nothing is cut: WSJT-X appends to the same file without the m³ lock, so a foreign QSO could land between any
        // check and the cut. The file stays as it is, m³ stops writing to it, and the QSO stays pending.
        m_writeBlock = WriteBlock::ShortWrite;
        m_writeBlockDetail = error;
        m_writeBlockReason = QStringLiteral("Writing a QSO to the logbook %1 failed (%2). The file may end with an incomplete record. "
                                            "m³ writes nothing more to it and keeps the QSO: back up the file, stop WSJT-X, check its end "
                                            "(remove an incomplete last record), then reload the logbook (Logbook window: Refresh). "
                                            "The QSO is saved then, unless it is already in the file.")
                                 .arg(QDir::toNativeSeparators(m_fileName), error);
        m_fileSize = 0;
        if (written > 0) {
            // Find our bytes: appends land at the end, another program may have written just before them.
            QByteArray ours = record.left(int(written));
            const int lead = ours.indexOf('<');   // only "\n" written: nothing of a record is in the file
            if (lead >= 0 && file.seek(currentSize)) {
                ours = ours.mid(lead);
                const QByteArray tail = file.read(file.size() - currentSize);
                const int at = tail.indexOf(ours);
                rememberIncompleteWrite(at >= 0 ? currentSize + at : currentSize + lead, ours);
            }
        }
        if (errorMessage) *errorMessage = m_writeBlockReason;
        return false;
    }
    const qint64 finalSize = file.size();
    if (finalSize != currentSize + record.size()) {
        // Another program appended between the check and this write: take over everything after the checked part
        // (its QSOs and ours, as they are in the file) and hash the whole file once.
        QCryptographicHash full(QCryptographicHash::Sha256);
        if (!hashRange(full, 0, finalSize, nullptr) || !file.seek(currentSize)) {
            // The QSO is in the file; the next append asks for a reload instead of guessing.
            m_fileSize = 0;
            external.append(normalized);
        } else {
            external += parseAdifBytes(file.read(finalSize - currentSize));
            m_fileDigest = full.result();
            m_fileSize = finalSize;
        }
        file.close();
        for (const LogbookEntry &entry : external) {
            m_records.append(entry);
            m_callsignIndex.insert(normalizeCallsign(entry.callsign));
        }
        return true;
    }
    file.close();
    digest.addData(record);
    m_fileDigest = digest.result();
    m_fileSize = finalSize;
    for (const LogbookEntry &entry : external) {
        m_records.append(entry);
        m_callsignIndex.insert(normalizeCallsign(entry.callsign));
    }
    m_records.append(normalized);
    m_callsignIndex.insert(normalized.callsign);
    return true;
}

namespace {

bool sameLogbookEntryForDelete(const LogbookEntry &a, const LogbookEntry &b)
{
    return AdifLogbook::normalizeCallsign(a.callsign) == AdifLogbook::normalizeCallsign(b.callsign) &&
           a.band.trimmed().compare(b.band.trimmed(), Qt::CaseInsensitive) == 0 &&
           a.mode.trimmed().compare(b.mode.trimmed(), Qt::CaseInsensitive) == 0 &&
           a.rstSent.trimmed().compare(b.rstSent.trimmed(), Qt::CaseInsensitive) == 0 &&
           a.rstReceived.trimmed().compare(b.rstReceived.trimmed(), Qt::CaseInsensitive) == 0 &&
           a.grid.trimmed().compare(b.grid.trimmed(), Qt::CaseInsensitive) == 0 &&
           a.utc.toUTC() == b.utc.toUTC();
}

} // namespace

int AdifLogbook::removeEntries(const QVector<LogbookEntry> &entries, QString *errorMessage)
{
    if (refuseWhileBlocked(errorMessage)) return -1;
    if (entries.isEmpty()) {
        return 0;
    }

    int removed = 0;
    QVector<LogbookEntry> remaining = m_records;
    for (const LogbookEntry &wanted : entries) {
        for (int i = 0; i < remaining.size(); ++i) {
            if (sameLogbookEntryForDelete(remaining.at(i), wanted)) {
                remaining.removeAt(i);
                ++removed;
                break;
            }
        }
    }

    if (removed <= 0) {
        return 0;
    }

    QByteArray foreign;
    if (!writeLogbookAtomically(m_fileName, m_headerText, remaining, errorMessage, &m_fileDigest, &m_fileSize, &foreign, &m_lastWarning)) {
        return -1;
    }
    remaining += parseAdifBytes(foreign);   // appended by another program meanwhile: kept
    m_records.swap(remaining);
    rebuildCallsignIndex();
    return removed;
}

bool AdifLogbook::importAdif(const QString &fileName, int *importedCount, QString *errorMessage)
{
    if (refuseWhileBlocked(errorMessage)) return false;
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        if (errorMessage != nullptr) {
            *errorMessage = file.errorString();
        }
        return false;
    }

    const QVector<LogbookEntry> imported = parseAdifBytes(file.readAll());
    QVector<LogbookEntry> nextRecords = m_records;
    int added = 0;
    for (const LogbookEntry &entry : imported) {
        nextRecords.append(entry);
        if (!normalizeCallsign(entry.callsign).isEmpty()) {
            ++added;
        }
    }
    QByteArray foreign;
    if (!writeLogbookAtomically(m_fileName, m_headerText, nextRecords, errorMessage, &m_fileDigest, &m_fileSize, &foreign, &m_lastWarning)) {
        if (importedCount != nullptr) {
            *importedCount = 0;
        }
        return false;
    }
    nextRecords += parseAdifBytes(foreign);
    m_records.swap(nextRecords);
    rebuildCallsignIndex();
    if (importedCount != nullptr) {
        *importedCount = added;
    }
    return true;
}

bool AdifLogbook::exportAdif(const QString &fileName, QString *errorMessage) const
{
    return exportRecordsAdif(fileName, m_records, errorMessage);
}

bool AdifLogbook::exportRecordsAdif(const QString &fileName,
                                    const QVector<LogbookEntry> &records,
                                    QString *errorMessage) const
{
    QSaveFile file(fileName);
    if (!file.open(QIODevice::WriteOnly)) {
        if (errorMessage != nullptr) {
            *errorMessage = file.errorString();
        }
        return false;
    }

    file.write(recordsToAdif(records, "Exported by MultiModeModem").toUtf8());
    if (file.error() != QFile::NoError) {
        if (errorMessage != nullptr) {
            *errorMessage = file.errorString();
        }
        return false;
    }
    if (!file.commit()) {
        if (errorMessage != nullptr) {
            *errorMessage = file.errorString();
        }
        return false;
    }
    return true;
}

QVector<LogbookEntry> AdifLogbook::records() const
{
    return m_records;
}

QStringList AdifLogbook::allAdifFieldNames() const
{
    QStringList fields;
    QSet<QString> seen;
    for (const LogbookEntry &entry : m_records) {
        QStringList ordered = entry.adifFieldOrder;
        for (auto it = entry.adifFields.constBegin(); it != entry.adifFields.constEnd(); ++it) {
            if (!ordered.contains(it.key())) {
                ordered.append(it.key());
            }
        }
        for (const QString &key : ordered) {
            const QString normalized = fieldKey(key);
            if (!normalized.isEmpty() && !seen.contains(normalized)) {
                seen.insert(normalized);
                fields.append(normalized);
            }
        }
    }
    return fields;
}

QVector<LogbookEntry> AdifLogbook::filteredRecords(const QString &needle) const
{
    LogbookSearchCriteria criteria;
    criteria.anyText = needle;
    return filteredRecords(criteria);
}

QVector<LogbookEntry> AdifLogbook::filteredRecords(const LogbookSearchCriteria &criteria) const
{
    const QString any = criteria.anyText.trimmed().toUpper();
    const QString call = normalizeCallsign(criteria.callsign);
    const QString rstSent = criteria.rstSent.trimmed().toUpper();
    const QString rstReceived = criteria.rstReceived.trimmed().toUpper();
    const QString band = criteria.band.trimmed().toUpper();
    const QString mode = criteria.mode.trimmed().toUpper();
    const QString grid = criteria.grid.trimmed().toUpper();

    QVector<LogbookEntry> result;
    for (const LogbookEntry &entry : m_records) {
        const QDate qsoDate = entry.utc.toUTC().date();

        if (!criteria.fromDateUtc.isNull() && criteria.fromDateUtc.isValid() && qsoDate < criteria.fromDateUtc) {
            continue;
        }
        if (!criteria.toDateUtc.isNull() && criteria.toDateUtc.isValid() && qsoDate > criteria.toDateUtc) {
            continue;
        }

        const QString entryCall = normalizeCallsign(entry.callsign);
        const QString entryBand = entry.band.toUpper();
        const QString entryMode = entry.mode.toUpper();
        const QString entryGrid = entry.grid.toUpper();
        const QString entryComment = entry.comment.toUpper();
        const QString entryRstSent = entry.rstSent.toUpper();
        const QString entryRstReceived = entry.rstReceived.toUpper();
        const QString entryUtc = entry.utc.toUTC().toString(Qt::ISODate).toUpper();
        const QString extra = extraFieldSummary(entry, 1000).toUpper();

        if (!call.isEmpty() && !entryCall.contains(call)) continue;
        if (!rstSent.isEmpty() && !entryRstSent.contains(rstSent)) continue;
        if (!rstReceived.isEmpty() && !entryRstReceived.contains(rstReceived)) continue;
        if (!band.isEmpty() && !entryBand.contains(band)) continue;
        if (!mode.isEmpty() && !entryMode.contains(mode)) continue;
        if (!grid.isEmpty() && !entryGrid.contains(grid)) continue;

        if (!any.isEmpty()) {
            const bool anyMatch = entryCall.contains(any) ||
                                  entryBand.contains(any) ||
                                  entryMode.contains(any) ||
                                  entryGrid.contains(any) ||
                                  entryComment.contains(any) ||
                                  entryRstSent.contains(any) ||
                                  entryRstReceived.contains(any) ||
                                  entryUtc.contains(any) ||
                                  entry.freq.toUpper().contains(any) ||
                                  entry.name.toUpper().contains(any) ||
                                  entry.qth.toUpper().contains(any) ||
                                  entry.country.toUpper().contains(any) ||
                                  entry.operatorCall.toUpper().contains(any) ||
                                  entry.stationCallsign.toUpper().contains(any) ||
                                  extra.contains(any);
            if (!anyMatch) {
                continue;
            }
        }

        result.append(entry);
    }
    return result;
}

bool AdifLogbook::containsCallsign(const QString &callsign) const
{
    return m_callsignIndex.contains(normalizeCallsign(callsign));
}

int AdifLogbook::count() const
{
    return m_records.size();
}

QString AdifLogbook::normalizeCallsign(const QString &callsign)
{
    QString normalized = callsign.trimmed().toUpper();
    normalized.remove(kRegexNotCallsignChar);
    return normalized;
}

QString AdifLogbook::entryToAdif(const LogbookEntry &entry)
{
    LogbookEntry copy = entry;
    syncCommonFieldsToAdif(&copy);

    QString line;
    QSet<QString> emitted;
    auto emitField = [&](const QString &key) {
        const QString k = fieldKey(key);
        if (k.isEmpty() || emitted.contains(k)) {
            return;
        }
        const QString value = copy.adifFields.value(k);
        if (!value.trimmed().isEmpty()) {
            line += adifTag(k, value);
            emitted.insert(k);
        }
    };

    for (const QString &key : copy.adifFieldOrder) {
        emitField(key);
    }
    for (auto it = copy.adifFields.constBegin(); it != copy.adifFields.constEnd(); ++it) {
        emitField(it.key());
    }
    line += "<EOR>";
    return line;
}

QString AdifLogbook::recordsToAdif(const QVector<LogbookEntry> &records, const QString &headerText)
{
    QString text;
    text += (headerText.trimmed().isEmpty() ? QStringLiteral("Generated by MultiModeModem (based on MadModem)") : headerText.trimmed());
    text += '\n';
    text += "<PROGRAMID:14>MultiModeModem <EOH>\n";
    for (const LogbookEntry &entry : records) {
        text += entryToAdif(entry);
        text += '\n';
    }
    return text;
}

QVector<LogbookEntry> AdifLogbook::parseAdif(const QString &text)
{
    return parseAdifBytes(text.toUtf8());
}

QString AdifLogbook::extraFieldSummary(const LogbookEntry &entry, int maxFields)
{
    static const QSet<QString> primary = {
        QStringLiteral("CALL"), QStringLiteral("RST_SENT"), QStringLiteral("RST_RCVD"),
        QStringLiteral("BAND"), QStringLiteral("MODE"), QStringLiteral("GRIDSQUARE"),
        QStringLiteral("COMMENT"), QStringLiteral("NOTES"), QStringLiteral("QSO_DATE"),
        QStringLiteral("TIME_ON"), QStringLiteral("QSO_DATE_OFF"), QStringLiteral("TIME_OFF"),
        QStringLiteral("FREQ"), QStringLiteral("NAME"), QStringLiteral("QTH"),
        QStringLiteral("COUNTRY"), QStringLiteral("OPERATOR"), QStringLiteral("STATION_CALLSIGN")
    };

    QStringList keys = entry.adifFieldOrder;
    for (auto it = entry.adifFields.constBegin(); it != entry.adifFields.constEnd(); ++it) {
        if (!keys.contains(it.key())) {
            keys.append(it.key());
        }
    }

    QStringList parts;
    for (const QString &key : keys) {
        if (primary.contains(key)) {
            continue;
        }
        const QString value = entry.adifFields.value(key).trimmed();
        if (value.isEmpty()) {
            continue;
        }
        parts.append(QStringLiteral("%1=%2").arg(key, value));
        if (parts.size() >= maxFields) {
            break;
        }
    }
    return parts.join(QStringLiteral("; "));
}

void AdifLogbook::rebuildCallsignIndex()
{
    m_callsignIndex.clear();
    for (const LogbookEntry &entry : m_records) {
        const QString call = normalizeCallsign(entry.callsign);
        if (!call.isEmpty()) {
            m_callsignIndex.insert(call);
        }
    }
}
