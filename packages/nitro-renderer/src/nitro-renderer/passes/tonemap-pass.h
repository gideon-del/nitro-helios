#pragma once
#include "nitro-renderer/render-context.h"

namespace nitro::renderer
{
    struct TonemapOutputs
    {
        frame::LogicalTextureHandle output;
    };

    struct TonemapInput
    {
        frame::LogicalTextureHandle sceneColor;
        frame::LogicalTextureHandle bloomTex;
        frame::LogicalTextureHandle exposureTex;
    };
    TonemapOutputs addTonemapPass(RenderContext &ctx, const TonemapInput input, const frame::LogicalTextureHandle outputTex);
} // namespace nitro::renderer
