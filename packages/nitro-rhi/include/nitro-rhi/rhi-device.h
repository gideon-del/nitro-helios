#pragma once
#include "rhi-buffer.h"
#include "rhi-command-buffer.h"
#include "rhi-texture.h"
#include "rhi-pipeline.h"
#include "rhi-surface.h"
#include "rhi-swapchain.h"
#include "rhi-descriptor-layout.h"
#include "rhi-descriptor-set.h"
#include "rhi-render-pass.h"
#include "rhi-timer.h"
#include "rhi-compute-pipeline.h"
#include "rhi-handle.h"
#include "rhi-sampler.h"
#include "rhi-heap.h"
#include "frame-upload-allocator.h"
#include <imgui.h>
#include <source_location>
#include <span>
#include <memory>
namespace nitro::rhi
{

    struct DefaultSamplers
    {
        RHISamplerHandle linearRepeat;
        RHISamplerHandle linearClamp;
        RHISamplerHandle nearestRepeat;
        RHISamplerHandle nearestClamp;
        RHISamplerHandle shadow;
        RHISamplerHandle anisotropicRepeat;
    };
    struct MemoryRequirements
    {
        size_t size;
        size_t alignment;
        uint32_t memoryTypeBits = 0;
    };

    struct DeviceLimits
    {
        uint32_t minUniformBufferOffsetAlignment = 256;
        uint32_t minStorageBufferOffsetAlignment = 256;
        uint32_t maxUniformBufferRange = 64 * 1024;
        uint32_t maxPushConstantSize = 128;
        uint32_t maxStorageBufferRange = 128 * 1024 * 1024;
    };
    class RHIDevice
    {
    public:
        virtual ~RHIDevice() = default;

        virtual RHISurface *createSurface(const NativeSurfaceDesc &desc) = 0;
        virtual RHISwapchain *createSwapchain(RHISurface &surface) = 0;
        virtual void imguiInit(RHISurface &surface) = 0;
        virtual RHIDescriptorLayoutHandle create(std::span<const RHIDescriptorBinding> bindings) = 0;
        virtual RHIDescriptorLayout *resolve(const RHIDescriptorLayoutHandle &handle) = 0;
        virtual void destroy(const RHIDescriptorLayoutHandle &handle) = 0;

        virtual DescriptorSetHandle create(const RHIDescriptorLayoutHandle &layoutHandle) = 0;
        virtual RHIDescriptorSet *resolve(const DescriptorSetHandle &handle) = 0;
        virtual void destroy(const DescriptorSetHandle &handle) = 0;

        virtual RHITimer *createTimer() = 0;
        virtual void destroyTimer(RHITimer *timer) = 0;

        virtual RHIRenderPass *createRenderPass(const RenderPassDesc &desc) = 0;
        virtual void destroyRenderPass(RHIRenderPass *renderPass) = 0;

        virtual RHIBufferHandle create(const BufferDesc &desc) = 0;
        virtual RHIBuffer *resolve(const RHIBufferHandle &handle) = 0;
        virtual void destroy(const RHIBufferHandle &handle) = 0;

        virtual RHITextureHandle create(const TextureDesc &desc) = 0;
        virtual RHITexture *resolve(const RHITextureHandle &handle) = 0;
        virtual void destroy(const RHITextureHandle &handle) = 0;

        virtual PipelineHandle create(const PipelineDesc &desc) = 0;
        virtual RHIPipeline *resolve(const PipelineHandle &handle) = 0;
        virtual void destroy(const PipelineHandle &handle) = 0;

        virtual ComputePipelineHandle create(const ComputePipelineDesc &desc) = 0;
        virtual RHIComputePipeline *resolve(const ComputePipelineHandle &handle) = 0;
        virtual void destroy(const ComputePipelineHandle &handle) = 0;

        virtual MemoryRequirements textureMemoryRequirements(const TextureDesc &desc) = 0;
        virtual RHISamplerHandle create(const RHISamplerDesc &desc) = 0;

        virtual void destroy(const RHISamplerHandle &handle) = 0;
        virtual const DefaultSamplers &defaultSamplers() const = 0;
        virtual void waitIdle() = 0;
        virtual uint32_t getCurrentFrameIndex() const = 0;
        virtual RHICommandBuffer *beginFrame() = 0;
        virtual RHICommandBuffer *createCommandBuffer() = 0;
        virtual void *getImGuiTextureRef(const RHITextureHandle handle) = 0;
        virtual void endFrame(RHICommandBuffer *cmd) = 0;
        virtual void endCommandBuffer(RHICommandBuffer *cmd) = 0;
        virtual void beginImGuiFrame() = 0;

        virtual void drawImGui(RHICommandBuffer *cmd) = 0;

        virtual RHIHeapHandle create(const HeapDesc &desc) = 0;
        virtual RHIHeap *resolve(const RHIHeapHandle &handle) = 0;
        virtual void destroy(const RHIHeapHandle &handle) = 0;

        virtual RHITextureHandle createTextureFromHeap(const RHIHeapHandle &heapHandle, const TextureDesc &desc, size_t offset) = 0;
        const DeviceLimits &limits() const { return m_deviceLimits; };

    protected:
        static void assignHandle(RHITexture &tex, RHITextureHandle h) { tex.m_handle = h; }
        static void assignHandle(RHIHeap &heap, RHIHeapHandle h) { heap.m_handle = h; }
        static void assignHandle(RHIBuffer &buffer, RHIBufferHandle handle) { buffer.m_handle = handle; }
        static void assignHandle(RHIDescriptorLayout &layout, RHIDescriptorLayoutHandle handle) { layout.m_handle = handle; }
        static void assignHandle(RHIPipeline &pipline, PipelineHandle handle) { pipline.m_handle = handle; }
        static void assignHandle(RHIComputePipeline &pipline, ComputePipelineHandle handle) { pipline.m_handle = handle; }
        static void assignHandle(RHIDescriptorSet &set, DescriptorSetHandle handle) { set.m_handle = handle; }
        void bindAllocator(RHICommandBuffer &cmd) { cmd.m_uploads = m_uploadAllocator.get(); }

    protected:
        DeviceLimits m_deviceLimits;
        std::unique_ptr<FrameUploadAllocator> m_uploadAllocator;
    };
}