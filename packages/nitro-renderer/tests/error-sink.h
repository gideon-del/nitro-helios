#pragma once
#include "nitro-core/logs/sink.h"

namespace test
{
    class ErrorSink : public nitro::ISink
    {
    public:
        uint64_t errorCount()
        {
            std::lock_guard lock(m_mutex);

            return m_errorCount;
        }

    private:
        void onWrite(const nitro::LogRecord &r) override
        {
            if (r.level >= nitro::LogLevel::Error)
            {
                m_errorCount++;
            }
        }

        uint64_t m_errorCount = 0;
    };
} // namespace test
