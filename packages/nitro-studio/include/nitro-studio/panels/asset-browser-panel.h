#pragma once
#include "imgui.h"
#include "nitro-studio/intents/intent-queue.h"
#include "nitro-studio/assets/render-assets.h"
#include "nitro-assets/manager.h"
#include "nitro-studio/utils.h"
#include <string>
#include "imgui.h"

namespace nitro::studio
{
    class AssetBrowserPanel
    {
    public:
        void draw(IntentQueue &intents, const assets::AssetManager &assetManager, const RenderAssets &renderAssets, const PreviewFn &prefviewFn);

    private:
        std::string m_renameBuffer = "";
        ImGuiTextFilter m_materialFilter;
    };
} // namespace nitro::studio
