#pragma once
#include "rhi-buffer.h"
#include "rhi-texture.h"
#include "rhi-handle.h"
#include "rhi-descriptor-layout.h"
#include "nitro-core/types/handle.h"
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

    struct DescriptorSetTag
    {
    };

    using DescriptorSetHandle = Handle<DescriptorSetTag>;
    using DescriptorSetHandleHash = HandleHash<DescriptorSetTag>;

    class RHIDescriptorSet
    {
        DescriptorSetHandle m_handle;
        friend class RHIDevice;

    public:
        virtual ~RHIDescriptorSet() = default;
        virtual void writeBuffer(RHIBuffer *buffer, uint32_t binding) = 0;
        virtual void writeTexture(const TextureBinding &textureBinding, uint32_t binding, ImageLayout imageLayout) = 0;
        virtual void writeTextureMip(const TextureBinding &textureBinding, uint32_t binding, ImageLayout imageLayout, TextureSubresource subresource = TextureSubresource{}) = 0;
        virtual void writeStorageImage(RHITexture *texture, uint32_t binding, ImageLayout imageLayout, TextureSubresource subresource) = 0;
        virtual void writeBindlessTextures(const std::vector<RHITexture *> &textures, uint32_t binding) = 0;
        virtual void writeSampler(RHISamplerHandle sampler, uint32_t binding) = 0;
        virtual void commit() = 0;
        DescriptorSetHandle getHandle() const { return m_handle; }
    };
} // namespace nitro::rhi
