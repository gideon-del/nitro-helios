#pragma once
#include "handles.h"
#include "entity-store.h"
#include "nitro-core/types/pool.h"
namespace nitro::studio
{

    class LightManager
    {
    public:
        LightManager(std::shared_ptr<EntityStore> entityStore);
        ~LightManager();

        PointLightHandle addPointLight(float radius, float intensity);
        PointLightHandle addPointLight(PointLight light);
        PointLight *getPointLight(const PointLightHandle &handle);
        const PointLight *getPointLight(const PointLightHandle &handle) const;
        void reclaimSlot(const PointLightHandle &handle);
        void deactivateSlot(const PointLightHandle &handle);
        bool reactivateSlot(const PointLightHandle &handle, PointLight light);
        void clear();
        void destroy(const PointLightHandle handle);

        uint32_t pointLightCount() const { return m_pool.size(); };
        size_t inactiveCount() const { return m_pool.inactiveCount(); }

    private:
        ResourcePool<PointLight> m_pool;
        std::shared_ptr<EntityStore> m_entityStore;
    };
} // namespace nitro::studio
