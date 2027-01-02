#include "nitro-core/logs/logger.h"
namespace nitro
{
    void Logger::dispatch(LogLevel level, std::string_view category, const std::string &message)
    {
        LogRecord record{
            .level = level,
            .category = category,
            .message = message,
            .time = std::chrono::system_clock::now()};

        for (auto &sink : m_sinks)
            sink->write(record);
    }

    void Logger::setLevel(std::string_view category, LogLevel level)
    {
        std::lock_guard lock{m_levelMutex};

        m_categoryLevels[std::string(category)] = level;
    }

    LogLevel Logger::levelFor(std::string_view category) const
    {
        std::lock_guard lock{m_levelMutex};

        auto it = m_categoryLevels.find(category);

        if (it != m_categoryLevels.end())
            return it->second;
        return m_level;
    }
    Logger &logger()
    {
        static Logger instance;
        return instance;
    }
} // namespace nitro
