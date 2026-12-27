#include "nitro-renderer/render-pipeline/deferred-pipeline.h"
#include "nitro-renderer/passes/mesh-compact-pass.h"
#include "nitro-renderer/passes/depth-prepass.h"
#include "nitro-renderer/passes/gbuffer-pass.h"
#include "nitro-renderer/passes/debug-view-pass.h"
#include "nitro-renderer/passes/deferred-lighting-pass.h"
#include "nitro-renderer/passes/tonemap-pass.h"
#include "nitro-renderer/stage-outputs.h"
#include "nitro-renderer/passes/shadow-pass.h"
#include "nitro-renderer/shadows/cascades.h"
#include "nitro-renderer/passes/ambient-occlusion-pass.h"
#include "nitro-renderer/passes/bilateral-blur-pass.h"
#include "nitro-renderer/passes/tile-light-cull-pass.h"
#include "nitro-renderer/passes/hiz-build-pass.h"
#include "nitro-renderer/passes/bloom-pass.h"
#include "nitro-renderer/passes/auto-exposure-pass.h"
#include "nitro-renderer/passes/fxaa-pass.h"
#include "nitro-renderer/passes/particle-billboard-pass.h"

#include <array>
#include <bit>
namespace nitro::renderer
{

    namespace
    {
        using namespace nitro::renderer;

        frame::LogicalTextureHandle pick(const GBufferOutputs &g, PipelineSettings::DebugMode mode)
        {
            switch (mode)
            {
            case PipelineSettings::DebugMode::Albedo:
                return g.albedo;
            case PipelineSettings::DebugMode::Normal:
                return g.normal;
            case PipelineSettings::DebugMode::Material:
                return g.material;
            case PipelineSettings::DebugMode::Emissive:
                return g.emissive;
            case PipelineSettings::DebugMode::Depth:
            case PipelineSettings::DebugMode::WorldPosition:
                return g.depth;
            case PipelineSettings::DebugMode::Lit:
                break;
            }
            assert(false && "mode has no G-buffer source");
            return g.albedo;
        }

        GBufferView toGBufferView(PipelineSettings::DebugMode mode)
        {
            switch (mode)
            {
            case PipelineSettings::DebugMode::Albedo:
                return GBufferView::Albedo;
            case PipelineSettings::DebugMode::Normal:
                return GBufferView::Normal;
            case PipelineSettings::DebugMode::Material:
                return GBufferView::Material;
            case PipelineSettings::DebugMode::Emissive:
                return GBufferView::Emissive;
            case PipelineSettings::DebugMode::Depth:
                return GBufferView::Depth;
            case PipelineSettings::DebugMode::WorldPosition:
                return GBufferView::WorldPosition;
            case PipelineSettings::DebugMode::Lit:
            case PipelineSettings::DebugMode::GGX:
            case PipelineSettings::DebugMode::Fresnel:
            case PipelineSettings::DebugMode::Geometry:
            case PipelineSettings::DebugMode::Ambient:
            case PipelineSettings::DebugMode::Direct:
                break;
            }
            assert(false && "mode has no G-buffer view");
            return GBufferView::Albedo;
        }

        void publish(RenderContext &ctx, RenderPipelineOutput output)
        {
            ctx.builder.blackboard().add<RenderPipelineOutput>(output);
        }

        bool isGBufferView(PipelineSettings::DebugMode m) { return m >= PipelineSettings::DebugMode::Depth && m <= PipelineSettings::DebugMode::WorldPosition; }
        std::array<glm::vec4, 6> extractFrustum(const glm::mat4 &vp)
        {
            std::array<glm::vec4, 6> planes;
            // Left Plane
            planes[0] = glm::vec4(
                vp[0][3] + vp[0][0],
                vp[1][3] + vp[1][0],
                vp[2][3] + vp[2][0],
                vp[3][3] + vp[3][0]);

            // Right Plane
            planes[1] = glm::vec4(
                vp[0][3] - vp[0][0],
                vp[1][3] - vp[1][0],
                vp[2][3] - vp[2][0],
                vp[3][3] - vp[3][0]);
            // Top Plane
            planes[2] = glm::vec4(
                vp[0][3] + vp[0][1],
                vp[1][3] + vp[1][1],
                vp[2][3] + vp[2][1],
                vp[3][3] + vp[3][1]);

            // Bottom Plane
            planes[3] = glm::vec4(
                vp[0][3] - vp[0][1],
                vp[1][3] - vp[1][1],
                vp[2][3] - vp[2][1],
                vp[3][3] - vp[3][1]);

            // Near Plane
            planes[4] = glm::vec4(
                vp[0][2],
                vp[1][2],
                vp[2][2],
                vp[3][2]);

            // Far Plane
            planes[5] = glm::vec4(
                vp[0][3] - vp[0][2],
                vp[1][3] - vp[1][2],
                vp[2][3] - vp[2][2],
                vp[3][3] - vp[3][2]);

            return planes;
        };
        bool isDataView(PipelineSettings::DebugMode m)
        {
            using M = PipelineSettings::DebugMode;
            return m == M::SSAO || m == M::Fresnel || m == M::Geometry || m == M::GGX || m == M::Cascade || m == M::TileLights;
        }
    }

    static frame::LogicalTextureHandle createPersistentOutputTexture(RenderContext &ctx, std::string_view name, const rhi::TextureDesc &desc)
    {
        frame::GPUResourceOptions options;
        options.viewHandle = ctx.view.handle;
        options.scope = frame::ResourceScope::View;
        options.lifetime = frame::ResourceLifetimeType::Persistent;
        options.instanceType = frame::ResourceInstanceType::Single;

        return ctx.builder.createTexture(std::string(name), desc, frame::ResourceSize::textureViewRelative(), options);
    }
    static frame::LogicalTextureHandle createSingleTransientTexture(RenderContext &ctx, std::string_view name, const rhi::TextureDesc &desc)
    {
        frame::GPUResourceOptions options;
        options.viewHandle = ctx.view.handle;
        options.scope = frame::ResourceScope::View;
        options.lifetime = frame::ResourceLifetimeType::Transient;
        options.instanceType = frame::ResourceInstanceType::Single;

        return ctx.builder.createTexture(std::string(name), desc, frame::ResourceSize::textureViewRelative(), options);
    }

    void DeferredPipeline::declare(RenderContext &ctx)
    {
        rhi::TextureDesc hizDesc;
        hizDesc.format = rhi::TextureDesc::ImageFormat::ColorR32;
        hizDesc.usage = rhi::TextureDesc::Usage::ShaderRead | rhi::TextureDesc::Usage::Storage;

        auto hizSize = frame::ResourceSize::viewRelativeExtent(ctx.view.size, 0.5f);
        uint32_t w = std::max(1u, hizSize.width), h = std::max(1u, hizSize.height);
        uint32_t mipCount = std::bit_width(std::max(w, h));
        hizDesc.mipmaps = mipCount;

        frame::GPUResourceOptions hizOptions;
        hizOptions.scope = frame::ResourceScope::View;
        hizOptions.viewHandle = ctx.view.handle;
        hizOptions.instanceType = frame::ResourceInstanceType::Temporal;
        hizOptions.historyCount = 2;
        hizOptions.lifetime = frame::ResourceLifetimeType::Persistent;

        auto hizTemporal = ctx.builder.createTemporalTexture("HiZ Buffer", hizDesc, frame::ResourceSize::textureViewRelative(0.5f), hizOptions);

        const auto mode = ctx.request.pipelineSettings.debugMode;
        auto cull = addMeshCompactPass(ctx, {.planes = extractFrustum(ctx.request.camera.viewProj), .frustumCull = ctx.request.pipelineSettings.frustumCullEnabled, .lodEnabled = ctx.request.pipelineSettings.lodEnabled, .occlusion = ctx.request.pipelineSettings.occlusionCullEnabled, .testNearPlane = true, .name = "Geometry"}, HiZInput{.texture = hizTemporal.previous, .mipCount = mipCount});

        m_cullSateGeometryHandle = cull.cullStatHandle;

        auto cascadeData = computeCascades(
            ctx.request.camera,
            ctx.request.lighting.sun.direction,
            ctx.request.pipelineSettings.shadow);
        ShadowCascadeOutput shadowOutput;
        shadowOutput.data = cascadeData;

        for (uint32_t i = 0; i < kCascadeCount; i++)
        {

            auto cascadeCullOutput = addMeshCompactPass(ctx, {.planes = extractFrustum(cascadeData.viewProj[i]),
                                                              .frustumCull = true,
                                                              .lodEnabled = true,
                                                              .occlusion = false,
                                                              .testNearPlane = false,
                                                              .name = "Shadow/Cascade " + std::to_string(i)});
            auto shadowOuput = addShadowPass(ctx, cascadeCullOutput, cascadeData.viewProj[i], i, ctx.request.pipelineSettings.shadow);
            shadowOutput.outputs[i] = shadowOuput.depth;
        }

        auto depthOutput = addDepthPrepass(ctx, cull);
        addHiZBuildPass(ctx, depthOutput.depth, {.texture = hizTemporal.current, .mipCount = mipCount});

        RenderPipelineOutput output;
        output.depth = depthOutput.depth;
        output.isDebugView = true;
        if (mode == PipelineSettings::DebugMode::HiZ)
        {
            output.color = addDebugViewPass(ctx, hizTemporal.previous, GBufferView::HiZ, float(ctx.request.pipelineSettings.hizMip), mipCount).output;
            return publish(ctx, output);
        };
        if (mode == PipelineSettings::DebugMode::Depth)
        {

            output.color = addDebugViewPass(ctx, depthOutput.depth, GBufferView::Depth).output;
            return publish(ctx, output);
        }

        auto tile = addTileLightCullPass(ctx, depthOutput.depth);

        auto gbuf = addGBufferPass(ctx, cull, depthOutput);

        if (isGBufferView(mode))
        {
            output.color = addDebugViewPass(ctx, pick(gbuf, mode), toGBufferView(mode)).output;
            return publish(ctx, output);
        }

        auto ambientOutput = addAmbientOcclusionPass(ctx, gbuf);
        auto blurOutput = addBilateralBlurPass(ctx, {.source = ambientOutput.output,
                                                     .radius = ctx.request.pipelineSettings.ssao.blurRadius,
                                                     .depthSigma = ctx.request.pipelineSettings.ssao.depthSigma,
                                                     .name = "AO"});

        auto lightOutput = addDeferredLightingPass(ctx, gbuf, shadowOutput, blurOutput, tile);

        if (isDataView(mode))
        {
            output.color = addDebugViewPass(ctx, lightOutput.sceneColor, GBufferView::Albedo).output;
            return publish(ctx, output);
        };

        auto sceneColor = lightOutput.sceneColor;

        addParticleBillboardPass(ctx, {.scene = sceneColor, .depth = gbuf.depth});

        auto bloomColor = ctx.request.postSettings.bloom.enabled ? addBloomPass(ctx, sceneColor) : ctx.scene.defaults.black;
        auto exposureTex = ctx.request.postSettings.autoExposure.enabled ? addAutoExposurePass(ctx, sceneColor) : ctx.scene.defaults.white;

        rhi::TextureDesc outputDesc;
        outputDesc.format = rhi::TextureDesc::ImageFormat::ColorSRGB8;
        outputDesc.usage = rhi::TextureDesc::Usage::RenderTarget | rhi::TextureDesc::Usage::ShaderRead | rhi::TextureDesc::Usage::CopySrc;

        auto outputTex = createPersistentOutputTexture(ctx, "Output Texture", outputDesc);

        if (ctx.request.postSettings.fxaa.enabled)
        {
            auto ldr = createSingleTransientTexture(ctx, "Tonemap", outputDesc);
            addTonemapPass(ctx, {sceneColor, bloomColor, exposureTex}, ldr);
            addFXAAPass(ctx, ldr, outputTex);
        }
        else
        {
            addTonemapPass(ctx, {sceneColor, bloomColor, exposureTex}, outputTex);
        }

        output.color = outputTex;
        output.isDebugView = false;
        publish(ctx, output);
    }

    void DeferredPipeline::readback(const ReadbackContext &ctx, ViewStats &stats)
    {
        const uint32_t slot = ctx.frame.rhiFrame;

        if (m_cullStatsWritten[slot])
        {
            if (auto *readbackBuffer = ctx.resources.get(m_cullSateGeometryHandle, ctx.frame))
            {
                auto *mapped = readbackBuffer->map();

                CullStats s;
                memcpy(&s, mapped, sizeof(CullStats));
                stats.cull = s;
                readbackBuffer->unmap();
            }
        }

        m_cullStatsWritten.set(slot);
    }
} // namespace nitro::renderer
