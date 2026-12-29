#pragma once
#include "nitro-studio/scene/handles.h"
#include "nitro-studio/scene/scene.h"
#include "nitro-studio/intents/intent-queue.h"
#include <optional>
#include <string>
namespace nitro::studio
{

    class HierarchyPanel
    {
    public:
        void draw(IntentQueue &intents, const Scene &scene);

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
