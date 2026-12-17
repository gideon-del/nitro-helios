#pragma once
#include "nitro-renderer/particles/particle-type.h"
#include "nitro-frame/resources/resource-types.h"
namespace nitro::renderer
{

    struct EmitterGPU
    {
        glm::vec4 position{0.0f, 0.0f, 0.0f, 1.0f}, direction{0, 1, 0, 0}, startColor{1.0f}, endColor{1.0f};
        glm::vec4 gravity{0.0f, -9.8f, 0.0f, 0.0f}, wind{0.0f}, spawnAreaExtent{0.0f};

        float startSize = 1.0f, endSize = 1.0f, initialSpeed = 1, speedVariance = 0;
        float cosSpread = 1, minLifetime = 1, maxLifetime = 2, velocityRetention = 1;
        float swayAmplitude = 0, swayFrequency = 0.0;
        uint32_t spawnCount = 0;
        uint32_t renderMode = 0;
        float stretchFactor = 0.02f;
        float softDistance = 0.0f;
        float _pads[2];
    };

    static_assert(sizeof(EmitterGPU) == 176);

    struct EmitterRuntime
    {
        float carry = 0;
        uint32_t lastTrigger = 0;
    };

    struct Particle
    {
        glm::vec3 position;
        float age;
        glm::vec3 velocity;
        float lifetime;
        uint32_t emitterId;
        uint32_t seed;
        float _pad[2];
    };
    static_assert(sizeof(Particle) == 48);

    struct ParticleCounters
    {
        uint32_t aliveCountIn;
        uint32_t aliveCountOut;
        uint32_t deadCount;
        uint32_t _pads;
    };

    static_assert(sizeof(ParticleCounters) == 16);

    struct ParticleResources
    {
        frame::LogicalBufferHandle particles;
        frame::LogicalBufferHandle deadList;
        frame::TemporalLogicalBuffer aliveList;
        frame::LogicalBufferHandle counters;
        frame::LogicalBufferHandle counterReadback;
        frame::LogicalBufferHandle emitters;
        frame::LogicalBufferHandle drawArgs;
    };

} // namespace nitro::renderer
