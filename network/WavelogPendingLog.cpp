#include "WavelogPendingLog.h"
#include "../utils/SaveFileCommit.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QSaveFile>
#include <QStandardPaths>

namespace WavelogPendingLog {
namespace {

const QString kHeader = QStringLiteral(
    "MultiModeModem: QSOs not yet uploaded to Wavelog/Cloudlog.\n"
    "Entries are removed automatically after a successful upload; the file can\n"
    "also be imported into Wavelog/Cloudlog by hand.\n"
    "<ADIF_VER:5>3.1.4 <PROGRAMID:14>MultiModeModem <EOH>\n");

// Name and declared length (bytes of the UTF-8 value) of the tag at @p lt; -1: no closing '>'.
struct Tag { QByteArray name; int length = 0; bool hasLength = false; int gt = -1; };
Tag tagAt(const QByteArray &text, int lt)
{
    Tag tag;
    tag.gt = int(text.indexOf('>', lt));
    if (tag.gt < 0) return tag;
    const QList<QByteArray> parts = text.mid(lt + 1, tag.gt - lt - 1).split(':');
    tag.name = parts.value(0).trimmed().toUpper();
    if (parts.size() >= 2) tag.length = qMax(0, parts.at(1).toInt(&tag.hasLength));
    return tag;
}

int headerEnd(const QByteArray &text)
{
    const int eoh = int(text.toUpper().indexOf("<EOH>"));
    return eoh < 0 ? 0 : eoh + 5;
}

// Splits ADIF text into records ending in <EOR>, honouring field lengths so
// that "<EOR>" inside a comment cannot end a record. ADIF counts bytes, so does this.
QStringList splitRecords(const QByteArray &text)
{
    QStringList out;
    int pos = headerEnd(text);
    QByteArray current;
    while (pos < text.size()) {
        const int lt = int(text.indexOf('<', pos));
        if (lt < 0) break;
        const Tag tag = tagAt(text, lt);
        if (tag.gt < 0) break;
        if (tag.name == "EOR") {
            const QString record = QString::fromUtf8(current + "<EOR>").trimmed();
            if (!fieldValue(record, QStringLiteral("CALL")).isEmpty()) out << record;
            current.clear();
            pos = tag.gt + 1;
            continue;
        }
        const int valueEnd = tag.gt + 1 + tag.length;
        current += text.mid(lt, valueEnd - lt) + ' ';
        pos = valueEnd;
    }
    return out;
}

// One process at a time changes the file: all configurations share it. The file itself is replaced atomically, so
// reading it for display needs no lock.
bool lockFor(QLockFile &lock, const QString &path, QString *error)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    if (lock.tryLock(1000)) return true;
    if (error) *error = lock.error() == QLockFile::LockFailedError ? QStringLiteral("in use by another m³ (%1.lock)").arg(path)
                                                                   : QStringLiteral("%1.lock cannot be created").arg(path);
    return false;
}

// False: the file exists but was not read completely. Nothing may be written then: it still holds QSOs.
bool readAll(const QString &path, QStringList *records, QByteArray *header, QString *error)
{
    records->clear();
    QFile file(path);
    if (!QFileInfo::exists(path)) return true;   // only a missing file is an empty one
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (error) *error = file.errorString();
        return false;
    }
    const QByteArray text = file.readAll();
    if (file.error() != QFileDevice::NoError) {
        if (error) *error = file.errorString();
        return false;
    }
    *records = splitRecords(text);
    if (header) *header = text.left(headerEnd(text));
    if (records->isEmpty() && !text.trimmed().isEmpty()) {
        // An empty list is never written, the file is removed instead: this one is damaged. Kept under another name.
        file.close();
        const QString aside = path + QStringLiteral(".damaged-") + QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd-HHmmss-zzz"));
        if (!QFile::rename(path, aside)) {
            if (error) *error = QStringLiteral("damaged, cannot be renamed");
            return false;
        }
    }
    return true;
}

bool writeAll(const QString &path, const QStringList &records, const QByteArray &header, QString *error)
{
    if (records.isEmpty()) {
        if (QFile::exists(path) && !QFile::remove(path)) {
            if (error) *error = QStringLiteral("cannot remove %1").arg(path);
            return false;
        }
        return true;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {   // no line end conversion: it would change the lengths of values
        if (error) *error = file.errorString();
        return false;
    }
    file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    QByteArray text = header.isEmpty() ? kHeader.toUtf8() : header + '\n';
    for (const QString &record : records) text += record.toUtf8() + '\n';
    if (file.write(text) != text.size() || !m3CommitSaveFile(file)) {
        if (error) *error = file.errorString();
        return false;
    }
    return true;
}

} // namespace

QString defaultPath()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dir.isEmpty()) dir = QDir::homePath() + QStringLiteral("/.MultiModeModem");
    return QDir(dir).filePath(QStringLiteral("wavelog_pending.adi"));
}

QString fieldValue(const QString &adifRecord, const QString &field)
{
    const QByteArray text = adifRecord.toUtf8(), wanted = field.toUpper().toUtf8();
    int pos = 0;
    while (pos < text.size()) {
        const int lt = int(text.indexOf('<', pos));
        if (lt < 0) break;
        const Tag tag = tagAt(text, lt);
        if (tag.gt < 0) break;
        if (tag.hasLength && tag.name == wanted) return QString::fromUtf8(text.mid(tag.gt + 1, tag.length)).trimmed();
        pos = tag.gt + 1 + tag.length;
    }
    return QString();
}

QString qsoKey(const QString &adifRecord)
{
    // m³ gives every logged QSO a unique id: two QSOs with the same station in
    // the same minute (e.g. a repeated contact) stay separate entries.
    const QString id = fieldValue(adifRecord, QStringLiteral("APP_M3_QSO_ID"));
    if (!id.isEmpty()) return QStringLiteral("ID|") + id.toLower();
    QStringList parts;
    for (const char *field : {"CALL", "QSO_DATE", "TIME_ON", "BAND", "MODE"})
        parts << fieldValue(adifRecord, QString::fromLatin1(field)).toUpper();
    // Older records without id: full time resolution; HHMM counts as HHMM00.
    QString time = parts.at(2);
    if (time.size() == 4) time += QStringLiteral("00");
    parts[2] = time;
    return parts.join(QLatin1Char('|'));
}

QStringList records(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    return splitRecords(file.readAll());
}

bool add(const QString &path, const QString &adifRecord, QString *error, const QString &headerText)
{
    QLockFile lock(path + QStringLiteral(".lock"));
    if (!lockFor(lock, path, error)) return false;
    QStringList list;
    QByteArray header;
    if (!readAll(path, &list, &header, error)) return false;
    const QString key = qsoKey(adifRecord);
    for (const QString &record : list)
        if (qsoKey(record) == key) return false;
    QString record = adifRecord.trimmed();
    if (!record.endsWith(QLatin1String("<EOR>"), Qt::CaseInsensitive)) record += QStringLiteral(" <EOR>");
    list << record;
    if (header.isEmpty() && !headerText.isEmpty()) header = headerText.toUtf8() + "\n<ADIF_VER:5>3.1.4 <PROGRAMID:14>MultiModeModem <EOH>";
    return writeAll(path, list, header, error);
}

bool remove(const QString &path, const QString &adifRecord, QString *error)
{
    if (!QFile::exists(path)) return false;
    QLockFile lock(path + QStringLiteral(".lock"));
    if (!lockFor(lock, path, error)) return false;
    QStringList list;
    QByteArray header;
    if (!readAll(path, &list, &header, error)) return false;
    const QString key = qsoKey(adifRecord);
    const int before = list.size();
    for (int i = list.size() - 1; i >= 0; --i)
        if (qsoKey(list.at(i)) == key) list.removeAt(i);
    if (list.size() == before) return false;
    return writeAll(path, list, header, error);
}

} // namespace WavelogPendingLog
