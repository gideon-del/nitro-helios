#include "nitro-frame/view/view-system.h"

namespace nitro::frame
{
    RenderViewHandle ViewSystem::createView(const Extent2D &extent)
    {

        auto state = std::make_unique<ViewState>();
        state->view.size = extent;

        auto handle = m_renderViews.emplace(std::move(state));

        m_renderViews.get(handle)->get()->view.handle = handle;

        return handle;
    };

    const RenderView *ViewSystem::getView(const RenderViewHandle handle) const
    {
        const auto *view = m_renderViews.get(handle);

        if (!view)
        {
            return nullptr;
        }

        return &view->get()->view;
    }

    void ViewSystem::resize(const RenderViewHandle handle, const Extent2D &extent)
    {
        auto *view = m_renderViews.get(handle);

        if (!view)
        {
            return;
        }

        if (view->get()->view.size == extent)
            return;

        view->get()->view.size = extent;
        view->get()->view.historyValid = false;
        view->get()->historyLost = true;
    }

    void ViewSystem::destroyView(const RenderViewHandle handle)
    {
        if (!m_renderViews.get(handle))
            return;
        m_resourceManager.destroyViewResources(handle);
        m_renderViews.free(handle);
    };
    void ViewSystem::resetView(RenderViewHandle handle)
    {
        auto viewState = m_renderViews.get(handle);
        if (!viewState)
            return;

        viewState->get()->graphExecutor.reset();
        viewState->get()->historyLost = true;
        viewState->get()->lastFrameNumber = UINT64_MAX;
        viewState->get()->view.historyValid = false;

        m_resourceManager.destroyViewResources(handle);
    };

    rhi::RHITextureHandle ViewSystem::render(const RenderViewHandle viewHandle, const FrameInfo &info, const ViewBuildFn &build)
    {
        auto viewState = m_renderViews.get(viewHandle);

        assert(viewState && "View Handle is stale or invalid");
        assert(build && "Build must not be null");

        auto *view = viewState->get();

        assert(view->lastFrameNumber != info.frameNumber && "View rendered twice in a frame");

        view->view.historyValid = !view->historyLost &&
                                  view->lastFrameNumber != UINT64_MAX &&
                                  info.frameNumber - view->lastFrameNumber == 1;

        RenderGraphBuilder graphBuilder(m_resourceManager);

        auto logicalOutput = build(graphBuilder, view->view);

        auto logical = graphBuilder.get(logicalOutput);
        assert(logical && "Invalid output handle");
        auto &outputInfo = m_resourceManager.info(logical->physicalHandle);

        assert(outputInfo.options.lifetime == ResourceLifetimeType::Persistent && "Output must have a persistent lifetime");
        assert(hasTextureUsageFlag(outputInfo.descriptor.usage, rhi::TextureDesc::Usage::CopySrc) && "Output must have CopySrc usage");
        assert(rhi::formatHasColor(outputInfo.descriptor.format) && "Output must be a color output");
        ResourceFrameInfo frameInfo{
            .rhiFrame = info.frameIndex,
            .viewFrame = view->view.frameIdx,
            .globalFrame = uint32_t(info.frameNumber),
            .viewHandle = viewHandle};
        GraphExecuteInfo executeInfo{
            .cmd = info.cmd,
            .view = &view->view,
            .frameInfo = frameInfo,
            .timer = info.timer};

        auto prep = view->graphExecutor.prepare(graphBuilder, m_resourceManager, executeInfo);

        if (prep.viewResourcesRebuilt)
            view->view.historyValid = false;

        view->graphExecutor.run(graphBuilder, executeInfo);

        auto outputTexture = m_resourceManager.get(logical->physicalHandle, frameInfo);
        assert(outputTexture && "Texture not built");
        rhi::TextureBarrier barrier;
        barrier.texture = outputTexture;
        barrier.to = rhi::ResourceState::ShaderRead;

        info.cmd.barrier({{barrier}});

        view->lastFrameNumber = info.frameNumber;
        view->view.frameIdx++;
        view->historyLost = false;

        return outputTexture->getHandle();
    }

} // namespace nitro::frame
