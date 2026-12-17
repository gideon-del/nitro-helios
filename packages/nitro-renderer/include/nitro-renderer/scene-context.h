#pragma once
#include "nitro-renderer/scene-request.h"
#include "nitro-renderer/shader-locator.h"
#include "nitro-rhi/pipeline-cache.h"
#include "nitro-rhi/descriptor-layout-cache.h"
#include "nitro-frame/graph/render-graph.h"
#include <span>

namespace nitro::renderer
{

        struct SceneContext
    {
        frame::RenderGraphBuilder &builder;
        rhi::PipelineCache &pipelines;
        rhi::DescriptorLayoutCache &layouts;
        const SceneRequest &request;
        const ShaderLocator &shaders;
        const rhi::DefaultSamplers &samplers;
    };
} // namespace nitro::renderer
