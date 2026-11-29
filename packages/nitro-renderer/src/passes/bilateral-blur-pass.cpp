#include "nitro-renderer/passes/bilateral-blur-pass.h"

namespace
{
    struct BilateralBlurPushConstant
    {
        glm::vec2 size;
        int radius;
        float depthSigma;
    };
}

namespace nitro::renderer
{
    BilateralBlurOutputs addBilateralBlurPass(RenderContext &ctx, const BilateralBlurParams &params)
    {
        rhi::TextureDesc blurDesc;
        blurDesc.format = rhi::TextureDesc::ImageFormat::ColorRG16F;
        blurDesc.usage = rhi::TextureDesc::Usage::ShaderRead | rhi::TextureDesc::Usage::Storage;

        frame::GPUResourceOptions blurOptions;
        blurOptions.scope = frame::ResourceScope::View;
        blurOptions.viewHandle = ctx.view.handle;
        blurOptions.instanceType = frame::ResourceInstanceType::Single;
        blurOptions.lifetime = frame::ResourceLifetimeType::Transient;

        auto blurHandle = ctx.builder.createTexture("Bilateral Blur/" + std::string(params.name), blurDesc, frame::ResourceSize::textureViewRelative(0.5f), blurOptions);

        auto blurPhysicalHandle = ctx.builder.get(blurHandle)->physicalHandle;

        std::vector<rhi::RHIDescriptorBinding> bindings{
            {
                .type = rhi::RHIDescriptorBinding::Type::Sampler,
                .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
                .binding = 0,
            },
            {
                .type = rhi::RHIDescriptorBinding::Type::StorageImage,
                .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
                .binding = 1,
            },
        };

        auto layout = ctx.layouts.get(bindings);

        rhi::ComputePipelineDesc pipelineDesc;
        pipelineDesc.hasPushConstant = true;
        pipelineDesc.pushConstantSize = sizeof(BilateralBlurPushConstant);
        pipelineDesc.layouts = {layout};
        pipelineDesc.shader = ctx.shaders.compute("bilateral-blur");
        pipelineDesc.threadGroupSizeX = 16;
        pipelineDesc.threadGroupSizeY = 16;
        pipelineDesc.threadGroupSizeZ = 1;

        auto pipeline = ctx.pipelines.get(pipelineDesc);

        BilateralBlurPushConstant pc{
            .size = glm::vec2(float(ctx.view.size.width), float(ctx.view.size.height)),
            .radius = params.radius,
            .depthSigma = params.depthSigma};

        auto sourcePhysicalHandle = ctx.builder.get(params.source)->physicalHandle;
        auto sampler = ctx.samplers.nearestClamp;

        ctx.builder.addRenderPass("Bilateral Blur/" + std::string(params.name), [=](const frame::PassContext &p)
                                  {
                                      auto *descriptorSet = p.cmd.allocateDescriptorSet(layout);

                                      rhi::TextureBinding binding;
                                      binding.texture = p.resources.get(sourcePhysicalHandle, p.frame);
                                      binding.sampler = sampler;
                                      descriptorSet->writeTexture(binding, 0, rhi::ImageLayout::ShaderReadOnly);

                                      descriptorSet->writeStorageImage(p.resources.get(blurPhysicalHandle, p.frame), 1, rhi::ImageLayout::General, rhi::TextureSubresource{});

                                      descriptorSet->commit();

                                      p.cmd.bindComputePipeline(pipeline);
                                      p.cmd.bindComputeDescriptorSet(descriptorSet, 0);
                                      p.cmd.setPushConstant(&pc, sizeof(BilateralBlurPushConstant), 1, true);
                                      uint32_t groupSizeX = std::max(((p.view.size.width / 2) + 15) / 16, 1u);
                                      uint32_t groupSizeY = std::max(((p.view.size.height / 2) + 15) / 16, 1u);

                                      p.cmd.dispatch(groupSizeX, groupSizeY, 1); })
            .read(params.source, rhi::ResourceState::ShaderRead)
            .write(blurHandle, rhi::ResourceState::ShaderWrite);

        BilateralBlurOutputs blurOutput{
            .output = blurHandle};

        return blurOutput;
    }
} // namespace nitro::renderer
