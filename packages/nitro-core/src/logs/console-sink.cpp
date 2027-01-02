#include "nitro-core/logs/console-sink.h"
#include "nitro-core/timers/utils.h"
#include <iostream>

#include <cstdlib>
#include <string_view>
#include <unistd.h>

namespace nitro
{

    static bool supportsColor()
    {
        const char *term = std::getenv("TERM");
        return isatty(STDOUT_FILENO) && term && std::string_view(term) != "dumb";
    }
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

    ConsoleSink::ConsoleSink() : m_useColor(supportsColor()) {}

    void ConsoleSink::onWrite(const LogRecord &record)
    {

        const std::string_view color = m_useColor ? colorFor(record.level) : "";
        const std::string_view reset = m_useColor ? "\x1b[0m" : "";

        std::cout << color << formatTime(record.time) << " [" << logLevelName(record.level) << "] " << record.category << ": " << record.message << reset << "\n";

        if (record.level >= LogLevel::Warn)
            std::cout.flush();
    };
} // namespace nitro
