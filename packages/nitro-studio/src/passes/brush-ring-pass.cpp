#include "nitro-studio/passes/brush-ring-pass.h"

namespace
{
    struct BrushRingPusshConstant
    {
        glm::mat4 invViewProj;
        glm::vec4 color;
        glm::vec2 mouse;
        float radius;
        float width;
    };

    static_assert(sizeof(BrushRingPusshConstant) == 96);
} // namespace

namespace nitro::studio
{
    frame::LogicalTextureHandle addBrushRingPass(const renderer::ExtensionPassContext &ctx,
                                                 const ShaderLocator &shaders,
                                                 const BrushRingParams &params)
    {

        std::vector<rhi::RHIDescriptorBinding> bindings{
            {.type = rhi::RHIDescriptorBinding::Type::Sampler,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             .binding = 0}};

        auto *layout = ctx.layoutCache.get(bindings);
        rhi::PipelineDesc pipelineDesc;

        rhi::RHIBlendDesc blendDesc;
        blendDesc.enabled = true;
        blendDesc.dstBlendFactor = rhi::RHIBlendDesc::BlendFactor::OneMinusSrcAlpha;
        blendDesc.srcBlendFactor = rhi::RHIBlendDesc::BlendFactor::One;

        pipelineDesc.colorAttachments.push_back({ctx.colorFormat, blendDesc});

        pipelineDesc.cullMode = rhi::PipelineDesc::CullMode::None;
        pipelineDesc.hasDepth = false;
        pipelineDesc.hasPushConstant = true;
        pipelineDesc.pushConstantSize = sizeof(BrushRingPusshConstant);
        pipelineDesc.shaders.push_back(shaders.vertex("tonemap"));
        pipelineDesc.shaders.push_back(shaders.fragment("brush-ring"));

        pipelineDesc.layouts = {layout->getHandle()};

        auto *pipeline = ctx.pipelineCache.get(pipelineDesc);

        auto colorHandle = ctx.color;
        auto depthHandle = ctx.depth;

        auto nearestClamp = ctx.samplers.nearestClamp;

        BrushRingPusshConstant pc{
            .invViewProj = ctx.camera.invViewProj,
            .color = params.color,
            .mouse = params.mouse,
        };

        pc.radius = params.radius;
        pc.width = params.width;
        ctx.builder.addRenderPass("Brush Ring", [=](const frame::PassContext &p)
                                  {
          auto* set = p.cmd.allocateDescriptorSet(layout);
          
          rhi::TextureBinding binding;
          binding.sampler = nearestClamp;
          binding.texture = p.resources.get(depthHandle);

          set->writeTexture(binding,0, rhi::ImageLayout::ShaderReadOnly);
          set->commit();
                rhi::ColorAttachment attachment;
                attachment.texture = p.resources.get(colorHandle);
                attachment.load = rhi::LoadOp::Load;
                attachment.store = rhi::StoreOp::Store;

                std::array colorAttachments{attachment};
                
                rhi::RenderingDesc renderPassDesc;
                renderPassDesc.colors = colorAttachments;

                p.cmd.beginRendering(renderPassDesc);
               
                p.cmd.bindPipeline(pipeline);
                p.cmd.bindDescriptorSet(set, 0);
                p.cmd.setPushConstant(&pc, sizeof(BrushRingPusshConstant), 1);
                rhi::RHIViewport viewport;
                viewport.height = p.view().size.height;
                viewport.width = p.view().size.width;

                 rhi::RHIScissor scissor;
                   scissor.height = p.view().size.height;
                scissor.width = p.view().size.width;

                p.cmd.setScissor(scissor);
                p.cmd.setViewPort(viewport);

                p.cmd.draw(3);


                p.cmd.endRendering(); })
            .write(colorHandle, rhi::ResourceState::RenderTarget)
            .read(depthHandle, rhi::ResourceState::ShaderRead);

        return colorHandle;
    }
} // namespace nitro::studio
