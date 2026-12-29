#pragma once
#include "nitro-renderer/render-request.h"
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
} // namespace nitro::studio
