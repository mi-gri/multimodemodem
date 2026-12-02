// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef M3_SAVEFILECOMMIT_H
#define M3_SAVEFILECOMMIT_H

#include <QSaveFile>

// Publishes a QSaveFile only when every buffered byte reached the disk.
// Qt 5 QSaveFile::commit() can rename a truncated temporary file when the
// final buffer flush fails (e.g. disk full or file size limit), replacing the
// old file with a cut-off one. Flushing first and checking the result keeps
// the old file in that case.
inline bool m3CommitSaveFile(QSaveFile &file)
{
    if (!file.flush()) {
        file.cancelWriting();
        return false;
    }
    return file.commit();
}

#endif // M3_SAVEFILECOMMIT_H
