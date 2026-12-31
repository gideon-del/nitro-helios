#include "nitro-studio/scene-extractor.h"

namespace nitro::studio
{
    renderer::SceneSnapshot SceneExtractor::extract(const Scene &scene,
                                                    const EmitterManager &emitterManager)
    {
        m_instances.clear();
        m_pointLights.clear();
        m_emitters.clear();

        const auto &meshManager = scene.meshes();
        const auto &lightManager = scene.lights();

        scene.entities().forEach([&](const Entity &entity)
                                 {
                                     if (entity.meshInstance)
                                     {
                                         if( const auto* instance = meshManager.getMeshInstance(*entity.meshInstance)){
                                          auto transform = entity.transformation.getTransform();

                                        m_instances.push_back(renderer::InstanceData{
                                            .mesh = instance->mesh,
                                            .material = instance->material,
                                            .modelTransform = transform.model
                                        });
                                      } 
                                     }

                                     if (entity.pointLight)
                                     {
                                        
                                        if(const auto* light = lightManager.getPointLight(*entity.pointLight)){
                                         
                                            m_pointLights.push_back({
                                                .position = glm::vec4(entity.transformation.baseTranslation(), 1.0f),
                                                .color = light->color,
                                                .radius = light->radius,
                                                .intensity = light->intensity
                                            });
                                        }
                                     } });

        emitterManager.forEach([&](const EmitterHandle handle, const EmitterEntry &entry)
                               { m_emitters.push_back(entry.emitter); });
        renderer::SceneSnapshot snapshot;
        snapshot.instances = m_instances;
        snapshot.pointLights = m_pointLights;
        snapshot.emitters = m_emitters;
        snapshot.meshInstanceVersion = scene.meshInstanceVersion();
        snapshot.pointLightVersion = scene.lightVersion();
        snapshot.emitterVersion = emitterManager.version();

        return snapshot;
    }
} // namespace nitro::studio
