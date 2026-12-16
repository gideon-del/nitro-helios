#pragma once
#include <nitro-rhi/rhi.h>
#include <nitro-renderer/scene/scene.h>
#include <nitro-renderer/legacy/per-frame.h>
#include <nitro-renderer/legacy/render-graph.h>
#include <glm/glm.hpp>
#include "shadow-pass.h"

namespace nitro::renderer
{
    struct LightView
    {
        glm::mat4 lightViewProj[4];
    };

    struct CascadeShadowContext
    {
        glm::mat4 cameraView;
        glm::mat4 lightView;
        float cameraFar;
        float cameraNear;
        float fov;
        float aspect;
        float lambda = 0.75f;
    };

    struct CascadeShadowMapResource
    {
        rhi::RHIBuffer *uniformBuffer;
        rhi::RHIDescriptorSet *descriptorSet;
        rhi::RHIBuffer *lastMeshInstanceBuffer = nullptr;
    };
    class CascadeShadowMapPass
    {
    public:
        CascadeShadowMapPass(std::shared_ptr<rhi::RHIDevice> device, std::string shaderDir, bool isMetal);

        ~CascadeShadowMapPass();

        void execute(rhi::RHICommandBuffer *cmd, Scene &scene, CascadeShadowContext ctx, rhi::RHIBuffer *drawCommandsBuffer, rhi::RHIBuffer *drawCountBuffer);
        void bindResources(const RGResources &resources, const std::vector<RGTextureID> textures);
        glm::mat4 lightViewProj[4];
        glm::vec4 cascadeSplit;
        static constexpr uint32_t CASCADE_COUNT = 4;

    private:
        std::shared_ptr<rhi::RHIDevice> m_device;
        std::vector<ShadowPass> m_shadowPasses;
        rhi::RHIPipeline *m_pipeline;
        rhi::RHIDescriptorLayoutHandle m_descriptorLayout;
        PerFrame<CascadeShadowMapResource> m_resources;

        bool isSceneBuffersStale(Scene &scene, CascadeShadowMapResource &resource);
        void bindSceneBuffers(Scene &scene, CascadeShadowMapResource &resource);
    };
} // namespace nitro::renderer
