// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>

#ifdef Q_OS_WIN
#include <QDir>
#include <windows.h>

// Full path of a file in the Windows system folder. With a bare name Windows also looks into the folder of the program
// and the current one, where a foreign file of that name would be loaded or started.
inline QString m3WindowsSystemPath(const QString &fileName)
{
    wchar_t folder[MAX_PATH + 1] = {};
    const UINT length = GetSystemDirectoryW(folder, MAX_PATH);
    if (length == 0 || length > MAX_PATH) return QString();
    return QDir(QString::fromWCharArray(folder, int(length))).filePath(fileName);
}
#endif
