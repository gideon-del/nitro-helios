#pragma once
#include "nitro-renderer/passes/gbuffer-pass.h"
#include "nitro-renderer/render-context.h"

namespace nitro::renderer
{
    struct AmbientOcclusionOutput
    {
        frame::LogicalTextureHandle output;
    };

    AmbientOcclusionOutput addAmbientOcclusionPass(RenderContext &ctx, const GBufferOutputs &gBuf);
} // namespace nitro::renderer
