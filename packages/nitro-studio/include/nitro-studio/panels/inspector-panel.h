#pragma once
#include "nitro-studio/intents/intent-queue.h"
#include "nitro-studio/scene/scene.h"
#include "imgui.h"

namespace nitro::studio
{
    class InspectorPanel
    {
    public:
        void draw(IntentQueue &intents, const Scene &scene);

    private:
        template <SetIntentType T>
        struct DragState
        {
            EntityHandle entity;
            decltype(T::before) before;
        };

        template <SetIntentType T, typename DrawFn>
        void editValue(IntentQueue &intents, std::optional<DragState<T>> &state, EntityHandle entity, const decltype(T::before) &current, DrawFn draw)
        {
            const auto before = current;
            auto edited = current;
            const bool changed = draw(edited);

            const bool ended = ImGui::IsItemDeactivatedAfterEdit();

            if (changed)
            {
                intents.post(T{
                    .entity = entity,
                    .before = current,
                    .after = edited,
                    .phase = EditPhase::Live});
            }
            if (ended && state)
            {
                intents.post(T{
                    .entity = state->entity,
                    .before = state->before,
                    .after = edited,
                    .phase = EditPhase::Commit});

                state.reset();
            }
            if (ImGui::IsItemActivated())
                state = {entity, ended ? edited : current};
        };

        std::optional<DragState<SetTransform>> m_transformEdit;
        std::optional<DragState<SetLight>> m_lightEdit;

        glm::vec3 m_rotationDegrees{0.0f};
    };
} // namespace nitro::studio
