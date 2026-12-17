#include <nitro-rhi-backends/metal/metal-descriptor-set.h>
#include <nitro-rhi-backends/metal/metal-device.h>
#include <nitro-rhi-backends/metal/metal-texture.h>
#include <nitro-rhi-backends/metal/metal-buffer.h>
#include <nitro-rhi-backends/metal/metal-descriptor-layout.h>

namespace nitro::rhi::metal
{
    MetalDescriptorSet::MetalDescriptorSet(MetalDevice *device, MetalDescriptorLayout *descriptorLayout) : m_device(device), descriptorLayout(descriptorLayout) {}

    MetalDescriptorSet::~MetalDescriptorSet() {}

    void MetalDescriptorSet::writeBuffer(const BufferBinding &bufferBinding, uint32_t binding)
    {

        assert(bufferBinding.isValid() && "Invalid buffer binding");
        MetalBuffer *mtBuffer = static_cast<MetalBuffer *>(bufferBinding.buffer);

        m_tempDescriptorSet.bufferBindings[mtBuffer] = binding;
    }
    void MetalDescriptorSet::writeTexture(const TextureBinding &textureBinding, uint32_t binding, ImageLayout imageLayout)
    {

        MetalTexture *mtTexture = static_cast<MetalTexture *>(textureBinding.texture);

        m_tempDescriptorSet.textureBindings[mtTexture] = binding;
    }
    void MetalDescriptorSet::writeStorageImage(RHITexture *texture, uint32_t binding, ImageLayout imageLayout, TextureSubresource subresource)
    {

        MetalTexture *mtTexture = static_cast<MetalTexture *>(texture);

        m_tempDescriptorSet.storageTextureBindings[mtTexture->getFace(subresource.baseLayer, subresource.baseMip)] = binding;
    }
    void MetalDescriptorSet::writeTextureMip(const TextureBinding &textureBinding, uint32_t binding, ImageLayout imageLayout, TextureSubresource subresource)
    {

        MetalTexture *mtTexture = static_cast<MetalTexture *>(textureBinding.texture);

        m_tempDescriptorSet.storageTextureBindings[mtTexture->getFace(subresource.baseLayer, subresource.baseMip)] = binding;
    }

    void MetalDescriptorSet::commit()
    {
        textureBindings.clear();
        bufferBindings.clear();

        textureBindings = m_tempDescriptorSet.textureBindings;
        bufferBindings = m_tempDescriptorSet.bufferBindings;
        storageTextureBindings = m_tempDescriptorSet.storageTextureBindings;

        m_tempDescriptorSet.textureBindings.clear();
        m_tempDescriptorSet.bufferBindings.clear();
        m_tempDescriptorSet.storageTextureBindings.clear();
    };

    void MetalDescriptorSet::writeBindlessTextures(const std::vector<RHITexture *> &textures, uint32_t binding)
    {
        throw std::runtime_error("writeBindlessTextures not yet implemented for Metal");
    }

    void MetalDescriptorSet::writeSampler(RHISamplerHandle sampler, uint32_t binding)
    {
        throw std::runtime_error("writeSampler not yet implemented for Metal");
    }

} // namespace nitro::rhi::metal
