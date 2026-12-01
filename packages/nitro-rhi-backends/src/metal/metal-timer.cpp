#include <nitro-rhi-backends/metal/metal-device.h>
#include <nitro-rhi-backends/metal/metal-command-buffer.h>
#include <nitro-rhi-backends/metal/metal-timer.h>

namespace nitro::rhi::metal
{
    MetalTimer::MetalTimer(MetalDevice *device) : m_device(device) {}

    void MetalTimer::beginFrame(RHICommandBuffer *cmd)
    {
        std::vector<std::pair<std::string, float>> results;
        {
            std::scoped_lock lock(m_pendingMutex);
            results.swap(m_pending);
        }
        if (results.empty())
            return;
        beginResults();
        for (auto &[name, ms] : results)
            record(name, ms);
    }

    void MetalTimer::begin(RHICommandBuffer *cmd, const std::string &name)
    {
    }

    void MetalTimer::end(RHICommandBuffer *cmd, const std::string &name)
    {
        auto *metalCmd = reinterpret_cast<MetalCommandBuffer *>(cmd);
        const std::string capName = name;

        metalCmd->commandBuffer->addCompletedHandler(
            [this, capName](MTL::CommandBuffer *buf)
            {
                double start = buf->GPUStartTime();
                double end = buf->GPUEndTime();
                auto ms = float((end - start) * 1000.0);
                std::scoped_lock lock(m_pendingMutex);
                m_pending.emplace_back(capName, ms);
            });
    }

    void MetalTimer::endFrame()
    {
    }

} // namespace nitro::rhi::metal
