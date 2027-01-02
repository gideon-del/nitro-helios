#pragma once
#include "nitro-core/logs/sink.h"

namespace nitro
{
    class ConsoleSink : public ISink
    {
    public:
        ConsoleSink();
        ~ConsoleSink() override = default;

    private:
        void onWrite(const LogRecord &record) override;

        bool m_useColor = true;
    };
} // namespace nitro
