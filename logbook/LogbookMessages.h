#pragma once
// Translated texts for what the logbook reports in English (write block, disk full, unfinished foreign record).

#include "AdifLogbook.h"

#include <QString>

// The message of the logbook's current write block in the UI language; empty without a block.
QString localizedWriteBlock(const AdifLogbook &book);
// An error message of the logbook (from append) in the UI language; unknown messages stay as they are.
QString localizedLogbookMessage(const QString &english, const AdifLogbook &book);
// Delete or import rewrite the logbook file: the operating rule (use the logbook alternately with another program) and,
// when known, the programs that have the file open now.
QString localizedLogbookRewriteRule(const AdifLogbook::SharedWriters &shared, bool askContinue = false);
