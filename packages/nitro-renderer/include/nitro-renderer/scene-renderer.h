#pragma once
#include "nitro-frame/resources/resource-manager.h"
#include "nitro-frame/view/view-system.h"
#include "nitro-frame/graph/render-graph-executor.h"
#include "nitro-renderer/render-pipeline/render-pipeline.h"
#include "nitro-renderer/render-context.h"
#include "nitro-renderer/shader-locator.h"
#include "nitro-rhi/rhi-device.h"
#include "nitro-rhi/pipeline-cache.h"
#include "nitro-rhi/descriptor-layout-cache.h"
#include "nitro-renderer/stage-outputs.h"
#include "nitro-renderer/renderer-defaults.h"
#include "nitro-renderer/particles/particle-system.h"
#include "nitro-renderer/scene-request.h"
#include <unordered_map>
#include <memory>

namespace nitro::renderer
{

    using SceneBuildFn = std::function<void(frame::RenderGraphBuilder &)>;

    class SceneRenderer
    {
    public:
        explicit SceneRenderer(rhi::RHIDevice &device, std::string shaderDir, bool isMetal) : m_defaultSamplers(device.defaultSamplers()), m_defaults(device), m_layoutCache(device), m_pipelineCache(device), m_resourceManager(device), m_viewSystem(m_resourceManager), m_shaderLocator(shaderDir, isMetal) {}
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
        const rhi::DefaultSamplers &m_defaultSamplers;
        RendererDefaults m_defaults;
        rhi::DescriptorLayoutCache m_layoutCache;
        rhi::PipelineCache m_pipelineCache;
        frame::ResourceManager m_resourceManager;
        frame::ViewSystem m_viewSystem;

        ShaderLocator m_shaderLocator;
        frame::RenderGraphExecutor m_renderGraphExecutor;
        uint64_t m_lastSceneFrameNumber = UINT64_MAX;
        SceneBuildFn m_sceneBuild;
        std::unordered_map<frame::RenderViewHandle, std::unique_ptr<IRenderPipeline>, frame::RenderViewHandleHash> m_viewPipelineLookup;

        ParticleSystem m_particleSystem;
    };
} // namespace nitro::renderer
