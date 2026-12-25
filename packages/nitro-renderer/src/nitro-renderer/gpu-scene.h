#pragma once
#include "nitro-frame/resources/resource-types.h"
#include "nitro-frame/resources/resource-manager.h"
#include "nitro-renderer/scene-snapshot.h"
#include <glm/glm.hpp>
#include <cstdint>
namespace nitro::renderer
{
    static constexpr uint32_t INVALID_RESOURCE_INDEX = 0xFFFFFFFFu;

    // Shader types in scene-types.glsl
    struct alignas(16) GPUMeshInstance
    {
        uint32_t meshId = INVALID_RESOURCE_INDEX;
        uint32_t materialId = INVALID_RESOURCE_INDEX;
        uint32_t _pad0[2] = {0, 0};
        glm::mat4 modelTransform = glm::mat4(1.0f);
        glm::mat4 normalTransform = glm::mat4(1.0f);
    };

    static_assert(sizeof(GPUMeshInstance) == 144);

    struct GPUScene
    {
        static constexpr size_t kDefaultCapacity = 1024;

        frame::PhysicalBufferHandle instances;
        size_t meshInstanceCapacity = kDefaultCapacity;
        uint32_t instanceCount = 0;

        frame::PhysicalBufferHandle pointLights;
        size_t pointLightCapacity = kDefaultCapacity;

        void upload(frame::ResourceManager &resources, const SceneSnapshot &snapshot,
                    const frame::ResourceFrameInfo &info);
    };

} // namespace nitro::renderer
