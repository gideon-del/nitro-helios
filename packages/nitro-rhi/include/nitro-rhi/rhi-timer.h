// rhi-timer.h
#pragma once
#include <string>
#include <unordered_map>
#include <array>
#include <algorithm>
#include <span>
#include <ranges>
#include <vector>

namespace nitro::rhi
{

    struct TimerStats
    {
        static constexpr uint32_t kWindow = 64;
        std::array<float, kWindow> samples{};
        uint32_t head = 0;
        uint32_t count = 0;

        void push(float ms)
        {
            samples[head] = ms;
            head = (head + 1) % kWindow;
            count = std::min(count + 1, kWindow);
        };
        float average() const
        {
            if (count == 0)
                return 0.0f;
            float total = 0.0f;

            for (uint32_t i = 0; i < count; i++)
            {
                total += samples[i];
            }

            return total / count;
        };
        float median() const
        {
            if (count == 0)
                return 0.0f;
            auto copiedSample = samples;

            auto mid = copiedSample.begin() + count / 2;
            std::nth_element(copiedSample.begin(), mid, copiedSample.begin() + count);
            return *mid;
        }
        float min() const
        {
            if (count == 0)
                return 0.0f;
            std::span<const float> valid{samples.data(), count};
            float lo = std::ranges::min(valid);

            return lo;
        };
    };

    struct TimerEntry
    {
        std::string_view name;
        const TimerStats *stats;
    };
    class RHICommandBuffer;

    struct StringHash
    {
        using is_transparent = void;
        size_t operator()(std::string_view s) const noexcept
        {
            return std::hash<std::string_view>{}(s);
        }
    };
    class RHITimer
    {
    public:
        virtual ~RHITimer() = default;

        virtual void beginFrame(RHICommandBuffer *cmd) = 0;

        virtual void begin(RHICommandBuffer *cmd, const std::string &name) = 0;
        virtual void end(RHICommandBuffer *cmd, const std::string &name) = 0;

        virtual void endFrame() = 0;

        std::span<const TimerEntry> getAllResults() const { return m_ordered; }
        float getResult(std::string_view name) const
        {
            auto it = m_stats.find(name);
            return it != m_stats.end() ? it->second.median() : 0.0f;
        };

    protected:
        void beginResults() { m_ordered.clear(); }
        void record(const std::string &name, float ms)
        {
            auto [it, inserted] = m_stats.try_emplace(name);
            it->second.push(ms);
            m_ordered.push_back({it->first, &it->second});
        }

    protected:
        std::unordered_map<std::string, TimerStats, StringHash, std::equal_to<>> m_stats;
        std::vector<TimerEntry> m_ordered;
    };
}