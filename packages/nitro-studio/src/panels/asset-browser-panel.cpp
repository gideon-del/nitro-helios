#include "nitro-studio/panels/asset-browser-panel.h"
#include "misc/cpp/imgui_stdlib.h"
namespace nitro::studio
{
    void AssetBrowserPanel::draw(IntentQueue &intents, const assets::AssetManager &assetManager, const RenderAssets &renderAssets, const PreviewFn &previewFn)
    {

        ImGui::Begin("Asset Browser");
        ImGui::SeparatorText("Materials");

        if (ImGui::Button("New"))
            intents.post(CreateMaterial{});
        ImGui::SameLine();
        m_materialFilter.Draw("###search", -FLT_MIN);
        const float cellWidth = ImGui::GetFrameHeight() * 4.0f;

        const float available = ImGui::GetContentRegionAvail().x;
        const float spacing = ImGui::GetStyle().ItemSpacing.x;
        const int columns = std::max(1, static_cast<int>((available + spacing) / (cellWidth + spacing)));

        int drawn = 0;
        assetManager.forEach([&](const assets::MaterialAssetHandle &handle, const assets::Material &material, const assets::AssetInfo &info)
                             {
                                if(!m_materialFilter.PassFilter(info.name.c_str()))return;
                                 if (drawn % columns != 0)
                                     ImGui::SameLine();
                                 ++drawn;
                                 ImGui::PushID(int(handle.index));

                                 const ImVec2 min = ImGui::GetCursorScreenPos();

                                 auto gpuHandle = renderAssets.findTexture(material.textures.albedo, rhi::TextureDesc::ImageFormat::ColorSRGB8);

                                 auto preview = gpuHandle ? previewFn(*gpuHandle) : TexturePreview{};

                                 ImGui::InvisibleButton("slot", {cellWidth, cellWidth});



                                 auto *drawList = ImGui::GetWindowDrawList();
                                 auto &albedo = material.parameters.albedo;
                                 drawThumbnail(drawList, preview,
                                               ImGui::ColorConvertFloat4ToU32({albedo.r, albedo.g, albedo.b, 1.0f}),
                                               min,
                                               cellWidth);
 
                                               if(ImGui::BeginPopupContextItem("row-menu")){
                                                if(ImGui::IsWindowAppearing()){
                                                     m_renameBuffer = info.name;
                                                    ImGui::SetKeyboardFocusHere();
                                                }
                                                if(ImGui::InputText("###rename", &m_renameBuffer,ImGuiInputTextFlags_EnterReturnsTrue)){
                                                    if (!m_renameBuffer.empty() && m_renameBuffer != info.name){
                                                        intents.post(RenameMaterial{
                                                        .target = handle,
                                                        .before = info.name,
                                                        .after = m_renameBuffer,
                                                        .phase = EditPhase::Commit
                                                     });

                                                     m_renameBuffer.clear();
                                                    }
                                                     ImGui::CloseCurrentPopup();
                                                }

                                                if(ImGui::MenuItem("Duplicate")){
                                                    intents.post(CreateMaterial{
                                                        .name = info.name + " Copy",
                                                        .material = material
                                                    });
                                                }


                                                ImGui::EndPopup();
                                               }
                                 if(ImGui::BeginItemTooltip()){
                                    ImGui::TextUnformatted(info.name.c_str());
                                    ImGui::EndTooltip();
                                 }



                                 ImGui::PopID(); });

        ImGui::End();
    }
} // namespace nitro::studio
