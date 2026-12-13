#pragma once
#include "nitro-renderer/particles/particle-resources.h"
#include "nitro-renderer/scene-context.h"

namespace nitro::renderer
{

    void addParticleFillPass(SceneContext &ctx, const ParticleResources &res);
} // namespace nitro::renderer
