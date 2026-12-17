#pragma once
#include "nitro-renderer/particles/particle-resources.h"
#include "nitro-renderer/scene-context.h"

namespace nitro::renderer
{
    void addParticleUpdatePass(SceneContext &ctx, const ParticleResources &res, uint32_t capacity, std::span<const EmitterGPU> emitters, float simDt);
} // namespace nitro::renderer
