#pragma once
#include "nitro-renderer/render-context.h"

namespace nitro::renderer
{
    struct TileLightCullOutput
    {
        frame::LogicalBufferHandle count;
        frame::LogicalBufferHandle indices;
        uint32_t numTilesX;
    };

    TileLightCullOutput addTileLightCullPass(RenderContext &ctx, frame::LogicalTextureHandle depth);
} // namespace nitro::renderer
