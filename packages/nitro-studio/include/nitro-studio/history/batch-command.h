#pragma once
#include "nitro-studio/history/command.h"
#include <memory>
#include <vector>
namespace nitro::studio
{

    class BatchCommand : public ICommand
    {
        std::vector<std::unique_ptr<ICommand>> m_commands;

    public:
        BatchCommand(std::vector<std::unique_ptr<ICommand>> commands) : m_commands(std::move(commands)) {};
        const char *name() const override { return "Batch Command"; }

        void execute(EditorContext &ctx) override
        {
            for (auto &command : m_commands)
                command->execute(ctx);
        }
        void undo(EditorContext &ctx) override
        {
            for (auto it = m_commands.rbegin(); it != m_commands.rend(); ++it)
                (*it)->undo(ctx);
        }
        void OnDiscard(EditorContext &ctx, DiscardFrom from) override
        {
            for (auto &command : m_commands)
                command->OnDiscard(ctx, from);
        }
    };

} // namespace nitro::studio
