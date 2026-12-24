#pragma once
#include <nitro-rhi/rhi-swapchain.h>
#include <vulkan/vulkan.h>
#include "vulkan-texture.h"
#include <vector>
#include <optional>
namespace nitro::rhi::vulkan
{

    struct SwapchainFormat
    {
        TextureDesc::ImageFormat format;
        VkSurfaceFormatKHR surface;
    };

    class VulkanDevice;
    class VulkanSurface;
    class VulkanSwapchain : public RHISwapchain
    {
    public:
        ~VulkanSwapchain() override;
        VulkanSwapchain(VulkanDevice *device, VulkanSurface &surface);
        RHITexture *getCurrentBackbuffer() override;
        void requestResize(uint32_t width, uint32_t height) override;
        uint32_t getWidth() override;
        uint32_t getHeight() override;
        RHIViewScale getViewScale() override { return m_viewScale; }
        void cleanup();
        VkSwapchainKHR swapchain;
        std::vector<VulkanTexture *> backBuffers;

        std::vector<uint64_t> imageLastFrame;
        std::vector<VkSemaphore> renderFinished;

        uint32_t currentImageIdx = 0;

        VulkanTexture *depthTexture = nullptr;
        VkSurfaceFormatKHR format;
        VkExtent2D extent;
        TextureDesc::ImageFormat imageFormat;
        bool recreate();

    private:
        VulkanDevice *m_device;
        RHIViewScale m_viewScale{1.0f, 1.0f};
        std::optional<Extent2D> m_pendingResize{std::nullopt};
        VulkanSurface &m_surface;
    };

}
