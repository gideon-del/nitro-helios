#pragma once
#include "nitro-renderer/scene-snapshot.h"
#include "nitro-studio/scene/scene.h"

namespace nitro::studio
{
    class SceneExtractor
    {
    public:
        renderer::SceneSnapshot extract(const Scene &scene,
                                        std::span<const renderer::ParticleEmitter> emitters);

    private:
        std::vector<renderer::InstanceData> m_instances;
        std::vector<renderer::PointLightData> m_pointLights;
    };
} // namespace nitro::studio
