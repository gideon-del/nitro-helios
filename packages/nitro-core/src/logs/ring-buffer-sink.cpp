#include "nitro-core/logs/ring-buffer-sink.h"

namespace nitro
{
    void RingBufferSink::onWrite(const LogRecord &r)
    {
        if (m_records.size() == m_capacity)
            m_records.pop_front();

        m_records.push_back({.level = r.level,
                             .category = std::string(r.category),
                             .message = std::string(r.message),
                             .time = r.time});
    }

    std::vector<StoredRecord> RingBufferSink::snapshot()
    {
        std::lock_guard lock{m_mutex};

        return std::vector<StoredRecord>(m_records.begin(), m_records.end());
    }
} // namespace nitro
