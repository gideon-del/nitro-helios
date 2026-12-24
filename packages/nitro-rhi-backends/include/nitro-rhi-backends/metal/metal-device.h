#pragma once
#include <nitro-rhi/rhi-device.h>
#include <Metal/Metal.hpp>
#include "nitro-core/types/pool.h"
#include "nitro-rhi/rhi-deffered-deletion-queue.h"
#include "nitro-rhi/rhi-constants.h"
#include "nitro-rhi/resource-store.h"
namespace nitro::rhi::metal
{

    class MetalSwapchain;
    class MetalCommandBuffer;
    class MetalTexture;
    class MetalHeap;
    class MetalBuffer;
    class MetalDescriptorLayout;
    class MetalPipeline;
    class MetalComputePipeline;
    class MetalDescriptorSet;

    class MetalDevice : public RHIDevice
    {
    public:
        MetalDevice(void *window);
        ~MetalDevice() override;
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

        PipelineHandle create(const PipelineDesc &desc) override;
        RHIPipeline *resolve(const PipelineHandle &handle) override;
        void destroy(const PipelineHandle &handle) override;

        ComputePipelineHandle create(const ComputePipelineDesc &desc) override;
        RHIComputePipeline *resolve(const ComputePipelineHandle &handle) override;
        void destroy(const ComputePipelineHandle &handle) override;

        RHIBufferHandle create(const BufferDesc &desc) override;
        RHIBuffer *resolve(const RHIBufferHandle &handle) override;
        void destroy(const RHIBufferHandle &handle) override;

        RHITextureHandle create(const TextureDesc &desc) override;
        RHITexture *resolve(const RHITextureHandle &handle) override;
        void destroy(const RHITextureHandle &handle) override;

        RHISamplerHandle create(const RHISamplerDesc &desc) override;
        void destroy(const RHISamplerHandle &handle) override;

        const DefaultSamplers &defaultSamplers() const override { return m_defaultSamplers; };
        RHICommandBuffer *beginFrame() override;
        void endFrame(RHICommandBuffer *cmd) override;
        uint32_t getCurrentFrameIndex() const override;
        void beginImGuiFrame() override;

        void drawImGui(RHICommandBuffer *cmd) override;
        RHICommandBuffer *createCommandBuffer() override;
        void endCommandBuffer(RHICommandBuffer *cmd) override;
        void *getImGuiTextureRef(const RHITextureHandle handle) override;
        void waitIdle() override;
        MTL::Device *device;
        MTL::CommandQueue *commandQueue;

        MemoryRequirements textureMemoryRequirements(const TextureDesc &desc) override;

        RHIHeapHandle create(const HeapDesc &desc) override;
        RHIHeap *resolve(const RHIHeapHandle &handle) override;
        void destroy(const RHIHeapHandle &handle) override;

        RHITextureHandle createTextureFromHeap(const RHIHeapHandle &heapHandle, const TextureDesc &desc, size_t offset) override;

    private:
        uint64_t getFrameCompleted() const
        {
            return m_frameEvent->signaledValue();
        }
        void waitForFrame()
        {
            if (m_frameNumber < kMaxFramesInFlight)
            {
                return;
            }
            auto maxFrame = m_frameNumber + 1 - kMaxFramesInFlight;
            if (getFrameCompleted() < maxFrame)
            {
                m_frameEvent->waitUntilSignaledValue(maxFrame, UINT64_MAX);
            }
        }
        void collectGarbage();
        uint64_t retireAt() const
        {
            return m_frameNumber + 1;
        }

    private:
        MetalSwapchain *m_swapchain = nullptr;
        void *m_window = nullptr;
        MTL::SharedEvent *m_frameEvent = nullptr;
        uint64_t m_frameNumber = 0;
        MetalCommandBuffer *m_currentCommandBuffer = nullptr;
        DefaultSamplers m_defaultSamplers;

        ResourceStore<MetalTexture, RHITextureTag> m_textures;
        ResourceStore<MetalBuffer, RHIBufferTag> m_buffers;
        ResourceStore<MetalHeap, RHIHeapTag> m_heaps;
        ResourceStore<MetalDescriptorSet, DescriptorSetTag> m_descriptorSets;
        ResourceStore<MetalDescriptorLayout, RHIDescriptorLayoutTag> m_descriptorLayouts;
        ResourceStore<MetalPipeline, PipelineTag> m_pipelines;
        ResourceStore<MetalComputePipeline, ComputePipelineTag> m_computePipelines;

        bool m_imguiInitialized = false;
    };
} // namespace nitro::rhi::metal
