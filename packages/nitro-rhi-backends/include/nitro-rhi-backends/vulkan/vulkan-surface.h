#pragma once
#include <nitro-rhi/rhi-surface.h>
#include <vulkan/vulkan.h>

namespace nitro::rhi::vulkan
{
    class VulkanSurface : public RHISurface
    {
    public:
        VulkanSurface(VkInstance instance, const NativeSurfaceDesc &desc, VkPhysicalDevice physicalDevice);
        ~VulkanSurface() override;
        uint32_t getWidth() const override { return m_size.width; };
        uint32_t getHeight() const override { return m_size.height; };
        void setSize(Extent2D size) { m_size = size; }
        VkInstance instance;
        VkSurfaceKHR surface;
        VkFormat format;

    private:
        Extent2D m_size;
    };
}