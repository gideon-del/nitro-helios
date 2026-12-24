#pragma once
#include "nitro-renderer/scene-snapshot.h"
#include "nitro-renderer/scene/scene.h"

namespace nitro::studio
{
    class SceneExtractor
    {
    public:
        renderer::SceneSnapshot extract(const renderer::Scene &scene,
                                        std::span<const renderer::ParticleEmitter> emitters);

    private:
        std::vector<renderer::InstanceData> m_instances;
        std::vector<renderer::PointLightData> m_pointLights;
    };
} // namespace nitro::studio
