#include "nitro-renderer/mesh-store.h"
#include "nitro-renderer/constants.h"
#include "nitro-core/logs/logs.h"
#include "meshoptimizer.h"
namespace nitro::renderer
{
    static std::vector<uint32_t> generateMeshLODIndices(const MeshDesc &desc, float ratio)
    {

        size_t targetIndexCount =
            static_cast<size_t>(
                desc.indices.size() * ratio);

        targetIndexCount =
            (targetIndexCount / 3) * 3;

        std::vector<uint32_t> lodIndices;
        lodIndices.resize(desc.indices.size());

        size_t indexCount = meshopt_simplify(
            lodIndices.data(),
            desc.indices.data(),
            desc.indices.size(),
            &desc.vertices[0].pos.x,
            desc.vertices.size(),
            sizeof(geometry::Vertex),
            targetIndexCount,
            0.01f,
            0,
            nullptr);

        lodIndices.resize(indexCount);

        return lodIndices;
    };
    namespace
    {
        struct LODLevel
        {
            float ratio;
            float screenThreshold;
        };
        constexpr std::array<LODLevel, GPU_MESH_LOD_COUNT> kLODLevels{{
            {1.0f, 1.0f},
            {0.5f, 0.15f},
            {0.25f, 0.07f},
            {0.125f, 0.03f},
        }};
    }
    MeshStore::MeshStore(rhi::RHIDevice &device) : m_device(device) {};

    MeshStore::~MeshStore()
    {
        destroyBuffers();
    }
    GPUMeshHandle MeshStore::create(const MeshDesc &desc)
    {
        if (desc.indices.empty() || desc.vertices.empty())
        {
            log::warn(kLogCategory, "Found mesh descriptor with empty indices or vertices");
            return GPUMeshHandle{};
        }

        MeshEntry entry{};
        entry.indices.clear();
        entry.vertices.assign(desc.vertices.begin(), desc.vertices.end());

        for (auto &v : entry.vertices)
        {
            entry.aabb.min = glm::min(v.pos, entry.aabb.min);
            entry.aabb.max = glm::max(v.pos, entry.aabb.max);
        }

        entry.boundingSphereRadius = glm::length(entry.aabb.extent()) * 0.5f;

        for (int i = 0; i < GPU_MESH_LOD_COUNT; i++)
        {

            std::vector<uint32_t> lodIndices;
            if (i == 0)
                lodIndices.assign(desc.indices.begin(), desc.indices.end());
            else
                lodIndices = generateMeshLODIndices(desc, kLODLevels[i].ratio);

            bool useful = i == 0 || (!lodIndices.empty() && lodIndices.size() < entry.lods[i - 1].indexCount);
            MeshLODRange lod;

            if (useful)
            {
                lod.indexOffset = uint32_t(entry.indices.size());
                lod.indexCount = uint32_t(lodIndices.size());

                entry.indices.insert(entry.indices.end(), lodIndices.begin(), lodIndices.end());
            }
            else
            {
                lod = entry.lods[i - 1];
            }

            lod.screenThreshold = kLODLevels[i].screenThreshold;
            entry.lods[i] = lod;
        }

        auto handle = m_entries.emplace(std::move(entry));
        markChange();

        return handle;
    }

    void MeshStore::destroy(const GPUMeshHandle handle)
    {
        if (!contains(handle))
            return;

        m_entries.free(handle);
        markChange();
    }

    void MeshStore::destroyBuffers()
    {
        m_device.destroy(m_descriptors);
        m_device.destroy(m_vertex);
        m_device.destroy(m_index);

        m_descriptors = {};
        m_vertex = {};
        m_index = {};
    }

    void MeshStore::createBuffers()
    {
        std::vector<geometry::Vertex> vertices;
        std::vector<uint32_t> indices;

        std::vector<GPUMeshDescriptor> descriptors(m_entries.capacity());

        m_entries.forEach([&](const GPUMeshHandle handle, const MeshEntry &entry)
                          {
                              uint32_t indexOffset = uint32_t(indices.size());
                              GPUMeshDescriptor descriptor;
                              descriptor.aabbMax = entry.aabb.max;
                              descriptor.aabbMin = entry.aabb.min;
                              descriptor.boundingSphereRadius = entry.boundingSphereRadius;
                              descriptor.vertexOffset = uint32_t(vertices.size());

                              indices.insert(indices.end(), entry.indices.begin(), entry.indices.end());
                              vertices.insert(vertices.end(), entry.vertices.begin(), entry.vertices.end());
                              for (int i = 0; i < GPU_MESH_LOD_COUNT; i++)
                              {
                                  auto &lod = entry.lods[i];
                                  descriptor.lod[i].indexOffset = indexOffset + lod.indexOffset;
                                  descriptor.lod[i].indexCount = lod.indexCount;
                                  descriptor.lod[i].screenThreshold = lod.screenThreshold;
                              } 

                              descriptors[handle.index] = descriptor; });

        if (descriptors.empty())
            descriptors.resize(1);
        if (vertices.empty())
            vertices.resize(1);
        if (indices.empty())
            indices.resize(1);

        rhi::BufferDesc vertexDesc;
        vertexDesc.initialData = vertices.data();
        vertexDesc.storage = rhi::BufferDesc::StorageMode::GPU;
        vertexDesc.size = sizeof(geometry::Vertex) * vertices.size();
        vertexDesc.usage = rhi::BufferDesc::Usage::Vertex;

        m_vertex = m_device.create(vertexDesc);

        rhi::BufferDesc indexDesc;
        indexDesc.initialData = indices.data();
        indexDesc.storage = rhi::BufferDesc::StorageMode::GPU;
        indexDesc.size = sizeof(uint32_t) * indices.size();
        indexDesc.usage = rhi::BufferDesc::Usage::Index;

        m_index = m_device.create(indexDesc);

        rhi::BufferDesc descriptorsDesc;
        descriptorsDesc.initialData = descriptors.data();
        descriptorsDesc.storage = rhi::BufferDesc::StorageMode::GPU;
        descriptorsDesc.size = sizeof(GPUMeshDescriptor) * descriptors.size();
        descriptorsDesc.usage = rhi::BufferDesc::Usage::Storage;

        m_descriptors = m_device.create(descriptorsDesc);
    }
    void MeshStore::flush()
    {
        if (!m_pendingRebuild)
            return;

        destroyBuffers();
        createBuffers();

        m_pendingRebuild = false;
    }
} // namespace nitro::renderer
