#pragma once
#include "nitro-core/logs/logger.h"

namespace nitro::log
{
    template <typename... Args>
    void info(std::string_view category, std::format_string<Args...> fmt, Args &&...args)
    {
        logger().log(LogLevel::Info, category, fmt, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void warn(std::string_view category, std::format_string<Args...> fmt, Args &&...args)
    {
        logger().log(LogLevel::Warn, category, fmt, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void trace(std::string_view category, std::format_string<Args...> fmt, Args &&...args)
    {
        logger().log(LogLevel::Trace, category, fmt, std::forward<Args>(args)...);
    }
    template <typename... Args>
    void debug(std::string_view category, std::format_string<Args...> fmt, Args &&...args)
    {
        logger().log(LogLevel::Debug, category, fmt, std::forward<Args>(args)...);
    }
    template <typename... Args>
    void error(std::string_view category, std::format_string<Args...> fmt, Args &&...args)
    {
        logger().log(LogLevel::Error, category, fmt, std::forward<Args>(args)...);
    }
} // namespace nitro::log
