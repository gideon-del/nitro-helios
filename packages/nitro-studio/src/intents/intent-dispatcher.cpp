#include "nitro-studio/intents/intent-dispatcher.h"
#include "nitro-core/logs/logs.h"
#include "nitro-studio/constants.h"
#include "nitro-studio/intents/apply-value.h"
#include "nitro-studio/history/set-command.h"
#include "nitro-studio/history/entity-commands.h"
#include "nitro-studio/history/batch-command.h"
#include "nitro-studio/utils.h"
namespace nitro::studio
{

    static geometry::Mesh convertShapeToMesh(const MeshShape shape)
    {
        switch (shape)
        {
        case MeshShape::Cube:
            return geometry::MeshGenerator::createCube(1.0f);
        case MeshShape::Sphere:
            return geometry::MeshGenerator::createUVSphere(0.5f, 100, 100);
        }

        assert(false && "Unhandled Mesh Shape");
        return geometry::Mesh{};
    }
    void IntentDispatcher::drain()
    {

        m_queue.drain([this](const auto &intent)
                      { apply(intent); });
    };
    void IntentDispatcher::apply(const auto &)
    {
        log::warn(kLogCategory, "intent not handled yet");
    }

    template <SetIntentType T>
    void IntentDispatcher::applySet(const T &intent)
    {
        if (intent.phase == EditPhase::Commit && intent.before != intent.after)
            m_history.push(std::make_unique<SetCommand<T>>(intent));
        else
            applyValue(m_ctx, intent, intent.after);
    }
    void IntentDispatcher::apply(const SetLight &intent)
    {
        applySet(intent);
    }
    void IntentDispatcher::apply(const SetMeshInstance &intent)
    {
        applySet(intent);
    }
    void IntentDispatcher::apply(const SetEmitter &intent)
    {
        m_ctx.emitterManager.update(intent.target, intent.after);
    }

    void IntentDispatcher::apply(const SetTransform &intent)
    {
        applySet(intent);
    }
    void IntentDispatcher::apply(const SetMaterial &intent)
    {
        applySet(intent);
    }

    void IntentDispatcher::apply(const Undo &)
    {
        m_history.undo();
    }
    void IntentDispatcher::apply(const Redo &)
    {
        m_history.redo();
    }
    void IntentDispatcher::apply(const CreateEntity &intent)
    {
        m_history.push(std::make_unique<CreateEntityCommand>(intent));
    }
    void IntentDispatcher::apply(const CreateMaterial &intent)
    {
        auto handle = m_ctx.assetManager.registerMaterial(std::make_unique<assets::Material>(std::move(intent.material)), intent.name);
        m_ctx.renderAssets.material(handle);
    }
    void IntentDispatcher::apply(const CreateMesh &intent)
    {
        auto &currentShape = m_shapes[static_cast<size_t>(intent.shape)];

        if (!currentShape.isValid())
        {
            currentShape = m_ctx.assetManager.registerMesh(std::make_unique<assets::Mesh>(std::move(convertShapeToMesh(intent.shape))));
        }
        m_ctx.renderAssets.mesh(currentShape);
    }
    void IntentDispatcher::apply(const CreateEmitter &intent)
    {
        m_ctx.emitterManager.create(intent.name, intent.emitter);
    }
    void IntentDispatcher::apply(const DeleteEntity &intent)
    {
        if (!m_ctx.scene.entityStore()->get(intent.entity))
            return;
        m_history.push(std::make_unique<DeleteEntityCommand>(intent));
    }
    void IntentDispatcher::apply(const DeleteEmitter &intent)
    {
        m_ctx.emitterManager.destroy(intent.target);
    }

    void IntentDispatcher::apply(const SaveScene &intent)
    {
        m_ctx.scene.serialize(intent.path);
        log::info(kLogCategory, "Scene saved at {}", intent.path.c_str());
    }
    void IntentDispatcher::apply(const LoadScene &intent)
    {
        auto result = m_ctx.scene.load(intent.path);
        if (result == LoadResult::Unchanged)
            return;
        m_history.clear();
        m_queue.discardRest();
        m_ctx.scene.setSelectedEntity(std::nullopt);
        m_shapes.fill(assets::MeshAssetHandle{});
        if (result == LoadResult::Loaded)
            log::info(kLogCategory, "Scene loaded from {}", intent.path.c_str());
    }
    void IntentDispatcher::apply(const ClearLight &)
    {
        std::vector<std::unique_ptr<ICommand>> commands;
        m_ctx.scene.entityStore()->forEach([&](const Entity &entity)
                                           {
                                               if (!entity.pointLight)
                                                   return;

                     if(auto* light =m_ctx.scene.lightManager()->getPointLight(*entity.pointLight)){
                        commands.push_back(std::make_unique<DeleteEntityCommand>(DeleteEntity(light->entity)));
                     } });

        if (!commands.empty())
            m_history.push(std::make_unique<BatchCommand>(std::move(commands)));
    }
    void IntentDispatcher::apply(const SpawnLight &intent)
    {

        if (!intent.bounds.isValid() || intent.count <= 0)
            return;
        std::mt19937 rng(1234);

        std::uniform_real_distribution<float> zDist(intent.bounds.min.z, intent.bounds.max.z);
        std::uniform_real_distribution<float> xDist(intent.bounds.min.x, intent.bounds.max.x);
        std::uniform_real_distribution<float> yDist(intent.bounds.min.y, intent.bounds.max.y);
        std::uniform_real_distribution<float> hueDist(0.0f, 1.0f);

        std::vector<std::unique_ptr<ICommand>> commands;
        for (int32_t i = 0; i < intent.count; i++)
        {
            float x = xDist(rng);
            float y = yDist(rng);
            float z = zDist(rng);
            glm::vec3 pos{x, y, z};

            geometry::MeshTransformation transform;
            transform.setTranslation(pos);
            glm::vec3 color = hsvToRgb(hueDist(rng), 1.0f, 1.0f);

            PointLight light;
            light.radius = intent.radius;
            light.intensity = intent.intensity;
            light.color = glm::vec4(color, 1.0f);

            commands.push_back(std::make_unique<CreateEntityCommand>(CreateEntity{
                .name = "Point light",
                .transform = transform,
                .mesh = std::nullopt,
                .light = light}));
        }

        m_history.push(std::make_unique<BatchCommand>(std::move(commands)));
    }

    void IntentDispatcher::apply(const SetPipelineSettings &intent)
    {
        m_viewSettings.pipeline = intent.value;
    }
    void IntentDispatcher::apply(const SetPostprocessSettings &intent)
    {
        m_viewSettings.post = intent.value;
    }
    void IntentDispatcher::apply(const SetViewLighting &intent)
    {
        const auto environment = m_viewSettings.lighting.environment;
        m_viewSettings.lighting = intent.value;
        m_viewSettings.lighting.environment = environment;
    }
    void IntentDispatcher::apply(const SetEnvironment &intent)
    {
        if (intent.path.empty())
        {
            m_ctx.renderAssets.destroyCurrentEnvironment();
            m_viewSettings.lighting.environment = {};
            m_viewSettings.environmentPath.clear();
            return;
        }

        const auto created = m_ctx.renderAssets.environment(intent.path);
        if (!created.isValid())
            return;

        m_viewSettings.lighting.environment = created;
        m_viewSettings.environmentPath = intent.path;
    }

    void IntentDispatcher::apply(const SelectEntity &intent)
    {
        if (!intent.entity || !m_ctx.scene.entityStore()->get(*intent.entity))
            return;

        m_ctx.scene.setSelectedEntity(intent.entity);
    }
    void IntentDispatcher::apply(const DeselectEntity &)
    {

        m_ctx.scene.setSelectedEntity(std::nullopt);
    }
    void IntentDispatcher::apply(const RenameEntity &intent)
    {
        applySet(intent);
    }
    void IntentDispatcher::apply(const RenameMaterial &intent)
    {
        applySet(intent);
    }
    void IntentDispatcher::apply(const DuplicateEntity &intent)
    {

        auto *entity = m_ctx.scene.entityStore()->get(intent.entity);

        if (!entity)
            return;
        std::optional<MeshInstance> mesh;
        if (entity->meshInstance)
        {
            if (auto *instance = m_ctx.scene.meshManager->getMeshInstance(*entity->meshInstance))
            {
                mesh = std::optional{*instance};
            }
        }
        std::optional<PointLight> light;

        if (entity->pointLight)
        {
            if (auto *pointLight = m_ctx.scene.lightManager()->getPointLight(*entity->pointLight))
            {
                light = std::optional{*pointLight};
            }
        }

        m_history.push(std::make_unique<CreateEntityCommand>(CreateEntity{
            .name = entity->name + " copy",
            .transform = entity->transformation,
            .mesh = mesh,
            .light = light}));
    }

    void IntentDispatcher::apply(const FireBurst &intent)
    {
        m_ctx.emitterManager.fireBurst(intent.target);
    }
    void IntentDispatcher::apply(const ResetParticles &)
    {
        m_ctx.emitterManager.resetParticles();
    }

} // namespace nitro::studio
