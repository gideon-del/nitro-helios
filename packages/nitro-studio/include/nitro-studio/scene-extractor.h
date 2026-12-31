#pragma once
#include "nitro-renderer/scene-snapshot.h"
#include "nitro-studio/scene/scene.h"
#include "nitro-studio/scene/emitter-manager.h"

namespace nitro::studio
{
    class SceneExtractor
    {
    public:
        renderer::SceneSnapshot extract(const Scene &scene,
                                        const EmitterManager &emitterManager);

    private:
        std::vector<renderer::InstanceData> m_instances;
        std::vector<renderer::PointLightData> m_pointLights;
        std::vector<renderer::ParticleEmitter> m_emitters;
    };
} // namespace nitro::studio
