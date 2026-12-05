#include "nitro-renderer/passes/tonemap-pass.h"

namespace
{

    using namespace nitro::renderer;
    struct TonemapPC
    {
        float exposure = 1.0f;
        uint32_t mode = 0;
        float strength = 0.1f;
        float _pads;
    };

    struct ColorGradeUBO
    {
        glm::vec4 lift{0.0f};
        glm::vec4 gain{1.0f};
        glm::vec4 gamma{1.0f};
        float saturation = 1.0f;
        float temperature = 0.0f;
        float tint = 0.0f;
        float contrast = 1.0f;
    };
    static_assert(sizeof(ColorGradeUBO) == 64);

    static bool isDataView(PipelineSettings::DebugMode m)
    {
        using M = PipelineSettings::DebugMode;
        switch (m)
        {
        case M::GGX:
        case M::Fresnel:
        case M::Geometry:
            return true;
        case M::Lit:
        case M::Ambient:
        case M::Direct:
        case M::Depth:
        case M::Albedo:
        case M::Normal:
        case M::Material:
        case M::Emissive:
        case M::WorldPosition:
            return false;
        }
        return false;
    }
}
namespace nitro::renderer
{
    TonemapOutputs addTonemapPass(RenderContext &ctx, const TonemapInput input)
    {
        rhi::TextureDesc tonemapDesc;
        tonemapDesc.format = rhi::TextureDesc::ImageFormat::ColorSRGB8;
        tonemapDesc.usage = rhi::TextureDesc::Usage::RenderTarget | rhi::TextureDesc::Usage::ShaderRead;

        frame::GPUResourceOptions tonemapOptions;
        tonemapOptions.scope = frame::ResourceScope::View;
        tonemapOptions.viewHandle = ctx.view.handle;
        tonemapOptions.lifetime = frame::ResourceLifetimeType::Persistent;
        tonemapOptions.instanceType = frame::ResourceInstanceType::Single;

        auto tonemapHandle = ctx.builder.createTexture("Tonemap", tonemapDesc, frame::ResourceSize::textureViewRelative(), tonemapOptions);

        auto sceneColorHandle = input.sceneColor;
        auto bloomColorHandle = input.bloomTex;
        auto exposureHandle = input.exposureTex;

        rhi::BufferDesc colorGradeDesc;
        colorGradeDesc.storage = rhi::BufferDesc::StorageMode::Shared;
        colorGradeDesc.usage = rhi::BufferDesc::Usage::Uniform;

        frame::GPUResourceOptions colorGradeOptions;
        colorGradeOptions.scope = frame::ResourceScope::View;
        colorGradeOptions.viewHandle = ctx.view.handle;
        colorGradeOptions.lifetime = frame::ResourceLifetimeType::Persistent;
        colorGradeOptions.instanceType = frame::ResourceInstanceType::PerFrame;

        auto colorGradeHandle = ctx.builder.createBuffer("Color Grade UBO", colorGradeDesc, frame::ResourceSize::bufferAbsolute(sizeof(ColorGradeUBO)), colorGradeOptions);

        std::vector<rhi::RHIDescriptorBinding>
            bindings{
                {.type = rhi::RHIDescriptorBinding::Type::Sampler,
                 .stage = rhi::RHIDescriptorBinding::ShaderStage::Fragment,
                 .binding = 0},
                {.type = rhi::RHIDescriptorBinding::Type::Sampler,
                 .stage = rhi::RHIDescriptorBinding::ShaderStage::Fragment,
                 .binding = 1},
                {.type = rhi::RHIDescriptorBinding::Type::Sampler,
                 .stage = rhi::RHIDescriptorBinding::ShaderStage::Fragment,
                 .binding = 2},
                {.type = rhi::RHIDescriptorBinding::Type::UniformBuffer,
                 .stage = rhi::RHIDescriptorBinding::ShaderStage::Fragment,
                 .binding = 3},
        };

        auto layout = ctx.layouts.get(bindings);

        rhi::PipelineDesc pipelineDesc;
        pipelineDesc.depthTest = rhi::CompareOp::Always;
        pipelineDesc.depthWrite = false;
        pipelineDesc.hasDepth = false;
        pipelineDesc.hasPushConstant = true;
        pipelineDesc.pushConstantSize = sizeof(TonemapPC);
        pipelineDesc.cullMode = rhi::PipelineDesc::CullMode::None;
        pipelineDesc.layouts = {layout};
        pipelineDesc.colorAttachments = {rhi::TextureDesc::ImageFormat::ColorSRGB8};

        pipelineDesc.shaders.push_back(ctx.shaders.vertex("tonemap"));
        pipelineDesc.shaders.push_back(ctx.shaders.fragment("tonemap"));

        auto pipeline = ctx.pipelines.get(pipelineDesc);

        const bool raw = isDataView(ctx.request.pipelineSettings.debugMode);
        const auto &tm = ctx.request.postSettings.tonemap;
        auto finalExposure = ctx.request.postSettings.autoExposure.enabled ? std::exp2(ctx.request.postSettings.autoExposure.compensationEV)
                                                                           : tm.exposure;
        TonemapPC pc{
            .exposure = raw ? 1.0f : finalExposure,
            .mode = raw ? 0u : static_cast<uint32_t>(tm.mode),
            .strength = ctx.request.postSettings.bloom.enabled ? ctx.request.postSettings.bloom.strength : 0.0f};

        auto sampler = ctx.samplers.linearClamp;
        ColorGradeUBO uboData{};

        if (ctx.request.postSettings.colorGrading.enabled && !raw)
        {
            auto &colorGrade = ctx.request.postSettings.colorGrading;
            uboData.lift = glm::vec4(colorGrade.lift, 1.0f);
            uboData.gain = glm::vec4(colorGrade.gain, 1.0f);
            uboData.gamma = glm::vec4(colorGrade.gamma, 1.0f);
            uboData.contrast = colorGrade.contrast;
            uboData.saturation = colorGrade.saturation;
            uboData.temperature = colorGrade.temperature;
            uboData.tint = colorGrade.tint;
        }
        ctx.builder.addRenderPass("Tonemap", [=](const frame::PassContext &p)
                                  {
                                    auto* ubo = p.resources.get(colorGradeHandle);
                                    ubo->upload(&uboData, sizeof(ColorGradeUBO));
                                      auto descriptorSet = p.cmd.allocateDescriptorSet(layout);

                                      rhi::TextureBinding binding;
                                      binding.texture = p.resources.get(sceneColorHandle);
                                      binding.sampler = sampler;
                                      descriptorSet->writeTexture(binding, 0, rhi::ImageLayout::ShaderReadOnly);
                                      binding.texture = p.resources.get(bloomColorHandle);
                                      descriptorSet->writeTexture(binding, 1, rhi::ImageLayout::ShaderReadOnly);
                                     
                                      binding.texture = p.resources.get(exposureHandle);
                                      descriptorSet->writeTexture(binding, 2, rhi::ImageLayout::ShaderReadOnly);
                                      descriptorSet->writeBuffer(ubo, 3);
                                      descriptorSet->commit();

                                      rhi::RenderingDesc renderPassDesc;
                                      renderPassDesc.colors = {

                                          {

                                              {.texture = p.resources.get(tonemapHandle),
                                               .load = rhi::LoadOp::Clear,
                                               .store = rhi::StoreOp::Store}}};
                                            
                                            
                                  p.cmd.beginRendering(renderPassDesc);
                                  p.cmd.bindPipeline(pipeline);
                                  p.cmd.bindDescriptorSet(descriptorSet, 0);
                                  p.cmd.setPushConstant(&pc, sizeof(TonemapPC),1);
                                                                  rhi::RHIViewport viewport;
        viewport.width = p.view.size.width;
        viewport.height =  p.view.size.height;

        rhi::RHIScissor scissor;
        scissor.width =  p.view.size.width;
        scissor.height =  p.view.size.height;

        p.cmd.setViewPort(viewport);
        p.cmd.setScissor(scissor);
        p.cmd.draw(3);

                                  p.cmd.endRendering(); })
            .read(input.sceneColor, rhi::ResourceState::ShaderRead)
            .read(input.bloomTex, rhi::ResourceState::ShaderRead)
            .read(input.exposureTex, rhi::ResourceState::ShaderRead)
            .read(colorGradeHandle, rhi::ResourceState::UniformBuffer)
            .write(tonemapHandle, rhi::ResourceState::RenderTarget);

        TonemapOutputs output{
            .output = tonemapHandle};

        return output;
    }
} // namespace nitro::renderer
