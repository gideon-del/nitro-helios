#pragma once
#include "nitro-renderer/render-context.h"
#include "nitro-renderer/passes/gbuffer-pass.h"
#include "nitro-renderer/shadows/cascades.h"
#include "nitro-renderer/passes/bilateral-blur-pass.h"
#include "nitro-renderer/passes/tile-light-cull-pass.h"

namespace nitro::renderer
{
    struct LightingOutputs
    {
        frame::LogicalTextureHandle sceneColor;
    };
    LightingOutputs addDeferredLightingPass(RenderContext &ctx, const GBufferOutputs &gbuf, const ShadowCascadeOutput &shadow, const BilateralBlurOutputs &ssao, const TileLightCullOutput &tileLight);
} // namespace nitro::renderer
