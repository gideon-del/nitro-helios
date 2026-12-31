#pragma once
#include "mesh-manager.h"
#include <vector>
#include "spatial-grid.h"
#include "nitro-geometry/ray.h"
#include "nitro-geometry/aabb.h"
#include "nitro-assets/manager.h"
#include "nitro-studio/cache/gpu-resource-cache.h"
#include "entity-store.h"
#include "light-manager.h"
#include <filesystem>
#include "nitro-studio/assets/render-assets.h"

namespace nitro::studio
{

    namespace DebugColor
    {
        constexpr glm::vec3 Ray{1.00f, 0.90f, 0.10f};
        constexpr glm::vec3 Tested{0.35f, 0.35f, 0.38f};
        constexpr glm::vec3 Hit{1.00f, 0.45f, 0.05f};
        constexpr glm::vec3 Best{0.10f, 1.00f, 0.30f};
        constexpr glm::vec3 Selected{0.10f, 0.85f, 1.00f};
    }
    struct PickDebug
    {
        geometry::Ray ray;
        std::vector<EntityHandle> tested;
        std::vector<EntityHandle> hit;
        OptionalEntityHandle best;
    };

    enum class LoadResult
    {
        Unchanged,
        Loaded,
        Failed
    };
    struct Scene
    {

        Scene(RenderAssets &renderAssets, std::shared_ptr<MeshManager> meshManager, std::shared_ptr<assets::AssetManager> assetManager, std::shared_ptr<EntityStore> entityStore, std::shared_ptr<LightManager> lightManager)
            : meshManager(meshManager),
              m_renderAssets(renderAssets),
              m_assetManager(std::move(assetManager)),
              m_entityStore(std::move(entityStore)),
              m_lightManager(std::move(lightManager))

        {
        }

        ~Scene() = default;

        uint32_t meshCount() const { return m_meshInstanceCount; }

        SpatialGrid &spatialGrid()
        {
            return m_grid;
        }

        const PickDebug &lastPick() const { return m_lastPick; }

        void setSelectedEntity(const OptionalEntityHandle &handle)
        {
            m_selectedEntity = handle;
        }

        const EntityStore &entities() const { return *m_entityStore; }
        const LightManager &lights() const { return *m_lightManager; }
        const MeshManager &meshes() const { return *meshManager; }

        std::shared_ptr<assets::AssetManager> assetManager() { return m_assetManager; }
        std::shared_ptr<EntityStore> entityStore() { return m_entityStore; }
        std::shared_ptr<LightManager> lightManager() { return m_lightManager; }

        uint32_t lightCount() const { return m_lightCount; }
        const OptionalEntityHandle &selectedEntity() const { return m_selectedEntity; }
        geometry::AABB loadGltfScene(std::string filePath);

        void updateEntity(const EntityHandle &handle);
        void reclaimEntitySlot(const EntityHandle &handle);
        void reactivateEntitySlot(EntityHandle &handle, Entity entity, std::optional<MeshInstance> meshInstance, std::optional<PointLight> pointLight);
        void deactivateEntitySlot(const EntityHandle &handle);
        void destroyEntity(const EntityHandle handle);

        OptionalEntityHandle pickEntity(const geometry::Ray &ray);
        void clear();
        bool serialize(const std::filesystem::path &filepath);
        LoadResult load(const std::filesystem::path &filepath);

        std::shared_ptr<MeshManager> meshManager;
        // std::shared_ptr<MaterialManager> materialManager;

        EntityHandle addMeshEntity(renderer::GPUMeshHandle mesh, renderer::GPUMaterialHandle material, const geometry::MeshTransformation &xf, std::string name);
        EntityHandle addMeshEntity(EntityID &id, renderer::GPUMeshHandle mesh, renderer::GPUMaterialHandle material, const geometry::MeshTransformation &xf, std::string name);
        EntityHandle addPointLightEntity(float radius, float intensity, glm::vec3 color);
        EntityHandle addPointLightEntity(EntityID &id, float radius, float intensity, glm::vec3 color);

        void attachEntity(const EntityHandle handle, std::optional<MeshInstance> meshInstance, std::optional<PointLight> pointLight);
        void clearPointLights();
        uint64_t meshInstanceVersion() const { return m_instanceVersion; }
        uint64_t lightVersion() const { return m_lightVersion; }
        static constexpr uint32_t s_MAX_DRAW_COMMANDS = 100000;
        static constexpr uint32_t s_VERSION = 2;

    private:
        RenderAssets &m_renderAssets;
        SpatialGrid m_grid;
        OptionalEntityHandle m_selectedEntity;
        PickDebug m_lastPick;
        std::shared_ptr<assets::AssetManager> m_assetManager;
        std::shared_ptr<EntityStore> m_entityStore;
        uint32_t m_meshInstanceCount = 0;
        uint32_t m_lightCount = 0;
        std::shared_ptr<LightManager> m_lightManager;
        uint64_t m_instanceVersion = 1;
        uint64_t m_lightVersion = 1;

        void markInstancesChanged() { m_instanceVersion++; }
        void markLightsChanged() { m_lightVersion++; }

        void calculateMeshInstanceAABB(Entity &entity);
        void calculatePointLightAABB(Entity &entity);
        std::optional<MeshInstance> readMeshInstance(const json &entityJSON);
    };
} // namespace nitro::studio
