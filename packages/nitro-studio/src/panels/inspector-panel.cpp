#include "nitro-studio/panels/inspector-panel.h"
#include "nitro-studio/constants.h"
namespace nitro::studio
{
    void InspectorPanel::draw(IntentQueue &intents, const Scene &scene, const RenderAssets &renderAssets, const assets::AssetManager &assetManger, PreviewFn &&previewFn)
    {

        ImGui::Begin("Inspector");

        const auto &selected = scene.selectedEntity();

        if (!selected)
        {

            ImGui::End();
            return;
        }

        const auto *entity = scene.entities().get(*selected);
        if (!entity)
        {
            ImGui::End();
            return;
        }

        if (!m_transformEdit)
            m_rotationDegrees = entity->transformation.baseRotationEuler();
        editValue<SetTransform>(intents, m_transformEdit, *selected, entity->transformation, [&](geometry::MeshTransformation &edited)
                                {
                                    auto position = edited.baseTranslation();
                                    bool changed = ImGui::DragFloat3("Position", &position.x, 0.4f);
                                    if (changed)
                                        edited.setTranslation(position);
                                    return changed; });

        editValue<SetTransform>(intents, m_transformEdit, *selected, entity->transformation, [&](geometry::MeshTransformation &edited)
                                {
                                    auto scale = edited.baseScale();
                                    bool changed = ImGui::DragFloat3("Scale", &scale.x, 0.01f);
                                    if (changed)
                                        edited.setScale(glm::max(scale, glm::vec3(0.001f)));
                                    return changed; });

        editValue<SetTransform>(intents, m_transformEdit, *selected, entity->transformation,
                                [&](geometry::MeshTransformation &edited)
                                {
                                    const bool changed = ImGui::DragFloat3("Rotation", &m_rotationDegrees.x, 0.5f);
                                    if (changed)
                                        edited.setRotationEuler(m_rotationDegrees);
                                    return changed;
                                });

        if (entity->pointLight)
        {
            if (auto *light = scene.lights().getPointLight(*entity->pointLight))
            {
                ImGui::SeparatorText("Point Light");

                editValue<SetLight>(intents, m_lightEdit, *selected, *light, [&](PointLight &edited)
                                    { return ImGui::ColorEdit4("Color", &edited.color.r, 0.4f); });
                editValue<SetLight>(intents, m_lightEdit, *selected, *light, [&](PointLight &edited)
                                    { 

                                        bool changed = ImGui::DragFloat("Radius", &edited.radius, 0.4f, 0.01f);
                                        edited.radius = std::max(edited.radius, 0.001f);
                                        return changed; });
                editValue<SetLight>(intents, m_lightEdit, *selected, *light, [&](PointLight &edited)
                                    { 

                                        bool changed = ImGui::DragFloat("Intensity", &edited.intensity, 0.4f, 0.0f);
                                        edited.intensity = std::max(edited.intensity, 0.0f);
                                        return changed; });
            }
        }

        if (entity->meshInstance)
        {
            if (auto *instance = scene.meshes().getMeshInstance(*entity->meshInstance))
            {
                drawMaterial(*instance, renderAssets, assetManger, intents, previewFn);
            }
        }
        ImGui::End();
    }

    void InspectorPanel::drawMaterial(const MeshInstance &instance, const RenderAssets &renderAssets, const assets::AssetManager &assetManger, IntentQueue &intents, PreviewFn &previewFn)
    {

        ImGui::SeparatorText("Material");
        const auto assetHandle = renderAssets.assetOf(instance.material);
        const float box = ImGui::GetFrameHeight() * 2.0f;
        const ImVec2 min = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("slot", {box, box});

        const auto *materialInfo = assetHandle ? assetManger.info(*assetHandle) : nullptr;
        const auto *material = assetHandle ? assetManger.getAsset(*assetHandle) : nullptr;
        if (ImGui::BeginDragDropTarget())
        {

            if (const auto *payload = ImGui::AcceptDragDropPayload(NITRO_DRAG_MATERIAL))
            {
                auto handle = *static_cast<assets::MaterialAssetHandle *>(payload->Data);
                auto gpuHandle = renderAssets.handleOf(handle);

                if (gpuHandle && *gpuHandle != instance.material)
                {
                    auto copy = instance;
                    copy.material = *gpuHandle;
                    intents.post(SetMeshInstance{
                        .target = instance.entity,
                        .before = instance,
                        .after = copy,
                        .phase = EditPhase::Commit});
                }
            }
            ImGui::EndDragDropTarget();
        }
        auto *drawList = ImGui::GetWindowDrawList();

        auto albedoHandle = !material ? std::optional(rhi::RHITextureHandle{}) : renderAssets.findTexture(material->textures.albedo, rhi::TextureDesc::ImageFormat::ColorSRGB8);
        auto materialPreview = previewFn(albedoHandle ? *albedoHandle : rhi::RHITextureHandle{});

        drawThumbnail(drawList, materialPreview, IM_COL32(30, 30, 30, 255), min, box);
        auto textHeight = ImGui::GetTextLineHeight();
        drawList->AddText({min.x + box + 10.0f, min.y + (box - textHeight) * 0.5f}, IM_COL32(255, 255, 255, 255), materialInfo ? materialInfo->name.c_str() : "Material");

        if (!material)
            return;

        editValue<SetMaterial>(intents, m_materialEdit, *assetHandle, *material, [&](assets::Material &edited)
                               { return ImGui::ColorEdit4("Albedo", &edited.parameters.albedo.r, 0.4f); });
        editValue<SetMaterial>(intents, m_materialEdit, *assetHandle, *material, [&](assets::Material &edited)
                               { return ImGui::ColorEdit4("Emissive", &edited.parameters.emissive.r, 0.4f); });
        editValue<SetMaterial>(intents, m_materialEdit, *assetHandle, *material, [&](assets::Material &edited)
                               { 

                                bool changed = ImGui::DragFloat("Roughness", &edited.parameters.roughness, 0.01f,0.05f, 1.0f);
                                edited.parameters.roughness = std::max(edited.parameters.roughness, 0.05f);
                            return changed; });
        editValue<SetMaterial>(intents, m_materialEdit, *assetHandle, *material, [&](assets::Material &edited)
                               { return ImGui::DragFloat("Metallic", &edited.parameters.metallic, 0.01f, 0.0f, 1.0f); });

        ImGui::SeparatorText("Textures");

        auto edited = *material;
        bool changed = textureSlot("Albedo", edited.textures.albedo, rhi::TextureDesc::ImageFormat::ColorSRGB8, renderAssets, previewFn);

        changed |= textureSlot("Normal", edited.textures.normalMap, rhi::TextureDesc::ImageFormat::ColorRGBA8, renderAssets, previewFn);
        changed |= textureSlot("Metal/Roughness", edited.textures.metallicRoughness, rhi::TextureDesc::ImageFormat::ColorRGBA8, renderAssets, previewFn);
        changed |= textureSlot("Occlusion", edited.textures.occlusionMap, rhi::TextureDesc::ImageFormat::ColorRGBA8, renderAssets, previewFn);
        changed |= textureSlot("Emissive", edited.textures.emissive, rhi::TextureDesc::ImageFormat::ColorSRGB8, renderAssets, previewFn);

        if (changed)
        {
            intents.post(SetMaterial{
                .target = *assetHandle,
                .before = *material,
                .after = edited,
                .phase = EditPhase::Commit});
        }
    }

    bool InspectorPanel::textureSlot(const std::string name, assets::TextureHandle &handle, const rhi::TextureDesc::ImageFormat format, const RenderAssets &renderAssets, PreviewFn &previewFn)
    {

        bool changed = false;
        auto gpuHandle = renderAssets.findTexture(handle, format);

        TexturePreview preview = gpuHandle ? previewFn(*gpuHandle) : TexturePreview{};

        ImGui::PushID(name.c_str());
        const float box = ImGui::GetFrameHeight() * 2.0f;

        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max{min.x + box, min.y + box};

        if (ImGui::InvisibleButton("slot", {box, box}))
            ImGui::OpenPopup("pick");

        if (preview.id != ImTextureID_Invalid && ImGui::BeginPopupContextItem("row-menu"))
        {

            if (ImGui::MenuItem("Clear"))
            {

                handle = {};
                changed = true;
            }
            ImGui::EndPopup();
        }
        if (preview.id != ImTextureID_Invalid && ImGui::BeginItemTooltip())
        {
            const float big = ImGui::GetFrameHeight() * 14.0f;
            const float scale = big / std::max(preview.width, preview.height);
            ImGui::Image(preview.id, {preview.width * scale, preview.height * scale});
            ImGui::EndTooltip();
        }
        auto *draw = ImGui::GetWindowDrawList();
        drawThumbnail(draw, preview, IM_COL32(30, 30, 30, 255), min, box);

        auto textHeight = ImGui::GetTextLineHeight();

        draw->AddText({max.x + 10.0f, min.y + (box - textHeight) * 0.5f}, IM_COL32(255, 255, 255, 255), name.c_str());

        if (ImGui::BeginPopup("pick"))
        {

            if (ImGui::IsWindowAppearing())
            {
                m_textureFilter.Clear();
                ImGui::SetKeyboardFocusHere();
            }

            m_textureFilter.Draw("###search");

            ImGui::BeginChild("list", {300.0f, 400.0f});
            auto *listDraw = ImGui::GetWindowDrawList();
            for (const auto &option : renderAssets.texturesWithFormat(format))
            {
                if (!m_textureFilter.PassFilter(option.name.c_str()))
                    continue;

                ImGui::PushID(int(option.asset.index));
                const ImVec2 min = ImGui::GetCursorScreenPos();
                const float big = ImGui::GetFrameHeight() * 3.0f;
                if (ImGui::Selectable("##row", option.asset == handle, 0, {0, big}))
                {
                    handle = option.asset;
                    changed = true;
                    ImGui::CloseCurrentPopup();
                }

                const ImVec2 max{min.x + big, min.y + big};
                auto optionPreview = previewFn(option.gpu);
                drawThumbnail(listDraw, optionPreview, IM_COL32(30, 30, 30, 255), min, big);

                listDraw->AddText({max.x + 10.0f, min.y + (big - textHeight) * 0.5f}, IM_COL32(255, 255, 255, 255), option.name.c_str());
                ImGui::PopID();
            }
            ImGui::EndChild();
            ImGui::EndPopup();
        }
        ImGui::PopID();
        return changed;
    }

} // namespace nitro::studio
