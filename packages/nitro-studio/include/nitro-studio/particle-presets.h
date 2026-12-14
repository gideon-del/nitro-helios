#pragma once
#include "nitro-renderer/particles/particle-type.h"

namespace nitro::studio
{

    struct EmitterPreset
    {
        const char *name;
        renderer::ParticleEmitter emitter;
    };

    inline std::vector<EmitterPreset> emitterPresets()
    {
        using namespace renderer;
        std::vector<EmitterPreset> p;

        ParticleEmitter snow{};
        snow.direction = {0, -1, 0};
        snow.spawnAreaExtent = {20, 0, 20};
        snow.spawnRate = 500;
        snow.initialSpeed = 0.3f;
        snow.speedVariance = 0.1f;
        snow.spreadDegrees = 30;
        snow.minLifetime = 8;
        snow.maxLifetime = 12;
        snow.gravity = {0, -0.8f, 0};
        snow.wind = {0.3f, 0, 0};
        snow.velocityRetention = 0.5f;
        snow.swayAmplitude = 0.15f;
        snow.swayFrequency = 0.5f;
        snow.startColor = {1, 1, 1, 0.4f};
        snow.endColor = {1, 1, 1, 0.0f};
        snow.startSize = snow.endSize = 0.045f;
        p.push_back({"Snow", snow});

        ParticleEmitter sparks{};
        sparks.spawnRate = 2000;
        sparks.initialSpeed = 4;
        sparks.speedVariance = 1.5f;
        sparks.spreadDegrees = 25;
        sparks.minLifetime = 0.6f;
        sparks.maxLifetime = 1.5f;
        sparks.gravity = {0, -9.8f, 0};
        sparks.velocityRetention = 0.975f;
        sparks.startColor = {4, 1.5f, 0.3f, 0.3f};
        sparks.endColor = {1, 0.2f, 0, 0};
        sparks.startSize = 0.03f;
        sparks.endSize = 0.01f;
        p.push_back({"Sparks", sparks});

        ParticleEmitter burst = sparks;
        burst.type = EmitterType::Burst;
        burst.burstCount = 300;
        burst.spreadDegrees = 60;
        p.push_back({"Spark burst", burst});

        ParticleEmitter embers{};
        embers.spawnRate = 15;
        embers.initialSpeed = 0.2f;
        embers.spreadDegrees = 20;
        embers.spawnAreaExtent = {0.1f, 0, 0.1f};
        embers.minLifetime = 2;
        embers.maxLifetime = 4;
        embers.gravity = {0, 0.3f, 0};
        embers.velocityRetention = 0.6f;
        embers.swayAmplitude = 0.05f;
        embers.swayFrequency = 0.8f;
        embers.startColor = {3, 1.2f, 0.2f, 0.6f};
        embers.endColor = {0.8f, 0.1f, 0, 0};
        embers.startSize = 0.015f;
        embers.endSize = 0.005f;
        p.push_back({"Embers", embers});

        return p;
    }
} // namespace nitro::studio
