#pragma once
#include "nitro-rhi/rhi-buffer.h"
#include "nitro-rhi/rhi-texture.h"
#include "nitro-rhi/rhi-sampler.h"
#include "nitro-rhi/rhi-handle.h"

namespace nitro::rhi
{
    struct TextureBinding
    {

        RHITexture *texture = nullptr;
        RHISamplerHandle sampler{};
        bool isValid() const
        {
            return texture != nullptr;
        }
    };

    inline constexpr size_t kWholeSize = ~size_t(0);
    struct BufferBinding
    {
        RHIBuffer *buffer = nullptr;
        size_t offset = 0;
        size_t size = kWholeSize;

        BufferBinding() = default;
        BufferBinding(RHIBuffer *buf, size_t off = 0, size_t sz = kWholeSize) : buffer(buf), offset(off), size(sz) {}
        bool isValid() const
        {
            return buffer != nullptr && size > 0;
        }
    };
} // namespace nitro::rhi
