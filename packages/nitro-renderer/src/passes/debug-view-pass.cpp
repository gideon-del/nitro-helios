#include "nitro-renderer/passes/debug-view-pass.h"

namespace
{
    struct DepthDebugPushConstant
    {
        glm::mat4 invViewProj;
        uint32_t mode;
        float near = 0;
        float far = 1;
        float mip = 0.0f;
        uint32_t maxMip = 0;
        float range = 30.0f;
    };
}
namespace nitro::renderer
{
    DebugViewOutput addDebugViewPass(RenderContext &ctx, frame::LogicalTextureHandle source, GBufferView view, float mip, uint32_t maxMip)
    {
        rhi::TextureDesc outputDesc;
        outputDesc.format = rhi::TextureDesc::ImageFormat::ColorRGBA8;
        outputDesc.usage = rhi::TextureDesc::Usage::RenderTarget | rhi::TextureDesc::Usage::ShaderRead | rhi::TextureDesc::Usage::CopySrc;

        frame::GPUResourceOptions outputOptions;
        outputOptions.scope = frame::ResourceScope::View;
        outputOptions.viewHandle = ctx.view.handle;
        outputOptions.lifetime = frame::ResourceLifetimeType::Persistent;
        outputOptions.instanceType = frame::ResourceInstanceType::Single;

        auto outputHandle = ctx.builder.createTexture("Debug View", outputDesc, frame::ResourceSize::textureViewRelative(), outputOptions);

        auto sourceHandle = source;

        std::vector<rhi::RHIDescriptorBinding> bindings{{.type = rhi::RHIDescriptorBinding::Type::Sampler,
                                                         .stage = rhi::RHIDescriptorBinding::ShaderStage::Fragment,
                                                         .binding = 0}};

        auto layout = ctx.layouts.get(bindings);

        rhi::PipelineDesc pipelineDesc{};
        pipelineDesc.colorAttachments = {{rhi::TextureDesc::ImageFormat::ColorRGBA8}};
        pipelineDesc.hasDepth = false;
        pipelineDesc.shaders.push_back(ctx.shaders.vertex("debug-view"));
        pipelineDesc.shaders.push_back(ctx.shaders.fragment("debug-view"));
        pipelineDesc.hasPushConstant = true;
        pipelineDesc.pushConstantSize = sizeof(DepthDebugPushConstant);
        pipelineDesc.layouts = {layout->getHandle()};

        auto pipeline = ctx.pipelines.get(pipelineDesc);
        auto sampler = ctx.samplers.nearestClamp;

        DepthDebugPushConstant pc{
            .invViewProj = ctx.request.camera.invViewProj,
            .mode = static_cast<uint32_t>(view),
            .near = ctx.request.camera.nearPlane,
            .far = ctx.request.camera.farPlane,
            .mip = mip,
            .maxMip = maxMip,
            .range = ctx.request.pipelineSettings.depthRange};
        ctx.builder.addRenderPass("Debug View", [=](const frame::PassContext &p)
                                  {
        auto descriptorSet = p.cmd.allocateDescriptorSet(layout);
         rhi::TextureBinding binding;
         binding.texture = p.resources.get(sourceHandle);
         binding.sampler = sampler;

         descriptorSet->writeTexture(binding, 0, rhi::ImageLayout::ShaderReadOnly);
         descriptorSet->commit();
        
         rhi::RenderingDesc renderPassDesc;
         rhi::ColorAttachment coloAttachment;
         coloAttachment.texture = p.resources.get(outputHandle);
         coloAttachment.load = rhi::LoadOp::DontCare;
         coloAttachment.store = rhi::StoreOp::Store;

         renderPassDesc.colors = {{coloAttachment}};

         p.cmd.beginRendering(renderPassDesc);

         p.cmd.bindPipeline(pipeline);
         p.cmd.bindDescriptorSet(descriptorSet,0);
        rhi::RHIViewport viewport;
        viewport.width = p.view().size.width;
        viewport.height =  p.view().size.height;

        rhi::RHIScissor scissor;
        scissor.width =  p.view().size.width;
        scissor.height =  p.view().size.height;

        p.cmd.setViewPort(viewport);
        p.cmd.setScissor(scissor);
         
        p.cmd.setPushConstant(&pc, sizeof(DepthDebugPushConstant), 1);

        p.cmd.draw(3);

         p.cmd.endRendering(); })
            .read(source, rhi::ResourceState::ShaderRead)
            .write(outputHandle, rhi::ResourceState::RenderTarget);

        DebugViewOutput debugOutput{.output = outputHandle};

        return debugOutput;
    };
} // namespace nitro::renderer
