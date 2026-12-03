#pragma once
#include "nitro-renderer/render-context.h"
#include "nitro-renderer/stage-outputs.h"
namespace nitro::renderer
{
    struct ReadbackContext
    {
        frame::ResourceManager &resources;
        frame::RenderViewHandle view;
        frame::ResourceFrameInfo frame;
    };
    class IRenderPipeline
    {
    public:
        virtual ~IRenderPipeline() = default;
        virtual void declare(RenderContext &ctx) = 0;
        virtual void readback(const ReadbackContext &, ViewStats &) {}
    };
} // namespace nitro::renderer
