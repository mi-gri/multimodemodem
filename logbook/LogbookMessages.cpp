#include "LogbookMessages.h"

#include "../utils/RuntimeI18n.h"

#include <QDir>
#include <QRegularExpression>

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
    if (const QString import = localizedImportProblem(english); !import.isEmpty()) return import;
    if (english.startsWith(QStringLiteral("Not enough free disk space")))
        return uiText("logbook_disk_full", "Not enough free disk space for the logbook; the QSO was not written.");
    static const QRegularExpression backup(QStringLiteral("^The backup of the logbook could not be written \\((.*)\\); nothing was changed\\.$"));
    if (const QRegularExpressionMatch m = backup.match(english); m.hasMatch())
        return uiText("logbook_backup_failed", "The backup of the logbook could not be written (%1); nothing was changed.").arg(m.captured(1));
    if (english.contains(QStringLiteral("another program has not finished")))
        return uiText("logbook_foreign_unfinished", "The logbook %1 ends with a record another program has not finished; the QSO is kept and saved with the next attempt (Logbook window: Refresh).")
            .arg(QDir::toNativeSeparators(book.fileName()));
    return english;
}

QString localizedImportProblem(const QString &english)
{
    static const QRegularExpression damaged(QStringLiteral("^The import file is damaged near byte (\\d+) \\((.*)\\); nothing was imported\\.$"));
    const QRegularExpressionMatch m = damaged.match(english);
    if (m.hasMatch())
        return uiText("logbook_import_damaged", "The import file is damaged near byte %1 (%2); nothing was imported.").arg(m.captured(1), m.captured(2));
    if (english == QLatin1String("The import file ends with an incomplete record; nothing was imported."))
        return uiText("logbook_import_incomplete", "The import file ends with an incomplete record; nothing was imported.");
    static const QRegularExpression unread(QStringLiteral("^The import file could not be read completely \\((.*)\\); nothing was imported\\.$"));
    const QRegularExpressionMatch r = unread.match(english);
    if (r.hasMatch())
        return uiText("logbook_import_unread", "The import file could not be read completely (%1); nothing was imported.").arg(r.captured(1));
    return QString();
}

QString localizedLogbookRewriteRule(const AdifLogbook::SharedWriters &shared, bool askContinue)
{
    QString text = uiText("logbook_rewrite_rule", "This rewrites the whole logbook file. If another program (e.g. WSJT-X) uses the same file, finish its QSOs and close it first; reload the logbook in the program you continue with.");
    if (shared.any())
        text += QStringLiteral("\n\n") + uiText("logbook_shared_open", "Another program has the logbook file open right now: %1. Close it first.")
                                             .arg(shared.processes.join(QStringLiteral(", ")));
    if (askContinue) text += QStringLiteral("\n\n") + uiText("logbook_rewrite_continue", "Continue?");
    return text;
}
