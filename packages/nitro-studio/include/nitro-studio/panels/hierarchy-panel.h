#pragma once
#include "nitro-studio/panels/panel-context.h"
#include <optional>
#include <string>
namespace nitro::studio
{

    class HierarchyPanel
    {
    public:
        void draw(PanelContext &ctx);

    private:
        struct RenameState
        {
            EntityHandle entity;
            std::string before;
            std::string text;
            bool focusNext = true;
        };
        std::optional<RenameState> m_rename;
    };
} // namespace nitro::studio
