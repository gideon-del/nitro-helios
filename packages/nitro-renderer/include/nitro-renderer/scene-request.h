#pragma once
#include "nitro-renderer/particles/particle-type.h"
#include <span>

namespace nitro::renderer
{

    struct SceneRequest
    {
        std::span<const ParticleEmitter> emitters;
        float deltaTime = 0.1f;
        bool resetParticles = false;
    };

} // namespace nitro::renderer
