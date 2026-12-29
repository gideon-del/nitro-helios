#include "nitro-studio/panels/inspector-panel.h"

namespace nitro::studio
{
    void InspectorPanel::draw(IntentQueue &intents, const Scene &scene)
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
        ImGui::End();
    }

} // namespace nitro::studio
