#include "nitro-studio/panels/viewport-panel.h"

namespace nitro::studio
{
    ViewportState ViewportPanel::draw(ImTextureID image)
    {

        ViewportState state;
        state.extent = {0, 0};

        if (ImGui::Begin("Viewport"))
        {
            ImVec2 size = ImGui::GetContentRegionAvail();
            ImGui::Image(image, size);
            auto origin = ImGui::GetItemRectMin();

            state.origin = {origin.x, origin.y};

            state.hovered = ImGui::IsItemHovered();
            state.focused = ImGui::IsWindowFocused();

            float dpi = ImGui::GetWindowViewport()->DpiScale;
            state.extent = {uint32_t(std::max(size.x, 0.0f) * dpi), uint32_t(std::max(size.y, 0.0f) * dpi)};
        }

        ImGui::End();

        return state;
    }
} // namespace nitro::studio
