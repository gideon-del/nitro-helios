#pragma once
#include "nitro-renderer/render-request.h"
#include <glm/glm.hpp>
#include "nitro-core/types/size.h"
#include <filesystem>
namespace nitro::studio
{
    struct ViewSettings
    {
        renderer::PipelineSettings pipeline;
        renderer::PostSettings post;
        renderer::ViewLighting lighting;
        std::filesystem::path environmentPath;
    };

    struct ViewportState
    {
        bool hovered = false;
        bool focused = false;
        glm::vec2 origin{};
        Extent2D extent{};
    };
} // namespace nitro::studio
