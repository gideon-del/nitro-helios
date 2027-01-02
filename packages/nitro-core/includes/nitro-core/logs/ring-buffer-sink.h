#pragma once
#include "nitro-core/logs/sink.h"
#include <deque>
#include <vector>
#include <cassert>
#include <string>
#include <chrono>
namespace nitro
{
    struct StoredRecord
    {
        LogLevel level;
        std::string category;
        std::string message;
        std::chrono::system_clock::time_point time;
    };
    class RingBufferSink : public ISink
    {

    public:
        explicit RingBufferSink(size_t capacity) : m_capacity(capacity)
        {
            assert(capacity > 0 && "RingBufferSink needs room for at least one record");
        };
        std::vector<StoredRecord> snapshot();

    private:
        void onWrite(const LogRecord &r) override;

        size_t m_capacity;
        std::deque<StoredRecord> m_records;
    };
} // namespace nitro
