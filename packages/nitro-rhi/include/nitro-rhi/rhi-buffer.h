#pragma once
#include <cstddef>
#include <iostream>
#include "rhi-utils.h"
#include "nitro-core/types/handle.h"
namespace nitro::rhi
{
    struct BufferDesc
    {

        enum class StorageMode
        {
            Shared,
            GPU,
            Dynamic
        } storage = StorageMode::GPU;

        enum class Usage : uint32_t
        {
            None = 0,
            Vertex = 1 << 0,
            Index = 1 << 1,
            Uniform = 1 << 2,
            Storage = 1 << 3,
            Staging = 1 << 4,
            TransferDst = 1 << 5,
            Indirect = 1 << 6
        } usage = Usage::None;

        size_t size = 0;

        const void *initialData = nullptr;
    };

    struct RHIBufferTag
    {
    };

    using RHIBufferHandle = Handle<RHIBufferTag>;
    using RHIBufferHandleHash = HandleHash<RHIBufferTag>;

    class RHIBuffer
    {
        RHIBufferHandle m_handle;
        friend class RHIDevice;
        friend class RHICommandBuffer;

        ResourceState m_state = ResourceState::Undefined;

    public:
        virtual ~RHIBuffer() = default;
        virtual void upload(const void *data, size_t size, size_t offset = 0) = 0;
        virtual size_t getSize() const = 0;

        virtual void *map() = 0;
        virtual void unmap() = 0;
        virtual void *mapped() = 0;
        RHIBufferHandle getHandle() const { return m_handle; }
        ResourceState state() const { return m_state; }
    };

    struct BufferBarrier
    {
        RHIBuffer *buffer;
        ResourceState to;
    };

    inline BufferDesc::Usage operator|(BufferDesc::Usage a, BufferDesc::Usage b)
    {
        return static_cast<BufferDesc::Usage>(
            static_cast<uint32_t>(a) |
            static_cast<uint32_t>(b));
    };

    inline bool operator==(const BufferDesc &a, const BufferDesc &b)
    {
        return a.storage == b.storage && a.size == b.size && a.usage == b.usage;
    };
    inline BufferDesc::Usage &operator|=(BufferDesc::Usage &a,
                                         BufferDesc::Usage b)
    {
        a = a | b;
        return a;
    }

    inline bool hasBufferUsageFlag(BufferDesc::Usage value,
                                   BufferDesc::Usage flag)
    {
        return (static_cast<uint32_t>(value) &
                static_cast<uint32_t>(flag)) != 0;
    }
}