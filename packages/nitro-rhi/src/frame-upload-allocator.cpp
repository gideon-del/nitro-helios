#include "nitro-rhi/frame-upload-allocator.h"
#include "nitro-rhi/rhi-device.h"
#include "nitro-core/utils.h"

namespace nitro::rhi
{
    FrameUploadAllocator::FrameUploadAllocator(RHIDevice &device) : m_device(device) {}
    FrameUploadAllocator::~FrameUploadAllocator()
    {
        clear();
    }
    void FrameUploadAllocator::clear()
    {
        for (auto &blocks : m_frames)
        {
            for (auto &block : blocks)
                m_device.destroy(block.buffer);

            blocks.clear();
        }

        for (auto &block : m_free)
            m_device.destroy(block.buffer);

        m_free.clear();
    }

    auto FrameUploadAllocator::acquireBlock(size_t size) -> Block &
    {
        for (size_t i = 0; i < m_free.size(); i++)
        {

            if (m_free[i].size >= size)
            {
                Block block = m_free[i];
                m_free[i] = m_free.back();
                m_free.pop_back();
                block.head = 0;
                m_frames[m_frameIdx].push_back(block);

                return m_frames[m_frameIdx].back();
            }
        }

        m_lastBlockSize = std::max(m_lastBlockSize, size * 2);
        BufferDesc blockDesc{};
        blockDesc.usage = BufferDesc::Usage::Uniform | BufferDesc::Usage::Storage | BufferDesc::Usage::Index | BufferDesc::Usage::Vertex | BufferDesc::Usage::Staging;

        blockDesc.size = m_lastBlockSize;
        blockDesc.storage = BufferDesc::StorageMode::Shared;

        Block block;
        block.buffer = m_device.create(blockDesc);
        block.cpu = static_cast<std::byte *>(m_device.resolve(block.buffer)->mapped());
        block.size = m_lastBlockSize;
        block.head = 0;

        m_frames[m_frameIdx].push_back(block);

        return m_frames[m_frameIdx].back();
    }

    auto FrameUploadAllocator::makeAllocation(Block &current, size_t offset, size_t size) -> UploadAllocation
    {
        current.head = offset + size;

        return UploadAllocation{
            .buffer = m_device.resolve(current.buffer),
            .offset = offset,
            .size = size,
            .cpu = current.cpu + offset};
    }

    auto FrameUploadAllocator::allocate(size_t size, UploadUsage usage) -> UploadAllocation
    {
        auto &limits = m_device.limits();
        size_t align = 0;

        switch (usage)
        {
        case UploadUsage::Uniform:
            align = limits.minUniformBufferOffsetAlignment;
            break;
        case UploadUsage::Storage:
            align = limits.minStorageBufferOffsetAlignment;
            break;
        case UploadUsage::Index:
        case UploadUsage::Vertex:
            align = 4;
            break;
        case UploadUsage::CopySrc:
            align = 16;
            break;
        }

        if (usage == UploadUsage::Uniform)
            assert(size <= limits.maxUniformBufferRange && "Too big for uniform usage, switch to storage");

        auto &blocks = m_frames[m_frameIdx];

        if (!blocks.empty())
        {
            auto &current = blocks.back();

            auto offset = alignUp(current.head, align);

            if (offset + size <= current.size)
            {
                return makeAllocation(current, offset, size);
            }
        }

        auto &freshBlock = acquireBlock(size);
        return makeAllocation(freshBlock, 0, size);
    }

    void FrameUploadAllocator::reset(uint32_t frameIdx)
    {

        m_frameIdx = frameIdx;
        auto &blocks = m_frames[m_frameIdx];
        m_free.insert(m_free.end(), blocks.begin(), blocks.end());
        blocks.clear();
    }
} // namespace nitro::rhi
