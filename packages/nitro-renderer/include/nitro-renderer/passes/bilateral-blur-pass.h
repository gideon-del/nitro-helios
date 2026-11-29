#pragma once
#include "nitro-renderer/render-context.h"

namespace nitro::renderer
{
    struct BilateralBlurParams
    {
        frame::LogicalTextureHandle source;
        int radius = 2;
        float depthSigma = 0.08f;
        std::string_view name;
    };

    struct BilateralBlurOutputs
    {
        frame::LogicalTextureHandle output;
    };
    BilateralBlurOutputs addBilateralBlurPass(RenderContext &ctx, const BilateralBlurParams &params);
} // namespace nitro::renderer
