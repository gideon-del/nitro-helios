#pragma once
#include <chrono>
#include <ctime>
#include <format>
#include <string>

namespace nitro
{
    std::string formatTime(std::chrono::system_clock::time_point time)
    {
        using namespace std::chrono;

        const std::time_t t = system_clock::to_time_t(time);
        std::tm local{};
        localtime_r(&t, &local);

        const auto ms = duration_cast<milliseconds>(time.time_since_epoch()).count() % 1000;

        return std::format("{:02}:{:02}:{:02}.{:03}",
                           local.tm_hour, local.tm_min, local.tm_sec, ms);
    }
} // namespace nitro
