#include "nitro-renderer/passes/mesh-compact-pass.h"
#include "nitro-renderer/passes/pass-constants.h"
#include "nitro-renderer/stage-outputs.h"
namespace
{
    struct CullParamsUBO
    {
        glm::vec4 cullPlanes[6];
        glm::mat4 cameraView;
        glm::mat4 cameraProj;
        glm::mat4 prevViewProj;
        uint32_t objectCount;
        float projScaleY;
        float screenHeight;
        int maxMip;
        uint32_t lodEnabled;
        uint32_t frustumCullEnabled;
        uint32_t occlusionCullEnabled;
        uint32_t skipNearPlane;
    };
    static_assert(sizeof(CullParamsUBO) == 320, "must match the shader's push constant block");

}

namespace nitro::renderer
{
    CullOutputs addMeshCompactPass(RenderContext &ctx, const CullParams &params, std::optional<HiZInput> hiz)
    {
        std::vector<rhi::RHIDescriptorBinding> bindings{
            {rhi::RHIDescriptorBinding::Type::UniformBuffer,
             rhi::RHIDescriptorBinding::ShaderStage::Compute,
             0},
            {rhi::RHIDescriptorBinding::Type::StorageBuffer,
             rhi::RHIDescriptorBinding::ShaderStage::Compute,
             2},
            {rhi::RHIDescriptorBinding::Type::StorageBuffer,
             rhi::RHIDescriptorBinding::ShaderStage::Compute,
             3},
            {rhi::RHIDescriptorBinding::Type::StorageBuffer,
             rhi::RHIDescriptorBinding::ShaderStage::Compute,
             4},
            {rhi::RHIDescriptorBinding::Type::StorageBuffer,
             rhi::RHIDescriptorBinding::ShaderStage::Compute,
             5},
            {rhi::RHIDescriptorBinding::Type::StorageBuffer,
             rhi::RHIDescriptorBinding::ShaderStage::Compute,
             6},
            {rhi::RHIDescriptorBinding::Type::Sampler,
             rhi::RHIDescriptorBinding::ShaderStage::Compute,
             7},
            {rhi::RHIDescriptorBinding::Type::StorageBuffer,
             rhi::RHIDescriptorBinding::ShaderStage::Compute,
             8},
        };
        auto *layout = ctx.layouts.get(bindings);

        rhi::ComputePipelineDesc computePipelineDesc;
        computePipelineDesc.hasPushConstant = false;

        computePipelineDesc.threadGroupSizeX = 64;
        computePipelineDesc.threadGroupSizeY = 1;
        computePipelineDesc.threadGroupSizeZ = 1;
        computePipelineDesc.layouts = {layout};
        computePipelineDesc.shader = ctx.shaders.compute("cull");

        auto computePipeline = ctx.pipelines.get(computePipelineDesc);

        rhi::BufferDesc drawCountDesc;
        drawCountDesc.storage = rhi::BufferDesc::StorageMode::GPU;
        drawCountDesc.usage = rhi::BufferDesc::Usage::Indirect | rhi::BufferDesc::Usage::Storage | rhi::BufferDesc::Usage::TransferDst;

        frame::GPUResourceOptions drawCountOptions;
        drawCountOptions.scope = frame::ResourceScope::View;
        drawCountOptions.viewHandle = ctx.view.handle;
        drawCountOptions.instanceType = frame::ResourceInstanceType::PerFrame;
        drawCountOptions.lifetime = frame::ResourceLifetimeType::Persistent;

        auto drawCountHandle = ctx.builder.createBuffer("Draw Count Buffer/" + std::string(params.name), drawCountDesc, frame::ResourceSize::bufferAbsolute(sizeof(uint32_t)), drawCountOptions);

        ctx.builder.addRenderPass("Clear Draw Count " + std::string(params.name), [=](const frame::PassContext &passCtx)
                                  {
        auto drawCountBuffer = passCtx.resources.get(drawCountHandle);
        passCtx.cmd.fillBuffer(drawCountBuffer, 0, 4, 0); })
            .write(drawCountHandle, rhi::ResourceState::CopyDst);

        assert(ctx.request.sceneData && ctx.request.sceneData->meshInstanceCount <= kMaxDrawCommands && "raise kMaxDrawCommands or add growth");

        rhi::BufferDesc drawCommandDesc;
        drawCommandDesc.storage = rhi::BufferDesc::StorageMode::GPU;
        drawCommandDesc.usage = rhi::BufferDesc::Usage::Indirect | rhi::BufferDesc::Usage::Storage;

        frame::GPUResourceOptions drawCommandOptions;
        drawCommandOptions.scope = frame::ResourceScope::View;
        drawCommandOptions.viewHandle = ctx.view.handle;
        drawCommandOptions.instanceType = frame::ResourceInstanceType::PerFrame;
        drawCommandOptions.lifetime = frame::ResourceLifetimeType::Persistent;

        auto drawCommandHandle = ctx.builder.createBuffer("Draw Commands/" + std::string(params.name), drawCommandDesc, frame::ResourceSize::bufferAbsolute(kMaxDrawCommands * sizeof(rhi::DrawIndexedIndirectArgs)), drawCommandOptions);

        rhi::BufferDesc uboDesc;
        uboDesc.storage = rhi::BufferDesc::StorageMode::Shared;
        uboDesc.usage = rhi::BufferDesc::Usage::Uniform;

        frame::GPUResourceOptions uboOptions;
        uboOptions.scope = frame::ResourceScope::View;
        uboOptions.viewHandle = ctx.view.handle;
        uboOptions.instanceType = frame::ResourceInstanceType::PerFrame;
        uboOptions.lifetime = frame::ResourceLifetimeType::Persistent;

        auto uboHandle = ctx.builder.createBuffer("Cull UBO" + std::string(params.name), uboDesc, frame::ResourceSize::bufferAbsolute(sizeof(CullParamsUBO)), uboOptions);

        rhi::TextureDesc hizDesc;
        hizDesc.format = rhi::TextureDesc::ImageFormat::ColorR32;
        hizDesc.usage = rhi::TextureDesc::Usage::ShaderRead;

        frame::GPUResourceOptions hizOptions;
        hizOptions.scope = frame::ResourceScope::View;
        hizOptions.viewHandle = ctx.view.handle;
        hizOptions.instanceType = frame::ResourceInstanceType::Single;
        hizOptions.lifetime = frame::ResourceLifetimeType::Persistent;

        auto hizHandle = ctx.builder.createTexture("HiZ Placeholder", hizDesc, frame::ResourceSize::textureAbsolute(1, 1), hizOptions);

        rhi::BufferDesc cullDesc;
        cullDesc.storage = rhi::BufferDesc::StorageMode::Shared;
        cullDesc.usage = rhi::BufferDesc::Usage::TransferDst | rhi::BufferDesc::Usage::Storage;

        frame::GPUResourceOptions cullOptions;
        cullOptions.scope = frame::ResourceScope::View;
        cullOptions.viewHandle = ctx.view.handle;
        cullOptions.instanceType = frame::ResourceInstanceType::PerFrame;
        cullOptions.lifetime = frame::ResourceLifetimeType::Persistent;

        std::string statsName = "Cull Stats/" + std::string(params.name);
        auto cullHandle = ctx.builder.createBuffer(statsName, cullDesc, frame::ResourceSize::bufferAbsolute(sizeof(CullStats)), cullOptions);

        ctx.builder.addRenderPass("Clear " + statsName, [=](const frame::PassContext &p)
                                  { p.cmd.fillBuffer(p.resources.get(cullHandle), 0, sizeof(CullStats), 0u); })
            .write(cullHandle, rhi::ResourceState::CopyDst);

        CullParamsUBO pc;

        pc.objectCount = ctx.request.sceneData->meshInstanceCount;
        pc.frustumCullEnabled = params.frustumCull ? 1 : 0;
        pc.lodEnabled = params.lodEnabled ? 1 : 0;
        pc.occlusionCullEnabled = params.occlusion ? 1 : 0;
        pc.cameraProj = ctx.request.camera.proj;
        pc.cameraView = ctx.request.camera.view;
        pc.prevViewProj = ctx.request.prevCamera.viewProj;
        pc.projScaleY = std::abs(ctx.request.camera.proj[1][1]);
        pc.screenHeight = ctx.view.size.height;
        pc.maxMip = hiz ? hiz->mipCount - 1 : 0;
        for (int i = 0; i < (int)params.planes.size(); i++)
        {
            pc.cullPlanes[i] = params.planes[i];
        }

        pc.skipNearPlane = params.testNearPlane ? 0u : 1u;

        auto meshesHandle = ctx.scene.meshes;
        auto instancesHandle = ctx.scene.instances;
        auto instanceIdsHandle = ctx.scene.sceneInstanceIds;

        auto sampler = ctx.samplers.nearestClamp;
        ctx.builder.addRenderPass("Mesh Compact" + std::string(params.name), [=](const frame::PassContext &p)
                                  {
                                    auto* ubo = p.resources.get(uboHandle);
                                    auto copiedPc = pc;

                                    copiedPc.occlusionCullEnabled = pc.occlusionCullEnabled == 1 && p.view.historyValid && hiz ? 1 : 0;

                                   

                                     
                                   
                                    ubo->upload(&copiedPc, sizeof(CullParamsUBO));
                                      auto descriptorSet = p.cmd.allocateDescriptorSet(layout);

                                      descriptorSet->writeBuffer(ubo, 0);
                                      descriptorSet->writeBuffer(p.resources.get(meshesHandle), 2);
                                      descriptorSet->writeBuffer(p.resources.get(instancesHandle), 3);
                                      descriptorSet->writeBuffer(p.resources.get(drawCountHandle), 4);
                                      descriptorSet->writeBuffer(p.resources.get(drawCommandHandle), 5);
                                      descriptorSet->writeBuffer(p.resources.get(instanceIdsHandle), 6);
                                      descriptorSet->writeBuffer(p.resources.get(cullHandle), 8);

                                      rhi::TextureBinding binding;
                                      binding.texture = p.resources.get(hiz ?hiz->texture :hizHandle);
                                      binding.sampler = sampler;

                                      descriptorSet->writeTexture(binding, 7, rhi::ImageLayout::ShaderReadOnly);
                                      descriptorSet->commit();

                                      uint32_t groupSize = std::max((pc.objectCount + 63) / 64, 1u);
                                      p.cmd.bindComputePipeline(computePipeline);
                                      p.cmd.bindComputeDescriptorSet(descriptorSet, 0);
                                    
                                      p.cmd.dispatch(groupSize, 1, 1); })
            .read(ctx.scene.meshes, rhi::ResourceState::ShaderRead)
            .read(ctx.scene.instances, rhi::ResourceState::ShaderRead)
            .read(ctx.scene.sceneInstanceIds, rhi::ResourceState::ShaderRead)
            .read(hiz ? hiz->texture : hizHandle, rhi::ResourceState::ShaderRead)
            .write(drawCountHandle, rhi::ResourceState::ShaderWrite)
            .write(drawCommandHandle, rhi::ResourceState::ShaderWrite)
            .read(uboHandle, rhi::ResourceState::UniformBuffer)
            .write(cullHandle, rhi::ResourceState::ShaderWrite);

        CullOutputs output{
            .drawCommands = drawCommandHandle,
            .drawCount = drawCountHandle,
            .cullStatHandle = ctx.builder.get(cullHandle)->physicalHandle};

        output.maxDrawCount = ctx.request.sceneData->meshInstanceCount;

        return output;
    }
} // namespace nitro::renderer
