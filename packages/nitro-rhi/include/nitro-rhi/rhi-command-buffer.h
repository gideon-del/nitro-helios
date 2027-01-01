#pragma once
#include <cstdint>
#include <cstddef>
#include <span>
#include "rhi-texture.h"
#include "rhi-buffer.h"
#include "rhi-render-pass.h"
#include "nitro-core/types/size.h"
#include "nitro-rhi/rhi-descriptor-layout.h"
#include "frame-upload-allocator.h"
#include <type_traits>
#include <cstring>
#include <vector>
namespace nitro::rhi
{
    struct FrameStats
    {
        uint32_t drawCalls = 0;
        uint32_t triangles = 0;
        uint32_t vertices = 0;
        uint32_t barrierCalls = 0;
        uint32_t imageBarriers = 0;
        uint32_t bufferBarriers = 0;
    };

    class RHIPipeline;
    class RHIComputePipeline;
    class RHIDescriptorSet;
    class RHIRenderPass;
    class RHIDevice;

    struct RHIRenderPassDesc
    {
        float clearColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        float clearDepth = 1.0f;
        bool hasDepth = true;
        RHITexture *colorTexture = nullptr;
        float depthBiasConstant = 0.0f;
        float depthBiasSlopScale = 0.0f;
        float depthBiasClamp = 0.0f;
    };

    struct RHIViewport
    {
        float x = 0.0f,
              y = 0.0f,
              width,
              height,
              minDepth = 0.0f,
              maxDepth = 1.0f;
    };
    struct RHIScissor
    {
        int32_t x = 0;
        int32_t y = 0;
        uint32_t width;
        uint32_t height;
    };

    struct DrawIndirectArgs
    {
        uint32_t vertexCount;
        uint32_t instanceCount;
        uint32_t firstVertex;
        uint32_t firstInstance;
    };

    struct BufferTextureCopy
    {

        uint64_t bufferOffset = 0;
        uint32_t bufferRowLength = 0;
        uint32_t bufferImageHeight = 0;

        TextureSubresource range{.baseMip = 0, .mipCount = 1};
        Offset3D imageOffset = {};
        Extent3D imageExtent = {};
    };
    struct DrawIndexedIndirectArgs
    {
        uint32_t indexCount;
        uint32_t instanceCount;
        uint32_t firstIndex;
        int vertexOffset;
        uint32_t firstInstance;
    };

    struct DispatchIndirectArgs
    {
        uint32_t x;
        uint32_t y;
        uint32_t z;
    };

    struct ResolvedTextureBarrier
    {
        RHITexture *texture;
        ResourceState from;
        ResourceState to;
        TextureSubresource range;
        bool discard = false;
    };

    struct ResolvedBufferBarrier
    {
        RHIBuffer *buffer;
        ResourceState from;
        ResourceState to;
    };

    inline bool isWriteState(ResourceState s)
    {
        switch (s)
        {
        case ResourceState::ShaderWrite:
        case ResourceState::RenderTarget:
        case ResourceState::DepthWrite:
        case ResourceState::CopyDst:
            return true;
        default:
            return false;
        }
    }
    inline bool needsBarrier(ResourceState from, ResourceState to)
    {
        return from != to || isWriteState(to);
    }

    enum class LoadOp
    {
        DontCare,
        Load,
        Clear
    };
    enum class StoreOp
    {
        DontCare,
        Store,
        None
    };
    struct ColorAttachment
    {
        RHITexture *texture = nullptr;
        LoadOp load = LoadOp::Clear;
        StoreOp store = StoreOp::Store;
        std::array<float, 4> clear{0, 0, 0, 1};
    };
    struct DepthStencilAttachment
    {
        RHITexture *texture = nullptr;
        LoadOp depthLoad = LoadOp::Clear;
        StoreOp depthStore = StoreOp::Store;
        float clearDepth = 1.0f;
        LoadOp stencilLoad = LoadOp::DontCare;
        StoreOp stencilStore = StoreOp::DontCare;
        uint32_t clearStencil = 0;
        bool readOnly = false;
    };

    struct RenderingDesc
    {
        std::span<const ColorAttachment> colors;
        DepthStencilAttachment depth;
    };

    enum class IndexType
    {
        UInt16,
        UInt32
    };
    class RHICommandBuffer
    {
    public:
        virtual ~RHICommandBuffer() = default;

        virtual void beginRenderPass(const RHIRenderPassDesc &desc) = 0;
        virtual void beginRenderPass(RHIRenderPass *renderPass) = 0;
        virtual void endRenderPass() = 0;

        virtual void beginRendering(const RenderingDesc &desc) = 0;
        virtual void endRendering() = 0;

        virtual void bindPipeline(RHIPipeline *pipeline) = 0;
        virtual void bindComputePipeline(RHIComputePipeline *pipeline) = 0;
        virtual void bindVertexBuffer(RHIBuffer *buffer, size_t offset = 0) = 0;
        virtual void bindIndexBuffer(RHIBuffer *buffer, size_t offset = 0, IndexType type = IndexType::UInt32) = 0;
        virtual void bindUniformBuffer(RHIBuffer *buffer, uint32_t binding) = 0;
        virtual void bindDescriptorSet(RHIDescriptorSet *descriptorSet, uint32_t binding) = 0;
        virtual void bindComputeDescriptorSet(RHIDescriptorSet *descriptorSet, uint32_t binding) = 0;
        virtual void setPushConstant(const void *data, size_t size, uint32_t binding, bool isCompute = false) = 0;
        virtual void setViewPort(const RHIViewport &viewport) = 0;
        virtual void setScissor(const RHIScissor &scissor) = 0;
        virtual void setStencilReference(uint32_t reference) = 0;
        virtual void generateMipmaps(RHITexture *texture) = 0;
        virtual void fillBuffer(RHIBuffer *buffer, size_t offset, size_t size, uint32_t value) = 0;
        virtual void draw(uint32_t vertexCount, uint32_t instanceCount = 1) = 0;

        virtual void drawIndirect(RHIBuffer *indirectBuffer, size_t offset = 0) = 0;
        virtual void drawIndexedIndirect(RHIBuffer *indirectBuffer, size_t offset, uint32_t drawCount, uint32_t stride) = 0;
        virtual void drawIndexedIndirectCount(RHIBuffer *indirectBuffer, size_t offset, RHIBuffer *countBuffer, size_t countOffset, uint32_t maxDrawCount, uint32_t stride) = 0;
        virtual void drawIndexed(uint32_t indexCount, uint32_t instanceCount = 1, uint32_t firstIndex = 0, int32_t vertexOffset = 0) = 0;

        virtual void copyTextureToTexture(RHITexture *src, RHITexture *dst) = 0;
        virtual FrameStats getFrameStats() = 0;
        virtual void resetFrameStats() = 0;
        virtual void updateVertexCount(uint32_t count) = 0;
        virtual void submit() = 0;
        virtual void present() = 0;
        virtual void dispatch(uint32_t x, uint32_t y, uint32_t z) = 0;
        virtual void dispatchIndirect(RHIBuffer *indirectBuffer, size_t offset = 0) = 0;
        virtual RHIDescriptorSet *allocateDescriptorSet(RHIDescriptorLayout *layout) = 0;

        void copyBufferToTexture(RHIBuffer &src, RHITexture &dst, std::span<const BufferTextureCopy> regions);
        void copyTextureToBuffer(RHITexture &src, RHIBuffer &dst, std::span<const BufferTextureCopy> regions);
        void barrier(std::span<const TextureBarrier> textures, std::span<const BufferBarrier> buffers = {});
        void discard(RHITexture &texture) { mutableState(texture).discardPending = true; }

        UploadAllocation allocateUpload(size_t size, UploadUsage usage = UploadUsage::Uniform);

        template <typename T>
        UploadAllocation upload(const T &data, UploadUsage usage = UploadUsage::Uniform)
        {
            static_assert(std::is_trivially_copyable_v<T>);
            auto a = allocateUpload(sizeof(T), usage);
            std::memcpy(a.cpu, &data, sizeof(T));
            return a;
        }

    protected:
        static TextureState &mutableState(RHITexture &texture) { return texture.m_resourceState; }
        static ResourceState &mutableState(RHIBuffer &buffer) { return buffer.m_state; }
        virtual void emitBarriers(std::span<const ResolvedTextureBarrier> textures, std::span<const ResolvedBufferBarrier> buffers) = 0;
        virtual void emitCopyBufferToTexture(RHIBuffer &src, RHITexture &dst, std::span<const BufferTextureCopy> regions) = 0;
        virtual void emitCopyTextureToBuffer(RHITexture &src, RHIBuffer &dst, std::span<const BufferTextureCopy> regions) = 0;

    protected:
        friend class RHIDevice;
        FrameUploadAllocator *m_uploads = nullptr;

    private:
        void transition(const TextureBarrier &barrier, std::vector<ResolvedTextureBarrier> &batch);
        void transition(const BufferBarrier &barrier, std::vector<ResolvedBufferBarrier> &batch);
    };

}