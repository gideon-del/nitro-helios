#include "nitro-studio/scene/light-manager.h"
#include "nitro-rhi/rhi-constants.h"

namespace nitro::studio
{
    LightManager::LightManager(std::shared_ptr<EntityStore> entityStore)
        : m_entityStore(std::move(entityStore))
    {
    }

    LightManager::~LightManager()
    {
        m_pool.clear();
    }

    PointLightHandle LightManager::addPointLight(float radius, float intensity)
    {
        PointLight light;
        light.color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);

        light.intensity = intensity;
        light.radius = radius;

        auto handle = m_pool.emplace(std::move(light));

        return handle;
    };
    PointLightHandle LightManager::addPointLight(PointLight light)
    {
        auto handle = m_pool.emplace(std::move(light));
        return handle;
    };

    PointLight *LightManager::getPointLight(const PointLightHandle &handle)
    {
        return m_pool.get(handle);
    }
    const PointLight *LightManager::getPointLight(const PointLightHandle &handle) const
    {
        return m_pool.get(handle);
    }

    void LightManager::reclaimSlot(const PointLightHandle &handle)
    {
        m_pool.reclaim(handle);
    }

    void LightManager::deactivateSlot(const PointLightHandle &handle)
    {
        m_pool.deactivate(handle);
    }

    void LightManager::destroy(const PointLightHandle handle)
    {
        m_pool.free(handle);
    }

    bool LightManager::reactivateSlot(const PointLightHandle &handle, PointLight light)
    {
        auto ok = m_pool.reactivate(handle, std::move(light));

        return ok;
    }

    void LightManager::clear()
    {
        m_pool.clear();
    };

} // namespace nitro::studio
