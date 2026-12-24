#pragma once
#include "nitro-rhi/rhi-device.h"

namespace nitro::renderer
{
    class RendererDefaults
    {
    public:
        explicit RendererDefaults(rhi::RHIDevice &device);
        ~RendererDefaults();
        RendererDefaults(const RendererDefaults &) = delete;
        RendererDefaults &operator=(const RendererDefaults &) = delete;

        rhi::RHITextureHandle black, white, flatNormal, hizPlaceholder;
        rhi::RHITextureHandle ssaoNoise;
        rhi::RHIBufferHandle ssaoKernel;
        uint32_t ssaoKernelCount = 16;

    private:
        rhi::RHIDevice &m_device;
    };
} // namespace nitro::renderer
