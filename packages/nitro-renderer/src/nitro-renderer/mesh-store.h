#pragma once
#include "nitro-geometry/vertex.h"
#include "nitro-geometry/aabb.h"
#include "nitro-rhi/rhi-buffer.h"
#include "nitro-rhi/rhi-device.h"
#include "nitro-core/types/pool.h"
#include "nitro-renderer/handles.h"
#include <cstdint>
#include <array>
#include <vector>
#include <glm/glm.hpp>
#include "nitro-renderer/mesh.h"
namespace nitro::renderer
{

    static constexpr uint32_t GPU_MESH_LOD_COUNT = 4;

    struct MeshLODRange
    {
        uint32_t indexOffset = 0;
        uint32_t indexCount = 0;
        float screenThreshold = 0.0f;
    };
    struct MeshEntry
    {
        std::vector<geometry::Vertex> vertices;
        std::vector<uint32_t> indices;
        geometry::AABB aabb;
        float boundingSphereRadius = 1.0f;
        std::array<MeshLODRange, GPU_MESH_LOD_COUNT> lods;
    };

    struct alignas(16) GPUMeshLODDesc
    {
        uint32_t indexOffset = 0;
        uint32_t indexCount = 0;
        float screenThreshold = 0.0f;
        float _pad;
    };
    struct alignas(16) GPUMeshDescriptor
    {
        uint32_t vertexOffset = 0;
        float _pad1[3];
        glm::vec3 aabbMin = glm::vec3(0);
        float boundingSphereRadius = 0.0f;
        glm::vec3 aabbMax = glm::vec3(0);
        float _pad2;
        GPUMeshLODDesc lod[GPU_MESH_LOD_COUNT];
    };

    static_assert(sizeof(GPUMeshLODDesc) == 16);
    static_assert(alignof(GPUMeshLODDesc) == 16);

    static_assert(sizeof(GPUMeshDescriptor) == 112);
    static_assert(alignof(GPUMeshDescriptor) == 16);

    class MeshStore
    {
    public:
        explicit MeshStore(rhi::RHIDevice &device);
        ~MeshStore();

        GPUMeshHandle create(const MeshDesc &desc);
        void destroy(const GPUMeshHandle handle);
        void flush();

        const rhi::RHIBufferHandle descriptorHandle() const { return m_descriptors; }
        const rhi::RHIBufferHandle vertexHandle() const { return m_vertex; }
        const rhi::RHIBufferHandle indexHandle() const { return m_index; }

        uint64_t version() const { return m_version; }
        bool contains(const GPUMeshHandle handle) const { return m_entries.get(handle) != nullptr; }

    private:
        void markChange()
        {
            m_pendingRebuild = true;
            m_version++;
        }
        void createBuffers();
        void destroyBuffers();

        rhi::RHIDevice &m_device;

        ResourcePool<MeshEntry, GPUMeshTag> m_entries;

        rhi::RHIBufferHandle m_descriptors;
        rhi::RHIBufferHandle m_vertex;
        rhi::RHIBufferHandle m_index;

        bool m_pendingRebuild = true;

        uint64_t m_version = 1;
    };
} // namespace nitro::renderer
