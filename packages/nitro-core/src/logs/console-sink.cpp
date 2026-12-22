#include "nitro-core/logs/console-sink.h"
#include "nitro-core/timers/utils.h"
#include <iostream>
namespace nitro
{
    constexpr std::string_view colorFor(LogLevel level)
    {
        switch (level)
        {
        case LogLevel::Warn:
            return "\x1b[33m";
        case LogLevel::Error:
            return "\x1b[31m";
        case LogLevel::Info:
            return "\x1b[32m";
        case LogLevel::Debug:
            return "\x1b[36m";
        case LogLevel::Trace:
            return "\x1b[30m";
        }
        return "";
    }

    void ConsoleSink::onWrite(const LogRecord &record)
    {

        std::cout << colorFor(record.level) << formatTime(record.time) << " [" << logLevelName(record.level) << "] " << record.category << ": " << record.message << "\x1b[0m" << "\n";

        if (record.level >= LogLevel::Warn)
            std::cout.flush();
    };
} // namespace nitro
