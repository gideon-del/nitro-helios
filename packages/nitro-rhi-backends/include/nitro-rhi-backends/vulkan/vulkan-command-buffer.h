#pragma once
#include <nitro-rhi/rhi-command-buffer.h>
#include <vulkan/vulkan.h>

namespace nitro::rhi::vulkan
{

    class VulkanDevice;
    class VulkanSwapchain;
    class VulkanPipeline;
    class VulkanRenderPass;
    class VulkanComputePipeline;

    struct PresentSync
    {
        VkSemaphore wait;
        VkSemaphore signal;
    };
    class VulkanCommandBuffer : public RHICommandBuffer
    {
    public:
        VulkanCommandBuffer(VulkanDevice *device, VulkanSwapchain *swapchain,
                            VkCommandBuffer cmd, uint32_t frameIdx, bool isOneTime = false);
        ~VulkanCommandBuffer() override;

        void setImageIndex(uint32_t imageIdx) { m_imageIdx = imageIdx; }

        void beginRenderPass(const RHIRenderPassDesc &desc) override;
        void beginRenderPass(RHIRenderPass *renderPass) override;
        void bindComputePipeline(RHIComputePipeline *pipeline) override;
        void endRenderPass() override;

        void beginRendering(const RenderingDesc &desc) override;
        void endRendering() override;

        void bindPipeline(RHIPipeline *pipeline) override;
        void bindVertexBuffer(RHIBuffer *buffer, size_t offset = 0) override;
        void bindIndexBuffer(RHIBuffer *buffer, size_t offset = 0, IndexType type = IndexType::UInt32) override;
        void bindUniformBuffer(RHIBuffer *buffer, uint32_t binding) override;
        void bindDescriptorSet(RHIDescriptorSet *descriptorSet, uint32_t binding) override;
        void bindComputeDescriptorSet(RHIDescriptorSet *descriptorSet, uint32_t binding) override;
        void setPushConstant(const void *data, size_t size, uint32_t binding, bool isCompute = false) override;

        void setViewPort(const RHIViewport &viewport) override;
        void setScissor(const RHIScissor &scissor) override;
        void setStencilReference(uint32_t reference) override;
        void draw(uint32_t vertexCount, uint32_t instanceCount = 1) override;
        void drawIndirect(RHIBuffer *indirectBuffer, size_t offset = 0) override;

        void drawIndexed(uint32_t indexCount, uint32_t instanceCount = 1, uint32_t firstIndex = 0, int32_t vertexOffset = 0) override;
        void drawIndexedIndirect(RHIBuffer *indirectBuffer, size_t offset, uint32_t drawCount, uint32_t stride) override;
        void drawIndexedIndirectCount(RHIBuffer *indirectBuffer, size_t offset, RHIBuffer *countBuffer, size_t countOffset, uint32_t maxDrawCount, uint32_t stride) override;
        FrameStats getFrameStats() override;
        void resetFrameStats() override;
        void updateVertexCount(uint32_t count) override;
        void present() override;
        void dispatch(uint32_t x, uint32_t y, uint32_t z) override;
        void dispatchIndirect(RHIBuffer *indirectBuffer, size_t offset = 0) override;
        void submit() override;
        void generateMipmaps(RHITexture *texture) override;

        void copyTextureToTexture(RHITexture *src, RHITexture *dst) override;

        void fillBuffer(RHIBuffer *buffer, size_t offset, size_t size, uint32_t value) override;

        RHIDescriptorSet *allocateDescriptorSet(RHIDescriptorLayout *layout) override;
        VkCommandBuffer cmd;
        VkFence inFlight = VK_NULL_HANDLE;
        VkSemaphore imageAvailable = VK_NULL_HANDLE;
        VulkanSwapchain *swapchain;
        bool submitted() const { return m_submitted; }
        void submitFrame(const PresentSync *sync);
        void reset()
        {
            m_submitted = false;
        }

    protected:
        void emitBarriers(std::span<const ResolvedTextureBarrier> textures, std::span<const ResolvedBufferBarrier> buffers) override;
        void emitCopyBufferToTexture(RHIBuffer &src, RHITexture &dst, std::span<const BufferTextureCopy> regions) override;
        void emitCopyTextureToBuffer(RHITexture &src, RHIBuffer &dst, std::span<const BufferTextureCopy> regions) override;

    private:
        VulkanDevice *m_device;
        uint32_t m_imageIdx = 0;
        uint32_t m_frameIdx;
        VulkanPipeline *m_pipeline = nullptr;
        VulkanRenderPass *m_activeRenderPass = nullptr;
        VulkanComputePipeline *m_computePipeline = nullptr;
        FrameStats m_FrameStats;

        bool m_renderingActive = false;
        bool m_isOneTime = false;
        bool m_submitted = false;
    };
} // namespace nitro::rhi::vulkan
