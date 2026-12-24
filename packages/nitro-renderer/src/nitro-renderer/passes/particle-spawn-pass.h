#pragma once
#include "nitro-renderer/particles/particle-resources.h"
#include "nitro-renderer/scene-context.h"

namespace nitro::renderer
{
    void addParticleSpawnPass(SceneContext &ctx, const ParticleResources &res, uint32_t simStep);
} // namespace nitro::renderer
