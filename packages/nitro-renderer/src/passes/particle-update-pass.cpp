#include "nitro-renderer/passes/particle-update-pass.h"

namespace
{
    struct PushConstant
    {
        float deltatTime = 0.1f;
        float _pads[3];
    };

    static_assert(sizeof(PushConstant) == 16);
}
namespace nitro::renderer
{
    void addParticleUpdatePass(SceneContext &ctx, const ParticleResources &res, uint32_t capacity, std::span<const EmitterGPU> emitters, float simDt)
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
            {.type = rhi::RHIDescriptorBinding::Type::StorageBuffer,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 5},
        };

        auto layout = ctx.layouts.get(bindings);

        rhi::ComputePipelineDesc pipelineDesc;

        pipelineDesc.hasPushConstant = true;
        pipelineDesc.pushConstantSize = sizeof(PushConstant);
        pipelineDesc.layouts = {layout->getHandle()};
        pipelineDesc.shader = ctx.shaders.compute("particles-update");
        pipelineDesc.threadGroupSizeX = 64;
        pipelineDesc.threadGroupSizeY = 1;
        pipelineDesc.threadGroupSizeZ = 1;

        auto pipeline = ctx.pipelines.get(pipelineDesc);

        auto resources = res;

        PushConstant pc{
            .deltatTime = simDt};

        std::vector<EmitterGPU> emitterData(emitters.begin(), emitters.end());
        ctx.builder.addRenderPass("Particle Update", [=](const frame::PassContext &p)
                                  {
         auto descriptorSet = p.cmd.allocateDescriptorSet(layout);
         auto* emitterBuffer = p.resources.get(resources.emitters);

         emitterBuffer->upload(emitterData.data(), emitterData.size() * sizeof(EmitterGPU));
         descriptorSet->writeBuffer(emitterBuffer,0);
         descriptorSet->writeBuffer(p.resources.get(resources.particles),1);
         descriptorSet->writeBuffer(p.resources.get(resources.aliveList.previous),2);
         descriptorSet->writeBuffer(p.resources.get(resources.aliveList.current),3);
         descriptorSet->writeBuffer(p.resources.get(resources.deadList),4);
         descriptorSet->writeBuffer(p.resources.get(resources.counters),5);
         descriptorSet->commit();


         p.cmd.bindComputePipeline(pipeline);
         p.cmd.bindComputeDescriptorSet(descriptorSet, 0);
         p.cmd.setPushConstant(&pc, sizeof(PushConstant), 1, true);
          
         uint32_t group = (capacity + 63)/64;
        
         p.cmd.dispatch(group, 1,1); })
            .read(res.emitters, rhi::ResourceState::ShaderRead)
            .write(res.particles, rhi::ResourceState::ShaderWrite)
            .read(res.aliveList.previous, rhi::ResourceState::ShaderRead)
            .write(res.aliveList.current, rhi::ResourceState::ShaderWrite)
            .write(res.deadList, rhi::ResourceState::ShaderWrite)
            .write(res.counters, rhi::ResourceState::ShaderWrite);
    }
} // namespace nitro::renderer
