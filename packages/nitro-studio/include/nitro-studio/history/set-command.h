#pragma once
#include "nitro-studio/history/command.h"
#include "nitro-studio/intents/apply-value.h"

namespace nitro::studio
{

    template <SetIntentType T>
    class SetCommand : public ICommand
    {
        T m_intent;

    public:
        SetCommand(T intent) : m_intent(std::move(intent)) {}
        ~SetCommand() = default;
        const char *name() const override { return "Set command"; }
        void execute(EditorContext &ctx) override { applyValue(ctx, m_intent, m_intent.after); }
        void undo(EditorContext &ctx) override { applyValue(ctx, m_intent, m_intent.before); }
        void OnDiscard(EditorContext &ctx, DiscardFrom from) override {};
    };
} // namespace nitro::studio
