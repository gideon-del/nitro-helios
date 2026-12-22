#pragma once
#include <string>
#include <chrono>
#include <string_view>
namespace nitro
{
    enum class LogLevel
    {
        Trace,
        Debug,
        Info,
        Warn,
        Error
    };
    inline constexpr std::string_view logLevelName(const LogLevel &level)
    {
        switch (level)
        {
        case LogLevel::Warn:
            return "Warn";
        case LogLevel::Error:
            return "Error";
        case LogLevel::Info:
            return "Info";
        case LogLevel::Debug:
            return "Debug";
        case LogLevel::Trace:
            return "Trace";
        }

        return "";
    }
    struct LogRecord
    {
        LogLevel level;
        std::string_view category;
        std::string_view message;
        std::chrono::system_clock::time_point time;
    };
} // namespace nitro
