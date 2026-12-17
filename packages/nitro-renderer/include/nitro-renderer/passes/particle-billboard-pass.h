#pragma once
#include "nitro-renderer/render-context.h"
#include "nitro-renderer/particles/particle-resources.h"

namespace nitro::renderer
{
    struct ParticleBillboardInput
    {
        frame::LogicalTextureHandle depth;
        frame::LogicalTextureHandle scene;
    };

    void addParticleBillboardPass(RenderContext &ctx, ParticleBillboardInput input);
} // namespace nitro::renderer
