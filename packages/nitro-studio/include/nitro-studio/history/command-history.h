#pragma once
#include "nitro-studio/history/command.h"
#include <deque>
#include <memory>
namespace nitro::studio
{
    class CommandHistory
    {
    public:
        CommandHistory(EditorContext &ctx, size_t historyCount = 100);
        ~CommandHistory() = default;

        void push(std::unique_ptr<ICommand> command);
        void undo();
        void redo();
        bool canUndo() const
        {
            return !m_done.empty();
        };
        bool canRedo() const
        {
            return !m_undone.empty();
        };
        void clear()
        {
            for (auto &command : m_done)
                command->OnDiscard(m_ctx, DiscardFrom::Done);
            m_done.clear();
            for (auto &command : m_undone)
                command->OnDiscard(m_ctx, DiscardFrom::Undone);
            m_undone.clear();
        };

    private:
        void clipDoneSize();

        EditorContext &m_ctx;
        std::deque<std::unique_ptr<ICommand>> m_done;
        std::deque<std::unique_ptr<ICommand>> m_undone;
        size_t m_historyCount = 100;
    };
} // namespace nitro::studio
