#pragma once
#include "nitro-renderer/extension-pass.h"
#include "nitro-studio/shader-locator.h"

namespace nitro::studio
{
    struct BrushRingParams
    {
        glm::vec4 color{1.0f};
        glm::vec2 mouse;
        float radius = 1.0f;
        float width = 1.0f;
    };

    frame::LogicalTextureHandle addBrushRingPass(const renderer::ExtensionPassContext &ctx,
                                                 const ShaderLocator &shaders,
                                                 const BrushRingParams &params);
} // namespace nitro::studio
