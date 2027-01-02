#include "nitro-renderer/passes/particle-spawn-pass.h"

namespace
{
    struct PushConstant
    {
        uint32_t simStep;
        uint32_t emitterCount;
        float _pads[2];
    };

    static_assert(sizeof(PushConstant) == 16);
}
namespace nitro::renderer
{
    void addParticleSpawnPass(SceneContext &ctx, const ParticleResources &res, uint32_t simStep)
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
            {.type = rhi::RHIDescriptorBinding::Type::StorageBuffer,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 3},
            {.type = rhi::RHIDescriptorBinding::Type::StorageBuffer,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 4},
        };

        auto layout = ctx.layouts.get(bindings);

        rhi::ComputePipelineDesc pipelineDesc;

        pipelineDesc.hasPushConstant = true;
        pipelineDesc.pushConstantSize = sizeof(PushConstant);
        pipelineDesc.layouts = {layout->getHandle()};
        pipelineDesc.shader = ctx.shaders.compute("particles-spawn");
        pipelineDesc.threadGroupSizeX = 64;
        pipelineDesc.threadGroupSizeY = 1;
        pipelineDesc.threadGroupSizeZ = 1;

        auto pipeline = ctx.pipelines.get(pipelineDesc);

        auto resources = res;

        PushConstant pc{
            .simStep = simStep,
            .emitterCount = uint32_t(ctx.snapshot.emitters.size())};

        ctx.builder.addRenderPass("Particle Spawn", [=](const frame::PassContext &p)
                                  {
                                      auto descriptorSet = p.cmd.allocateDescriptorSet(layout);
                                      descriptorSet->writeBuffer(p.resources.get(resources.emitters), 0);
                                      descriptorSet->writeBuffer(p.resources.get(resources.particles), 1);
                                      descriptorSet->writeBuffer(p.resources.get(resources.aliveList.current), 2);
                                      descriptorSet->writeBuffer(p.resources.get(resources.deadList), 3);
                                      descriptorSet->writeBuffer(p.resources.get(resources.counters), 4);
                                      descriptorSet->commit();

                                      p.cmd.bindComputePipeline(pipeline);
                                      p.cmd.bindComputeDescriptorSet(descriptorSet, 0);
                                      p.cmd.setPushConstant(&pc, sizeof(PushConstant), 1, true);

                                      auto group = std::max(pc.emitterCount, 1u);

                                      p.cmd.dispatch(group, 1, 1); })
            .read(res.emitters, rhi::ResourceState::ShaderRead)
            .write(res.particles, rhi::ResourceState::ShaderWrite)
            .write(res.aliveList.current, rhi::ResourceState::ShaderWrite)
            .read(res.deadList, rhi::ResourceState::ShaderRead)
            .write(res.counters, rhi::ResourceState::ShaderWrite);
    }
} // namespace nitro::renderer
