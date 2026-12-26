#pragma once
#include <glm/glm.hpp>
#include "nitro-rhi/pipeline-cache.h"
#include "nitro-rhi/descriptor-layout-cache.h"
#include "nitro-frame/graph/render-graph.h"
#include "nitro-frame/view/render-view.h"
#include <span>
#include "nitro-renderer/shader-locator.h"
#include "nitro-renderer/renderer-defaults.h"
#include "nitro-renderer/particles/particle-resources.h"
#include "nitro-renderer/render-request.h"
namespace nitro::renderer
{

    struct SceneGraphDefaults
    {
        frame::LogicalTextureHandle black;
        frame::LogicalTextureHandle white;
        frame::LogicalTextureHandle flatNormal;
        frame::LogicalTextureHandle hiZ;
        frame::LogicalTextureHandle ssaoNoise;

        frame::LogicalBufferHandle ssaoKernel;
        uint32_t ssaoKernelCount = 16;
    };
    struct SceneGraphResources
    {
        frame::LogicalBufferHandle vertices;
        frame::LogicalBufferHandle indices;
        frame::LogicalBufferHandle meshes;
        frame::LogicalBufferHandle instances;
        uint32_t meshInstanceCount = 0;

        frame::LogicalBufferHandle materials;
        rhi::RHIDescriptorLayoutHandle materialTextureLayout;
        rhi::RHIDescriptorSet *materialTextureSet = nullptr;

        frame::LogicalBufferHandle lights;
        uint32_t lightCount = 0;

        frame::LogicalTextureHandle environment;
        frame::LogicalTextureHandle irradiance;
        frame::LogicalTextureHandle prefilter;
        frame::LogicalTextureHandle brdfLUT;
        uint32_t prefilterMipCount = 2;
        bool environmentValid = false;

        SceneGraphDefaults defaults;
        ParticleResources particle;
    };

    struct RenderContext
    {
        frame::RenderGraphBuilder &builder;
        const frame::RenderView &view;
        const RenderRequest &request;
        rhi::PipelineCache &pipelines;
        rhi::DescriptorLayoutCache &layouts;
        const ShaderLocator &shaders;
        const SceneGraphResources &scene;
        const rhi::DefaultSamplers &samplers;
        float deltaTime = 0.0f;
        double time = 0.0;
    };

} // namespace nitro::renderer
