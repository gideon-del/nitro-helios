#pragma once
#include "nitro-renderer/passes/mesh-compact-pass.h"
#include "nitro-renderer/render-context.h"

namespace nitro::renderer
{
    struct HiZBuildOutput
    {
        HiZInput hiz;
    };

    HiZBuildOutput addHiZBuildPass(RenderContext &ctx, frame::LogicalTextureHandle depth, const HiZInput &hiz);
} // namespace nitro::renderer
