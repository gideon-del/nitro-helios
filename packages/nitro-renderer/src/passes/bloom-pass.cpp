#include "nitro-renderer/passes/bloom-pass.h"
#include <bit>

namespace
{
    struct BloomDownsamplePushConstant
    {
        uint32_t karisFlag;
        float _pads[3];
    };

    static_assert(sizeof(BloomDownsamplePushConstant) == 16);
    struct BloomUpsamplePushConstant
    {
        float radius;
        float _pads[3];
    };

    static_assert(sizeof(BloomUpsamplePushConstant) == 16);
    struct BloomCombinePushConstant
    {
        float strength;
        float _pads[3];
    };

    static_assert(sizeof(BloomCombinePushConstant) == 16);
}
namespace nitro::renderer
{
    frame::LogicalTextureHandle addBloomPass(RenderContext &ctx, frame::LogicalTextureHandle scene)
    {
        auto base = frame::ResourceSize::viewRelativeExtent(ctx.view.size, 0.5f);
        uint32_t smallest = std::max(1u, std::min(base.width, base.height));
        uint32_t bw = std::bit_width(smallest);
        uint32_t maxLevels = bw > 3 ? bw - 3 : 1;
        uint32_t levels = std::min(ctx.request.postSettings.bloom.levels, maxLevels);

        rhi::TextureDesc bloomDesc;
        bloomDesc.format = rhi::TextureDesc::ImageFormat::ColorRGBA16;
        bloomDesc.usage = rhi::TextureDesc::Usage::Storage | rhi::TextureDesc::Usage::ShaderRead;

        frame::GPUResourceOptions bloomOptions;
        bloomOptions.scope = frame::ResourceScope::View;
        bloomOptions.viewHandle = ctx.view.handle;
        bloomOptions.lifetime = frame::ResourceLifetimeType::Transient;
        bloomOptions.instanceType = frame::ResourceInstanceType::Single;

        std::vector<frame::LogicalTextureHandle> bloomDownSamples;
        std::vector<frame::LogicalTextureHandle> bloomUpSamples;
        bloomDownSamples.reserve(levels);
        bloomUpSamples.reserve(levels - 1);

        for (uint32_t i = 0; i < levels; i++)
        {
            bloomDownSamples.push_back(ctx.builder.createTexture("Bloom Downsample " + std::to_string(i),
                                                                 bloomDesc,
                                                                 frame::ResourceSize::textureViewRelative(
                                                                     0.5f / float(1u << i)),
                                                                 bloomOptions));
            if (i != levels - 1)
            {
                bloomUpSamples.push_back(ctx.builder.createTexture("Bloom Upsample " + std::to_string(i),
                                                                   bloomDesc,
                                                                   frame::ResourceSize::textureViewRelative(
                                                                       0.5f / float(1u << i)),
                                                                   bloomOptions));
            }
        }

        std::vector<rhi::RHIDescriptorBinding> downsampleBindings{
            {.type = rhi::RHIDescriptorBinding::Type::Sampler,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 0},
            {.type = rhi::RHIDescriptorBinding::Type::StorageImage,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 1},
        };

        auto downsampleLayout = ctx.layouts.get(downsampleBindings);

        rhi::ComputePipelineDesc downsamplePipelineDesc;
        downsamplePipelineDesc.hasPushConstant = true;
        downsamplePipelineDesc.pushConstantSize = sizeof(BloomDownsamplePushConstant);
        downsamplePipelineDesc.layouts = {downsampleLayout};
        downsamplePipelineDesc.shader = ctx.shaders.compute("bloom-downsample");
        downsamplePipelineDesc.threadGroupSizeX = 16;
        downsamplePipelineDesc.threadGroupSizeY = 16;
        downsamplePipelineDesc.threadGroupSizeZ = 1;

        auto *downsamplePipeline = ctx.pipelines.get(downsamplePipelineDesc);

        auto sampler = ctx.samplers.linearClamp;

        ctx.builder.addRenderPass("Bloom Downsample 0", [=](const frame::PassContext &p)
                                  {
                                      auto descriptorSet = p.cmd.allocateDescriptorSet(downsampleLayout);
                                      rhi::TextureBinding binding;
                                      binding.texture = p.resources.get(scene);
                                      binding.sampler = sampler;

                                      descriptorSet->writeTexture(binding, 0, rhi::ImageLayout::ShaderReadOnly);
                                      auto bloomTex = p.resources.get(bloomDownSamples[0]);
                                      descriptorSet->writeStorageImage(bloomTex, 1, rhi::ImageLayout::General, rhi::TextureSubresource{});

                                      descriptorSet->commit();

                                      BloomDownsamplePushConstant pc{
                                          .karisFlag = 1};
                                      p.cmd.bindComputePipeline(downsamplePipeline);
                                      p.cmd.bindComputeDescriptorSet(descriptorSet, 0);
                                      p.cmd.setPushConstant(&pc, sizeof(BloomDownsamplePushConstant), 1, true);

                                      auto size = bloomTex->extent();
                                      uint32_t groupX = (size.width + 15) / 16;
                                      uint32_t groupY = (size.height + 15) / 16;

                                      p.cmd.dispatch(groupX, groupY, 1); })
            .read(scene, rhi::ResourceState::ShaderRead)
            .write(bloomDownSamples[0], rhi::ResourceState::ShaderWrite);

        for (uint32_t i = 1; i < levels; i++)
        {

            ctx.builder.addRenderPass("Bloom Downsample " + std::to_string(i), [=](const frame::PassContext &p)
                                      {
                                          auto descriptorSet = p.cmd.allocateDescriptorSet(downsampleLayout);
                                          rhi::TextureBinding binding;
                                          binding.texture = p.resources.get(bloomDownSamples[i - 1]);
                                          binding.sampler = sampler;

                                          descriptorSet->writeTexture(binding, 0, rhi::ImageLayout::ShaderReadOnly);
                                          auto bloomTex = p.resources.get(bloomDownSamples[i]);
                                          descriptorSet->writeStorageImage(bloomTex, 1, rhi::ImageLayout::General, rhi::TextureSubresource{});

                                          descriptorSet->commit();

                                          BloomDownsamplePushConstant pc{
                                              .karisFlag = 0};
                                          p.cmd.bindComputePipeline(downsamplePipeline);
                                          p.cmd.bindComputeDescriptorSet(descriptorSet, 0);
                                          p.cmd.setPushConstant(&pc, sizeof(BloomDownsamplePushConstant), 1, true);

                                          auto size = bloomTex->extent();
                                          uint32_t groupX = (size.width + 15) / 16;
                                          uint32_t groupY = (size.height + 15) / 16;

                                          p.cmd.dispatch(groupX, groupY, 1); })
                .read(bloomDownSamples[i - 1], rhi::ResourceState::ShaderRead)
                .write(bloomDownSamples[i], rhi::ResourceState::ShaderWrite);
        }

        std::vector<rhi::RHIDescriptorBinding> upsampleBindings{
            {.type = rhi::RHIDescriptorBinding::Type::Sampler,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 0},
            {.type = rhi::RHIDescriptorBinding::Type::Sampler,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 1},
            {.type = rhi::RHIDescriptorBinding::Type::StorageImage,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 2},
        };

        auto upsampleLayout = ctx.layouts.get(upsampleBindings);

        rhi::ComputePipelineDesc upsamplePipelineDesc;
        upsamplePipelineDesc.hasPushConstant = true;
        upsamplePipelineDesc.pushConstantSize = sizeof(BloomUpsamplePushConstant);
        upsamplePipelineDesc.layouts = {upsampleLayout};
        upsamplePipelineDesc.shader = ctx.shaders.compute("bloom-upsample");
        upsamplePipelineDesc.threadGroupSizeX = 16;
        upsamplePipelineDesc.threadGroupSizeY = 16;
        upsamplePipelineDesc.threadGroupSizeZ = 1;

        auto *upsamplePipeline = ctx.pipelines.get(upsamplePipelineDesc);

        BloomUpsamplePushConstant upsamplePc{
            .radius = ctx.request.postSettings.bloom.radius};

        for (int i = int(levels) - 2; i >= 0; --i)
        {
            auto src = (i == int(levels) - 2) ? bloomDownSamples[levels - 1] : bloomUpSamples[i + 1];
            auto down = bloomDownSamples[i];
            auto dst = bloomUpSamples[i];

            ctx.builder.addRenderPass("Bloom Upsample " + std::to_string(i), [=](const frame::PassContext &p)
                                      {
                                          auto descriptorSet = p.cmd.allocateDescriptorSet(upsampleLayout);
                                          rhi::TextureBinding binding;
                                          binding.texture = p.resources.get(src);
                                          binding.sampler = sampler;

                                          descriptorSet->writeTexture(binding, 0, rhi::ImageLayout::ShaderReadOnly);
                                           binding.texture = p.resources.get(down);
                                          descriptorSet->writeTexture(binding, 1, rhi::ImageLayout::ShaderReadOnly);

                                          auto bloomTex = p.resources.get(dst);
                                          descriptorSet->writeStorageImage(bloomTex, 2, rhi::ImageLayout::General, rhi::TextureSubresource{});

                                          descriptorSet->commit();

                                        
                                          p.cmd.bindComputePipeline(upsamplePipeline);
                                          p.cmd.bindComputeDescriptorSet(descriptorSet, 0);
                                          p.cmd.setPushConstant(&upsamplePc, sizeof(BloomUpsamplePushConstant), 1, true);

                                          auto size = bloomTex->extent();
                                          uint32_t groupX = (size.width + 15) / 16;
                                          uint32_t groupY = (size.height + 15) / 16;

                                          p.cmd.dispatch(groupX, groupY, 1); })
                .read(src, rhi::ResourceState::ShaderRead)
                .read(down, rhi::ResourceState::ShaderRead)
                .write(dst, rhi::ResourceState::ShaderWrite);
        }

        std::vector<rhi::RHIDescriptorBinding> combineBindings{
            {.type = rhi::RHIDescriptorBinding::Type::Sampler,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 0},
            {.type = rhi::RHIDescriptorBinding::Type::Sampler,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 1},
            {.type = rhi::RHIDescriptorBinding::Type::StorageImage,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 2},
        };

        auto combineLayout = ctx.layouts.get(combineBindings);

        rhi::ComputePipelineDesc combinePipelineDesc;
        combinePipelineDesc.hasPushConstant = true;
        combinePipelineDesc.pushConstantSize = sizeof(BloomCombinePushConstant);
        combinePipelineDesc.layouts = {combineLayout};
        combinePipelineDesc.shader = ctx.shaders.compute("bloom-combine");
        combinePipelineDesc.threadGroupSizeX = 16;
        combinePipelineDesc.threadGroupSizeY = 16;
        combinePipelineDesc.threadGroupSizeZ = 1;

        auto *combinePipeline = ctx.pipelines.get(combinePipelineDesc);

        auto combineHandle = ctx.builder.createTexture("Bloom Combine", bloomDesc, frame::ResourceSize::textureViewRelative(), bloomOptions);

        auto finalBloomHandle = levels > 1 ? bloomUpSamples[0] : bloomDownSamples[0];

        BloomCombinePushConstant combinePc{
            .strength = ctx.request.postSettings.bloom.strength};

        ctx.builder.addRenderPass("Bloom Combine ", [=](const frame::PassContext &p)
                                  {
                                          auto descriptorSet = p.cmd.allocateDescriptorSet(combineLayout);
                                          rhi::TextureBinding binding;
                                          binding.texture = p.resources.get(scene);
                                          binding.sampler = sampler;

                                          descriptorSet->writeTexture(binding, 0, rhi::ImageLayout::ShaderReadOnly);
                                           binding.texture = p.resources.get(finalBloomHandle);
                                          descriptorSet->writeTexture(binding, 1, rhi::ImageLayout::ShaderReadOnly);

                                          auto combineTex = p.resources.get(combineHandle);
                                          descriptorSet->writeStorageImage(combineTex, 2, rhi::ImageLayout::General, rhi::TextureSubresource{});

                                          descriptorSet->commit();

                                        
                                          p.cmd.bindComputePipeline(combinePipeline);
                                          p.cmd.bindComputeDescriptorSet(descriptorSet, 0);
                                          p.cmd.setPushConstant(&combinePc, sizeof(BloomCombinePushConstant), 1, true);

                                          auto size = combineTex->extent();
                                          uint32_t groupX = (size.width + 15) / 16;
                                          uint32_t groupY = (size.height + 15) / 16;

                                          p.cmd.dispatch(groupX, groupY, 1); })
            .read(scene, rhi::ResourceState::ShaderRead)
            .read(finalBloomHandle, rhi::ResourceState::ShaderRead)
            .write(combineHandle, rhi::ResourceState::ShaderWrite);

        return combineHandle;
    }
} // namespace nitro::renderer
