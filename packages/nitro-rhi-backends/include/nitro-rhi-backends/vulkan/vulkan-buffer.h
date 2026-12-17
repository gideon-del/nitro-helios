#pragma once
#include <nitro-rhi/rhi-buffer.h>
#include <vulkan/vulkan.h>
#include <vk_mem_alloc.h>
namespace nitro::rhi::vulkan
{
    class VulkanDevice;
    class VulkanBuffer : public RHIBuffer
    {
    public:
        VulkanBuffer(VulkanDevice *device, const BufferDesc &desc);
        ~VulkanBuffer() override;

        void upload(const void *data, size_t size, size_t offset = 0) override;
        size_t getSize() const override;
        void *map() override;
        void unmap() override;
        void *mapped() override { return m_mapped; }
        VmaAllocation allocation = VK_NULL_HANDLE;
        VkBuffer buffer = VK_NULL_HANDLE;

    private:
        VulkanDevice *m_device;
        size_t m_size;
        void *m_mapped = nullptr;
    };
}