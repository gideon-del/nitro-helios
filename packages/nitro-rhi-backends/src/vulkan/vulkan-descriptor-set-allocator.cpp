#include "nitro-rhi-backends/vulkan/vulkan-descriptor-set-allocator.h"
#include "nitro-rhi-backends/vulkan/vulkan-utils.h"
#include "nitro-rhi-backends/vulkan/vulkan-device.h"
namespace nitro::rhi::vulkan
{

    VulkanDescriptorSetAllocator::~VulkanDescriptorSetAllocator()
    {

        clear();
    }

    void VulkanDescriptorSetAllocator::clear()
    {

        for (auto &pool : m_pools)
            vkDestroyDescriptorPool(m_device.device, pool, nullptr);

        m_pools.clear();
    }
    VkDescriptorPool VulkanDescriptorSetAllocator::newPool()
    {
        const VkDescriptorPoolSize sizes[] = {
            {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 512},
            {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 256},
            {VK_DESCRIPTOR_TYPE_SAMPLER, 128},
            {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 256},
            {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 256},
            {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 128},
        };

        VkDescriptorPoolCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        info.maxSets = 256;
        info.poolSizeCount = uint32_t(std::size(sizes));
        info.pPoolSizes = sizes;
        VkDescriptorPool pool;
        checkVkResult(vkCreateDescriptorPool(m_device.device, &info, nullptr, &pool), "frame descriptor pool");

        m_pools.push_back(pool);
        return pool;
    }

    VkResult VulkanDescriptorSetAllocator::tryAllocate(VkDescriptorPool &pool, VkDescriptorSet &set, VkDescriptorSetLayout &layout)
    {
        VkDescriptorSetAllocateInfo allocateInfo{};
        allocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        allocateInfo.descriptorPool = pool;
        allocateInfo.descriptorSetCount = 1;
        allocateInfo.pSetLayouts = &layout;

        return vkAllocateDescriptorSets(
            m_device.device,
            &allocateInfo,
            &set);
    }

    DescriptorAllocation VulkanDescriptorSetAllocator::allocate(VkDescriptorSetLayout layout)
    {
        if (m_current == VK_NULL_HANDLE)
            m_current = newPool();
        VkDescriptorSet set;

        auto r = tryAllocate(m_current, set, layout);

        if (r == VK_ERROR_OUT_OF_POOL_MEMORY || r == VK_ERROR_FRAGMENTED_POOL)
        {
            m_current = newPool();
            r = tryAllocate(m_current, set, layout);
        }

        checkVkResult(r, "descriptor set doesn't fit in an empty pool");
        return {set, m_current};
    }
} // namespace nitro::rhi::vulkan
