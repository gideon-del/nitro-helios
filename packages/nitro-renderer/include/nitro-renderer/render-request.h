#pragma once

#include "nitro-rhi/rhi-buffer.h"
#include "nitro-rhi/rhi-texture.h"
#include "nitro-renderer/render-settings.h"
#include "nitro-rhi/rhi-descriptor-layout.h"
#include "nitro-rhi/rhi-descriptor-set.h"
#include "nitro-renderer/handles.h"
#include <glm/glm.hpp>
#include <span>
namespace nitro::renderer
{

    struct CameraData
    {
        glm::mat4 view{1.0f}, proj{1.0f}, viewProj{1.0f}, invViewProj{1.0f};
        glm::vec3 position{0.0f};
        float nearPlane = 0.1f, farPlane = 1000.0f;
        float fovY = 0.0f;
        float aspect = 1.0f;
    };

    struct DirectionalLight
    {
        glm::mat4 view{1.0f};
        glm::vec3 direction{0.0f, -1.0f, 0.0f};
        glm::vec3 color = glm::vec3(1.0f);
        float intensity = 1.0f;
    };

    struct ViewLighting
    {
        DirectionalLight sun;
        float environmentIntensity = 1.0f;
        glm::vec4 ambient{glm::vec3(1.0f), 1.0f};
        glm::vec4 sky{glm::vec3(0.0f), 1.0f};
        GPUEnvironmentHandle environment;
    };

    struct RenderRequest
    {
        CameraData camera{};
        CameraData prevCamera{};

        PipelineSettings pipelineSettings;
        PostSettings postSettings;
        ViewLighting lighting;
    };

} // namespace nitro::renderer
