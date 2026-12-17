#include "nitro-renderer/passes/particle-args-pass.h"

namespace nitro::renderer
{
    void addParticleArgsPass(SceneContext &ctx, const ParticleResources &res)
    {
        std::vector<rhi::RHIDescriptorBinding> bindings{

            {.type = rhi::RHIDescriptorBinding::Type::StorageBuffer,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 0},
            {.type = rhi::RHIDescriptorBinding::Type::StorageBuffer,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 1},
            {.type = rhi::RHIDescriptorBinding::Type::StorageBuffer,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 2},
        };

        auto layout = ctx.layouts.get(bindings);

        rhi::ComputePipelineDesc pipelineDesc;

        pipelineDesc.hasPushConstant = false;
        pipelineDesc.layouts = {layout->getHandle()};
        pipelineDesc.shader = ctx.shaders.compute("particles-args");
        pipelineDesc.threadGroupSizeX = 1;
        pipelineDesc.threadGroupSizeY = 1;
        pipelineDesc.threadGroupSizeZ = 1;

        auto pipeline = ctx.pipelines.get(pipelineDesc);

        auto resources = res;

        ctx.builder.addRenderPass("Particle Args", [=](const frame::PassContext &p)
                                  {
        auto descriptorSet = p.cmd.allocateDescriptorSet(layout);
        descriptorSet->writeBuffer(p.resources.get(resources.counters), 0);
        descriptorSet->writeBuffer(p.resources.get(resources.drawArgs), 1);
        descriptorSet->writeBuffer(p.resources.get(resources.counterReadback), 2);
        descriptorSet->commit();
          p.cmd.bindComputePipeline(pipeline);
         p.cmd.bindComputeDescriptorSet(descriptorSet, 0);
         p.cmd.dispatch(1,1,1); })
            .read(res.counters, rhi::ResourceState::ShaderRead)
            .write(res.counterReadback, rhi::ResourceState::ShaderWrite)
            .write(res.drawArgs, rhi::ResourceState::ShaderWrite);
    }
} // namespace nitro::renderer
