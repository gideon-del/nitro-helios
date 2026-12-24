#pragma once
#include <nitro-rhi/rhi-device.h>
#include <nitro-rhi/rhi-deffered-deletion-queue.h>
#include <nitro-rhi/rhi-pool.h>
#include <nitro-core/types/pool.h>
#define VK_ENABLE_BETA_EXTENSIONS
#include <vulkan/vulkan.h>

#include <optional>
#include "vulkan-surface.h"
#include <vector>
#include "vulkan-sampler.h"
#include "vulkan-sampler-cache.h"
#include <source_location>
#include "nitro-rhi/resource-store.h"
#include "nitro-rhi/rhi-pipeline.h"
#include "nitro-rhi/rhi-compute-pipeline.h"
#include "nitro-rhi-backends/vulkan/vulkan-descriptor-set-allocator.h"

struct VmaAllocator_T;
typedef VmaAllocator_T *VmaAllocator;

namespace nitro::rhi::vulkan

{

    struct QueueFamilyIndices
    {
        std::optional<uint32_t> graphicsFamily;
        std::optional<uint32_t> presentFamily;
        bool isComplete()
        {
            return graphicsFamily.has_value() && presentFamily.has_value();
        }
    };

    class VulkanCommandBuffer;
    class VulkanSwapchain;
    class VulkanTexture;
    class VulkanBuffer;
    class VulkanHeap;
    class VulkanFrameDescriptorAllocator;
    class VulkanDescriptorLayout;
    class VulkanPipeline;
    class VulkanComputePipeline;
    class VulkanDescriptorSet;
    class VulkanDevice : public RHIDevice
    {

    public:
        ~VulkanDevice();
        VulkanDevice();

        RHISurface *createSurface(const NativeSurfaceDesc &desc) override;
        RHISwapchain *createSwapchain(RHISurface &surface) override;
        void imguiInit(RHISurface &surface) override;
        RHIDescriptorLayoutHandle create(std::span<const RHIDescriptorBinding> bindings) override;
        RHIDescriptorLayout *resolve(const RHIDescriptorLayoutHandle &handle) override;
        void destroy(const RHIDescriptorLayoutHandle &handle) override;

        DescriptorSetHandle create(const RHIDescriptorLayoutHandle &layoutHandle) override;
        RHIDescriptorSet *resolve(const DescriptorSetHandle &handle) override;
        void destroy(const DescriptorSetHandle &handle) override;

        RHITimer *createTimer() override;
        void destroyTimer(RHITimer *timer) override;
        RHIRenderPass *createRenderPass(const RenderPassDesc &desc) override;
        void destroyRenderPass(RHIRenderPass *renderPass) override;

        RHIBufferHandle create(const BufferDesc &desc) override;
        RHIBuffer *resolve(const RHIBufferHandle &handle) override;
        void destroy(const RHIBufferHandle &handle) override;

        RHITextureHandle create(const TextureDesc &desc) override;
        RHITexture *resolve(const RHITextureHandle &handle) override;
        void destroy(const RHITextureHandle &handle) override;

        PipelineHandle create(const PipelineDesc &desc) override;
        RHIPipeline *resolve(const PipelineHandle &handle) override;
        void destroy(const PipelineHandle &handle) override;

        ComputePipelineHandle create(const ComputePipelineDesc &desc) override;
        RHIComputePipeline *resolve(const ComputePipelineHandle &handle) override;
        void destroy(const ComputePipelineHandle &handle) override;

        uint32_t getCurrentFrameIndex() const override;

        RHISamplerHandle create(const RHISamplerDesc &desc) override;
        void destroy(const RHISamplerHandle &handle) override;

        void *getImGuiTextureRef(const RHITextureHandle handle) override;
        MemoryRequirements textureMemoryRequirements(const TextureDesc &desc) override;
        const DefaultSamplers &defaultSamplers() const override { return m_defaultSamplers; };
        const VulkanSampler &get(RHISamplerHandle handle) { return m_samplers.get(handle.id); }
        void beginImGuiFrame() override;

        void drawImGui(RHICommandBuffer *cmd) override;
        void copyBuffer(VkBuffer src, VkBuffer dst, VkDeviceSize size);

        VkCommandBuffer beginOneTimeCommands();
        void endOneTimeCommands(VkCommandBuffer &cmd);
        RHICommandBuffer *createCommandBuffer() override;
        RHICommandBuffer *beginFrame() override;
        void endFrame(RHICommandBuffer *cmd) override;
        void endCommandBuffer(RHICommandBuffer *cmd) override;
        void waitIdle() override;

        RHIHeapHandle create(const HeapDesc &desc) override;
        RHIHeap *resolve(const RHIHeapHandle &handle) override;
        void destroy(const RHIHeapHandle &handle) override;

        RHITextureHandle createTextureFromHeap(const RHIHeapHandle &heapHandle, const TextureDesc &desc, size_t offset) override;

        VkFormat getSurfaceFormat() const;
        bool supportsSamplerComparison() const { return m_mutableComparisonSamplers; };

        VulkanFrameDescriptorAllocator &frameDescriptors() { return *m_frameDescriptors; }
        VkDevice device;
        VmaAllocator allocator;
        VkCommandPool commandPool;
        VkQueue graphicsQueue;
        VulkanSurface *surface = nullptr;
        VkRenderPass defaultRenderPass;
        VkPhysicalDevice physicalDevice;
        VkQueryPool queryPool;
        float timestampPeriod;

    private:
        VkInstance m_instance;
        VkDebugUtilsMessengerEXT m_messageCallback;

        QueueFamilyIndices m_queueFamilyIndices;

        std::vector<std::unique_ptr<VulkanCommandBuffer>> m_frames;
        uint32_t m_currentFrame = 0;
        uint64_t m_frameNumber = 0;
        VulkanSwapchain *m_swapchain = nullptr;
        RHIPool<VulkanSampler> m_samplers;
        VulkanSamplerCache m_samplerCache;
        DefaultSamplers m_defaultSamplers;

        VulkanDescriptorSetAllocator m_setAllocator;

        std::unordered_map<RHITextureHandle, VkDescriptorSet, RHITextureHandleHash> m_imguiTextureCache;
        bool m_mutableComparisonSamplers = false;

        ResourceStore<VulkanTexture, RHITextureTag> m_textures;
        ResourceStore<VulkanBuffer, RHIBufferTag> m_buffers;
        ResourceStore<VulkanHeap, RHIHeapTag> m_heaps;
        ResourceStore<VulkanDescriptorSet, DescriptorSetTag> m_descriptorSets;
        ResourceStore<VulkanDescriptorLayout, RHIDescriptorLayoutTag> m_descriptorLayouts;
        ResourceStore<VulkanPipeline, PipelineTag> m_pipelines;
        ResourceStore<VulkanComputePipeline, ComputePipelineTag> m_computePipelines;

        std::unique_ptr<VulkanFrameDescriptorAllocator> m_frameDescriptors;
        std::vector<std::pair<VkDescriptorSet, uint64_t>> m_imguiSetGraveyard;

        bool m_initializeImGui = false;
        // This flag is to know if the gpu device extensions has the swapchain and surface extension
        bool m_canPresent = false;

    private:
        void collectGarbage();
        bool acquireImage(VulkanCommandBuffer &cmd);
        void createFrames();
    };
}