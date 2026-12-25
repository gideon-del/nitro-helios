#include "nitro-renderer/scene/mesh-manager.h"
#include "meshoptimizer.h"
#include "nitro-rhi/rhi-constants.h"

namespace nitro::renderer
{
    MeshLOD generateMeshLOD(geometry::Mesh &mesh, float ratio)
    {

        MeshLOD lod;

        size_t targetIndexCount =
            static_cast<size_t>(
                mesh.indices.size() * ratio);

        targetIndexCount =
            (targetIndexCount / 3) * 3;

        lod.indices.resize(mesh.indices.size());

        size_t indexCount = meshopt_simplify(
            lod.indices.data(),
            mesh.indices.data(),
            mesh.indices.size(),
            reinterpret_cast<const float *>(
                mesh.vertices.data()),
            mesh.vertices.size(),
            sizeof(geometry::Vertex),

            targetIndexCount,
            0.01f,
            0,
            nullptr);

        lod.indices.resize(indexCount);

        return lod;
    };

    MeshManager::MeshManager(std::shared_ptr<rhi::RHIDevice> device, std::shared_ptr<assets::AssetManager> assetManager, std::shared_ptr<EntityStore> entityStore) : m_device(device),
                                                                                                                                                                     m_assetManager(std::move(assetManager)),
                                                                                                                                                                     m_entityStore(std::move(entityStore))
    {

        m_resources.create(
            kMaxFramesInFlight,
            [](uint32_t frameIdx)
            {
                return MeshManagerResource{};
            });
    };
    MeshManager::~MeshManager()
    {

        for (auto &resource : m_resources)
        {

            if (resource.descriptorBuffer)
            {
                m_device->destroy(resource.descriptorBuffer->getHandle());
            }
            if (resource.vertexBuffer)
            {
                m_device->destroy(resource.vertexBuffer->getHandle());
            }
            if (resource.indexBuffer)
            {
                m_device->destroy(resource.indexBuffer->getHandle());
            }
        }
    }

    GPUMeshHandle MeshManager::addMesh(geometry::Mesh mesh)
    {
        HandleValueType id = static_cast<HandleValueType>(m_gpuMeshes.size());
        auto handle = m_assetManager->registerMesh(std::make_unique<Mesh>(mesh));
        return addMeshFromAsset(handle);
    }

    GPUMeshHandle MeshManager::addMeshFromAsset(MeshAssetHandle assetHandle)
    {
        if (auto it = m_assetHandleToGPUHandle.find(assetHandle); it != m_assetHandleToGPUHandle.end())
        {
            return it->second;
        }
        auto mesh = m_assetManager->getAsset(assetHandle);
        if (!mesh)
            return {};

        MeshGpuInfo info;
        info.meshHandle = assetHandle;

        constexpr float LOD_RATIOS[MESH_LOD_COUT] =
            {
                1.0f,
                0.5f,
                0.25f,
                0.125f};

        constexpr float LOD_SCREEN_THRESHOLDS[MESH_LOD_COUT] = {
            1.0f,
            0.15f,
            0.07f,
            0.03f};
        MeshLOD lod0;
        lod0.indices = mesh->indices;
        lod0.screenThreshold = LOD_SCREEN_THRESHOLDS[0];

        info.meshLod[0] = std::move(lod0);

        for (int i = 1; i < MESH_LOD_COUT; i++)
        {
            info.meshLod[i] = generateMeshLOD(*mesh, LOD_RATIOS[i]);

            info.meshLod[i].screenThreshold = LOD_SCREEN_THRESHOLDS[i];
        };

        m_gpuMeshes.push_back(info);
        markMeshDescriptorDirty();
        GPUMeshHandle handle{static_cast<HandleValueType>(m_gpuMeshes.size() - 1)};
        m_assetHandleToGPUHandle[assetHandle] = handle;
        return handle;
    }

    MeshInstanceHandle MeshManager::addMeshInstances(MeshInstance &instance)
    {

        auto gpuMesh = getGPUMesh(instance.mesh);
        assert(gpuMesh != nullptr);
        m_assetManager->getAsset(gpuMesh->meshHandle);

        m_entityStore->get(instance.entity);

        return m_instances.emplace(std::move(instance));
    }

    void MeshManager::buildMegaVertexBuffer(uint32_t frameIdx)
    {
        auto &resource = m_resources.current(frameIdx);
        if (m_gpuMeshes.empty())
            return;

        // pass 1: assign offsets, measure total
        uint32_t cursor = 0;
        for (auto &info : m_gpuMeshes)
        {

            const auto *mesh = m_assetManager->getAsset(info.meshHandle);
            if (!mesh)
                continue;
            info.vertexOffset = cursor;
            cursor += static_cast<uint32_t>(mesh->vertices.size());
        }

        std::vector<geometry::Vertex> vertices(cursor);
        for (auto &info : m_gpuMeshes)
        {

            const auto *mesh = m_assetManager->getAsset(info.meshHandle);
            if (!mesh)
                continue;
            memcpy(vertices.data() + info.vertexOffset,
                   mesh->vertices.data(),
                   sizeof(geometry::Vertex) * mesh->vertices.size());
        }

        if (resource.vertexBuffer)
            m_device->destroy(resource.vertexBuffer->getHandle());
        rhi::BufferDesc desc;
        desc.initialData = vertices.data();
        desc.size = sizeof(geometry::Vertex) * cursor;
        desc.storage = rhi::BufferDesc::StorageMode::GPU;
        desc.usage = rhi::BufferDesc::Usage::Vertex;
        resource.vertexBuffer = m_device->resolve(m_device->create(desc));
    }

    void MeshManager::buildMegaIndexBuffer(uint32_t frameIdx)
    {
        auto &resource = m_resources.current(frameIdx);
        if (m_gpuMeshes.size() == 0)
            return;
        if (resource.indexBuffer)
            m_device->destroy(resource.indexBuffer->getHandle());

        uint32_t cursor = 0;

        for (auto &info : m_gpuMeshes)
        {
            auto mesh = m_assetManager->getAsset(info.meshHandle);

            for (int i = 0; i < MESH_LOD_COUT; i++)
            {
                info.meshLod[i].indexOffset = cursor;
                cursor += static_cast<uint32_t>(info.meshLod[i].indices.size());
            }
        }
        std::vector<uint32_t> indices(cursor);
        for (auto &info : m_gpuMeshes)
        {
            for (int i = 0; i < MESH_LOD_COUT; i++)
            {
                memcpy(indices.data() + info.meshLod[i].indexOffset, info.meshLod[i].indices.data(), sizeof(uint32_t) * info.meshLod[i].indices.size());
            }
        }

        rhi::BufferDesc indexDesc;
        indexDesc.initialData = indices.data();
        indexDesc.size = sizeof(uint32_t) * cursor;
        indexDesc.storage = rhi::BufferDesc::StorageMode::GPU;
        indexDesc.usage = rhi::BufferDesc::Usage::Index;

        resource.indexBuffer = m_device->resolve(m_device->create(indexDesc));
    }

    void MeshManager::buildMegaBuffers()
    {

        for (uint32_t i = 0; i < kMaxFramesInFlight; i++)
        {

            buildMegaVertexBuffer(i);
            buildMegaIndexBuffer(i);
            buildMeshDescriptorBuffer(i);
        }

        m_dirtyDescriptorBufferMask = 0;
    }

    MeshGpuInfo *MeshManager::getGPUMesh(const GPUMeshHandle &handle)
    {
        if (!handle.isValid() || handle.index >= m_gpuMeshes.size())
        {
            return nullptr;
        }

        return &m_gpuMeshes[handle.index];
    }

    MeshInstance *MeshManager::getMeshInstance(const MeshInstanceHandle handle)
    {

        return m_instances.get(handle);
    }
    const MeshInstance *MeshManager::getMeshInstance(const MeshInstanceHandle handle) const
    {

        return m_instances.get(handle);
    }

        void MeshManager::flusDirtyMeshInstances()
    {
        auto frameIdx = m_device->getCurrentFrameIndex();
        const uint8_t bit = 1 << frameIdx;

        if (m_dirtyDescriptorBufferMask & bit)
        {
            buildMegaIndexBuffer(frameIdx);
            buildMegaVertexBuffer(frameIdx);
            buildMeshDescriptorBuffer(frameIdx);
            m_dirtyDescriptorBufferMask &= ~bit;
        }
    }

    void MeshManager::buildMeshDescriptorBuffer(uint32_t frameIdx)
    {
        auto &resource = m_resources.current(frameIdx);
        const size_t needed = m_gpuMeshes.size();

        if (!resource.descriptorBuffer || needed > resource.meshCapacity)
        {
            m_device->waitIdle();
            if (resource.descriptorBuffer)
                m_device->destroy(resource.descriptorBuffer->getHandle());

            if (needed > resource.meshCapacity)
                resource.meshCapacity = std::max(needed * 2, size_t(1024));

            rhi::BufferDesc desc;
            desc.size = sizeof(MeshDescriptor) * resource.meshCapacity;
            desc.storage = rhi::BufferDesc::StorageMode::Dynamic;
            desc.usage = rhi::BufferDesc::Usage::Storage;
            resource.descriptorBuffer = m_device->resolve(m_device->create(desc));
        }

        std::vector<MeshDescriptor> descriptors;
        descriptors.reserve(resource.meshCapacity);
        for (auto &meshInfo : m_gpuMeshes)
        {
            auto mesh = m_assetManager->getAsset(meshInfo.meshHandle);
            assert(mesh != nullptr);
            MeshDescriptor descriptor{};
            descriptor.indexOffset = meshInfo.meshLod[MESH_LOD_COUT - 1].indexOffset;
            // descriptor.indexCount = static_cast<uint32_t>(meshInfo.mesh.indices.size());
            descriptor.vertexOffset = meshInfo.vertexOffset;
            descriptor.aabbMax = mesh->aabbMax;
            descriptor.aabbMin = mesh->aabbMin;
            descriptor.boundingSphereRadius = mesh->boundingSphereRadius;

            for (int i = 0; i < MESH_LOD_COUT; i++)
            {
                MeshLODDescriptor lodDescriptor{};
                lodDescriptor.indexCount = static_cast<uint32_t>(meshInfo.meshLod[i].indices.size());
                lodDescriptor.indexOffset = static_cast<uint32_t>(meshInfo.meshLod[i].indexOffset);
                lodDescriptor.screenThreshold = meshInfo.meshLod[i].screenThreshold;

                descriptor.lod[i] = std::move(lodDescriptor);
            }

            descriptors.push_back(std::move(descriptor));
        }

        resource.descriptorBuffer->upload(descriptors.data(),
                                          sizeof(MeshDescriptor) * resource.meshCapacity, 0);
    };

    void MeshManager::reclaimInstance(const MeshInstanceHandle &handle)
    {
        m_instances.reclaim(handle);
    };
    void MeshManager::deactivateMeshInstance(const MeshInstanceHandle &handle)
    {
        m_instances.deactivate(handle);
    };
    void MeshManager::destroy(const MeshInstanceHandle &handle)
    {
        m_instances.free(handle);
    };
    bool MeshManager::reactivateMeshInstance(MeshInstanceHandle &handle, MeshInstance &instance)
    {
        MeshInstance copied = instance;
        bool ok = m_instances.reactivate(handle, std::move(copied));

        return ok;
    }

    void MeshManager::clear()
    {
        m_gpuMeshes.clear();
        m_assetHandleToGPUHandle.clear();
        m_instances.clear();
    };

} // namespace nitro::renderer
