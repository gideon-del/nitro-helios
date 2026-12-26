#pragma once
#include "nitro-frame/resources/resource-types.h"
#include "nitro-frame/resources/resource-manager.h"
#include "nitro-renderer/scene-snapshot.h"
#include "nitro-renderer/mesh-store.h"
#include <glm/glm.hpp>
#include <cstdint>
#include <bitset>
#include "nitro-renderer/constants.h"
#include "nitro-renderer/material-store.h"
namespace nitro::renderer
{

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

    struct GPUPointLight
    {
        glm::vec4 position{5.0f, 5.0f, 5.0f, 1.0f};
        glm::vec4 color{1.0f, 0.0f, 1.0f, 1.0f};
        float radius = 200.0f;
        float intensity = 1.0f;
        float pad[2];
    };

    static_assert(sizeof(GPUPointLight) == 48);

    struct GPUScene
    {
        static constexpr size_t kDefaultCapacity = 1024;

        frame::PhysicalBufferHandle instances;
        size_t meshInstanceCapacity = kDefaultCapacity;
        uint32_t instanceCount = 0;

        frame::PhysicalBufferHandle pointLights;
        size_t pointLightCapacity = kDefaultCapacity;
        uint32_t pointLightCount = 0;

        void upload(frame::ResourceManager &resources, const SceneSnapshot &snapshot,
                    const frame::ResourceFrameInfo &info, const MeshStore &meshStore, const MaterialStore &materialStore);

    private:
        struct UploadState
        {
            uint64_t version = 0;
            std::bitset<rhi::kMaxFramesInFlight> dirty;
        };
        UploadState m_meshInstance;
        UploadState m_pointLight;
        uint64_t m_meshVersion = 0;
        uint64_t m_materialVersion = 0;
    };

} // namespace nitro::renderer
