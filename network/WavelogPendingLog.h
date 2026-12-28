#ifndef WAVELOGPENDINGLOG_H
#define WAVELOGPENDINGLOG_H

#include <QString>
#include <QStringList>

/**
 * @brief Second ADIF file with the QSOs whose Wavelog/Cloudlog upload failed.
 *
 * A QSO is added on its first failed attempt and removed as soon as an upload
 * succeeds (or Wavelog reports it as a duplicate, i.e. it is already there).
 * The file is a normal ADIF log, so it can also be imported by hand. Records
 * are matched by APP_M3_QSO_ID, or for records without it by CALL, QSO_DATE,
 * TIME_ON (to the second), BAND and MODE. Writes are atomic and
 * the file is owner-only (it is part of the station log).
 */
namespace WavelogPendingLog {

QString defaultPath();
/// Adds @p adifRecord unless a record for the same QSO is present. True if added. A file that cannot be read or is in use by
/// another process is never replaced: false with @p error, and the caller keeps the QSO. @p headerText: for a new file.
bool add(const QString &path, const QString &adifRecord, QString *error = nullptr, const QString &headerText = QString());
/// Removes the record for the same QSO. True if one was removed.
bool remove(const QString &path, const QString &adifRecord, QString *error = nullptr);
/// All pending records ("...<EOR>"), oldest first; empty also when the file cannot be read (display and retries only).
QStringList records(const QString &path);
/// "ID|<APP_M3_QSO_ID>" or "CALL|QSO_DATE|HHMMSS|BAND|MODE" of an ADIF record.
QString qsoKey(const QString &adifRecord);
QString fieldValue(const QString &adifRecord, const QString &field);

} // namespace WavelogPendingLog

#endif // WAVELOGPENDINGLOG_H
