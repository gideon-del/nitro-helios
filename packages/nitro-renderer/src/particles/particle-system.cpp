#include "nitro-renderer/particles/particle-system.h"
#include "nitro-renderer/passes/particle-reset-pass.h"
#include "nitro-renderer/passes/particle-fill-pass.h"
#include "nitro-renderer/passes/particle-update-pass.h"
#include "nitro-renderer/passes/particle-spawn-pass.h"
#include "nitro-renderer/passes/particle-args-pass.h"
#include "nitro-rhi/rhi-command-buffer.h"
#include "nitro-renderer/render-result.h"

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
            .startColor = glm::vec4(glm::vec3(e.startColor) * e.intensity, e.startColor.a),
            .endColor = glm::vec4(glm::vec3(e.endColor) * e.intensity, e.endColor.a),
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
            .velocityRetention = std::clamp(e.velocityRetention, 1e-4f, 1.0f),
            .swayAmplitude = e.swayAmplitude,
            .swayFrequency = e.swayFrequency,
            .spawnCount = 0,
            .renderMode = static_cast<uint32_t>(e.renderMode),
            .stretchFactor = e.stretchFactor,
            .softDistance = e.softDistance};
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
        rhi::BufferDesc counterReadbackDesc;
        counterReadbackDesc.storage = rhi::BufferDesc::StorageMode::Shared;
        counterReadbackDesc.usage = rhi::BufferDesc::Usage::Storage | rhi::BufferDesc::Usage::TransferDst;

        frame::GPUResourceOptions counterReadbackOptions;
        counterReadbackOptions.scope = frame::ResourceScope::Global;
        counterReadbackOptions.instanceType = frame::ResourceInstanceType::PerFrame;
        counterReadbackOptions.lifetime = frame::ResourceLifetimeType::Persistent;

        resources.counterReadback = b.createBuffer("Scene/ParticleCounterReadback", counterReadbackDesc, frame::ResourceSize::bufferAbsolute(sizeof(ParticleStats)), counterReadbackOptions);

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

        m_statsReadbackHandle = ctx.builder.get(r.counterReadback)->physicalHandle;
        if (m_pendingReset)
        {
            addParticleResetPass(ctx, r, m_capacity);
            m_pendingReset = false;
            m_simStep = 0;
        }

        addParticleFillPass(ctx, r);
        if (m_simDt > 0.0f)
        {
            addParticleUpdatePass(ctx, r, m_capacity, m_emitters, m_simDt);
            addParticleSpawnPass(ctx, r, m_simStep);
        }
        addParticleArgsPass(ctx, r);

        if (m_simDt > 0.0f)
        {
            m_simStep++;
        }
    }

    std::optional<ParticleStats> ParticleSystem::readback(const frame::ResourceManager &rm, const frame::ResourceFrameInfo &frameInfo)
    {

        std::optional<ParticleStats> stats{std::nullopt};
        const uint32_t slot = frameInfo.rhiFrame;
        if (m_readbackWritten[slot])
        {
            if (auto *readbackBuffer = rm.get(m_statsReadbackHandle, frameInfo))
            {
                ParticleStats bufferStat;
                auto *mapped = readbackBuffer->map();

                memcpy(&bufferStat, mapped, sizeof(ParticleStats));
                stats = bufferStat;

                readbackBuffer->unmap();
            }
        }

        m_readbackWritten.set(slot);
        return stats;
    }
} // namespace nitro::renderer
