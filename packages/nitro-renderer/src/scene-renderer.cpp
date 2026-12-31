#include "nitro-renderer/scene-renderer.h"
#include "nitro-frame/graph/render-graph-executor.h"
#include "nitro-renderer/shader-locator.h"
#include "nitro-renderer/renderer-defaults.h"
#include "nitro-renderer/particles/particle-system.h"
#include "nitro-rhi/pipeline-cache.h"
#include "nitro-rhi/descriptor-layout-cache.h"
#include "nitro-frame/resources/resource-manager.h"
#include "nitro-renderer/render-pipeline/deferred-pipeline.h"
#include "nitro-rhi/rhi-device.h"
#include "nitro-frame/view/view-system.h"
#include "nitro-renderer/stage-outputs.h"
#include "nitro-renderer/gpu-scene.h"
#include "nitro-renderer/mesh-store.h"
#include "nitro-renderer/material-store.h"
#include "nitro-renderer/environment-store.h"

#include <unordered_map>
namespace nitro::renderer
{

    static std::unique_ptr<IRenderPipeline> makePipeline(PipelineKind kind)
    {
        switch (kind)
        {
        case PipelineKind::Deferred:
            return std::make_unique<DeferredPipeline>();
        }
        throw std::runtime_error("unknown PipelineKind");
    }

    struct SceneRenderer::Impl
    {
        rhi::RHIDevice &device;
        const rhi::DefaultSamplers &defaultSamplers;
        RendererDefaults defaults;
        rhi::DescriptorLayoutCache layoutCache;
        rhi::PipelineCache pipelineCache;
        frame::ResourceManager resourceManager;
        frame::ViewSystem viewSystem;

        ShaderLocator shaderLocator;
        frame::RenderGraphExecutor renderGraphExecutor;
        uint64_t lastSceneFrameNumber = UINT64_MAX;
        std::unordered_map<frame::RenderViewHandle, std::unique_ptr<IRenderPipeline>, frame::RenderViewHandleHash> viewPipelineLookup;

        ParticleSystem particleSystem;

        GPUScene gpuScene;
        MeshStore meshStore;
        MaterialStore materialStore;
        EnvironmentStore environmentStore;
        Impl(rhi::RHIDevice &device, std::string shaderDir, bool isMetal)
            : device(device), defaultSamplers(device.defaultSamplers()),
              defaults(device),
              layoutCache(device),
              pipelineCache(device),
              resourceManager(device),
              viewSystem(resourceManager),
              shaderLocator(shaderDir, isMetal),
              meshStore(device),
              materialStore(device),
              environmentStore(device, pipelineCache, layoutCache, shaderLocator)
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

        SceneGraphResources importScene(frame::RenderGraphBuilder &b, const GPUEnvironmentHandle environmentHandle)
        {

            SceneGraphResources r{};
            auto impTexture = [&](const char *name, rhi::RHITextureHandle h)
            {
                return h.isValid() ? b.importTexture(name, h) : frame::LogicalTextureHandle{};
            };
            auto imp = [&](const char *name, rhi::RHIBufferHandle h)
            {
                return h.isValid() ? b.importBuffer(name, h) : frame::LogicalBufferHandle{};
            };
            r.particle = particleSystem.declareResources(b);
            r.defaults.ssaoNoise = impTexture("Scene/OcclusionNoise", defaults.ssaoNoise);
            r.defaults.ssaoKernel = imp("Scene/OcclusionSampleBuffer", defaults.ssaoKernel);
            r.defaults.ssaoKernelCount = defaults.ssaoKernelCount;
            r.defaults.black = impTexture("Scene/Default/Black", defaults.black);
            r.defaults.white = impTexture("Scene/Default/White", defaults.white);
            r.defaults.flatNormal = impTexture("Scene/Default/Normal", defaults.flatNormal);
            r.defaults.hiZ = impTexture("Scene/Default/HiZ", defaults.hizPlaceholder);

            r.vertices = imp("Scene/Vertices", meshStore.vertexHandle());
            r.indices = imp("Scene/Indices", meshStore.indexHandle());
            r.meshes = imp("Scene/Meshes", meshStore.descriptorHandle());
            r.instances = b.createBuffer(gpuScene.instances);
            r.meshInstanceCount = gpuScene.instanceCount;
            r.materials = b.createBuffer(materialStore.materialBuffer());
            r.materialTextureSet = materialStore.descriptorSet();
            r.materialTextureLayout = materialStore.descriptorLayoutHandle();
            r.lights = b.createBuffer(gpuScene.pointLights);
            r.lightCount = gpuScene.pointLightCount;

            const auto &environment = environmentStore.get(environmentHandle);
            r.environment = impTexture("Scene/Environment", environment.cubemap);
            r.irradiance = impTexture("Scene/Irradiance", environment.irradianceMap);
            r.prefilter = impTexture("Scene/Prefilter", environment.prefilterMap);
            r.brdfLUT = impTexture("Scene/BRDFLUT", environmentStore.brdfLUT());
            r.prefilterMipCount = environment.prefilterMipCount;
            r.environmentValid = environmentStore.contains(environmentHandle);

            return r;
        }
    };

    SceneRenderer::SceneRenderer(rhi::RHIDevice &device, std::string shaderDir, bool isMetal) : m_impl(std::make_unique<SceneRenderer::Impl>(device, shaderDir, isMetal)) {}
    SceneRenderer::~SceneRenderer() = default;
    GPUMeshHandle SceneRenderer::createMesh(const MeshDesc &desc)
    {
        return m_impl->meshStore.create(desc);
    }
    void SceneRenderer::destroyMesh(const GPUMeshHandle handle)
    {
        m_impl->meshStore.destroy(handle);
    }

    GPUMaterialHandle SceneRenderer::createMaterial(const MaterialDesc &desc)
    {
        return m_impl->materialStore.create(desc);
    }

    void SceneRenderer::destroyMaterial(const GPUMaterialHandle handle)
    {
        m_impl->materialStore.destroy(handle);
    }
    void SceneRenderer::updateMaterial(const GPUMaterialHandle handle, const MaterialDesc &desc)
    {
        m_impl->materialStore.update(handle, desc);
    }
    frame::RenderViewHandle SceneRenderer::createView(const Extent2D &extent, PipelineKind pipeline)
    {

        auto viewHandle = m_impl->viewSystem.createView(extent);

        m_impl->viewPipelineLookup[viewHandle] = makePipeline(pipeline);

        return viewHandle;
    }

    void SceneRenderer::setViewPipeline(frame::RenderViewHandle view, PipelineKind pipeline)
    {

        auto it = m_impl->viewPipelineLookup.find(view);
        if (it == m_impl->viewPipelineLookup.end())
            return;

        m_impl->viewSystem.resetView(view);

        it->second = makePipeline(pipeline);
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

    GPUEnvironmentHandle SceneRenderer::createEnvironment(const EnvironmentDesc &desc)
    {
        return m_impl->environmentStore.create(desc);
    }
    void SceneRenderer::destroyEnvironment(const GPUEnvironmentHandle handle)
    {
        m_impl->environmentStore.destroy(handle);
    }

    SceneFrameResult SceneRenderer::prepareFrame(const SceneSnapshot &snapshot, const FrameParams &frameInfo)
    {
        assert(m_impl->lastSceneFrameNumber != frameInfo.frameNumber && "Scene has prepared twice");
        m_impl->meshStore.flush();

        frame::RenderGraphBuilder graphBuilder{m_impl->resourceManager};
        frame::ResourceFrameInfo resourceFrameInfo{
            .rhiFrame = m_impl->device.getCurrentFrameIndex(),
            .viewFrame = uint32_t(frameInfo.frameNumber),
            .globalFrame = uint32_t(frameInfo.frameNumber),
            .viewHandle = frame::RenderViewHandle{}};
        m_impl->materialStore.flush(m_impl->resourceManager, resourceFrameInfo);
        m_impl->gpuScene.upload(m_impl->resourceManager, snapshot, resourceFrameInfo, m_impl->meshStore, m_impl->materialStore);

        SceneContext ctx{
            .builder = graphBuilder,
            .pipelines = m_impl->pipelineCache,
            .layouts = m_impl->layoutCache,
            .snapshot = snapshot,
            .shaders = m_impl->shaderLocator,
            .samplers = m_impl->defaultSamplers,
            .deltaTime = frameInfo.deltaTime,
            .simulatedDeltaTime = frameInfo.simulationDeltaTime,
            .time = frameInfo.time};
        m_impl->particleSystem.update(snapshot.emitters, frameInfo.simulationDeltaTime, snapshot.emitterVersion);

        m_impl->particleSystem.declare(ctx);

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

    RenderResult SceneRenderer::render(frame::RenderViewHandle view, const RenderRequest &request, const FrameParams &frameParams)
    {

        assert(m_impl->lastSceneFrameNumber == frameParams.frameNumber && "render() called before prepareFrame() this frame");
        auto it = m_impl->viewPipelineLookup.find(view);

        assert(it != m_impl->viewPipelineLookup.end() && "View not found");

        auto pipeline = it->second.get();

        RenderResult result;

        frame::FrameInfo frameInfo{
            .cmd = frameParams.cmd,
            .frameIndex = m_impl->device.getCurrentFrameIndex(),
            .frameNumber = frameParams.frameNumber,
            .timer = frameParams.timer};
        result.output = m_impl->viewSystem.render(view, frameInfo, [&](frame::RenderGraphBuilder &builder, const frame::RenderView &renderView)
                                                  {
                                                      RenderContext ctx{
                                                          .builder = builder,
                                                          .view = renderView,
                                                          .request = request,
                                                          .pipelines = m_impl->pipelineCache,
                                                          .layouts = m_impl->layoutCache,
                                                          .shaders = m_impl->shaderLocator,
                                                          .scene = m_impl->importScene(builder, request.lighting.environment),
                                                          .samplers = m_impl->defaultSamplers,
                                                          .deltaTime = frameParams.deltaTime,
                                                          .time = frameParams.time};

                                                      pipeline->declare(ctx);

                                                      pipeline->readback({.resources = m_impl->resourceManager,
                                                                          .view = ctx.view.handle,
                                                                          .frame = {
                                                                              .rhiFrame = frameInfo.frameIndex,
                                                                              .viewFrame = ctx.view.frameIdx,
                                                                              .viewHandle = ctx.view.handle}},
                                                                         result.stats);

                                                      auto &output = builder.blackboard().get<RenderPipelineOutput>();

                                                      if (!request.extension || output.isDebugView)
                                                          return output.color;

                                                      ExtensionPassContext extensionCtx{
                                                          .builder = builder,
                                                          .pipelineCache = ctx.pipelines,
                                                          .layoutCache = ctx.layouts,
                                                          .samplers = m_impl->defaultSamplers,
                                                          .color = output.color,
                                                          .colorFormat = m_impl->resourceManager.info(builder.get(output.color)->physicalHandle).descriptor.format,
                                                          .depth = output.depth,
                                                          .depthFormat = m_impl->resourceManager.info(builder.get(output.depth)->physicalHandle).descriptor.format,
                                                          .extent = ctx.view.size,
                                                          .camera = request.camera,
                                                      };                                                     
                                                
                                                return request.extension(extensionCtx); });

        return result;
    }

} // namespace nitro::renderer
