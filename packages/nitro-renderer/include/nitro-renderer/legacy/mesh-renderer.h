#pragma once
#include <nitro-geometry/mesh.h>
#include <nitro-geometry/mesh-transformation.h>
#include <nitro-rhi/rhi-buffer.h>
#include <nitro-rhi/rhi-device.h>
#include <nitro-rhi/rhi-command-buffer.h>

namespace nitro::renderer
{
    class MeshRenderer
    {
    public:
        MeshRenderer(const geometry::Mesh &mesh, std::shared_ptr<rhi::RHIDevice> device);
        ~MeshRenderer();
        void draw(rhi::RHICommandBuffer *cmd);

    private:
        rhi::RHIBufferHandle m_vertexBuffer;
        rhi::RHIBufferHandle m_indexBuffer;
        uint32_t m_indexCount;
        uint32_t m_vertexCount;
        std::shared_ptr<rhi::RHIDevice> m_device;
    };
}