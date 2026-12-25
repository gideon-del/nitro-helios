#pragma once
#include "nitro-rhi/rhi-device.h"
#include "fake-texture.h"
#include "fake-buffer.h"
#include "nitro-core/types/pool.h"
#include <memory>
#include <vector>
#include "nitro-rhi/resource-store.h"

namespace nitro::tests
{
    using namespace nitro::rhi;

    // Add overrides here if RHIDescriptorLayout gains pure virtuals.
    struct FakeDescriptorLayout : RHIDescriptorLayout
    {
        std::vector<RHIDescriptorBinding> bindings;
    };

    struct FakePipeline : RHIPipeline
    {
        rhi::PipelineDesc desc;
    };
    struct FakeComputePipeline : RHIComputePipeline
    {
    };

    class CountingDevice : public RHIDevice
    {

        ResourcePool<std::unique_ptr<FakeTexture>, RHITextureTag> m_textures;
        ResourcePool<std::unique_ptr<FakeBuffer>, RHIBufferTag> m_buffers;
        uint32_t m_creates = 0;
        uint32_t m_live = 0;
        uint32_t m_destroys = 0;
        uint32_t m_next = 1;
        DefaultSamplers m_samplers{};
        uint32_t m_heapCreates = 0, m_heapLive = 0;

        ResourceStore<FakeDescriptorLayout, RHIDescriptorLayoutTag> m_layouts;
        ResourceStore<FakePipeline, PipelineTag> m_graphicPipelines;
        ResourceStore<FakeComputePipeline, ComputePipelineTag> m_computePipelines;

        uint32_t m_layoutCreates = 0;
        uint32_t m_layoutDestroys = 0;

        uint32_t m_graphicPiplineCreates = 0;
        uint32_t m_graphicPiplineDestroys = 0;

        uint32_t m_computePiplineCreates = 0;
        uint32_t m_computePiplineDestroys = 0;

    public:
        CountingDevice()
        {
            m_uploadAllocator = std::make_unique<FrameUploadAllocator>(*this);
        }
        ~CountingDevice() override {}
        RHISurface *createSurface(const NativeSurfaceDesc &desc) override { return nullptr; }
        RHISwapchain *createSwapchain(RHISurface &surface) override { return nullptr; }
        void imguiInit(RHISurface &surface) override {}
        RHIDescriptorLayoutHandle create(std::span<const RHIDescriptorBinding> bindings) override
        {
            ++m_layoutCreates;
            auto layout = std::make_unique<FakeDescriptorLayout>();
            layout->bindings = {bindings.begin(), bindings.end()};
            auto handle = m_layouts.add(std::move(layout));

            assignHandle(*m_layouts.get(handle), handle);
            return handle;
        }

        RHIDescriptorLayout *resolve(const RHIDescriptorLayoutHandle &handle) override
        {
            return m_layouts.get(handle);
        }

        void destroy(const RHIDescriptorLayoutHandle &handle) override
        {
            auto layout = resolve(handle);
            if (layout)
            {
                ++m_layoutDestroys;
            }
        }

        RHITimer *createTimer() override { return nullptr; }

        DescriptorSetHandle create(const RHIDescriptorLayoutHandle &layoutHandle) override { return {}; }
        RHIDescriptorSet *resolve(const DescriptorSetHandle &handle) override { return nullptr; }
        void destroy(const DescriptorSetHandle &handle) override {}

        RHIRenderPass *createRenderPass(const RenderPassDesc &desc) override { return nullptr; }

        void destroyRenderPass(RHIRenderPass *renderPass) override {}

        RHITexture *resolve(const RHITextureHandle &handle) override
        {
            auto texture = m_textures.get(handle);
            if (!texture)
            {
                return nullptr;
            }

            return texture->get();
        }
        RHITextureHandle create(const TextureDesc &desc) override
        {
            m_creates++;
            m_live++;

            auto handle = m_textures.emplace(std::make_unique<FakeTexture>(desc.mipmaps, desc.type == TextureDesc::Type::Cube ? 6 : 1));

            auto texture = m_textures.get(handle)->get();
            assignHandle(*texture, handle);
            return handle;
        }
        void destroy(const RHITextureHandle &handle) override
        {
            m_live--;
            m_destroys++;
            m_textures.free(handle);
        }

        RHIBuffer *resolve(const RHIBufferHandle &handle) override
        {
            auto buffer = m_buffers.get(handle);

            if (!buffer)
            {
                return nullptr;
            }

            return buffer->get();
        }
        void destroy(const RHIBufferHandle &handle) override
        {
            m_live--;
            m_destroys++;

            m_buffers.free(handle);
        }

        RHIBufferHandle create(const BufferDesc &desc) override
        {
            m_creates++;
            m_live++;

            auto handle = m_buffers.emplace(std::make_unique<FakeBuffer>());

            auto buffer = m_buffers.get(handle)->get();
            assignHandle(*buffer, handle);
            return handle;
        }

        PipelineHandle create(const PipelineDesc &desc) override
        {
            auto pipeline = std::make_unique<FakePipeline>();
            pipeline->desc = desc;

            auto handle = m_graphicPipelines.add(std::move(pipeline));

            assignHandle(*resolve(handle), handle);
            m_graphicPiplineCreates++;
            return handle;
        }

        RHIPipeline *resolve(const PipelineHandle &handle) override
        {
            return m_graphicPipelines.get(handle);
        }

        void destroy(const PipelineHandle &handle) override
        {
            if (resolve(handle))
                m_graphicPiplineDestroys++;
        }

        ComputePipelineHandle create(const ComputePipelineDesc &desc) override
        {
            auto pipeline = std::make_unique<FakeComputePipeline>();

            auto handle = m_computePipelines.add(std::move(pipeline));

            assignHandle(*resolve(handle), handle);
            m_computePiplineCreates++;
            return handle;
        }

        RHIComputePipeline *resolve(const ComputePipelineHandle &handle) override
        {
            return m_computePipelines.get(handle);
        }

        void destroy(const ComputePipelineHandle &handle) override
        {
            if (resolve(handle))
                m_computePiplineDestroys++;
        }

        MemoryRequirements textureMemoryRequirements(const TextureDesc &desc) override
        {
            return {.size = size_t(desc.size.width) * desc.size.height * 4,
                    .alignment = 64 * 1024,
                    .memoryTypeBits = 0b011};
        }
        RHISamplerHandle create(const RHISamplerDesc &desc) override { return {}; }

        void destroy(const RHISamplerHandle &handle) override {};
        const DefaultSamplers &defaultSamplers() const override { return m_samplers; }

        void destroyTimer(RHITimer *timer) override {}
        void waitIdle() override {};

        uint32_t getCurrentFrameIndex() const override { return 0; }
        RHICommandBuffer *beginFrame() override { return nullptr; }
        RHICommandBuffer *createCommandBuffer() override { return nullptr; }

        void *getImGuiTextureRef(const RHITextureHandle handle) override
        {
            return nullptr;
        }

        void endFrame(RHICommandBuffer *cmd) override
        {
        }

        void endCommandBuffer(RHICommandBuffer *cmd) override {}

        void beginImGuiFrame() override {};

        void drawImGui(RHICommandBuffer *cmd) override {};

        RHIHeapHandle create(const HeapDesc &desc) override
        {
            ++m_heapCreates;
            ++m_heapLive;
            return {m_next++, 1};
        };

        RHIHeap *resolve(const RHIHeapHandle &handle) override { return nullptr; }
        void destroy(const RHIHeapHandle &handle) override
        {
            m_heapLive--;
        }

        RHITextureHandle createTextureFromHeap(const RHIHeapHandle &heapHandle, const TextureDesc &desc, size_t offset) override
        {

            return create(desc);
        }

        uint32_t getCreateCount() const { return m_creates; }
        uint32_t getLiveCount() const { return m_live; }
        uint32_t getDestroyCount() const { return m_destroys; }
        uint32_t getHeapCreateCount() const { return m_heapCreates; }
        uint32_t getHeapLiveCount() const { return m_heapLive; }
        uint32_t layoutCreateCount() const { return m_layoutCreates; }
        uint32_t layoutDestroyCount() const { return m_layoutDestroys; }

        uint32_t pipelineCreateCount() const { return m_graphicPiplineCreates; }
        uint32_t pipelineDestroyCount() const { return m_graphicPiplineDestroys; }

        uint32_t computePipelineCreateCount() const { return m_computePiplineCreates; }
        uint32_t computePipelineDestroyCount() const { return m_computePiplineDestroys; }
    };
}