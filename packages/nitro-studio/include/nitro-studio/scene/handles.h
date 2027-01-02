#pragma once
#include "nitro-core/core.h"
#include <optional>
#include <glm/glm.hpp>
#include "nitro-geometry/geometry.h"
#include "spatial-grid-coord.h"
#include "nitro-core/uuid.h"
#include "nitro-renderer/handles.h"
namespace nitro::studio
{

    struct Entity;

    struct MeshInstance
    {
        renderer::GPUMeshHandle mesh;
        renderer::GPUMaterialHandle material;
        Handle<Entity> entity;
        bool operator==(const MeshInstance &) const = default;
    };
    using MeshInstanceHandle = Handle<MeshInstance>;

    using MeshInstanceHandleHash = HandleHash<MeshInstance>;
    using OptionalMeshInstanceHandle = std::optional<MeshInstanceHandle>;

    struct PointLight
    {
        glm::vec4 color{1.0f, 0.0f, 1.0f, 1.0f};
        float radius = 20.0f;
        float intensity = 1.0f;
        Handle<Entity> entity;
        bool operator==(const PointLight &) const = default;
    };

    using PointLightHandle = Handle<PointLight>;
    using OptionalPointLightHandle = std::optional<PointLightHandle>;

    using EntityID = UUID;
    struct Entity
    {
        EntityID id;
        std::string name = "Entity";
        geometry::MeshTransformation transformation;
        glm::vec3 worldAABBMin{0.0f};
        glm::vec3 worldAABBMax{0.0f};
        std::vector<GridCellCoord> cells;
        OptionalMeshInstanceHandle meshInstance{};
        OptionalPointLightHandle pointLight{};
    };

    using EntityHandle = Handle<Entity>;
    using EntityHandleHash = HandleHash<Entity>;

    using OptionalEntityHandle = std::optional<EntityHandle>;

    struct EmitterTag
    {
    };

    using EmitterHandle = Handle<EmitterTag>;
    using EmitterHandleHash = HandleHash<EmitterTag>;
} // namespace nitro::studio
