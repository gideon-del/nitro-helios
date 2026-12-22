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

    Logger &logger()
    {
        static Logger instance;
        return instance;
    }
} // namespace nitro
