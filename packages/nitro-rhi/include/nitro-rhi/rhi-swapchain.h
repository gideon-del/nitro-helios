#pragma once
#include "rhi-texture.h"
#include <cstdint>
#include <vector>
#include <functional>
namespace nitro::rhi
{

    struct RHIViewScale
    {
        float x = 1.0f;
        float y = 1.0f;
    };
    class RHISwapchain
    {
    public:
        virtual ~RHISwapchain() = default;
        virtual void requestResize(uint32_t width, uint32_t height) = 0;
        virtual uint32_t getWidth() = 0;
        virtual uint32_t getHeight() = 0;
        virtual RHITexture *getCurrentBackbuffer() = 0;
        virtual RHIViewScale getViewScale() = 0;
    };
}