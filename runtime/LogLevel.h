// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace M3 {
enum class LogLevel { Off, Error, Info, Detail, Debug, Safety };

inline LogLevel logLevelFromInt(int value, LogLevel fallback)
{
    return value >= int(LogLevel::Off) && value <= int(LogLevel::Debug)
        ? static_cast<LogLevel>(value) : fallback;
}

inline bool logsAt(LogLevel configured, LogLevel required)
{
    return required == LogLevel::Safety || (configured != LogLevel::Off && configured >= required);
}
}
