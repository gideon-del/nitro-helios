#pragma once
#include <nitro-rhi/rhi-command-buffer.h>
#include <Metal/Metal.hpp>

namespace nitro::rhi::metal
{
    class MetalDevice;
    class MetalSwapchain;
    class MetalBuffer;
    class MetalPipeline;
    class MetalComputePipeline;
    class MetalCommandBuffer : public RHICommandBuffer
    {
    public:
        MetalCommandBuffer(MetalDevice *device, MetalSwapchain *swapchain);
        MetalCommandBuffer(MetalDevice *device);
        ~MetalCommandBuffer() override;

        void beginRenderPass(const RHIRenderPassDesc &desc) override;
        void beginRenderPass(RHIRenderPass *renderPass) override;
        void endRenderPass() override;

        void beginRendering(const RenderingDesc &desc) override;
        void endRendering() override;

        void bindPipeline(RHIPipeline *pipeline) override;
        void bindComputePipeline(RHIComputePipeline *pipeline) override;
        void bindVertexBuffer(RHIBuffer *buffer, size_t offset = 0) override;
        void bindIndexBuffer(RHIBuffer *buffer, size_t offset = 0, IndexType type = IndexType::UInt32) override;
        void bindUniformBuffer(RHIBuffer *buffer, uint32_t binding) override;
        void bindDescriptorSet(RHIDescriptorSet *descriptorSet, uint32_t binding) override;
        void bindComputeDescriptorSet(RHIDescriptorSet *descriptorSet, uint32_t binding) override;
        ;
        void setPushConstant(const void *data, size_t size, uint32_t binding, bool isCompute = false) override;
        void setViewPort(const RHIViewport &viewport) override;
        void setScissor(const RHIScissor &scissor) override;
        void setStencilReference(uint32_t reference) override;

        void draw(uint32_t vertexCount, uint32_t instanceCount = 1) override;
        void drawIndirect(RHIBuffer *indirectBuffer, size_t offset = 0) override;
        void drawIndexed(uint32_t indexCount, uint32_t instanceCount = 1, uint32_t firstIndex = 0, int32_t vertexOffset = 0) override;
        void dispatch(uint32_t x, uint32_t y, uint32_t z) override;
        void dispatchIndirect(RHIBuffer *indirectBuffer, size_t offset = 0) override;
        void submit() override;
        void present() override;
        FrameStats getFrameStats() override;
        void resetFrameStats() override;
        void updateVertexCount(uint32_t count) override;
        void generateMipmaps(RHITexture *texture) override;

        void copyTextureToTexture(RHITexture *src, RHITexture *dst) override;
        void fillBuffer(RHIBuffer *buffer, size_t offset, size_t size, uint32_t value) override;
        void drawIndexedIndirect(RHIBuffer *indirectBuffer, size_t offset, uint32_t drawCount, uint32_t stride) override;
        void drawIndexedIndirectCount(RHIBuffer *indirectBuffer, size_t offset, RHIBuffer *countBuffer, size_t countOffset, uint32_t maxDrawCount, uint32_t stride) override;
        RHIDescriptorSet *allocateDescriptorSet(RHIDescriptorLayout *layout) override;
        void endEncoders();
        MTL::CommandBuffer *commandBuffer = nullptr;
        MTL::RenderCommandEncoder *encoder = nullptr;
        MetalSwapchain *swapchain;
        MTL::RenderPassDescriptor *rpd = nullptr;

    protected:
        void emitBarriers(std::span<const ResolvedTextureBarrier> textures, std::span<const ResolvedBufferBarrier> buffers) override;
        void emitCopyBufferToTexture(RHIBuffer &src, RHITexture &dst, std::span<const BufferTextureCopy> regions) override;
        void emitCopyTextureToBuffer(RHITexture &src, RHIBuffer &dst, std::span<const BufferTextureCopy> regions) override;

    private:
        MetalDevice *m_device;
        MetalBuffer *m_currentIndexBuffer = nullptr;
        size_t m_currentIndexOffset = 0;
        IndexType m_currentIndextype = IndexType::UInt32;
        MetalPipeline *m_pipeline = nullptr;
        FrameStats m_FrameStats;
        MTL::ComputeCommandEncoder *m_computeEncoder = nullptr;
        MetalComputePipeline *m_computePipeline = nullptr;
    };
} // namespace nitro::rhi::metal
