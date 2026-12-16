#include "nitro-renderer/passes/fxaa-pass.h"
namespace
{
    struct FXAAPushConstant
    {
        float edgeThreshold;
        float edgeThresholdMin;
        float subpixelQuality;
        float _pads;
    };
}
namespace nitro::renderer
{
    frame::LogicalTextureHandle addFXAAPass(RenderContext &ctx, const frame::LogicalTextureHandle input, const frame::LogicalTextureHandle output)
    {
        std::vector<rhi::RHIDescriptorBinding> bindings{{.type = rhi::RHIDescriptorBinding::Type::Sampler,
                                                         .stage = rhi::RHIDescriptorBinding::ShaderStage::Fragment,
                                                         .binding = 0}};

        auto layout = ctx.layouts.get(bindings);

        rhi::PipelineDesc pipelineDesc;
        pipelineDesc.hasDepth = false;
        pipelineDesc.cullMode = rhi::PipelineDesc::CullMode::None;
        pipelineDesc.shaders.push_back(ctx.shaders.vertex("fxaa"));
        pipelineDesc.shaders.push_back(ctx.shaders.fragment("fxaa"));

        pipelineDesc.hasPushConstant = true;
        pipelineDesc.pushConstantSize = sizeof(FXAAPushConstant);

        pipelineDesc.colorAttachments = {{rhi::TextureDesc::ImageFormat::ColorSRGB8}};
        pipelineDesc.layouts = {layout->getHandle()};

        auto pipeline = ctx.pipelines.get(pipelineDesc);

        FXAAPushConstant pc{
            .edgeThreshold = ctx.request.postSettings.fxaa.edgeThreshold,
            .edgeThresholdMin = ctx.request.postSettings.fxaa.edgeThresholdMin,
            .subpixelQuality = ctx.request.postSettings.fxaa.subpixelQuality,
        };
        auto sampler = ctx.samplers.linearClamp;

        ctx.builder.addRenderPass("FXAA", [=](const frame::PassContext &p)
                                  {
                                      auto *outputTex = p.resources.get(output);

                                      auto descriptorSet = p.cmd.allocateDescriptorSet(layout);
                                      rhi::TextureBinding binding;
                                      binding.texture = p.resources.get(input);
                                      binding.sampler = sampler;

                                      descriptorSet->writeTexture(binding, 0, rhi::ImageLayout::ShaderReadOnly);
                                      descriptorSet->commit();

                                      rhi::RenderingDesc renderPassDesc;

                                      renderPassDesc.colors = {{{.texture = outputTex,
                                                                 .load = rhi::LoadOp::Clear,
                                                                 .store = rhi::StoreOp::Store}}};

                                      p.cmd.beginRendering(renderPassDesc);
                                      p.cmd.bindPipeline(pipeline);
                                      p.cmd.bindDescriptorSet(descriptorSet, 0);
                                      p.cmd.setPushConstant(&pc, sizeof(FXAAPushConstant), 1);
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
            .read(input, rhi::ResourceState::ShaderRead)
            .write(output, rhi::ResourceState::RenderTarget);

        return output;
    }
} // namespace nitro::renderer
