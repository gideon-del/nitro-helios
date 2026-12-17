#pragma once
#include "nitro-renderer/passes/depth-prepass.h"
#include "nitro-renderer/render-context.h"

namespace nitro::renderer
{
    struct DebugViewOutput
    {
        frame::LogicalTextureHandle output;
    };
    enum class GBufferView : uint32_t
    {
        Depth,
        Albedo,
        Normal,
        Material,
        Emissive,
        WorldPosition,
        Scalar,
        HiZ,
        Lit
    };
    DebugViewOutput addDebugViewPass(RenderContext &ctx, frame::LogicalTextureHandle source, GBufferView view, float mip = 0.0f, uint32_t maxMip = 0);

} // namespace nitro::renderer
