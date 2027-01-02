#include "nitro-rhi/rhi-command-buffer.h"
#include <algorithm>
#include <cassert>
namespace nitro::rhi
{

    static void checkCopyRegion(const RHITexture &texture, const RHIBuffer &buffer,
                                const BufferTextureCopy &region, ResourceState expected)
    {
        auto extent = texture.extent();

        const auto &state = texture.state();

        auto resolvedRange = region.range.resolve(state.mipCount(), state.layerCount());

        assert(state.isRangeIn(expected, resolvedRange.baseMip, resolvedRange.mipCount, resolvedRange.baseLayer, resolvedRange.layerCount) && "Texture is in wrong state");

        assert(resolvedRange.mipCount == 1 && "Only one mip per region");
        assert(region.bufferRowLength == 0 || region.bufferRowLength >= region.imageExtent.width);
        assert(region.bufferImageHeight == 0 || region.bufferImageHeight >= region.imageExtent.height);
        assert(region.imageExtent.width && region.imageExtent.height && region.imageExtent.depth && "Must be greater than 0");

        auto mipWidth = std::max(1u, extent.width >> resolvedRange.baseMip);
        auto mipHeight = std::max(1u, extent.height >> resolvedRange.baseMip);

        assert(region.imageOffset.x >= 0 && region.imageOffset.y >= 0);
        assert(region.imageExtent.width + region.imageOffset.x <= mipWidth && "Out of bound copy");
        assert(region.imageExtent.height + region.imageOffset.y <= mipHeight && "Out of bound copy");

        const uint32_t bpt = getImageFormatSize(texture.format());
        const uint32_t rowLen = region.bufferRowLength ? region.bufferRowLength : region.imageExtent.width;
        const uint32_t rows = region.bufferImageHeight ? region.bufferImageHeight : region.imageExtent.height;

        const uint64_t bytesPerRow = uint64_t(rowLen) * bpt;
        const uint64_t bytesPerImage = bytesPerRow * rows;

        uint64_t lastByte = region.bufferOffset + (resolvedRange.layerCount - 1) * bytesPerImage + (region.imageExtent.height - 1) * bytesPerRow + uint64_t(region.imageExtent.width) * bpt;
        assert(lastByte <= buffer.getSize() && "copy reads past the end of the staging buffer");
    }
    void RHICommandBuffer::copyBufferToTexture(RHIBuffer &src, RHITexture &dst, std::span<const BufferTextureCopy> regions)
    {
        for (const auto &region : regions)
            checkCopyRegion(dst, src, region, ResourceState::CopyDst);
        emitCopyBufferToTexture(src, dst, regions);
    }

    void RHICommandBuffer::copyTextureToBuffer(RHITexture &src, RHIBuffer &dst, std::span<const BufferTextureCopy> regions)
    {
        assert(dst.state() == ResourceState::CopyDst);
        for (const auto &region : regions)
            checkCopyRegion(src, dst, region, ResourceState::CopySrc);
        emitCopyTextureToBuffer(src, dst, regions);
    }
    void RHICommandBuffer::barrier(std::span<const TextureBarrier> textures, std::span<const BufferBarrier> buffers)
    {

        std::vector<ResolvedTextureBarrier> textureResolvedBarriers;

        for (auto &barrier : textures)
        {
            transition(barrier, textureResolvedBarriers);
        }

        std::vector<ResolvedBufferBarrier> bufferResolvedBarriers;

        for (auto &barrier : buffers)
        {
            transition(barrier, bufferResolvedBarriers);
        }

        if (textureResolvedBarriers.empty() && bufferResolvedBarriers.empty())
            return;
        emitBarriers(textureResolvedBarriers, bufferResolvedBarriers);
    }

    UploadAllocation RHICommandBuffer::allocateUpload(size_t size, UploadUsage usage)
    {
        assert(m_uploads && "no upload allocator bound");
        return m_uploads->allocate(size, usage);
    }

    void RHICommandBuffer::transition(const TextureBarrier &barrier, std::vector<ResolvedTextureBarrier> &batch)
    {
        if (!barrier.texture)
            return;

        auto &state = mutableState(*barrier.texture);

        auto resolvedRange = barrier.range.resolve(state.mipCount(), state.layerCount());

        if (state.discardPending)
        {
            auto from = state.get(0);
            batch.push_back({barrier.texture, from, barrier.to, resolvedRange, true});
            state.updateAll(barrier.to);
            state.discardPending = false;
            return;
        }

        if (state.isUniform())
        {
            auto from = state.get(0);
            if (!needsBarrier(from, barrier.to))
                return;
            batch.push_back({barrier.texture, from, barrier.to, resolvedRange});
            if (barrier.range.isAll())
                state.updateAll(barrier.to);
            else
                state.updateRange(barrier.to, resolvedRange.baseMip, resolvedRange.mipCount, resolvedRange.baseLayer, resolvedRange.layerCount);
            return;
        }

        for (uint32_t layer = resolvedRange.baseLayer; layer < resolvedRange.baseLayer + resolvedRange.layerCount; ++layer)
        {

            uint32_t runStart = resolvedRange.baseMip;
            ResourceState runState = state.get(state.subIndex(runStart, layer));

            auto flush = [&](uint32_t end)
            {
                if (needsBarrier(runState, barrier.to))
                {

                    TextureSubresource newRange{};
                    newRange.baseMip = runStart;
                    newRange.baseLayer = layer;
                    newRange.mipCount = end - runStart;
                    newRange.layerCount = 1;

                    batch.push_back({.texture = barrier.texture,
                                     .from = runState,
                                     .to = barrier.to,
                                     .range = newRange});
                }
            };

            for (uint32_t mip = resolvedRange.baseMip; mip < resolvedRange.baseMip + resolvedRange.mipCount; mip++)
            {
                auto subState = state.get(state.subIndex(mip, layer));

                if (subState != runState)
                {
                    flush(mip);
                    runState = subState;
                    runStart = mip;
                }
            }

            flush(resolvedRange.baseMip + resolvedRange.mipCount);
        }
        state.updateRange(barrier.to, resolvedRange.baseMip, resolvedRange.mipCount, resolvedRange.baseLayer, resolvedRange.layerCount);
    }

    void RHICommandBuffer::transition(const BufferBarrier &barrier, std::vector<ResolvedBufferBarrier> &batch)
    {

        if (!barrier.buffer)
            return;
        auto &state = mutableState(*barrier.buffer);

        if (needsBarrier(state, barrier.to))
        {
            batch.push_back({.buffer = barrier.buffer,
                             .from = state,
                             .to = barrier.to});
            state = barrier.to;
        }
    }

} // namespace nitro::rhi
