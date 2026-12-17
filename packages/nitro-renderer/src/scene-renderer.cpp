#include "nitro-renderer/scene-renderer.h"
#include "nitro-renderer/stage-outputs.h"
namespace nitro::renderer
{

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
    SceneRenderer::~SceneRenderer()
    {
        for (auto &[handle, pipeline] : m_viewPipelineLookup)
        {
            m_viewSystem.destroyView(handle);
        }
        m_viewPipelineLookup.clear();
    }

    frame::RenderViewHandle SceneRenderer::createView(const Extent2D &extent, std::unique_ptr<IRenderPipeline> pipeline)
    {
        assert(pipeline);

        auto viewHandle = m_viewSystem.createView(extent);

        m_viewPipelineLookup[viewHandle] = std::move(pipeline);

        return viewHandle;
    }

    void SceneRenderer::setViewPipeline(frame::RenderViewHandle view, std::unique_ptr<IRenderPipeline> pipeline)
    {
        assert(pipeline);
        auto it = m_viewPipelineLookup.find(view);
        if (it == m_viewPipelineLookup.end())
            return;

        m_viewSystem.resetView(view);

        it->second = std::move(pipeline);
    }

    void SceneRenderer::resize(frame::RenderViewHandle view, const Extent2D &extent)
    {
        m_viewSystem.resize(view, extent);
    }

    void SceneRenderer::destroyView(frame::RenderViewHandle view)
    {
        m_viewPipelineLookup.erase(view);
        m_viewSystem.destroyView(view);
    }

    SceneFrameResult SceneRenderer::prepareFrame(const SceneRequest &req, const frame::FrameInfo &frameInfo)
    {
        frame::RenderGraphBuilder graphBuilder{m_resourceManager};

        assert(m_lastSceneFrameNumber != frameInfo.frameNumber && "Scene has prepared twice");
        SceneContext ctx{
            .builder = graphBuilder,
            .pipelines = m_pipelineCache,
            .layouts = m_layoutCache,
            .request = req,
            .shaders = m_shaderLocator,
            .samplers = m_defaultSamplers};
        m_particleSystem.update(req.emitters, req.deltaTime, req.resetParticles);
        if (m_sceneBuild)
            m_sceneBuild(graphBuilder);

        m_particleSystem.declare(ctx);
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
        m_renderGraphExecutor.prepare(graphBuilder, m_resourceManager, executeInfo);
        m_renderGraphExecutor.run(graphBuilder, executeInfo);
        SceneFrameResult result;
        result.stats.particle = m_particleSystem.readback(m_resourceManager, resourceFrameInfo);

        m_lastSceneFrameNumber = frameInfo.frameNumber;

        return result;
    }
    RenderResult SceneRenderer::render(frame::RenderViewHandle view, const RenderRequest &request, const frame::FrameInfo &frameInfo)
    {

        assert(m_lastSceneFrameNumber == frameInfo.frameNumber && "render() called before prepareFrame() this frame");
        auto it = m_viewPipelineLookup.find(view);

        assert(it != m_viewPipelineLookup.end() && "View not found");

        auto pipeline = it->second.get();

        RenderResult result;
        result.output = m_viewSystem.render(view, frameInfo, [&](frame::RenderGraphBuilder &builder, const frame::RenderView &renderView)
                                            {
         RenderContext ctx{
            .builder = builder,
            .view = renderView,
            .request = request,
            .pipelines = m_pipelineCache,
            .layouts = m_layoutCache,
            .shaders = m_shaderLocator,
            .scene = importScene(builder, m_defaults,m_particleSystem,request.sceneData),
            .samplers = m_defaultSamplers
         };

         pipeline->declare(ctx);
        

         pipeline->readback({
            .resources = m_resourceManager,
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
