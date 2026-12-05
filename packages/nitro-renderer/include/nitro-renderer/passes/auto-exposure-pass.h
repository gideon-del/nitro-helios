#pragma once
#include "nitro-renderer/render-context.h"

namespace nitro::renderer
{

    frame::LogicalTextureHandle addAutoExposurePass(RenderContext &ctx, frame::LogicalTextureHandle scene);
} // namespace nitro::renderer
