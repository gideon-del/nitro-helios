#include "nitro-studio/scene/mesh-manager.h"
#include "nitro-rhi/rhi-constants.h"

namespace nitro::studio
{

    MeshManager::MeshManager(std::shared_ptr<assets::AssetManager> assetManager, std::shared_ptr<EntityStore> entityStore, renderer::SceneRenderer &renderer)
        : m_renderer(renderer),
          m_assetManager(std::move(assetManager)),
          m_entityStore(std::move(entityStore))

    {

    };
    MeshManager::~MeshManager() = default;

    renderer::GPUMeshHandle MeshManager::addMesh(geometry::Mesh mesh)
    {
        auto handle = m_assetManager->registerMesh(std::make_unique<Mesh>(mesh));
        return addMeshFromAsset(handle);
    }

    renderer::GPUMeshHandle MeshManager::addMeshFromAsset(MeshAssetHandle assetHandle)
    {
        if (auto it = m_assetHandleToGPUHandle.find(assetHandle); it != m_assetHandleToGPUHandle.end())
        {
            return it->second;
        }
        auto mesh = m_assetManager->getAsset(assetHandle);
        if (!mesh)
            return {};

        renderer::MeshDesc desc;
        desc.vertices = mesh->vertices;
        desc.indices = mesh->indices;

        auto handle = m_renderer.createMesh(desc);
        if (!handle.isValid())
            return handle;
        m_assetHandleToGPUHandle[assetHandle] = handle;
        m_gpuToAsset[handle] = assetHandle;

        return handle;
    }

    MeshInstanceHandle MeshManager::addMeshInstances(MeshInstance &instance)
    {

        m_entityStore->get(instance.entity);

        return m_instances.emplace(std::move(instance));
    }

    std::optional<MeshAssetHandle> MeshManager::assetOf(renderer::GPUMeshHandle handle) const
    {
        auto it = m_gpuToAsset.find(handle);
        return it != m_gpuToAsset.end() ? std::optional{it->second} : std::nullopt;
    }

    MeshInstance *MeshManager::getMeshInstance(const MeshInstanceHandle handle)
    {

        return m_instances.get(handle);
    }
    const MeshInstance *MeshManager::getMeshInstance(const MeshInstanceHandle handle) const
    {

        return m_instances.get(handle);
    }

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

        m_assetHandleToGPUHandle.clear();

        for (auto &[handle, assetHandle] : m_gpuToAsset)
            m_renderer.destroyMesh(handle);
        m_gpuToAsset.clear();
        m_instances.clear();
    };

} // namespace nitro::studio
