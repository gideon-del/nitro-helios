#pragma once
#include "nitro-studio/editor-context.h"
namespace nitro::studio
{
    enum class DiscardFrom
    {
        Done,
        Undone
    };

    class ICommand
    {
    public:
        virtual const char *name() const = 0;
        virtual void undo(EditorContext &) = 0;
        virtual void execute(EditorContext &) = 0;
        virtual void OnDiscard(EditorContext &, DiscardFrom) {};
        virtual ~ICommand() = default;
    };
} // namespace nitro::studio
