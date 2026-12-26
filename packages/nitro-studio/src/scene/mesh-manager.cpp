#include "nitro-studio/scene/mesh-manager.h"
#include "nitro-rhi/rhi-constants.h"

namespace nitro::studio
{

    MeshManager::MeshManager(std::shared_ptr<EntityStore> entityStore)
        : m_entityStore(std::move(entityStore))

    {

    };
    MeshManager::~MeshManager() = default;

    MeshInstanceHandle MeshManager::addMeshInstances(MeshInstance &instance)
    {

        m_entityStore->get(instance.entity);

        return m_instances.emplace(std::move(instance));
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

        m_instances.clear();
    };

} // namespace nitro::studio
