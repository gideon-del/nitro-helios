#include "nitro-renderer/passes/deferred-lighting-pass.h"

namespace
{
    using namespace nitro::renderer;
    struct LightingFrame
    {
        glm::mat4 invViewProj;
        glm::vec4 cameraPosition;
        glm::vec4 lightDirection;
        glm::vec4 lightColor;
        glm::vec4 ambient;
        glm::vec4 skyColor;
        uint32_t debugMode;
        uint32_t prefilterMipCount;
        float envIntensity;
        uint32_t hasEnvironment;
        float aoDepthSigma;
        uint32_t numTilesX;
        float emissiveScale;
        float _pads;
    };
    static_assert(sizeof(LightingFrame) == 176);

    struct ShadowFrame
    {
        glm::mat4 cascadeViewProj[4];
        glm::mat4 view;
        glm::vec4 splits;
        glm::vec4 params;
        glm::vec4 texelWorld;
    };

    static_assert(sizeof(ShadowFrame) == 368);

    uint32_t
    toLightingDebug(PipelineSettings::DebugMode mode)
    {
        using M = PipelineSettings::DebugMode;
        switch (mode)
        {
        case M::GGX:
            return 1;
        case M::Fresnel:
            return 2;
        case M::Geometry:
            return 3;
        case M::Ambient:
            return 4;
        case M::Direct:
            return 5;
        case M::DiffuseIBL:
            return 6;
        case M::SpecularIBL:
            return 7;
        case M::Cascade:
            return 8;
        case M::SSAO:
            return 9;
        case M::TileLights:
            return 10;
        case M::Lit:
        case M::Depth:
        case M::Albedo:
        case M::Normal:
        case M::Material:
        case M::Emissive:
        case M::WorldPosition:
            return 0;
        }
        return 0;
    }
}
namespace nitro::renderer
{
    LightingOutputs addDeferredLightingPass(RenderContext &ctx, const GBufferOutputs &gbuf, const ShadowCascadeOutput &shadow, const BilateralBlurOutputs &ssao, const TileLightCullOutput &tileLight)
    {
        rhi::TextureDesc lightingDesc;
        lightingDesc.format = rhi::TextureDesc::ImageFormat::ColorRGBA16;
        lightingDesc.usage = rhi::TextureDesc::Usage::RenderTarget | rhi::TextureDesc::Usage::ShaderRead;

        frame::GPUResourceOptions lightingOptions;
        lightingOptions.scope = frame::ResourceScope::View;
        lightingOptions.viewHandle = ctx.view.handle;
        lightingOptions.lifetime = frame::ResourceLifetimeType::Transient;
        lightingOptions.instanceType = frame::ResourceInstanceType::Single;

        auto lightingHandle = ctx.builder.createTexture("Lighting", lightingDesc, frame::ResourceSize::textureViewRelative(), lightingOptions);

        auto albedoHandle = gbuf.albedo;
        auto normalHandle = gbuf.normal;
        auto materialHandle = gbuf.material;
        auto emissiveHandle = gbuf.emissive;
        auto depthHandle = gbuf.depth;

        auto environmentHandle = ctx.scene.environment;
        auto irradianceHandle = ctx.scene.irradiance;
        auto prefilterHandle = ctx.scene.prefilter;
        auto brdfLUTHandle = ctx.scene.brdfLUT;

        rhi::BufferDesc uboDesc;

        uboDesc.usage = rhi::BufferDesc::Usage::Uniform;
        uboDesc.storage = rhi::BufferDesc::StorageMode::Shared;

        frame::GPUResourceOptions uboOptions;
        uboOptions.scope = frame::ResourceScope::View;
        uboOptions.viewHandle = ctx.view.handle;
        uboOptions.lifetime = frame::ResourceLifetimeType::Persistent;
        uboOptions.instanceType = frame::ResourceInstanceType::PerFrame;

        auto uboHandle = ctx.builder.createBuffer("Lighting UBO", uboDesc, frame::ResourceSize::bufferAbsolute(sizeof(LightingFrame)), uboOptions);

        rhi::BufferDesc shadowUBODesc;

        shadowUBODesc.usage = rhi::BufferDesc::Usage::Uniform;
        shadowUBODesc.storage = rhi::BufferDesc::StorageMode::Shared;

        frame::GPUResourceOptions shadowUBOOptions;
        shadowUBOOptions.scope = frame::ResourceScope::View;
        shadowUBOOptions.viewHandle = ctx.view.handle;
        shadowUBOOptions.lifetime = frame::ResourceLifetimeType::Persistent;
        shadowUBOOptions.instanceType = frame::ResourceInstanceType::PerFrame;

        auto shadowUboHandle = ctx.builder.createBuffer("Shadow UBO", shadowUBODesc, frame::ResourceSize::bufferAbsolute(sizeof(ShadowFrame)), shadowUBOOptions);

        auto ssaoHandle = ssao.output;
        std::vector<rhi::RHIDescriptorBinding> bindings = {
            {rhi::RHIDescriptorBinding::Type::UniformBuffer,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             0},
            {rhi::RHIDescriptorBinding::Type::Sampler,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             1},
            {rhi::RHIDescriptorBinding::Type::Sampler,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             2},
            {rhi::RHIDescriptorBinding::Type::Sampler,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             3},
            {rhi::RHIDescriptorBinding::Type::Sampler,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             4},
            {rhi::RHIDescriptorBinding::Type::Sampler,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             5},
            {rhi::RHIDescriptorBinding::Type::Sampler,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             6},
            {rhi::RHIDescriptorBinding::Type::Sampler,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             7},
            {rhi::RHIDescriptorBinding::Type::Sampler,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             8},
            {rhi::RHIDescriptorBinding::Type::Sampler,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             9},
            {rhi::RHIDescriptorBinding::Type::UniformBuffer,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             10},
            {rhi::RHIDescriptorBinding::Type::Sampler,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             11},
            {rhi::RHIDescriptorBinding::Type::Sampler,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             12},
            {rhi::RHIDescriptorBinding::Type::Sampler,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             13},
            {rhi::RHIDescriptorBinding::Type::Sampler,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             14},
            {rhi::RHIDescriptorBinding::Type::Sampler,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             15},

            {rhi::RHIDescriptorBinding::Type::StorageBuffer,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             16},
            {rhi::RHIDescriptorBinding::Type::StorageBuffer,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             17},
            {rhi::RHIDescriptorBinding::Type::StorageBuffer,
             rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             18},
        };

        auto layout = ctx.layouts.get(bindings);

        rhi::PipelineDesc pipelineDesc;
        pipelineDesc.hasPushConstant = false;
        pipelineDesc.layouts = {layout->getHandle()};
        pipelineDesc.hasDepth = false;
        pipelineDesc.colorAttachments = {rhi::TextureDesc::ImageFormat::ColorRGBA16};

        pipelineDesc.shaders.push_back(ctx.shaders.vertex("lighting"));
        pipelineDesc.shaders.push_back(ctx.shaders.fragment("lighting"));

        auto pipeline = ctx.pipelines.get(pipelineDesc);

        LightingFrame lightingFrame{
            .invViewProj = ctx.request.camera.invViewProj,
            .cameraPosition = glm::vec4(ctx.request.camera.position, 0.0f),
            .lightDirection = glm::vec4(ctx.request.sceneData->directionalLight.direction, 0.0f),
            .lightColor = glm::vec4(ctx.request.sceneData->directionalLight.color, ctx.request.sceneData->directionalLight.intensity),
            .ambient = glm::vec4(ctx.request.sceneData->environment.ambientColor, ctx.request.sceneData->environment.ambientIntensity),
            .skyColor = glm::vec4(ctx.request.sceneData->environment.skyColor, 1.0f),
            .debugMode = toLightingDebug(ctx.request.pipelineSettings.debugMode),
            .prefilterMipCount = ctx.request.sceneData->environment.prefilterMipCount,
            .envIntensity = ctx.request.sceneData->environment.intensity,
            .hasEnvironment = ctx.request.sceneData->environment.valid() ? 1u : 0u,
            .aoDepthSigma = ctx.request.pipelineSettings.ssao.depthSigma,
            .numTilesX = tileLight.numTilesX,
            .emissiveScale = ctx.request.pipelineSettings.emissiveScale};
        auto sampler = ctx.samplers.linearClamp;
        auto shadowSampler = ctx.samplers.shadow;
        auto nearestSampler = ctx.samplers.nearestClamp;
        std::array<frame::LogicalTextureHandle, kCascadeCount> shadowDepths;

        for (size_t i = 0; i < shadow.outputs.size(); i++)
        {
            shadowDepths[i] = shadow.outputs[i];
        }
        ShadowFrame shadowFrame;

        shadowFrame.params = glm::vec4(ctx.request.pipelineSettings.shadow.normalOffset, 1.0f / float(ctx.request.pipelineSettings.shadow.resolution), ctx.request.pipelineSettings.shadow.enabled ? 1.0f : 0.0f, 0.0f);
        shadowFrame.splits = shadow.data.splits;
        shadowFrame.view = ctx.request.camera.view;
        shadowFrame.texelWorld = shadow.data.texelWorld;
        for (size_t i = 0; i < shadow.data.viewProj.size(); i++)
        {
            shadowFrame.cascadeViewProj[i] = shadow.data.viewProj[i];
        }

        auto lightCountHandle = tileLight.count;
        auto lightIndicesHandle = tileLight.indices;
        auto pointLightHandle = ctx.scene.lights;

        auto &renderPass = ctx.builder.addRenderPass("Deferred Lighting", [=](const frame::PassContext &p)
                                                     {
                                      auto *ubo = p.resources.get(uboHandle);
                                      ubo->upload(&lightingFrame, sizeof(LightingFrame));

                                      auto *shadowUbo = p.resources.get(shadowUboHandle);
                                      shadowUbo->upload(&shadowFrame, sizeof(ShadowFrame));

                                      auto *descriptorSet = p.cmd.allocateDescriptorSet(layout);

                                      descriptorSet->writeBuffer(ubo, 0);
                                      rhi::TextureBinding textureBinding;
                                      textureBinding.sampler = sampler;

                                      textureBinding.texture = p.resources.get(albedoHandle);
                                      descriptorSet->writeTexture(textureBinding, 1, rhi::ImageLayout::ShaderReadOnly);

                                      textureBinding.texture = p.resources.get(normalHandle);
                                      descriptorSet->writeTexture(textureBinding, 2, rhi::ImageLayout::ShaderReadOnly);

                                      textureBinding.texture = p.resources.get(materialHandle);
                                      descriptorSet->writeTexture(textureBinding, 3, rhi::ImageLayout::ShaderReadOnly);

                                      textureBinding.texture = p.resources.get(emissiveHandle);
                                      descriptorSet->writeTexture(textureBinding, 4, rhi::ImageLayout::ShaderReadOnly);

                                      textureBinding.texture = p.resources.get(depthHandle);
                                      descriptorSet->writeTexture(textureBinding, 5, rhi::ImageLayout::ShaderReadOnly);

                                      textureBinding.texture = p.resources.get(environmentHandle);
                                      descriptorSet->writeTexture(textureBinding, 6, rhi::ImageLayout::ShaderReadOnly);

                                      textureBinding.texture = p.resources.get(irradianceHandle);
                                      descriptorSet->writeTexture(textureBinding, 7, rhi::ImageLayout::ShaderReadOnly);

                                      textureBinding.texture = p.resources.get(prefilterHandle);
                                      descriptorSet->writeTexture(textureBinding, 8, rhi::ImageLayout::ShaderReadOnly);

                                      textureBinding.texture = p.resources.get(brdfLUTHandle);
                                      descriptorSet->writeTexture(textureBinding, 9, rhi::ImageLayout::ShaderReadOnly);

                                         descriptorSet->writeBuffer(shadowUbo, 10);

                                       textureBinding.sampler = shadowSampler;
                                    
                   for(size_t i=0; i < shadowDepths.size(); i++){

                                      textureBinding.texture = p.resources.get(shadowDepths[i]);
                                      descriptorSet->writeTexture(textureBinding, 11 +i, rhi::ImageLayout::ShaderReadOnly);
                         }
                         textureBinding.sampler = nearestSampler;
                            textureBinding.texture = p.resources.get(ssaoHandle);
                                      descriptorSet->writeTexture(textureBinding, 15, rhi::ImageLayout::ShaderReadOnly);

                                      descriptorSet->writeBuffer(p.resources.get(pointLightHandle), 16);
                                      descriptorSet->writeBuffer(p.resources.get(lightCountHandle), 17);
                                      descriptorSet->writeBuffer(p.resources.get(lightIndicesHandle), 18);
                                   

                                      descriptorSet->commit();

                                      rhi::RenderingDesc renderPassDesc;

                                      renderPassDesc.colors = {{{.texture = p.resources.get(lightingHandle),
                                                                 .load = rhi::LoadOp::Clear,
                                                                 .store = rhi::StoreOp::Store}}};

                                      p.cmd.beginRendering(renderPassDesc);
                                      p.cmd.bindPipeline(pipeline);
                                      p.cmd.bindDescriptorSet(descriptorSet, 0);

                                      rhi::RHIViewport viewport;
                                      viewport.width = p.view().size.width;
                                      viewport.height = p.view().size.height;

                                      rhi::RHIScissor scissor;
                                      scissor.width = p.view().size.width;
                                      scissor.height = p.view().size.height;

                                      p.cmd.setViewPort(viewport);
                                      p.cmd.setScissor(scissor);

                                      p.cmd.draw(3);
                                      p.cmd.endRendering(); })
                               .read(gbuf.albedo, rhi::ResourceState::ShaderRead)
                               .read(gbuf.normal, rhi::ResourceState::ShaderRead)
                               .read(gbuf.material, rhi::ResourceState::ShaderRead)
                               .read(gbuf.emissive, rhi::ResourceState::ShaderRead)
                               .read(gbuf.depth, rhi::ResourceState::ShaderRead)
                               .read(ssao.output, rhi::ResourceState::ShaderRead)
                               .write(lightingHandle, rhi::ResourceState::RenderTarget)
                               .read(uboHandle, rhi::ResourceState::UniformBuffer)
                               .read(shadowUboHandle, rhi::ResourceState::UniformBuffer)
                               .read(environmentHandle, rhi::ResourceState::ShaderRead)
                               .read(irradianceHandle, rhi::ResourceState::ShaderRead)
                               .read(prefilterHandle, rhi::ResourceState::ShaderRead)
                               .read(brdfLUTHandle, rhi::ResourceState::ShaderRead)
                               .read(tileLight.count, rhi::ResourceState::ShaderRead)
                               .read(tileLight.indices, rhi::ResourceState::ShaderRead)
                               .read(ctx.scene.lights, rhi::ResourceState::ShaderRead)

            ;

        for (auto &s : shadow.outputs)
        {
            renderPass.read(s, rhi::ResourceState::ShaderRead);
        }
        LightingOutputs output{
            .sceneColor = lightingHandle};

        return output;
    }
} // namespace nitro::renderer
