#pragma once
#include "nitro-core/logs/log-types.h"
#include <mutex>
#include <atomic>
namespace nitro
{
    class ISink
    {
    public:
        virtual ~ISink() = default;

        void setLevel(LogLevel level) { m_level = level; }
        void write(const LogRecord &record)
        {
            if (record.level < m_level)
                return;
            std::lock_guard lock(m_mutex);
            onWrite(record);
        }

    private:
        virtual void onWrite(const LogRecord &record) = 0;

    protected:
        std::mutex m_mutex;

    private:
        std::atomic<LogLevel> m_level{LogLevel::Trace};
    };
} // namespace nitro
