#include "nitro-renderer/scene-renderer.h"
#include "nitro-frame/graph/render-graph-executor.h"
#include "nitro-renderer/shader-locator.h"
#include "nitro-renderer/renderer-defaults.h"
#include "nitro-renderer/particles/particle-system.h"
#include "nitro-rhi/pipeline-cache.h"
#include "nitro-rhi/descriptor-layout-cache.h"
#include "nitro-frame/resources/resource-manager.h"
#include <unordered_map>
namespace nitro::renderer
{

    using SceneBuildFn = std::function<void(frame::RenderGraphBuilder &)>;
    static SceneGraphResources importScene(frame::RenderGraphBuilder &b, const RendererDefaults &defaults, const ParticleSystem &particleSystem, const SceneRenderData *data)
    {
        SceneGraphResources r{};
        if (!data)
            return r;
        auto imp = [&](const char *name, rhi::RHIBufferHandle h)
        {
            return h.isValid() ? b.importBuffer(name, h) : frame::LogicalBufferHandle{};
        };
        auto impTexture = [&](const char *name, rhi::RHITextureHandle h)
        {
            return h.isValid() ? b.importTexture(name, h) : frame::LogicalTextureHandle{};
        };
        r.vertices = imp("Scene/Vertices", data->vertexBuffer);
        r.indices = imp("Scene/Indices", data->indexBuffer);
        r.meshes = imp("Scene/Meshes", data->meshBuffer);
        r.instances = imp("Scene/Instances", data->meshInstanceBuffer);
        r.sceneInstanceIds = imp("Scene/SceneInstanceIds", data->sceneInstanceIdBuffer);
        r.materials = imp("Scene/Materials", data->materialBuffer);
        r.lights = imp("Scene/Lights", data->lightBuffer);

        r.defaults.ssaoNoise = impTexture("Scene/OcclusionNoise", defaults.ssaoNoise);
        r.defaults.ssaoKernel = imp("Scene/OcclusionSampleBuffer", defaults.ssaoKernel);
        r.defaults.ssaoKernelCount = defaults.ssaoKernelCount;
        r.defaults.black = impTexture("Scene/Default/Black", defaults.black);
        r.defaults.white = impTexture("Scene/Default/White", defaults.white);
        r.defaults.flatNormal = impTexture("Scene/Default/Normal", defaults.flatNormal);
        r.defaults.hiZ = impTexture("Scene/Default/HiZ", defaults.hizPlaceholder);

        if (data->environment.valid())
        {
            r.environment = impTexture("Scene/Environment", data->environment.environment);
            r.irradiance = impTexture("Scene/Irradiance", data->environment.irradiance);
            r.prefilter = impTexture("Scene/Prefilter", data->environment.prefiltered);
            r.brdfLUT = impTexture("Scene/BRDFLUT", data->environment.brdfLut);
        }

        r.particle = particleSystem.declareResources(b);
        return r;
    }

    struct SceneRenderer::Impl
    {
        const rhi::DefaultSamplers &defaultSamplers;
        RendererDefaults defaults;
        rhi::DescriptorLayoutCache layoutCache;
        rhi::PipelineCache pipelineCache;
        frame::ResourceManager resourceManager;
        frame::ViewSystem viewSystem;

        ShaderLocator shaderLocator;
        frame::RenderGraphExecutor renderGraphExecutor;
        uint64_t lastSceneFrameNumber = UINT64_MAX;
        SceneBuildFn sceneBuild;
        std::unordered_map<frame::RenderViewHandle, std::unique_ptr<IRenderPipeline>, frame::RenderViewHandleHash> viewPipelineLookup;

        ParticleSystem particleSystem;
        Impl(rhi::RHIDevice &device, std::string shaderDir, bool isMetal) : defaultSamplers(device.defaultSamplers()), defaults(device), layoutCache(device), pipelineCache(device), resourceManager(device), viewSystem(resourceManager), shaderLocator(shaderDir, isMetal)
        {
        }
        ~Impl()
        {

            for (auto &[handle, pipeline] : viewPipelineLookup)
            {
                viewSystem.destroyView(handle);
            }
            viewPipelineLookup.clear();
        }
    };

    SceneRenderer::SceneRenderer(rhi::RHIDevice &device, std::string shaderDir, bool isMetal) : m_impl(std::make_unique<SceneRenderer::Impl>(device, shaderDir, isMetal)) {}
    SceneRenderer::~SceneRenderer() = default;

    frame::RenderViewHandle SceneRenderer::createView(const Extent2D &extent, std::unique_ptr<IRenderPipeline> pipeline)
    {
        assert(pipeline);

        auto viewHandle = m_impl->viewSystem.createView(extent);

        m_impl->viewPipelineLookup[viewHandle] = std::move(pipeline);

        return viewHandle;
    }

    void SceneRenderer::setViewPipeline(frame::RenderViewHandle view, std::unique_ptr<IRenderPipeline> pipeline)
    {
        assert(pipeline);
        auto it = m_impl->viewPipelineLookup.find(view);
        if (it == m_impl->viewPipelineLookup.end())
            return;

        m_impl->viewSystem.resetView(view);

        it->second = std::move(pipeline);
    }

    void SceneRenderer::resize(frame::RenderViewHandle view, const Extent2D &extent)
    {
        m_impl->viewSystem.resize(view, extent);
    }

    void SceneRenderer::destroyView(frame::RenderViewHandle view)
    {
        m_impl->viewPipelineLookup.erase(view);
        m_impl->viewSystem.destroyView(view);
    }

    SceneFrameResult SceneRenderer::prepareFrame(const SceneRequest &req, const frame::FrameInfo &frameInfo)
    {
        frame::RenderGraphBuilder graphBuilder{m_impl->resourceManager};

        assert(m_impl->lastSceneFrameNumber != frameInfo.frameNumber && "Scene has prepared twice");
        SceneContext ctx{
            .builder = graphBuilder,
            .pipelines = m_impl->pipelineCache,
            .layouts = m_impl->layoutCache,
            .request = req,
            .shaders = m_impl->shaderLocator,
            .samplers = m_impl->defaultSamplers};
        m_impl->particleSystem.update(req.emitters, req.deltaTime, req.resetParticles);
        if (m_impl->sceneBuild)
            m_impl->sceneBuild(graphBuilder);

        m_impl->particleSystem.declare(ctx);
        frame::ResourceFrameInfo resourceFrameInfo{
            .rhiFrame = frameInfo.frameIndex,
            .viewFrame = uint32_t(frameInfo.frameNumber),
            .globalFrame = uint32_t(frameInfo.frameNumber),
            .viewHandle = frame::RenderViewHandle{}};
        frame::GraphExecuteInfo executeInfo{
            .cmd = frameInfo.cmd,
            .view = nullptr,
            .frameInfo = resourceFrameInfo,
            .timer = frameInfo.timer};
        m_impl->renderGraphExecutor.prepare(graphBuilder, m_impl->resourceManager, executeInfo);
        m_impl->renderGraphExecutor.run(graphBuilder, executeInfo);
        SceneFrameResult result;
        result.stats.particle = m_impl->particleSystem.readback(m_impl->resourceManager, resourceFrameInfo);

        m_impl->lastSceneFrameNumber = frameInfo.frameNumber;

        return result;
    }
    RenderResult SceneRenderer::render(frame::RenderViewHandle view, const RenderRequest &request, const frame::FrameInfo &frameInfo)
    {

        assert(m_impl->lastSceneFrameNumber == frameInfo.frameNumber && "render() called before prepareFrame() this frame");
        auto it = m_impl->viewPipelineLookup.find(view);

        assert(it != m_impl->viewPipelineLookup.end() && "View not found");

        auto pipeline = it->second.get();

        RenderResult result;
        result.output = m_impl->viewSystem.render(view, frameInfo, [&](frame::RenderGraphBuilder &builder, const frame::RenderView &renderView)
                                                  {
         RenderContext ctx{
            .builder = builder,
            .view = renderView,
            .request = request,
            .pipelines = m_impl->pipelineCache,
            .layouts = m_impl->layoutCache,
            .shaders = m_impl->shaderLocator,
            .scene = importScene(builder, m_impl->defaults,m_impl->particleSystem,request.sceneData),
            .samplers = m_impl->defaultSamplers
         };

         pipeline->declare(ctx);
        

         pipeline->readback({
            .resources = m_impl->resourceManager,
            .view = ctx.view.handle,
            .frame = {
                .rhiFrame = frameInfo.frameIndex,
                .viewFrame = ctx.view.frameIdx,
                .viewHandle = ctx.view.handle
            }
         }, result.stats);


       return builder.blackboard().get<SceneColor>().texture; });

        return result;
    }

} // namespace nitro::renderer
