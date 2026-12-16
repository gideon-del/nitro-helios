#pragma once
#include <chrono>

namespace nitro
{

    class StopWatch
    {
    private:
        using Clock = std::chrono::steady_clock;

    public:
        StopWatch() : m_start(Clock::now()) {}

        double elapsedMs() const
        {
            auto elapsed = Clock::now() - m_start;
            return std::chrono::duration<double, std::milli>(elapsed).count();
        }

        void reset()
        {
            m_start = Clock::now();
        }

    private:
        Clock::time_point m_start;
    };

} // namespace nitro
