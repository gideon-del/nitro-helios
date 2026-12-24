#pragma once
#include "nitro-renderer/particles/particle-resources.h"
#include "nitro-renderer/scene-context.h"

namespace nitro::renderer
{
    void addParticleResetPass(SceneContext &ctx, const ParticleResources &res, uint32_t capacity);
} // namespace nitro::renderer
