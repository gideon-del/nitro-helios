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

    void IntentDispatcher::apply(const SetTransform &intent)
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
    void IntentDispatcher::apply(const DeleteEntity &intent)
    {
        m_history.push(std::make_unique<DeleteEntityCommand>(intent));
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

        if (!intent.bounds.isValid() || intent.count == 0)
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

} // namespace nitro::studio
