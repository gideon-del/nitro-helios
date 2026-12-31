#pragma once
#include "imgui.h"
#include "nitro-studio/panels/panel-context.h"
#include <string>
#include "imgui.h"

namespace nitro::studio
{
    class AssetBrowserPanel
    {
    public:
        void draw(PanelContext &ctx);

    private:
        void drawMaterials(PanelContext &ctx);
        void drawMaterialCell(const assets::MaterialAssetHandle &handle, const assets::Material &material, const assets::AssetInfo &info, PanelContext &ctx);
        void drawMaterialMenu(const assets::MaterialAssetHandle &handle, const assets::AssetInfo &info, IntentQueue &intents, const assets::Material &material);

        void drawMeshes(PanelContext &ctx);
        void drawMeshCell(const assets::MeshAssetHandle &handle, const assets::Mesh &mesh, const assets::AssetInfo &info, PanelContext &ctx);
        void drawMeshMenu(const assets::MeshAssetHandle &handle, const assets::AssetInfo &info, PanelContext &ctx);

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
