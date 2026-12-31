#include "nitro-studio/panels/asset-browser-panel.h"
#include "misc/cpp/imgui_stdlib.h"
#include "nitro-studio/constants.h"
#include "nitro-geometry/mesh-generator.h"
namespace nitro::studio
{

    void AssetBrowserPanel::draw(PanelContext &ctx)
    {

        ImGui::Begin("Asset Browser");
        m_grid.cellWidth = ImGui::GetFrameHeight() * 4.0f;

        const float available = ImGui::GetContentRegionAvail().x;
        const float spacing = ImGui::GetStyle().ItemSpacing.x;
        m_grid.columns = std::max(1, static_cast<int>((available + spacing) / (m_grid.cellWidth + spacing)));
        drawMaterials(
            ctx);
        drawMeshes(
            ctx);

        ImGui::End();
    }

    void AssetBrowserPanel::drawMaterials(PanelContext &ctx)
    {

        if (ImGui::CollapsingHeader("Materials", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::PushID("materials");

            if (ImGui::Button("New"))
            {
                assets::Material material;
                material.parameters.roughness = 0.5f;
                ctx.intents.post(CreateMaterial{
                    .name = "Material",
                    .material = material});
            };
            ImGui::SameLine();
            m_materialFilter.Draw("###search", -FLT_MIN);

            m_grid.drawn = 0;
            ctx.assetManager.forEach([&](const assets::MaterialAssetHandle &handle, const assets::Material &material, const assets::AssetInfo &info)
                                     { drawMaterialCell(handle, material, info, ctx); });
            ImGui::PopID();
        }
    }

    void AssetBrowserPanel::drawMaterialCell(const assets::MaterialAssetHandle &handle, const assets::Material &material, const assets::AssetInfo &info, PanelContext &ctx)
    {

        if (!m_materialFilter.PassFilter(info.name.c_str()))
            return;
        m_grid.nextCell();
        ImGui::PushID(int(handle.index));

        const ImVec2 min = ImGui::GetCursorScreenPos();

        auto gpuHandle = ctx.renderAssets.findTexture(material.textures.albedo, rhi::TextureDesc::ImageFormat::ColorSRGB8);

        auto preview = gpuHandle ? ctx.previewFn(*gpuHandle) : TexturePreview{};

        ImGui::InvisibleButton("slot", {m_grid.cellWidth, m_grid.cellWidth});
        auto &albedo = material.parameters.albedo;
        if (ImGui::BeginDragDropSource())
        {
            ImGui::SetDragDropPayload(NITRO_DRAG_MATERIAL, &handle, sizeof(assets::MaterialAssetHandle));

            ImGui::TextUnformatted(info.name.c_str());
            ImGui::EndDragDropSource();
        }

        auto *drawList = ImGui::GetWindowDrawList();

        drawThumbnail(drawList, preview,
                      ImGui::ColorConvertFloat4ToU32({albedo.r, albedo.g, albedo.b, 1.0f}),
                      min,
                      m_grid.cellWidth);
        drawMaterialMenu(handle, info, ctx.intents, material);
        if (ImGui::BeginItemTooltip())
        {
            ImGui::TextUnformatted(info.name.c_str());
            ImGui::EndTooltip();
        }

        ImGui::PopID();
    }
    void AssetBrowserPanel::drawMaterialMenu(const assets::MaterialAssetHandle &handle, const assets::AssetInfo &info, IntentQueue &intents, const assets::Material &material)
    {
        if (ImGui::BeginPopupContextItem("row-menu"))
        {
            if (ImGui::IsWindowAppearing())
            {
                m_renameBuffer = info.name;
                ImGui::SetKeyboardFocusHere();
            }
            if (ImGui::InputText("###rename", &m_renameBuffer, ImGuiInputTextFlags_EnterReturnsTrue))
            {
                if (!m_renameBuffer.empty() && m_renameBuffer != info.name)
                {
                    intents.post(RenameMaterial{
                        .target = handle,
                        .before = info.name,
                        .after = m_renameBuffer,
                        .phase = EditPhase::Commit});

                    m_renameBuffer.clear();
                }
                ImGui::CloseCurrentPopup();
            }

            if (ImGui::MenuItem("Duplicate"))
            {
                intents.post(CreateMaterial{
                    .name = info.name + " Copy",
                    .material = material});
            }

            ImGui::EndPopup();
        }
    }

    void AssetBrowserPanel::drawMeshes(PanelContext &ctx)
    {
        if (ImGui::CollapsingHeader("Meshes", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::PushID("meshes");
            if (ImGui::Button("New"))
                ImGui::OpenPopup("mesh-options");

            if (ImGui::BeginPopup("mesh-options"))
            {

                if (ImGui::MenuItem("Cube"))
                    ctx.intents.post(CreateMesh(MeshShape::Cube));
                if (ImGui::MenuItem("Sphere"))
                    ctx.intents.post(CreateMesh(MeshShape::Sphere));

                ImGui::EndPopup();
            }

            ImGui::SameLine();
            m_meshFilter.Draw("###search", -FLT_MIN);

            m_grid.drawn = 0;
            ctx.assetManager.forEach([&](const assets::MeshAssetHandle &handle, const assets::Mesh &mesh, const assets::AssetInfo &info)
                                     { drawMeshCell(handle, mesh, info, ctx); });
            ImGui::PopID();
        }
    }

    void AssetBrowserPanel::drawMeshCell(const assets::MeshAssetHandle &handle, const assets::Mesh &mesh, const assets::AssetInfo &info, PanelContext &ctx)
    {
        if (!m_meshFilter.PassFilter(info.name.c_str()))
            return;
        ImGui::PushID(handle.index);
        m_grid.nextCell();

        const ImVec2 min = ImGui::GetCursorScreenPos();
        if (ImGui::InvisibleButton("slot", {m_grid.cellWidth, m_grid.cellWidth}))
        {
            ImGui::OpenPopup("mesh-pick");
        }
        drawMeshMenu(handle, info, ctx);
        auto *drawList = ImGui::GetWindowDrawList();
        drawThumbnail(drawList,
                      TexturePreview{},
                      IM_COL32(30, 30, 30, 255),
                      min,
                      m_grid.cellWidth);

        const auto label = std::to_string(mesh.indices.size() / 3);
        const ImVec2 size = ImGui::CalcTextSize(label.c_str());
        drawList->AddText({min.x + (m_grid.cellWidth - size.x) * 0.5f,
                           min.y + (m_grid.cellWidth - size.y) * 0.5f},
                          IM_COL32_WHITE, label.c_str());
        if (ImGui::BeginItemTooltip())
        {
            ImGui::TextUnformatted(info.name.c_str());
            ImGui::EndTooltip();
        }

        ImGui::PopID();
    }

    void AssetBrowserPanel::drawMeshMenu(const assets::MeshAssetHandle &handle, const assets::AssetInfo &info, PanelContext &ctx)
    {
        if (ImGui::BeginPopupContextItem("mesh-pick"))
        {

            if (ImGui::MenuItem("Add to scene"))
            {
                auto gpuHandle = ctx.renderAssets.handleOf(handle);

                if (gpuHandle)
                {
                    MeshInstance instance;
                    instance.mesh = *gpuHandle;
                    auto transform = geometry::MeshTransformation{};
                    transform.setTranslation(ctx.spawnPoint);
                    ctx.intents.post(CreateEntity{
                        .name = info.name,
                        .transform = transform,
                        .mesh = instance,
                        .light = std::nullopt});
                }
                else
                {
                    log::warn(kLogCategory, "GPU Handle not found for mesh with handle {}", handle.index);
                }
            }
            ImGui::EndPopup();
        }
    }
} // namespace nitro::studio
