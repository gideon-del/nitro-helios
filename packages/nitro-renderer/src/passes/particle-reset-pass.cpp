#include "nitro-renderer/passes/particle-reset-pass.h"

namespace
{
    struct PushConstant
    {
        uint32_t capacity;
        float _pads[3];
    };

    static_assert(sizeof(PushConstant) == 16);

}
namespace nitro::renderer
{
    void addParticleResetPass(SceneContext &ctx, const ParticleResources &res, uint32_t capacity)
    {

        auto deadListHandle = res.deadList;
        auto countersHandle = res.counters;

        std::vector<rhi::RHIDescriptorBinding> bindings{
            {.type = rhi::RHIDescriptorBinding::Type::StorageBuffer,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 0},
            {.type = rhi::RHIDescriptorBinding::Type::StorageBuffer,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 1},
        };

        auto layout = ctx.layouts.get(bindings);

        rhi::ComputePipelineDesc pipelineDesc;
        pipelineDesc.hasPushConstant = true;
        pipelineDesc.pushConstantSize = sizeof(PushConstant);
        pipelineDesc.layouts = {layout->getHandle()};
        pipelineDesc.shader = ctx.shaders.compute("particle-reset");
        pipelineDesc.threadGroupSizeX = 64;
        pipelineDesc.threadGroupSizeY = 1;
        pipelineDesc.threadGroupSizeZ = 1;

        auto pipeline = ctx.pipelines.get(pipelineDesc);

        PushConstant pc{
            .capacity = capacity};

        ctx.builder.addRenderPass("Particle Reset", [=](const frame::PassContext &p)
                                  {

       auto descriptorSet = p.cmd.allocateDescriptorSet(layout);
       
       descriptorSet->writeBuffer(p.resources.get(deadListHandle),0);
       descriptorSet->writeBuffer(p.resources.get(countersHandle),1);
       descriptorSet->commit();

        p.cmd.bindComputePipeline(pipeline);
        p.cmd.bindComputeDescriptorSet(descriptorSet,0);
        p.cmd.setPushConstant(&pc, sizeof(PushConstant),1,true);

        auto group = (capacity + 63) / 64;

        std::printf("[particles] reset: %u groups (capacity %u)\n", group, capacity);
    
     p.cmd.dispatch(group,1,1); })
            .write(res.deadList, rhi::ResourceState::ShaderWrite)
            .write(res.counters, rhi::ResourceState::ShaderWrite);
    }
} // namespace nitro::renderer
