#pragma once
#include "nitro-renderer/render-pipeline/render-pipeline.h"
#include "nitro-renderer/render-context.h"
#include "nitro-frame/view/view-system.h"
#include "nitro-rhi/rhi-device.h"
#include "nitro-renderer/scene-request.h"
#include "nitro-renderer/stage-outputs.h"
#include <memory>

namespace nitro::renderer
{

    class SceneRenderer
    {
    public:
        explicit SceneRenderer(rhi::RHIDevice &device, std::string shaderDir, bool isMetal);
        ~SceneRenderer();

        frame::RenderViewHandle createView(const Extent2D &extent, std::unique_ptr<IRenderPipeline> pipeline);
        void setViewPipeline(frame::RenderViewHandle view, std::unique_ptr<IRenderPipeline> pipeline);
        void resize(frame::RenderViewHandle view, const Extent2D &extent);

        void destroyView(frame::RenderViewHandle view);

        SceneFrameResult prepareFrame(const SceneRequest &req, const frame::FrameInfo &frameInfo);
        RenderResult render(frame::RenderViewHandle view, const RenderRequest &request, const frame::FrameInfo &frameInfo);

        SceneRenderer(const SceneRenderer &) = delete;
        SceneRenderer &operator=(const SceneRenderer &) = delete;

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
} // namespace nitro::renderer
