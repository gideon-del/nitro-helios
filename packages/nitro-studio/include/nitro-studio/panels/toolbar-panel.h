#pragma once
#include "nitro-studio/intents/intent-queue.h"
#include <array>

namespace nitro::studio
{
    class ToolbarPanel
    {
    public:
        void draw(IntentQueue &intents, bool canUndo, bool canRedo);

    private:
        std::array<char, 256> m_scenePath{};
    };
} // namespace nitro::studio
