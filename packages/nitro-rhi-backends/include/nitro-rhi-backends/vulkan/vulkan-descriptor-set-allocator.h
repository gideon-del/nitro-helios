#pragma once
#include <vulkan/vulkan.h>
#include <utility>
#include <vector>
namespace nitro::rhi::vulkan
{
    struct DescriptorAllocation
    {
        VkDescriptorSet set = VK_NULL_HANDLE;
        VkDescriptorPool pool = VK_NULL_HANDLE;
    };
    class VulkanDevice;
    class VulkanDescriptorSetAllocator
    {
    public:
        explicit VulkanDescriptorSetAllocator(VulkanDevice &device) : m_device(device) {};
        ~VulkanDescriptorSetAllocator();
        DescriptorAllocation allocate(VkDescriptorSetLayout layout);
        void clear();

    private:
        VkDescriptorPool newPool();
        VkResult tryAllocate(VkDescriptorPool &pool, VkDescriptorSet &set, VkDescriptorSetLayout &layout);

    private:
        VulkanDevice &m_device;
        VkDescriptorPool m_current = VK_NULL_HANDLE;
        std::vector<VkDescriptorPool> m_pools;
    };
} // namespace nitro::rhi::vulkan
