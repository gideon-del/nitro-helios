#pragma once
#include "nitro-studio/intents/intent-queue.h"
#include "nitro-studio/scene/scene.h"
#include "nitro-studio/assets/render-assets.h"
#include "nitro-assets/manager.h"
#include "nitro-core/logs/logs.h"
#include "nitro-studio/constants.h"
#include "imgui.h"
#include <functional>

namespace nitro::studio
{

    struct TexturePreview
    {
        ImTextureID id = ImTextureID_Invalid;
        float width = 0.0f;
        float height = 0.0f;
    };

    using PreviewFn = std::function<TexturePreview(rhi::RHITextureHandle)>;
    class InspectorPanel
    {
    public:
        void draw(IntentQueue &intents, const Scene &scene, const RenderAssets &renderAssets, const assets::AssetManager &assetManger, PreviewFn &&previewFn);

    private:
        template <SetIntentType T>
        struct DragState
        {
            decltype(T::target) target;
            decltype(T::before) before;
        };

        template <SetIntentType T, typename DrawFn>
        void editValue(IntentQueue &intents, std::optional<DragState<T>> &state, decltype(T::target) target, const decltype(T::before) &current, DrawFn draw)
        {
            const auto before = current;
            auto edited = current;
            const bool changed = draw(edited);

            const bool ended = ImGui::IsItemDeactivatedAfterEdit();

            if (changed)
            {
                intents.post(T{
                    .target = target,
                    .before = current,
                    .after = edited,
                    .phase = EditPhase::Live});
            }
            if (ended && state)
            {

                intents.post(T{
                    .target = state->target,
                    .before = state->before,
                    .after = edited,
                    .phase = EditPhase::Commit});

                state.reset();
            }
            if (ImGui::IsItemActivated())
                state = {target, ended ? edited : current};
        };

        void drawMaterial(const renderer::GPUMaterialHandle handle, const RenderAssets &renderAssets, const assets::AssetManager &assetManger, IntentQueue &intents, PreviewFn &previewFn);

        bool textureSlot(const std::string name, assets::TextureHandle &handle, const rhi::TextureDesc::ImageFormat format, const RenderAssets &renderAssets, PreviewFn &previewFn);
        std::optional<DragState<SetTransform>> m_transformEdit;
        std::optional<DragState<SetLight>> m_lightEdit;
        std::optional<DragState<SetMaterial>> m_materialEdit;

        glm::vec3 m_rotationDegrees{0.0f};

        ImGuiTextFilter m_textureFilter;
    };
} // namespace nitro::studio
