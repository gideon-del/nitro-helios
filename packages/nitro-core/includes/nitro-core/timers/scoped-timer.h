#pragma once
#include "nitro-core/timers/stop-watch.h"
#include "nitro-core/macros.h"
#include <print>
namespace nitro
{

    class ScopedTimer
    {
    public:
        explicit ScopedTimer(const char *name) : m_name(name) {}
        ScopedTimer(const ScopedTimer &) = delete;
        ScopedTimer &operator=(const ScopedTimer &) = delete;
        ~ScopedTimer()
        {

            double ms = m_stopwatch.elapsedMs();

            std::println("{} - {:.3f} ms", m_name, ms);
        }

    private:
        const char *m_name;
        StopWatch m_stopwatch;
    };

} // namespace nitro
#ifdef NITRO_ENABLE_TIMERS
#define NITRO_SCOPED_TIMER(name) ::nitro::ScopedTimer NITRO_CONCAT(nitroTimer_, __LINE__)(name)
#else
#define NITRO_SCOPED_TIMER(name) ((void)0)

#endif