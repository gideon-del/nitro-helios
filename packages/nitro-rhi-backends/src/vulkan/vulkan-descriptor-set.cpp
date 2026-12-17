#include <nitro-rhi-backends/vulkan/vulkan-descriptor-layout.h>
#include <nitro-rhi-backends/vulkan/vulkan-descriptor-set.h>
#include <nitro-rhi-backends/vulkan/vulkan-device.h>
#include <nitro-rhi-backends/vulkan/vulkan-utils.h>
#include <nitro-rhi-backends/vulkan/vulkan-texture.h>
#include <nitro-rhi-backends/vulkan/vulkan-buffer.h>
#include <nitro-rhi-backends/vulkan/vulkan-type-conversions.h>

namespace nitro::rhi::vulkan
{
    static int kDescriptorSetCount = 0;
    VulkanDescriptorSet::VulkanDescriptorSet(
        VulkanDevice *device,
        VulkanDescriptorLayout *layout,
        VkDescriptorSet descriptorSet, VkDescriptorPool pool, bool ownsSet) : m_device(device),
                                                                              m_layout(layout),
                                                                              descriptorSet(descriptorSet),
                                                                              m_pool(pool),
                                                                              m_ownsSet(ownsSet)
    {
        ++kDescriptorSetCount;
    }

    void VulkanDescriptorSet::reset(VulkanDescriptorLayout *layout, VkDescriptorSet set)
    {
        m_layout = layout;
        descriptorSet = set;
        m_pendingWrites.clear();
    }
    void VulkanDescriptorSet::writeBuffer(const BufferBinding &bufferBinding, uint32_t binding)
    {

        PendingDescriptorWrite pendingWrite{DescriptorResourceType::Buffer};

        assert(bufferBinding.isValid() && "Invalid buffer binding");

        auto range = bufferBinding.size == kWholeSize ? bufferBinding.buffer->getSize() - bufferBinding.offset
                                                      : bufferBinding.size;
        assert(bufferBinding.offset + range <= bufferBinding.buffer->getSize() && "binding out of range");
        VulkanBuffer *vulkanBuffer = static_cast<VulkanBuffer *>(bufferBinding.buffer);

        pendingWrite.bufferInfo.buffer = vulkanBuffer->buffer;
        pendingWrite.bufferInfo.offset = bufferBinding.offset;
        pendingWrite.bufferInfo.range = bufferBinding.size == kWholeSize ? VK_WHOLE_SIZE : bufferBinding.size;

        pendingWrite.write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        pendingWrite.write.descriptorCount = 1;
        pendingWrite.write.descriptorType = m_layout->getBufferType(binding);
        pendingWrite.write.dstSet = descriptorSet;
        pendingWrite.write.dstBinding = binding;
        pendingWrite.write.dstArrayElement = 0;
        pendingWrite.write.pBufferInfo = &pendingWrite.bufferInfo;

        m_pendingWrites.push_back(std::move(pendingWrite));
    }

    void VulkanDescriptorSet::writeTexture(const TextureBinding &textureBinding, uint32_t binding, ImageLayout imageLayout)
    {
        VulkanTexture *vulkanTexture = static_cast<VulkanTexture *>(textureBinding.texture);
        PendingDescriptorWrite pendingWrite{DescriptorResourceType::Texture};

        pendingWrite.imageInfo.imageLayout = toVkImageLayout(imageLayout);
        pendingWrite.imageInfo.imageView = vulkanTexture->imageView;
        pendingWrite.imageInfo.sampler = m_device->get(textureBinding.sampler).sampler;

        pendingWrite.write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        pendingWrite.write.descriptorCount = 1;
        pendingWrite.write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        pendingWrite.write.dstSet = descriptorSet;
        pendingWrite.write.dstBinding = binding;
        pendingWrite.write.dstArrayElement = 0;
        pendingWrite.write.pImageInfo = &pendingWrite.imageInfo;

        m_pendingWrites.push_back(std::move(pendingWrite));
    }
    void VulkanDescriptorSet::writeStorageImage(RHITexture *texture, uint32_t binding, ImageLayout imageLayout, TextureSubresource subresource)
    {
        VulkanTexture *vulkanTexture = static_cast<VulkanTexture *>(texture);
        PendingDescriptorWrite pendingWrite{DescriptorResourceType::Texture};

        pendingWrite.imageInfo.imageLayout = toVkImageLayout(imageLayout);
        pendingWrite.imageInfo.imageView = vulkanTexture->getFace(subresource.baseLayer, subresource.baseMip);
        pendingWrite.imageInfo.sampler = vulkanTexture->sampler;

        pendingWrite.write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        pendingWrite.write.descriptorCount = 1;
        pendingWrite.write.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        pendingWrite.write.dstSet = descriptorSet;
        pendingWrite.write.dstBinding = binding;
        pendingWrite.write.dstArrayElement = 0;
        pendingWrite.write.pImageInfo = &pendingWrite.imageInfo;

        m_pendingWrites.push_back(std::move(pendingWrite));
    }
    void VulkanDescriptorSet::writeTextureMip(const TextureBinding &textureBinding, uint32_t binding, ImageLayout imageLayout, TextureSubresource subresource)
    {
        VulkanTexture *vulkanTexture = static_cast<VulkanTexture *>(textureBinding.texture);
        auto resolvedRange = subresource.resolve(vulkanTexture->mipmapLevels, vulkanTexture->totalLayers);
        PendingDescriptorWrite pendingWrite{DescriptorResourceType::Texture};

        pendingWrite.imageInfo.imageLayout = toVkImageLayout(imageLayout);
        pendingWrite.imageInfo.imageView = vulkanTexture->getFace(resolvedRange.baseLayer, resolvedRange.baseMip);
        pendingWrite.imageInfo.sampler = m_device->get(textureBinding.sampler).sampler;

        pendingWrite.write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        pendingWrite.write.descriptorCount = 1;
        pendingWrite.write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        pendingWrite.write.dstSet = descriptorSet;
        pendingWrite.write.dstBinding = binding;
        pendingWrite.write.dstArrayElement = 0;
        pendingWrite.write.pImageInfo = &pendingWrite.imageInfo;

        m_pendingWrites.push_back(std::move(pendingWrite));
    }

    void VulkanDescriptorSet::commit()
    {

        std::vector<VkWriteDescriptorSet> writes;
        writes.reserve(m_pendingWrites.size());

        for (auto &pendingWrite : m_pendingWrites)
        {
            auto write = pendingWrite.write;

            if (pendingWrite.type == DescriptorResourceType::Buffer)
            {
                write.pBufferInfo = &pendingWrite.bufferInfo;
            }
            if (pendingWrite.type == DescriptorResourceType::Texture)
            {
                write.pImageInfo = &pendingWrite.imageInfo;
            }
            if (pendingWrite.type == DescriptorResourceType::Bindless)
            {
                write.pImageInfo = pendingWrite.bindlessImageInfos.data();
            }
            writes.push_back(write);
        }

        vkUpdateDescriptorSets(m_device->device,
                               static_cast<uint32_t>(writes.size()),
                               writes.data(),
                               0,
                               nullptr);

        m_pendingWrites.clear();
    }

    void VulkanDescriptorSet::writeBindlessTextures(const std::vector<RHITexture *> &textures, uint32_t binding)
    {

        if (textures.empty())
            return;
        PendingDescriptorWrite pendingWrite{DescriptorResourceType::Bindless};

        pendingWrite.bindlessImageInfos.reserve(textures.size());
        for (auto *texture : textures)
        {
            VulkanTexture *vulkanTexture = static_cast<VulkanTexture *>(texture);

            VkDescriptorImageInfo imageInfo{};
            imageInfo.imageLayout = toVkImageLayout(ImageLayout::ShaderReadOnly);
            imageInfo.imageView = vulkanTexture->imageView;

            pendingWrite.bindlessImageInfos.push_back(imageInfo);
        }

        pendingWrite.write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        pendingWrite.write.descriptorCount = static_cast<uint32_t>(pendingWrite.bindlessImageInfos.size());
        pendingWrite.write.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
        pendingWrite.write.dstSet = descriptorSet;
        pendingWrite.write.dstBinding = binding;
        pendingWrite.write.dstArrayElement = 0;
        pendingWrite.write.pImageInfo = pendingWrite.bindlessImageInfos.data();

        m_pendingWrites.push_back(std::move(pendingWrite));
    }

    void VulkanDescriptorSet::writeSampler(RHISamplerHandle sampler, uint32_t binding)
    {
        PendingDescriptorWrite pendingWrite{DescriptorResourceType::Texture};

        pendingWrite.imageInfo.sampler = m_device->get(sampler).sampler;

        pendingWrite.write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        pendingWrite.write.descriptorCount = 1;
        pendingWrite.write.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER;
        pendingWrite.write.dstSet = descriptorSet;
        pendingWrite.write.dstBinding = binding;
        pendingWrite.write.dstArrayElement = 0;
        pendingWrite.write.pImageInfo = &pendingWrite.imageInfo;

        m_pendingWrites.push_back(std::move(pendingWrite));
    }
    VulkanDescriptorSet::~VulkanDescriptorSet()
    {
        if (!m_ownsSet)
            return;

        if (descriptorSet != VK_NULL_HANDLE && m_pool != VK_NULL_HANDLE)
        {
            checkVkResult(vkFreeDescriptorSets(m_device->device, m_pool, 1, &descriptorSet), "Failed to de-allocate descriptor set");
        }
    };
} // namespace nitro::rhi::vulkan
