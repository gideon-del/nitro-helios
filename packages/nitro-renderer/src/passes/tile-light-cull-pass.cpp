
#include "nitro-renderer/passes/tile-light-cull-pass.h"

namespace
{
    const uint32_t kTileSize = 16;
    const uint32_t kMaxLightPerTile = 256;

    struct CameraUBO
    {
        glm::mat4 view;
        glm::mat4 invProj;
        glm::vec2 screenSize;
        float nearPlane;
        float farPlane;
        uint32_t numTilesX;
        uint32_t numTilesY;
        uint32_t totalLightCount;
    };

}
namespace nitro::renderer
{

    TileLightCullOutput addTileLightCullPass(RenderContext &ctx, frame::LogicalTextureHandle depth)
    {
        rhi::BufferDesc lightCountDesc;
        lightCountDesc.usage = rhi::BufferDesc::Usage::Storage;
        lightCountDesc.storage = rhi::BufferDesc::StorageMode::GPU;

        frame::GPUResourceOptions lightCountOptions;
        lightCountOptions.scope = frame::ResourceScope::View;
        lightCountOptions.viewHandle = ctx.view.handle;
        lightCountOptions.lifetime = frame::ResourceLifetimeType::Persistent;
        lightCountOptions.instanceType = frame::ResourceInstanceType::PerFrame;

        auto lightCountHandle = ctx.builder.createBuffer("Light Count", lightCountDesc, frame::ResourceSize::bufferTileRelative(kTileSize, sizeof(uint32_t)), lightCountOptions);

        auto lightIndicesHandle = ctx.builder.createBuffer("Light Indices", lightCountDesc, frame::ResourceSize::bufferTileRelative(kTileSize, sizeof(uint32_t) * kMaxLightPerTile), lightCountOptions);

        rhi::BufferDesc uboDesc;
        uboDesc.usage = rhi::BufferDesc::Usage::Uniform;
        uboDesc.storage = rhi::BufferDesc::StorageMode::Shared;

        frame::GPUResourceOptions uboOptions;
        uboOptions.scope = frame::ResourceScope::View;
        uboOptions.viewHandle = ctx.view.handle;
        uboOptions.lifetime = frame::ResourceLifetimeType::Persistent;
        uboOptions.instanceType = frame::ResourceInstanceType::PerFrame;

        auto uboHandle = ctx.builder.createBuffer("Tile Light UBO", uboDesc, frame::ResourceSize::bufferAbsolute(sizeof(CameraUBO)), uboOptions);

        auto depthHandle = depth;

        auto sampler = ctx.samplers.nearestClamp;

        auto pointLightHandle = ctx.scene.lights;

        CameraUBO uboData{
            .view = ctx.request.camera.view,
            .invProj = glm::inverse(ctx.request.camera.proj),
            .screenSize = glm::vec2(float(ctx.view.size.width), float(ctx.view.size.height)),
            .nearPlane = ctx.request.camera.nearPlane,
            .farPlane = ctx.request.camera.farPlane,
            .numTilesX = (ctx.view.size.width + kTileSize - 1) / kTileSize,
            .numTilesY = (ctx.view.size.height + kTileSize - 1) / kTileSize,
            .totalLightCount = static_cast<uint32_t>(ctx.request.sceneData->lightCount)};

        std::vector<rhi::RHIDescriptorBinding> bindings{
            {
                .type = rhi::RHIDescriptorBinding::Type::UniformBuffer,
                .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
                .binding = 2,
            },
            {
                .type = rhi::RHIDescriptorBinding::Type::Sampler,
                .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
                .binding = 3,
            },
            {
                .type = rhi::RHIDescriptorBinding::Type::StorageBuffer,
                .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
                .binding = 4,
            },
            {
                .type = rhi::RHIDescriptorBinding::Type::StorageBuffer,
                .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
                .binding = 5,
            },
            {
                .type = rhi::RHIDescriptorBinding::Type::StorageBuffer,
                .stage = rhi::RHIDescriptorBinding::ShaderStage::Compute,
                .binding = 6,
            },
        };

        auto layout = ctx.layouts.get(bindings);

        rhi::ComputePipelineDesc pipelineDesc{};
        pipelineDesc.hasPushConstant = false;
        pipelineDesc.layouts = {layout};
        pipelineDesc.shader = ctx.shaders.compute("tile-light-cull");
        pipelineDesc.threadGroupSizeX = 16;
        pipelineDesc.threadGroupSizeY = 16;
        pipelineDesc.threadGroupSizeZ = 1;

        auto pipeline = ctx.pipelines.get(pipelineDesc);

        ctx.builder.addRenderPass("Tile Light Cull", [=](const frame::PassContext &p)
                                  {
                                      auto ubo = p.resources.get(uboHandle);
                                      ubo->upload(&uboData, sizeof(CameraUBO));

                                      auto descriptorSet = p.cmd.allocateDescriptorSet(layout);
                                      descriptorSet->writeBuffer(ubo, 2);
                                      rhi::TextureBinding binding;
                                      binding.texture = p.resources.get(depthHandle);
                                      binding.sampler = sampler;
                                      descriptorSet->writeTexture(binding, 3, rhi::ImageLayout::ShaderReadOnly);
                                      descriptorSet->writeBuffer(p.resources.get(pointLightHandle), 4);
                                      descriptorSet->writeBuffer(p.resources.get(lightCountHandle), 5);
                                      descriptorSet->writeBuffer(p.resources.get(lightIndicesHandle), 6);
                                      descriptorSet->commit();

                                      p.cmd.bindComputePipeline(pipeline);
                                      p.cmd.bindComputeDescriptorSet(descriptorSet, 0);

                                      uint32_t groupX = std::max((p.view.size.width) + 15 / 16, 1u);
                                      uint32_t groupY = std::max((p.view.size.height) + 15 / 16, 1u);

                                      p.cmd.dispatch(groupX, groupY, 1); })
            .read(uboHandle, rhi::ResourceState::UniformBuffer)
            .read(pointLightHandle, rhi::ResourceState::ShaderRead)
            .write(lightCountHandle, rhi::ResourceState::ShaderWrite)
            .write(lightIndicesHandle, rhi::ResourceState::ShaderWrite)
            .read(depthHandle, rhi::ResourceState::ShaderRead);

        TileLightCullOutput cullOutput{
            .count = lightCountHandle,
            .indices = lightIndicesHandle};

        return cullOutput;
    }
} // namespace nitro::renderer
