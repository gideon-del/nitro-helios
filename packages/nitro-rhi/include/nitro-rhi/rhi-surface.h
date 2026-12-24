#pragma once
#include <cstdint>
#include "nitro-core/types/size.h"

namespace nitro::rhi
{
    struct NativeSurfaceDesc
    {
        enum class Kind
        {

            CAMetalLayer
        } kind;

        void *handle = nullptr;
        void *display = nullptr;
        // The dimension values are in pixels not points
        Extent2D size;
    };
    class RHISurface
    {
    public:
        virtual ~RHISurface() = default;
        virtual uint32_t getWidth() const = 0;
        virtual uint32_t getHeight() const = 0;
    };
}
