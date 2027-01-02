#pragma once
#include "nitro-renderer/shader-locator.h"
#include "nitro-rhi/pipeline-cache.h"
#include "nitro-rhi/descriptor-layout-cache.h"
#include "nitro-frame/graph/render-graph.h"
#include "nitro-renderer/scene-snapshot.h"
#include <span>

namespace nitro::renderer
{

    struct SceneContext
    {
        frame::RenderGraphBuilder &builder;
        rhi::PipelineCache &pipelines;
        rhi::DescriptorLayoutCache &layouts;
        const SceneSnapshot &snapshot;
        const ShaderLocator &shaders;
        const rhi::DefaultSamplers &samplers;
        float deltaTime = 0.0f;
        float simulatedDeltaTime = 0.0f;
        double time = 0.0f;
    };
} // namespace nitro::renderer
