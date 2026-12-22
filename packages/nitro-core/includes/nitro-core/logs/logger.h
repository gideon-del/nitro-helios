#pragma once
#include "nitro-core/logs/sink.h"
#include <memory>
#include <vector>
#include <atomic>
#include <format>
#include <string_view>
#include <utility>

namespace nitro
{
    class Logger
    {
    public:
        // call only at startup, before other threads log.
        void addSink(std::unique_ptr<ISink> sink) { m_sinks.push_back(std::move(sink)); };
        void setLevel(LogLevel level) { m_level = level; };

        template <typename... Args>
        void log(LogLevel level, std::string_view category, std::format_string<Args...> fmt, Args &&...args)
        {
            if (level < m_level)
                return;

            dispatch(level, category, std::format(fmt, std::forward<Args>(args)...));
        }

    private:
        void dispatch(LogLevel level, std::string_view category, const std::string &message);
        std::atomic<LogLevel> m_level{LogLevel::Info};
        std::vector<std::unique_ptr<ISink>> m_sinks;
    };

    Logger &logger();
} // namespace nitro
