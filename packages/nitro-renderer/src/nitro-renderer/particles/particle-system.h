#pragma once
#include "nitro-renderer/particles/particle-resources.h"
#include "nitro-renderer/scene-context.h"
#include "nitro-renderer/render-result.h"
#include "nitro-frame/resources/resource-manager.h"
#include "nitro-rhi/rhi-constants.h"
#include <span>
#include <bitset>
namespace nitro::renderer
{

    class ParticleSystem
    {
    public:
        static EmitterGPU toGPU(const ParticleEmitter &particleEmitter);

        void update(std::span<const ParticleEmitter> particleEmitters, float dt, const uint64_t version);
        void declare(SceneContext &ctx);
        ParticleResources declareResources(frame::RenderGraphBuilder &b) const;
        std::optional<ParticleStats> readback(const frame::ResourceManager &rm, const frame::ResourceFrameInfo &frameInfo);

    private:
        uint32_t spawnCount(EmitterRuntime &rt, const ParticleEmitter &emitter, float dt);

    private:
        std::vector<EmitterRuntime> m_emitterRuntimes;
        std::vector<EmitterGPU> m_emitters;
        uint32_t m_capacity = 1u << 16;
        bool m_pendingReset = true;
        uint32_t m_simStep = 0;
        float m_simDt = 0.1f;
        uint32_t m_emitterCapacity = 16;

        frame::PhysicalBufferHandle m_statsReadbackHandle;
        std::bitset<rhi::kMaxFramesInFlight> m_readbackWritten;
        uint64_t m_version = 0;
    };
} // namespace nitro::renderer
