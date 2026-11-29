#include "nitro-renderer/passes/ambient-occlusion-pass.h"

namespace
{
    struct AmbientOcclusionUBO
    {

        glm::mat4 view;
        glm::mat4 invProj;
        glm::mat4 proj;
        glm::vec2 halfSize;
        uint sampleCount;
        float radius;
        float bias;
        float _pads[3];
    };

    static_assert(sizeof(AmbientOcclusionUBO) == 224);
}

namespace nitro::renderer
{
    AmbientOcclusionOutput addAmbientOcclusionPass(RenderContext &ctx, const GBufferOutputs &gBuf)
    {

        rhi::TextureDesc ambientDesc;
        ambientDesc.format = rhi::TextureDesc::ImageFormat::ColorRGBA16;
        ambientDesc.usage = rhi::TextureDesc::Usage::Storage | rhi::TextureDesc::Usage::ShaderRead;

        frame::GPUResourceOptions ambientOptions;
        ambientOptions.scope = frame::ResourceScope::View;
        ambientOptions.viewHandle = ctx.view.handle;
        ambientOptions.lifetime = frame::ResourceLifetimeType::Transient;
        ambientOptions.instanceType = frame::ResourceInstanceType::Single;

        auto ambientHandle = ctx.builder.createTexture("AO Texture", ambientDesc, frame::ResourceSize::textureViewRelative(0.5f), ambientOptions);
        auto ambientPhysicalHandle = ctx.builder.get(ambientHandle)->physicalHandle;

        rhi::BufferDesc uboDesc;
        uboDesc.storage = rhi::BufferDesc::StorageMode::Shared;
        uboDesc.usage = rhi::BufferDesc::Usage::Uniform;

        frame::GPUResourceOptions uboOptions;
        uboOptions.scope = frame::ResourceScope::View;
        uboOptions.viewHandle = ctx.view.handle;
        uboOptions.lifetime = frame::ResourceLifetimeType::Persistent;
        uboOptions.instanceType = frame::ResourceInstanceType::PerFrame;

        auto uboHandle = ctx.builder.createBuffer("Ambient Occlusion UBO", uboDesc, frame::ResourceSize::bufferAbsolute(sizeof(AmbientOcclusionUBO)), uboOptions);
        auto uboPhysicalHandle = ctx.builder.get(uboHandle)->physicalHandle;

        std::vector<rhi::RHIDescriptorBinding> bindings{
            {.type = rhi::RHIDescriptorBinding::Type::Sampler,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 0},
            {.type = rhi::RHIDescriptorBinding::Type::Sampler,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 1},
            {.type = rhi::RHIDescriptorBinding::Type::StorageImage,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 2},
            {.type = rhi::RHIDescriptorBinding::Type::StorageBuffer,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 3},
            {.type = rhi::RHIDescriptorBinding::Type::Sampler,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 4},
            {.type = rhi::RHIDescriptorBinding::Type::UniformBuffer,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
             .binding = 5},
        };

        auto layout = ctx.layouts.get(bindings);

        rhi::ComputePipelineDesc pipelineDesc;

        pipelineDesc.hasPushConstant = false;
        pipelineDesc.layouts = {layout};
        pipelineDesc.shader = ctx.shaders.compute("ambient-occlusion");
        pipelineDesc.threadGroupSizeX = 16;
        pipelineDesc.threadGroupSizeY = 16;
        pipelineDesc.threadGroupSizeZ = 1;

        auto pipeline = ctx.pipelines.get(pipelineDesc);

        auto samplePhysicalHandle = ctx.builder.get(ctx.scene.occlusionSamples)->physicalHandle;
        auto noisePhysicalHandle = ctx.builder.get(ctx.scene.occlusionNoise)->physicalHandle;

        auto depthPhysicalHandle = ctx.builder.get(gBuf.depth)->physicalHandle;
        auto normalPhysicalHandle = ctx.builder.get(gBuf.normal)->physicalHandle;

        AmbientOcclusionUBO uboData{
            .view = ctx.request.camera.view,
            .invProj = glm::inverse(ctx.request.camera.proj),
            .proj = ctx.request.camera.proj,
            .halfSize = glm::vec2(float(ctx.view.size.width / 2), float(ctx.view.size.height / 2)),
            .sampleCount = ctx.request.sceneData->ambientOcclusion.sampleCount,
            .radius = ctx.request.pipelineSettings.ssao.radius,
            .bias = ctx.request.pipelineSettings.ssao.depthBias};

        auto sampler = ctx.samplers.linearRepeat;
        auto nearestSampler = ctx.samplers.nearestClamp;

        ctx.builder.addRenderPass("Ambient Occlusion", [=](const frame::PassContext &p)
                                  {
                                      auto ubo = p.resources.get(uboPhysicalHandle, p.frame);

                                      ubo->upload(&uboData, sizeof(AmbientOcclusionUBO));
                                      auto descriptorSet = p.cmd.allocateDescriptorSet(layout);

                                      rhi::TextureBinding binding;
                                      binding.sampler = nearestSampler;
                                      binding.texture = p.resources.get(depthPhysicalHandle, p.frame);
                                      descriptorSet->writeTexture(binding, 0, rhi::ImageLayout::ShaderReadOnly);

                                      binding.texture = p.resources.get(normalPhysicalHandle, p.frame);
                                      descriptorSet->writeTexture(binding, 1, rhi::ImageLayout::ShaderReadOnly);

                                      descriptorSet->writeStorageImage(p.resources.get(ambientPhysicalHandle, p.frame), 2, rhi::ImageLayout::General, rhi::TextureSubresource{});

                                      descriptorSet->writeBuffer(p.resources.get(samplePhysicalHandle, p.frame), 3);

                                      binding.sampler = sampler;
                                      binding.texture = p.resources.get(noisePhysicalHandle, p.frame);
                                      descriptorSet->writeTexture(binding, 4, rhi::ImageLayout::ShaderReadOnly);

                                      descriptorSet->writeBuffer(ubo, 5);
                                      descriptorSet->commit();

                                      p.cmd.bindComputePipeline(pipeline);
                                      p.cmd.bindComputeDescriptorSet(descriptorSet, 0);

                                      uint32_t groupSizeX = std::max(((p.view.size.width/2) + 15) / 16, 1u);
                                      uint32_t groupSizeY = std::max(((p.view.size.height/2) + 15) / 16, 1u);

                                      p.cmd.dispatch(groupSizeX, groupSizeY, 1); })
            .read(gBuf.depth, rhi::ResourceState::ShaderRead)
            .read(gBuf.normal, rhi::ResourceState::ShaderRead)
            .read(ctx.scene.occlusionNoise, rhi::ResourceState::ShaderRead)
            .read(ctx.scene.occlusionSamples, rhi::ResourceState::ShaderRead)
            .write(ambientHandle, rhi::ResourceState::ShaderWrite);

        AmbientOcclusionOutput ambientOutput{
            .output = ambientHandle};

        return ambientOutput;
    }
} // namespace nitro::renderer
