#include "nitro-renderer/particles/particle-system.h"
#include "nitro-renderer/passes/particle-reset-pass.h"
#include "nitro-rhi/rhi-command-buffer.h"

#include <cmath>
#include <algorithm>
#include <bit>
namespace nitro::renderer
{
    EmitterGPU ParticleSystem::toGPU(const ParticleEmitter &e)
    {
        return EmitterGPU{
            .position = glm::vec4(e.position, 1.0f),
            .direction = glm::vec4(glm::length(e.direction) > 1e-6f ? glm::normalize(e.direction) : glm::vec3(0, 1, 0), 0.0f),
            .startColor = e.startColor,
            .endColor = e.endColor,
            .gravity = glm::vec4(e.gravity, 0.0f),
            .wind = glm::vec4(e.wind, 0.0f),
            .spawnAreaExtent = glm::vec4(e.spawnAreaExtent, 0.0f),
            .startSize = e.startSize,
            .endSize = e.endSize,
            .initialSpeed = e.initialSpeed,
            .speedVariance = e.speedVariance,
            .cosSpread = std::cos(glm::radians(e.spreadDegrees)),
            .minLifetime = e.minLifetime,
            .maxLifetime = e.maxLifetime,
            .velocityRetention = e.velocityRetention,
            .swayAmplitude = e.swayAmplitude,
            .swayFrequency = e.swayFrequency,
            .spawnCount = 0,
            .renderMode = static_cast<uint32_t>(e.renderMode)};
    }

    void ParticleSystem::update(std::span<const ParticleEmitter> emitters, float dt, bool reset)
    {

        bool countChanged = emitters.size() != m_emitterRuntimes.size();
        m_pendingReset |= reset || countChanged;
        m_simDt = std::min(dt, 0.1f);

        if (m_pendingReset)
        {
            m_emitterRuntimes.assign(emitters.size(), {});
        }
        m_emitters.clear();

        for (size_t i = 0; i < emitters.size(); i++)
        {
            auto &emitter = emitters[i];
            auto &runtime = m_emitterRuntimes[i];
            auto emitterGPU = toGPU(emitter);

            emitterGPU.spawnCount = spawnCount(runtime, emitter, m_simDt);

            m_emitters.push_back(emitterGPU);
        }

        m_emitterCapacity = std::max(m_emitterCapacity,
                                     std::max<uint32_t>(16, std::bit_ceil(uint32_t(m_emitters.size()))));
    }

    uint32_t ParticleSystem::spawnCount(EmitterRuntime &rt, const ParticleEmitter &emitter, float dt)
    {

        switch (emitter.type)
        {
        case EmitterType::Burst:
            if (rt.lastTrigger == emitter.burstTrigger)
                return 0;
            rt.lastTrigger = emitter.burstTrigger;
            return emitter.burstCount;

        case EmitterType::Continuous:
        {
            rt.carry += emitter.spawnRate * dt;
            uint32_t n = uint32_t(std::floor(rt.carry));
            rt.carry -= n;
            return n;
        }
        }
        return 0;
    }

    ParticleResources ParticleSystem::declareResources(frame::RenderGraphBuilder &b) const
    {
        ParticleResources resources;

        rhi::BufferDesc particleDesc;
        particleDesc.storage = rhi::BufferDesc::StorageMode::GPU;
        particleDesc.usage = rhi::BufferDesc::Usage::Storage;

        frame::GPUResourceOptions particleOptions;
        particleOptions.scope = frame::ResourceScope::Global;
        particleOptions.instanceType = frame::ResourceInstanceType::Single;
        particleOptions.lifetime = frame::ResourceLifetimeType::Persistent;

        resources.particles = b.createBuffer("Scene/Particles", particleDesc, frame::ResourceSize::bufferAbsolute(sizeof(Particle) * m_capacity), particleOptions);

        rhi::BufferDesc deadListDesc;
        deadListDesc.storage = rhi::BufferDesc::StorageMode::GPU;
        deadListDesc.usage = rhi::BufferDesc::Usage::Storage;

        frame::GPUResourceOptions deadListOptions;
        deadListOptions.scope = frame::ResourceScope::Global;
        deadListOptions.instanceType = frame::ResourceInstanceType::Single;
        deadListOptions.lifetime = frame::ResourceLifetimeType::Persistent;

        resources.deadList = b.createBuffer("Scene/DeadList", deadListDesc, frame::ResourceSize::bufferAbsolute(sizeof(uint32_t) * m_capacity), deadListOptions);

        rhi::BufferDesc aliveListDesc;
        aliveListDesc.storage = rhi::BufferDesc::StorageMode::GPU;
        aliveListDesc.usage = rhi::BufferDesc::Usage::Storage;

        frame::GPUResourceOptions aliveListOptions;
        aliveListOptions.scope = frame::ResourceScope::Global;
        aliveListOptions.instanceType = frame::ResourceInstanceType::Temporal;
        aliveListOptions.lifetime = frame::ResourceLifetimeType::Persistent;
        aliveListOptions.historyCount = 2;

        resources.aliveList = b.createTemporalBuffer("Scene/AliveList", aliveListDesc, frame::ResourceSize::bufferAbsolute(sizeof(uint32_t) * m_capacity), aliveListOptions);

        rhi::BufferDesc countersDesc;
        countersDesc.storage = rhi::BufferDesc::StorageMode::GPU;
        countersDesc.usage = rhi::BufferDesc::Usage::Storage;

        frame::GPUResourceOptions countersOptions;
        countersOptions.scope = frame::ResourceScope::Global;
        countersOptions.instanceType = frame::ResourceInstanceType::Single;
        countersOptions.lifetime = frame::ResourceLifetimeType::Persistent;

        resources.counters = b.createBuffer("Scene/ParticleCounters", countersDesc, frame::ResourceSize::bufferAbsolute(sizeof(ParticleCounters)), countersOptions);

        rhi::BufferDesc drawArgsDesc;
        drawArgsDesc.storage = rhi::BufferDesc::StorageMode::GPU;
        drawArgsDesc.usage = rhi::BufferDesc::Usage::Storage | rhi::BufferDesc::Usage::Indirect;

        frame::GPUResourceOptions drawArgsOptions;
        drawArgsOptions.scope = frame::ResourceScope::Global;
        drawArgsOptions.instanceType = frame::ResourceInstanceType::Single;
        drawArgsOptions.lifetime = frame::ResourceLifetimeType::Persistent;

        resources.drawArgs = b.createBuffer("Scene/ParticleDrawArgs", drawArgsDesc, frame::ResourceSize::bufferAbsolute(sizeof(rhi::DrawIndirectArgs)), drawArgsOptions);

        rhi::BufferDesc emitterDesc;
        emitterDesc.storage = rhi::BufferDesc::StorageMode::Shared;
        emitterDesc.usage = rhi::BufferDesc::Usage::Storage;

        frame::GPUResourceOptions emitterOptions;
        emitterOptions.scope = frame::ResourceScope::Global;
        emitterOptions.instanceType = frame::ResourceInstanceType::PerFrame;
        emitterOptions.lifetime = frame::ResourceLifetimeType::Persistent;

        resources.emitters = b.createBuffer("Scene/ParticleEmitter", emitterDesc, frame::ResourceSize::bufferAbsolute(sizeof(EmitterGPU) * m_emitterCapacity), emitterOptions);

        return resources;
    }

    void ParticleSystem::declare(SceneContext &ctx)
    {
        auto r = declareResources(ctx.builder);

        if (m_pendingReset)
        {
            addParticleResetPass(ctx, r, m_capacity);
            m_pendingReset = false;
            m_simStep = 0;
        }
    }
} // namespace nitro::renderer
