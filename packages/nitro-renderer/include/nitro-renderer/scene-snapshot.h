#pragma once
#include <glm/glm.hpp>
#include <span>
#include "nitro-renderer/handles.h"
#include "nitro-renderer/particles/particle-type.h"
namespace nitro::renderer
{

    struct InstanceData
    {
        GPUMeshHandle mesh;
        GPUMaterialHandle material{};
        glm::mat4 modelTransform = glm::mat4(1.0f);
    };

    struct PointLightData
    {
        glm::vec4 position{glm::vec3{0.0f}, 1.0f};
        glm::vec4 color{1.0f};
        float radius = 1.0f;
        float intensity = 2.0f;
    };

    struct SceneSnapshot
    {
        std::span<const InstanceData> instances;
        uint64_t meshInstanceVersion = 1;

        std::span<const PointLightData> pointLights;
        uint64_t pointLightVersion = 1;

        std::span<const ParticleEmitter> emitters;
        bool resetParticles = false;
    };
} // namespace nitro::renderer
