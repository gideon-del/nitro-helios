#pragma once
#include <nitro-rhi/rhi-timer.h>
#include <nitro-rhi/rhi-command-buffer.h>
#include <Metal/Metal.hpp>
#include <unordered_map>
#include <string>
#include <mutex>
namespace nitro::rhi::metal
{

    class MetalDevice;
    class MetalTimer : public RHITimer
    {

    public:
        MetalTimer(MetalDevice *device);
        ~MetalTimer() override = default;

        void beginFrame(RHICommandBuffer *cmd) override;
        void begin(RHICommandBuffer *cmd, const std::string &name) override;
        void end(RHICommandBuffer *cmd, const std::string &name) override;
        void endFrame() override;

    private:
        MetalDevice *m_device;

        std::mutex m_pendingMutex;
        std::vector<std::pair<std::string, float>> m_pending;
    };

} // namespace nitro::rhi::metal
