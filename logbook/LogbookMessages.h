#pragma once
// Translated texts for what the logbook reports in English (write block, disk full, unfinished foreign record).

#include "AdifLogbook.h"

#include <QString>

// The message of the logbook's current write block in the UI language; empty without a block.
QString localizedWriteBlock(const AdifLogbook &book);
// An error message of the logbook (from append) in the UI language; unknown messages stay as they are.
QString localizedLogbookMessage(const QString &english, const AdifLogbook &book);
// Delete or import of a logbook another program may write to as well: why, and what the operator should do first.
QString localizedSharedWriterQuestion(const AdifLogbook::SharedWriters &shared);
// A QSO another program wrote into the replaced logbook file (background watch after delete or import).
QString localizedReplacedNotice(AdifLogbook::ReplacedNotice kind, const QString &fileName, const QString &savedAs);
