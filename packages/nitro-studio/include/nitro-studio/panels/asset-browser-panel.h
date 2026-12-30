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
        void drawMaterials(IntentQueue &intents, const assets::AssetManager &assetManager, const RenderAssets &renderAssets, const PreviewFn &previewFn);
        void drawMaterialCell(const assets::MaterialAssetHandle &handle, const assets::Material &material, const assets::AssetInfo &info, const PreviewFn &previewFn, IntentQueue &intents, const RenderAssets &renderAssets);
        void drawMaterialMenu(const assets::MaterialAssetHandle &handle, const assets::AssetInfo &info, IntentQueue &intents, const assets::Material &material);

        void drawMeshes(IntentQueue &intents, const assets::AssetManager &assetManager, const RenderAssets &renderAssets, const PreviewFn &previewFn);

        std::string m_renameBuffer = "";
        ImGuiTextFilter m_materialFilter;
        ImGuiTextFilter m_meshFilter;

        struct Grid
        {
            int columns = 1;
            float cellWidth = 1.0f;
            int drawn = 0;

            void nextCell()
            {
                if (drawn % columns != 0)
                    ImGui::SameLine();
                ++drawn;
            }
        };

        Grid m_grid;
    };
} // namespace nitro::studio
