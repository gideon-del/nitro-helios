#include "nitro-renderer/passes/particle-fill-pass.h"

namespace nitro::renderer
{
    void addParticleFillPass(SceneContext &ctx, const ParticleResources &res)
    {
        auto counterHandle = res.counters;

        std::vector<rhi::RHIDescriptorBinding> bindings{
            {.type = rhi::RHIDescriptorBinding::Type::StorageBuffer,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 0}};

        auto layout = ctx.layouts.get(bindings);

        rhi::ComputePipelineDesc pipelineDesc;
        pipelineDesc.hasPushConstant = false;
        pipelineDesc.layouts = {layout->getHandle()};
        pipelineDesc.shader = ctx.shaders.compute("particles-fill");
        pipelineDesc.threadGroupSizeX = 1;
        pipelineDesc.threadGroupSizeY = 1;
        pipelineDesc.threadGroupSizeZ = 1;

        auto pipeline = ctx.pipelines.get(pipelineDesc);

        ctx.builder.addRenderPass("Particle Fill Pass", [=](const frame::PassContext &p)
                                  {
                                      auto descriptorSet = p.cmd.allocateDescriptorSet(layout);

                                      descriptorSet->writeBuffer(p.resources.get(counterHandle), 0);
                                      descriptorSet->commit();

                                      p.cmd.bindComputePipeline(pipeline);
                                      p.cmd.bindComputeDescriptorSet(descriptorSet, 0);
                                      p.cmd.dispatch(1, 1, 1); })
            .write(counterHandle, rhi::ResourceState::ShaderWrite);
    }
} // namespace nitro::renderer
