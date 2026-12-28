#pragma once
#include "nitro-studio/intents/intent-queue.h"
#include "nitro-studio/history/command.h"

namespace nitro::studio
{
    class CreateEntityCommand : public ICommand
    {
        CreateEntity m_intent;
        OptionalEntityHandle m_handle;
        Entity m_entity;
        std::optional<PointLight> m_light;
        std::optional<MeshInstance> m_meshInstance;

    public:
        CreateEntityCommand(CreateEntity intent) : m_intent(std::move(intent)) {};
        const char *name() const override { return "Create Entity"; }
        void execute(EditorContext &ctx) override;
        void undo(EditorContext &ctx) override;
        void OnDiscard(EditorContext &ctx, DiscardFrom from) override;
        OptionalEntityHandle handle() const { return m_handle; }
    };

    class DeleteEntityCommand : public ICommand
    {
        DeleteEntity m_intent;
        std::optional<Entity> m_entity;
        std::optional<PointLight> m_light;
        std::optional<MeshInstance> m_meshInstance;

    public:
        DeleteEntityCommand(DeleteEntity intent) : m_intent(std::move(intent)) {};
        const char *name() const override { return "Delete Entity"; }
        void execute(EditorContext &ctx) override;
        void undo(EditorContext &ctx) override;
        void OnDiscard(EditorContext &ctx, DiscardFrom from) override;
    };
} // namespace nitro::studio
