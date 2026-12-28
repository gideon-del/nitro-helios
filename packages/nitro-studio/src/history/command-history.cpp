#include "nitro-studio/history/command-history.h"

namespace nitro::studio
{
    CommandHistory::CommandHistory(EditorContext &ctx, size_t historyCount) : m_ctx(ctx), m_historyCount(historyCount)
    {
        assert(m_historyCount > 0 && "History count must not be zero");
    }

    void CommandHistory::clipDoneSize()
    {
        auto size = m_done.size();

        if (size >= m_historyCount)
        {
            m_done.back()->OnDiscard(m_ctx, DiscardFrom::Done);
            m_done.pop_back();
        }
    }

    void CommandHistory::push(std::unique_ptr<ICommand> command)
    {

        for (auto &command : m_undone)
            command->OnDiscard(m_ctx, DiscardFrom::Undone);

        m_undone.clear();
        clipDoneSize();
        command->execute(m_ctx);
        m_done.push_front(std::move(command));
    }

    void CommandHistory::undo()
    {
        if (!canUndo())
            return;

        auto command = std::move(m_done.front());
        m_done.pop_front();
        command->undo(m_ctx);
        m_undone.push_front(std::move(command));
    }
    void CommandHistory::redo()
    {
        if (!canRedo())
            return;

        auto command = std::move(m_undone.front());
        m_undone.pop_front();
        command->execute(m_ctx);
        m_done.push_front(std::move(command));
    }
} // namespace nitro::studio
