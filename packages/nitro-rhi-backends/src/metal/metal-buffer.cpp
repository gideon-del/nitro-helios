#include <nitro-rhi-backends/metal/metal-buffer.h>
#include <nitro-rhi-backends/metal/metal-device.h>

namespace nitro::rhi::metal
{
    MetalBuffer::MetalBuffer(MetalDevice *device, const BufferDesc &desc) : m_device(device), m_size(desc.size)
    {
        if (desc.initialData != nullptr)
        {
            buffer = m_device->device->newBuffer(
                desc.initialData,
                NS::UInteger(desc.size),
                MTL::ResourceStorageModeShared);
        }
        else
        {
            buffer = m_device->device->newBuffer(
                NS::UInteger(desc.size),
                MTL::ResourceStorageModeShared);
        }
    }

    MetalBuffer::~MetalBuffer()
    {
        if (buffer)
            buffer->release();
    }
    void MetalBuffer::upload(const void *data, size_t size, size_t offset)
    {
        memcpy(static_cast<char *>(mapped()) + offset, data, size);
    }

    size_t MetalBuffer::getSize() const
    {
        return m_size;
    }

    void *MetalBuffer::map()
    {
        return mapped();
    }
    void *MetalBuffer::mapped()
    {
        return buffer->contents();
    }

    void MetalBuffer::unmap()
    {
    }
} // namespace nitro::rhi::metal
