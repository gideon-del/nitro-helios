#pragma once
#include "nitro-rhi/rhi-buffer.h"
#include "nitro-rhi/rhi-bindings.h"
#include "nitro-rhi/rhi-constants.h"
#include <vector>
#include <array>
#include <cstddef>
namespace nitro::rhi
{

    struct UploadAllocation
    {
        RHIBuffer *buffer = nullptr;
        size_t offset = 0u;
        size_t size = kWholeSize;
        void *cpu = nullptr;

        BufferBinding binding() const
        {
            return BufferBinding{buffer, offset, size};
        }
    };

    enum class UploadUsage
    {
        Uniform,
        Storage,
        Index,
        Vertex,
        CopySrc
    };

    class RHIDevice;
    class FrameUploadAllocator
    {
    public:
        FrameUploadAllocator(RHIDevice &device);
        ~FrameUploadAllocator();

        void clear();
        void reset(uint32_t frameIdx);
        UploadAllocation allocate(size_t size, UploadUsage usage = UploadUsage::Uniform);

    private:
        struct Block
        {
            RHIBufferHandle buffer;
            size_t size = 1;
            size_t head = 0;
            std::byte *cpu = nullptr;
        };

        Block &acquireBlock(size_t size);
        UploadAllocation makeAllocation(Block &current, size_t offset, size_t size);

    private:
        RHIDevice &m_device;
        std::array<std::vector<Block>, kMaxFramesInFlight> m_frames;
        std::vector<Block> m_free;
        uint32_t m_frameIdx = 0;
        size_t m_lastBlockSize = 1 * 1024 * 1024;
    };
} // namespace nitro::rhi
