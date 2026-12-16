#include "nitro-renderer/passes/auto-exposure-pass.h"

namespace
{

    struct ExposureAdaptPushConstant
    {
        float minLog;
        float maxLog;
        float lowPercent;
        float highPercent;
        float minExposure;
        float maxExposure;
        float adaptToBright;
        float adaptToDark;
        float dt;
        uint historyValid;
        float _pads[2];
    };

    static_assert(sizeof(ExposureAdaptPushConstant) == 48);

    struct LuminanceHistogramPushConstant
    {
        float minLog;
        float maxLog;
        float _pads[2];
    };

    static_assert(sizeof(LuminanceHistogramPushConstant) == 16);
}

namespace nitro::renderer
{
    frame::LogicalTextureHandle addAutoExposurePass(RenderContext &ctx, frame::LogicalTextureHandle scene)
    {
        rhi::TextureDesc exposureDesc;
        exposureDesc.format = rhi::TextureDesc::ImageFormat::ColorR32;
        exposureDesc.usage = rhi::TextureDesc::Usage::ShaderRead | rhi::TextureDesc::Usage::Storage;

        frame::GPUResourceOptions exposureOptions;
        exposureOptions.scope = frame::ResourceScope::View;
        exposureOptions.viewHandle = ctx.view.handle;
        exposureOptions.lifetime = frame::ResourceLifetimeType::Persistent;
        exposureOptions.instanceType = frame::ResourceInstanceType::Temporal;
        exposureOptions.historyCount = 2;

        auto exposureTemporal = ctx.builder.createTemporalTexture("Exposure", exposureDesc, frame::ResourceSize::textureAbsolute(1, 1), exposureOptions);

        rhi::BufferDesc globalBinDesc;
        globalBinDesc.storage = rhi::BufferDesc::StorageMode::GPU;
        globalBinDesc.usage = rhi::BufferDesc::Usage::Storage | rhi::BufferDesc::Usage::TransferDst;

        frame::GPUResourceOptions globalBinOptions;

        globalBinOptions.scope = frame::ResourceScope::View;
        globalBinOptions.viewHandle = ctx.view.handle;
        globalBinOptions.lifetime = frame::ResourceLifetimeType::Persistent;
        globalBinOptions.instanceType = frame::ResourceInstanceType::PerFrame;

        auto globalBinHandle = ctx.builder.createBuffer("Exposure Bin", globalBinDesc, frame::ResourceSize::bufferAbsolute(256 * sizeof(uint32_t)), globalBinOptions);

        ctx.builder.addRenderPass("Clear Global Bin", [=](const frame::PassContext &p)
                                  { p.cmd.fillBuffer(p.resources.get(globalBinHandle), 0, 256 * sizeof(uint32_t), 0); })
            .write(globalBinHandle, rhi::ResourceState::CopyDst);

        std::vector<rhi::RHIDescriptorBinding> histogramBindings{
            {.type = rhi::RHIDescriptorBinding::Type::Sampler,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 0},
            {.type = rhi::RHIDescriptorBinding::Type::StorageBuffer,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 1},
        };

        auto histogramLayout = ctx.layouts.get(histogramBindings);

        rhi::ComputePipelineDesc histogramPipelineDesc;
        histogramPipelineDesc.hasPushConstant = true;
        histogramPipelineDesc.pushConstantSize = sizeof(LuminanceHistogramPushConstant);
        histogramPipelineDesc.layouts = {histogramLayout->getHandle()};
        histogramPipelineDesc.shader = ctx.shaders.compute("luminance-histogram");
        histogramPipelineDesc.threadGroupSizeX = 16;
        histogramPipelineDesc.threadGroupSizeY = 16;
        histogramPipelineDesc.threadGroupSizeZ = 1;

        auto histogramPipeline = ctx.pipelines.get(histogramPipelineDesc);

        LuminanceHistogramPushConstant histogramPc{
            .minLog = ctx.request.postSettings.autoExposure.minLog,
            .maxLog = ctx.request.postSettings.autoExposure.maxLog};

        auto sampler = ctx.samplers.nearestClamp;
        ctx.builder.addRenderPass("Luminance Histogram", [=](const frame::PassContext &p)
                                  {
                                      auto descriptorSet = p.cmd.allocateDescriptorSet(histogramLayout);
                                      auto *sceneTex = p.resources.get(scene);
                                      rhi::TextureBinding binding;
                                      binding.texture = sceneTex;
                                      binding.sampler = sampler;
                                      descriptorSet->writeTexture(binding, 0, rhi::ImageLayout::ShaderReadOnly);
                                      descriptorSet->writeBuffer(p.resources.get(globalBinHandle), 1);
                                      descriptorSet->commit();

                                      auto baseSize = sceneTex->extent();

                                      p.cmd.bindComputePipeline(histogramPipeline);
                                      p.cmd.bindComputeDescriptorSet(descriptorSet, 0);
                                      p.cmd.setPushConstant(&histogramPc, sizeof(LuminanceHistogramPushConstant), 1, true);

                                      uint32_t groupSizeX = std::max((baseSize.width + 15) / 16, 1u);
                                      uint32_t groupSizeY = std::max((baseSize.height + 15) / 16, 1u);

                                      p.cmd.dispatch(groupSizeX, groupSizeY, 1); })
            .read(scene, rhi::ResourceState::ShaderRead)
            .write(globalBinHandle, rhi::ResourceState::ShaderWrite);

        std::vector<rhi::RHIDescriptorBinding> exposureAdaptBindings{
            {.type = rhi::RHIDescriptorBinding::Type::Sampler,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 0},
            {.type = rhi::RHIDescriptorBinding::Type::StorageBuffer,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 1},
            {.type = rhi::RHIDescriptorBinding::Type::StorageImage,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 2},
        };

        auto exposureAdaptLayout = ctx.layouts.get(exposureAdaptBindings);

        rhi::ComputePipelineDesc exposureAdaptPipelineDesc;
        exposureAdaptPipelineDesc.hasPushConstant = true;
        exposureAdaptPipelineDesc.pushConstantSize = sizeof(ExposureAdaptPushConstant);
        exposureAdaptPipelineDesc.layouts = {exposureAdaptLayout->getHandle()};
        exposureAdaptPipelineDesc.shader = ctx.shaders.compute("exposure-adapt");
        exposureAdaptPipelineDesc.threadGroupSizeX = 1;
        exposureAdaptPipelineDesc.threadGroupSizeY = 1;
        exposureAdaptPipelineDesc.threadGroupSizeZ = 1;

        auto exposureAdaptPipeline = ctx.pipelines.get(exposureAdaptPipelineDesc);

        ExposureAdaptPushConstant exposurePc{
            .minLog = ctx.request.postSettings.autoExposure.minLog,
            .maxLog = ctx.request.postSettings.autoExposure.maxLog,
            .lowPercent = ctx.request.postSettings.autoExposure.lowPercent,
            .highPercent = ctx.request.postSettings.autoExposure.highPercent,
            .minExposure = ctx.request.postSettings.autoExposure.minExposure,
            .maxExposure = ctx.request.postSettings.autoExposure.maxExposure,
            .adaptToBright = ctx.request.postSettings.autoExposure.adaptToBright,
            .adaptToDark = ctx.request.postSettings.autoExposure.adaptToDark,
            .dt = ctx.request.deltaTime,
        };

        ctx.builder.addRenderPass("Exposure Adapt", [=](const frame::PassContext &p)
                                  {

            auto descriptorSet = p.cmd.allocateDescriptorSet(exposureAdaptLayout);
            rhi::TextureBinding binding;
            binding.sampler = sampler;
            binding.texture = p.resources.get(exposureTemporal.previous);

            descriptorSet->writeTexture(binding, 0, rhi::ImageLayout::ShaderReadOnly);
            descriptorSet->writeBuffer(p.resources.get(globalBinHandle),1);
            descriptorSet->writeStorageImage(p.resources.get(exposureTemporal.current), 2, rhi::ImageLayout::General, rhi::TextureSubresource{});

            descriptorSet->commit();

            auto pc = exposurePc;
            pc.historyValid = p.view().historyValid ? 1u : 0u;
        
            p.cmd.bindComputePipeline(exposureAdaptPipeline);
            p.cmd.bindComputeDescriptorSet(descriptorSet, 0);
            p.cmd.setPushConstant(&pc, sizeof(ExposureAdaptPushConstant), 1,true);
            p.cmd.dispatch(1,1,1); })
            .read(globalBinHandle, rhi::ResourceState::ShaderRead)
            .read(exposureTemporal.previous, rhi::ResourceState::ShaderRead)
            .write(exposureTemporal.current, rhi::ResourceState::ShaderWrite);

        return exposureTemporal.current;
    }
} // namespace nitro::renderer
