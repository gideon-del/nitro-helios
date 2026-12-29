#include "nitro-studio/panels/inspector-panel.h"

namespace nitro::studio
{
    void InspectorPanel::draw(IntentQueue &intents, const Scene &scene, const RenderAssets &renderAssets, const assets::AssetManager &assetManger)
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
                drawMaterial(instance->material, renderAssets, assetManger, intents);
            }
        }
        ImGui::End();
    }

    void InspectorPanel::drawMaterial(const renderer::GPUMaterialHandle handle, const RenderAssets &renderAssets, const assets::AssetManager &assetManger, IntentQueue &intents)
    {
        if (!handle.isValid())
            return;

        const auto assetHandle = renderAssets.assetOf(handle);

        if (!assetHandle)
            return;

        const auto *material = assetManger.getAsset(*assetHandle);

        if (!material)
            return;

        ImGui::SeparatorText("Material");

        editValue<SetMaterial>(intents, m_materialEdit, *assetHandle, *material, [&](assets::Material &edited)
                               { return ImGui::ColorEdit4("Albedo", &edited.parameters.albedo.r, 0.4f); });
        editValue<SetMaterial>(intents, m_materialEdit, *assetHandle, *material, [&](assets::Material &edited)
                               { return ImGui::ColorEdit4("Emissive", &edited.parameters.emissive.r, 0.4f); });
        editValue<SetMaterial>(intents, m_materialEdit, *assetHandle, *material, [&](assets::Material &edited)
                               { 

                                bool changed = ImGui::DragFloat("Roughness", &edited.parameters.roughness, 0.04f,0.05f, 1.0f);
                                edited.parameters.roughness = std::max(edited.parameters.roughness, 0.05f);
                            return changed; });
        editValue<SetMaterial>(intents, m_materialEdit, *assetHandle, *material, [&](assets::Material &edited)
                               { return ImGui::DragFloat("Metallic", &edited.parameters.metallic, 0.4f, 0.05f, 1.0f); });
    }

} // namespace nitro::studio
