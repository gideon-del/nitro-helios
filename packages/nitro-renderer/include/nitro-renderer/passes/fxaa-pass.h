#pragma once
#include "nitro-renderer/render-context.h"

namespace nitro::renderer
{

    frame::LogicalTextureHandle addFXAAPass(RenderContext &ctx, const frame::LogicalTextureHandle input, const frame::LogicalTextureHandle output);
} // namespace nitro::renderer
