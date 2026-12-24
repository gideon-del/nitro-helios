#include <nitro-rhi-backends/vulkan/vulkan-swapchain.h>
#include <nitro-rhi-backends/vulkan/vulkan-device.h>
#include <nitro-rhi-backends/vulkan/vulkan-surface.h>
#include <nitro-rhi-backends/vulkan/vulkan-utils.h>

namespace nitro::rhi::vulkan
{
    VkSurfaceCapabilitiesKHR get_surface_capabilities(VkPhysicalDevice &physicalDevice, VkSurfaceKHR &surface)
    {
        VkSurfaceCapabilitiesKHR capabilities;

        checkVkResult(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &capabilities), "Unable to fetch capabilites");

        return capabilities;
    };

    VkPresentModeKHR choose_present_mode(VkPhysicalDevice &physicalDevice, VkSurfaceKHR &surface, bool vsync = true)
    {
        uint32_t presentCount;
        vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentCount, nullptr);
        std::vector<VkPresentModeKHR> presentModes(presentCount);
        vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentCount, presentModes.data());

        auto has = [&](VkPresentModeKHR m)
        { return std::find(presentModes.begin(), presentModes.end(), m) != presentModes.end(); };

        if (!vsync)
        {
            if (has(VK_PRESENT_MODE_IMMEDIATE_KHR))
                return VK_PRESENT_MODE_IMMEDIATE_KHR;
            if (has(VK_PRESENT_MODE_MAILBOX_KHR))
                return VK_PRESENT_MODE_MAILBOX_KHR;
        }
        return VK_PRESENT_MODE_FIFO_KHR;
    }
    VkExtent2D choose_swap_extent(VkSurfaceCapabilitiesKHR &capabilities, Extent2D size)
    {
        if (capabilities.currentExtent.width != UINT32_MAX)
        {
            return capabilities.currentExtent;
        }

        VkExtent2D extent = convertToVkExtent2D(size);

        extent.width = std::clamp(extent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
        extent.height = std::clamp(extent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);

        return extent;
    }

    SwapchainFormat choose_surface_format(VkPhysicalDevice &physicalDevice, VkSurfaceKHR &surface)
    {
        uint32_t formatCount;

        vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, nullptr);

        std::vector<VkSurfaceFormatKHR> formats(formatCount);

        vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, formats.data());

        constexpr TextureDesc::ImageFormat kSwapchainPreference[] = {
            TextureDesc::ImageFormat::ColorBGRA8_SRGB,
            TextureDesc::ImageFormat::ColorSRGB8,
        };

        for (auto &f : kSwapchainPreference)
        {
            for (const auto &format : formats)
            {

                if (format.format == convertToFormat(f) && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
                {
                    return {f, format};
                }
            }
        }

        assert(false && "no supported swapchain format");

        return {kSwapchainPreference[0], formats[0]};
    }
    VulkanSwapchain::VulkanSwapchain(VulkanDevice *device, VulkanSurface &surface) : m_device(device), m_surface(surface)
    {

        VkSurfaceCapabilitiesKHR capabilities = get_surface_capabilities(m_device->physicalDevice, m_surface.surface);
        VkPresentModeKHR presentMode = choose_present_mode(m_device->physicalDevice, m_surface.surface);

        Extent2D size = {surface.getWidth(), surface.getHeight()};
        auto swapchainFormat = choose_surface_format(m_device->physicalDevice, m_surface.surface);
        format = swapchainFormat.surface;
        imageFormat = swapchainFormat.format;
        extent = choose_swap_extent(capabilities, size);

        VkSwapchainCreateInfoKHR swapchainInfo{};

        swapchainInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        swapchainInfo.imageColorSpace = format.colorSpace;
        swapchainInfo.imageFormat = format.format;
        swapchainInfo.presentMode = presentMode;
        swapchainInfo.imageExtent = extent;
        swapchainInfo.imageArrayLayers = 1;
        swapchainInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        swapchainInfo.clipped = VK_TRUE;
        swapchainInfo.preTransform = capabilities.currentTransform;
        swapchainInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        swapchainInfo.surface = m_surface.surface;
        uint32_t imageCount = capabilities.minImageCount + 1;

        if (capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount)
        {
            imageCount = capabilities.maxImageCount;
        }

        swapchainInfo.minImageCount = imageCount;

        checkVkResult(vkCreateSwapchainKHR(m_device->device, &swapchainInfo, nullptr, &swapchain), "Swapchain not created");

        uint32_t swapchainImageCount;

        vkGetSwapchainImagesKHR(m_device->device, swapchain, &swapchainImageCount, nullptr);
        std::vector<VkImage> images(swapchainImageCount);
        vkGetSwapchainImagesKHR(m_device->device, swapchain, &swapchainImageCount, images.data());

        for (auto image : images)
        {
            backBuffers.push_back(new VulkanTexture(m_device, image, extent.width, extent.height, imageFormat));
        }

        imageLastFrame.resize(images.size(), UINT64_MAX);

        TextureDesc depthDesc;
        depthDesc.format = TextureDesc::ImageFormat::Depth32Float;
        depthDesc.size = {.width = extent.width, .height = extent.height};
        depthDesc.usage = TextureDesc::Usage::DepthStencil;
        depthTexture = static_cast<VulkanTexture *>(m_device->resolve(m_device->create(depthDesc)));

        renderFinished.resize(images.size());

        for (int i = 0; i < images.size(); i++)
        {
            VkSemaphoreCreateInfo semaphoreInfo{};
            semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

            checkVkResult(vkCreateSemaphore(m_device->device, &semaphoreInfo, nullptr, &renderFinished[i]), "Semaphore not created");
        }
    }

    uint32_t VulkanSwapchain::getWidth()
    {
        return extent.width;
    }
    uint32_t VulkanSwapchain::getHeight()
    {
        return extent.height;
    }
    void VulkanSwapchain::cleanup()
    {

        for (auto &renderSemaphore : renderFinished)
        {
            vkDestroySemaphore(m_device->device, renderSemaphore, nullptr);
        }

        for (auto &backBuffer : backBuffers)
        {
            delete backBuffer;
        }

        vkDestroySwapchainKHR(m_device->device, swapchain, nullptr);
        renderFinished.clear();

        backBuffers.clear();

        if (depthTexture)
        {
            m_device->destroy(depthTexture->getHandle());
            depthTexture = nullptr;
        }
    }
    VulkanSwapchain::~VulkanSwapchain()
    {

        cleanup();
    }

    RHITexture *VulkanSwapchain::getCurrentBackbuffer()
    {
        return backBuffers[currentImageIdx];
    }

    void VulkanSwapchain::requestResize(uint32_t width, uint32_t height)
    {

        m_pendingResize = {width, height};
        m_surface.setSize(*m_pendingResize);
    }
    bool VulkanSwapchain::recreate()
    {

        if (!m_pendingResize)
            return true;

        if (m_pendingResize->width == 0 || m_pendingResize->height == 0)
            return false;
        m_device->waitIdle();
        cleanup();
        VulkanSwapchain *newSwapchain = new VulkanSwapchain(m_device, m_surface);

        swapchain = newSwapchain->swapchain;
        backBuffers = newSwapchain->backBuffers;

        renderFinished = newSwapchain->renderFinished;
        depthTexture = newSwapchain->depthTexture;
        format = newSwapchain->format;
        extent = newSwapchain->extent;
        imageFormat = newSwapchain->imageFormat;

        imageLastFrame = newSwapchain->imageLastFrame;

        newSwapchain->swapchain = VK_NULL_HANDLE;
        newSwapchain->depthTexture = nullptr;
        newSwapchain->backBuffers.clear();

        newSwapchain->renderFinished.clear();

        m_pendingResize = std::nullopt;
        delete newSwapchain;

        return true;
    }
}