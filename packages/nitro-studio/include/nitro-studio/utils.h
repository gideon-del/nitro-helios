#pragma once
#include <glm/glm.hpp>
#include "imgui.h"
#include "nitro-rhi/rhi-texture.h"
#include "functional"
namespace nitro::studio
{
    struct TexturePreview
    {
        ImTextureID id = ImTextureID_Invalid;
        float width = 0.0f;
        float height = 0.0f;
    };

    using PreviewFn = std::function<TexturePreview(rhi::RHITextureHandle)>;
    inline glm::vec3 hsvToRgb(float h, float s, float v)
    {
        glm::vec3 k = glm::vec3(0.0f, 4.0f, 2.0f);
        glm::vec3 p = glm::abs(glm::mod(h * 6.0f + k, 6.0f) - 3.0f);
        glm::vec3 rgb = glm::clamp(p - 1.0f, 0.0f, 1.0f);
        return v * glm::mix(glm::vec3(1.0f), rgb, s);
    }

    inline void drawThumbnail(ImDrawList *drawList, const TexturePreview preview, const ImColor color, const ImVec2 min, const float size)
    {

        const ImVec2 max{min.x + size, min.y + size};
        drawList->AddRectFilled(min, max, color);

        if (preview.id != ImTextureID_Invalid)
        {
            const float scale = size / std::max(std::max(preview.width, preview.height), 0.001f);
            const ImVec2 thumbnailSize{preview.width * scale, preview.height * scale};
            const ImVec2 at{min.x + (size - thumbnailSize.x) * 0.5f, min.y + (size - thumbnailSize.y) * 0.5f};
            drawList->AddImage(preview.id, at, {at.x + thumbnailSize.x, at.y + thumbnailSize.y});
        }

        drawList->AddRect(min, max, IM_COL32(90, 90, 90, 255));
    }
} // namespace nitro::studio
