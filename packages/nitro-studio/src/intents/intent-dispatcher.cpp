#include "nitro-studio/intents/intent-dispatcher.h"
#include "nitro-core/logs/logs.h"
#include "nitro-studio/constants.h"
#include "nitro-studio/intents/apply-value.h"
#include "nitro-studio/history/set-command.h"
#include "nitro-studio/history/entity-commands.h"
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

} // namespace nitro::studio
