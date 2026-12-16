#include "nitro-renderer/passes/hiz-build-pass.h"

namespace nitro::renderer
{
    HiZBuildOutput addHiZBuildPass(RenderContext &ctx, frame::LogicalTextureHandle depth, const HiZInput &hiz)
    {

        std::vector<rhi::RHIDescriptorBinding> bindings{
            {
                .type = rhi::RHIDescriptorBinding::Type::Sampler,
                .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
                .binding = 2,
            },
            {
                .type = rhi::RHIDescriptorBinding::Type::StorageImage,
                .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
                .binding = 3,
            },
        };

        auto layout = ctx.layouts.get(bindings);

        rhi::ComputePipelineDesc pipelineDesc;
        pipelineDesc.hasPushConstant = false;
        pipelineDesc.shader = ctx.shaders.compute("hiz-mip-gen");
        pipelineDesc.layouts = {layout->getHandle()};
        pipelineDesc.threadGroupSizeX = 8;
        pipelineDesc.threadGroupSizeY = 8;
        pipelineDesc.threadGroupSizeZ = 1;

        auto pipeline = ctx.pipelines.get(pipelineDesc);

        auto hizHandle = hiz.texture;
        auto mipCount = hiz.mipCount;

        auto sampler = ctx.samplers.nearestClamp;

        ctx.builder.addRenderPass("HiZ Mip 0", [=](const frame::PassContext &p)
                                  {
                                      auto descriptorSet = p.cmd.allocateDescriptorSet(layout);

                                      rhi::TextureBinding binding;
                                      binding.texture = p.resources.get(depth);
                                      binding.sampler = sampler;

                                      descriptorSet->writeTexture(binding, 2, rhi::ImageLayout::ShaderReadOnly);

                                      rhi::TextureSubresource subResource{};
                                      subResource.baseMip = 0;
                                      subResource.baseLayer = 0;
                                      subResource.mipCount = 1;
                                      subResource.layerCount = 1;
                                       auto* hizTex  = p.resources.get(hizHandle);
                                         assert(hizTex->state().mipCount() == mipCount);
                                      descriptorSet->writeStorageImage(hizTex, 3, rhi::ImageLayout::General, subResource);
                                      descriptorSet->commit();

                                      p.cmd.bindComputePipeline(pipeline);
                                      p.cmd.bindComputeDescriptorSet(descriptorSet, 0);

                                    

                                      auto base = hizTex->extent();
                                      uint32_t groupX = std::max(1u, (base.width + 7) / 8);
                                      uint32_t groupY = std::max(1u, (base.height + 7) / 8);

                                      p.cmd.dispatch(groupX, groupY, 1); })
            .read(depth, rhi::ResourceState::ShaderRead)
            .write(hizHandle, rhi::ResourceState::ShaderWrite, rhi::TextureSubresource{.baseMip = 0, .mipCount = 1});
        ;

        for (uint32_t i = 1; i < mipCount; i++)
        {
            ctx.builder.addRenderPass("HiZ Mip " + std::to_string(i), [=](const frame::PassContext &p)
                                      {
                                      auto descriptorSet = p.cmd.allocateDescriptorSet(layout);

                                      auto* hizTex  = p.resources.get(hizHandle);
                                      assert(hizTex->state().mipCount() == mipCount);
                                      rhi::TextureBinding binding;
                                      binding.texture = hizTex;
                                      binding.sampler = sampler;

                                       rhi::TextureSubresource subResource{};
                                      subResource.baseMip = i-1;
                                      subResource.baseLayer = 0;
                                      subResource.mipCount = 1;
                                      subResource.layerCount = 1;
                                      descriptorSet->writeTextureMip(binding, 2, rhi::ImageLayout::ShaderReadOnly,subResource);

                                       subResource.baseMip = i;
                                      subResource.baseLayer = 0;
                                     
                                      descriptorSet->writeStorageImage(hizTex, 3, rhi::ImageLayout::General, subResource);
                                      descriptorSet->commit();

                                      p.cmd.bindComputePipeline(pipeline);
                                      p.cmd.bindComputeDescriptorSet(descriptorSet, 0);

                                      auto base = hizTex->extent(); 
                                      auto mipWidth = std::max(1u, (base.width) >> i);
                                      auto mipHeight =std::max(1u,  (base.height) >> i);

                                      uint32_t groupX = std::max(1u,( mipWidth + 7 )/ 8);
                                      uint32_t groupY = std::max(1u, (mipHeight + 7) / 8);

                                      p.cmd.dispatch(groupX, groupY, 1); })
                .read(hizHandle, rhi::ResourceState::ShaderRead, rhi::TextureSubresource{.baseMip = i - 1, .mipCount = 1})
                .write(hizHandle, rhi::ResourceState::ShaderWrite, rhi::TextureSubresource{.baseMip = i, .mipCount = 1});
        }
        return HiZBuildOutput{
            .hiz = hiz};
    }
} // namespace nitro::renderer
