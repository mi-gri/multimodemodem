#include "LogbookMessages.h"

#include "../utils/RuntimeI18n.h"

#include <QDir>

namespace {
QString uiText(const char *key, const char *fallback)
{
    return M3I18n::translate(QString::fromUtf8(key), QString::fromUtf8(fallback));
}
}

QString localizedWriteBlock(const AdifLogbook &book)
{
    const QString file = QDir::toNativeSeparators(book.fileName());
    switch (book.writeBlock()) {
    case AdifLogbook::WriteBlock::None:
        return QString();
    case AdifLogbook::WriteBlock::ShortWrite:
        return uiText("logbook_block_short_write", "Writing a QSO to the logbook %1 failed (%2). The file may end with an incomplete record. m³ writes nothing more to it and keeps the QSO: back up the file, stop WSJT-X, remove the incomplete last record, then reload the logbook (Logbook window: Refresh). The QSO is saved then, unless it is already in the file.")
            .arg(file, book.writeBlockDetail());
    case AdifLogbook::WriteBlock::IncompleteEnd:
        return uiText("logbook_block_incomplete_end", "The logbook %1 ends with an incomplete record. m³ writes nothing to it until it is repaired: back up the file, stop WSJT-X, remove the incomplete last record, then reload the logbook (Logbook window: Refresh). QSOs not saved meanwhile are kept and saved then, unless they are already in the file. If another program was just writing, Refresh again is enough.")
            .arg(file);
    case AdifLogbook::WriteBlock::Fragment:
        return uiText("logbook_block_fragment", "The logbook %1 still contains the incomplete record of a failed write at byte %2. m³ writes nothing to it until it is removed: back up the file, stop WSJT-X, delete that incomplete record (it ends where the next record begins), then reload the logbook (Logbook window: Refresh). QSOs not saved meanwhile are kept and saved then, unless they are already in the file.")
            .arg(file).arg(book.writeBlockPosition());
    case AdifLogbook::WriteBlock::Merged:
        return uiText("logbook_block_broken_record", "The logbook %1 contains a broken record near byte %2 (%3), usually an incomplete record followed by another one. m³ writes nothing to it until it is repaired: back up the file, stop WSJT-X, remove the incomplete part, then reload the logbook (Logbook window: Refresh).")
            .arg(file).arg(book.writeBlockPosition()).arg(book.writeBlockDetail());
    }
    return book.writeBlockReason();
}

QString localizedLogbookMessage(const QString &english, const AdifLogbook &book)
{
    if (!english.isEmpty() && english == book.writeBlockReason()) return localizedWriteBlock(book);
    if (english.startsWith(QStringLiteral("Not enough free disk space")))
        return uiText("logbook_disk_full", "Not enough free disk space for the logbook; the QSO was not written.");
    if (english.contains(QStringLiteral("another program has not finished")))
        return uiText("logbook_foreign_unfinished", "The logbook %1 ends with a record another program has not finished; the QSO is kept and saved with the next attempt (Logbook window: Refresh).")
            .arg(QDir::toNativeSeparators(book.fileName()));
    if (english.startsWith(QStringLiteral("The logbook was replaced, but a record another program wrote"))) {
        const int at = english.indexOf(QStringLiteral(" saved to "));
        if (at < 0)
            return uiText("logbook_replaced_foreign_lost", "Done, but a record another program wrote into the old logbook file at the same time could not be carried over. Check the last QSO of the other program.");
        const int end = english.indexOf(QStringLiteral("; check"), at);
        const QString path = english.mid(at + 10, end > at ? end - at - 10 : -1);
        return uiText("logbook_replaced_foreign_saved", "Done, but a record another program wrote into the old logbook file at the same time was incomplete. It was saved to %1; check the last QSO of the other program.").arg(path);
    }
    return english;
}

QString localizedSharedWriterQuestion(const AdifLogbook::SharedWriters &shared)
{
    QStringList reasons;
    if (!shared.processes.isEmpty())
        reasons << uiText("logbook_shared_open", "another program has the file open now: %1").arg(shared.processes.join(QStringLiteral(", ")));
    if (!shared.linkTarget.isEmpty())
        reasons << uiText("logbook_shared_link", "the logbook is a link to %1").arg(shared.linkTarget);
    if (shared.foreignRecords > 0)
        reasons << uiText("logbook_shared_records", "%1 record(s) were written by another program").arg(shared.foreignRecords);
    QString text = uiText("logbook_shared_intro", "Another program may write to this logbook as well (e.g. WSJT-X):");
    for (const QString &reason : reasons) text += QStringLiteral("\n- ") + reason;
    text += QStringLiteral("\n\n") + uiText("logbook_shared_advice", "This replaces the logbook file. Stop the other program first, or make sure it saves no QSO during the next 30 seconds. m³ carries over what it writes meanwhile as far as possible and saves an unfinished record aside. Continue?");
    return text;
}

QString localizedReplacedNotice(AdifLogbook::ReplacedNotice kind, const QString &fileName, const QString &savedAs)
{
    const QString file = QDir::toNativeSeparators(fileName);
    switch (kind) {
    case AdifLogbook::ReplacedNotice::CarriedOver:
        return uiText("logbook_replaced_carried", "Logbook %1: a QSO another program wrote into the replaced file was carried over.").arg(file);
    case AdifLogbook::ReplacedNotice::SavedAside:
        return uiText("logbook_replaced_saved", "Logbook %1: a record another program wrote into the replaced file was incomplete; it was saved to %2. Check the last QSO of the other program.")
            .arg(file, QDir::toNativeSeparators(savedAs));
    case AdifLogbook::ReplacedNotice::Lost:
        return uiText("logbook_replaced_lost", "Logbook %1: a record another program wrote into the replaced file could not be carried over or saved. Check the last QSO of the other program.").arg(file);
    }
    return QString();
}
