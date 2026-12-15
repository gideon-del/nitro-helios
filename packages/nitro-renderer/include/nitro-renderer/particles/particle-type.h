#pragma once
#include <glm/glm.hpp>
#include <cstdint>
namespace nitro::renderer
{
    enum class EmitterType : uint32_t
    {
        Continuous = 0,
        Burst
    };
    enum class ParticleRenderMode : uint32_t
    {
        Billboard = 0,
        VelocityStretched
    };

    struct ParticleEmitter
    {

        glm::vec3 position{0.0f}, direction{0, 1, 0}, spawnAreaExtent{0.0f};
        glm::vec4 startColor{1.0f}, endColor{1.0f};
        glm::vec3 gravity{0.0f, -9.8f, 0.0f}, wind{0.0f};

        float startSize = 1, endSize = 1, initialSpeed = 1, speedVariance = 0;
        float spreadDegrees = 0, minLifetime = 1, maxLifetime = 2, velocityRetention = 1;
        float swayAmplitude = 0, swayFrequency = 0;
        EmitterType type = EmitterType::Continuous;

        float spawnRate = 0;
        uint32_t burstCount = 0;
        uint32_t burstTrigger = 1;
        ParticleRenderMode renderMode = ParticleRenderMode::Billboard;

        float intensity = 4.0f;
        float stretchFactor = 0.02f;
        float softDistance = 0.0f;
    };

} // namespace nitro::renderer
