#pragma once
#include <nitro-geometry/mesh.h>
#include <nitro-geometry/mesh-transformation.h>
#include <nitro-rhi/rhi.h>
#include <glm/glm.hpp>
#include "spatial-grid-coord.h"
#include "handles.h"
#include "nitro-core/types/pool.h"
#include "nitro-assets/manager.h"
#include "entity-store.h"
#include "nitro-rhi/rhi-constants.h"
#include "nitro-renderer/scene-renderer.h"

namespace nitro::studio
{

    using namespace nitro::assets;

    class MeshManager
    {
    public:
        MeshManager(std::shared_ptr<EntityStore> entityStore);
        ~MeshManager();

        MeshInstanceHandle addMeshInstances(MeshInstance &instance);
        void reclaimInstance(const MeshInstanceHandle &handle);
        void deactivateMeshInstance(const MeshInstanceHandle &handle);
        void destroy(const MeshInstanceHandle &handle);
        bool reactivateMeshInstance(MeshInstanceHandle &handle, MeshInstance &instance);

        uint32_t instanceCount() { return static_cast<uint32_t>(m_instances.size()); }

        MeshInstance *getMeshInstance(const MeshInstanceHandle handle);
        const MeshInstance *getMeshInstance(const MeshInstanceHandle handle) const;

        size_t poolCapacity() const { return m_instances.size(); }
        void clear();
        size_t inactiveCount() const { return m_instances.inactiveCount(); }

    private:
        ResourcePool<MeshInstance> m_instances;
        std::shared_ptr<EntityStore> m_entityStore;
    };
} // namespace nitro::studio
