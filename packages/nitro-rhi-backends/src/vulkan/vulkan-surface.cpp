#include <nitro-rhi-backends/vulkan/vulkan-surface.h>
#include <nitro-rhi-backends/vulkan/vulkan-utils.h>
#include <vulkan/vulkan_metal.h>
namespace nitro::rhi::vulkan
{

    static VkFormat query_device_format(VkPhysicalDevice &physicalDevice, VkSurfaceKHR &surface)
    {

        uint32_t formatCount;
        vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, nullptr);
        std::vector<VkSurfaceFormatKHR> formats(formatCount);
        vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, formats.data());

        for (const auto &format : formats)
        {

            if (format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR && format.format == VK_FORMAT_B8G8R8A8_SRGB)
            {
                return format.format;
            }
        }

        return formats[0].format;
    }

    void createSurface(const NativeSurfaceDesc &desc, VkSurfaceKHR &surface, VkInstance instance)
    {

        if (!desc.handle)
        {
            throw std::runtime_error("Window handle is required");
        }
        switch (desc.kind)
        {
        case NativeSurfaceDesc::Kind::CAMetalLayer:
        {
            VkMetalSurfaceCreateInfoEXT info{};
            info.sType = VK_STRUCTURE_TYPE_METAL_SURFACE_CREATE_INFO_EXT;
            info.pLayer = static_cast<const CAMetalLayer *>(desc.handle);
            auto create = reinterpret_cast<PFN_vkCreateMetalSurfaceEXT>(
                vkGetInstanceProcAddr(instance, "vkCreateMetalSurfaceEXT"));

            if (!create)
                throw std::runtime_error("vkCreateMetalSurfaceEXT not found");

            checkVkResult(create(instance, &info, nullptr, &surface), "Surface not created");
            return;
        }
        }

        throw std::runtime_error("Unhandle surface");
    }
    VulkanSurface::VulkanSurface(VkInstance instance, const NativeSurfaceDesc &desc, VkPhysicalDevice physicalDevice) : instance(instance)
    {

        createSurface(desc, surface, instance);

        format = query_device_format(physicalDevice, surface);
    }

    VulkanSurface::~VulkanSurface()
    {
        vkDestroySurfaceKHR(instance, surface, nullptr);
    }

}