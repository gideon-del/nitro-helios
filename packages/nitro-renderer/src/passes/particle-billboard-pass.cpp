#include "nitro-renderer/passes/particle-billboard-pass.h"

namespace
{
    struct CameraUBO
    {
        glm::mat4 view;
        glm::mat4 proj;
        glm::vec4 params;
    };

    static_assert(sizeof(CameraUBO) == 144);
} // namespace

namespace nitro::renderer
{
    void addParticleBillboardPass(RenderContext &ctx, ParticleBillboardInput input)
    {

        rhi::BufferDesc uboDesc;
        uboDesc.usage = rhi::BufferDesc::Usage::Uniform;
        uboDesc.storage = rhi::BufferDesc::StorageMode::Shared;

        frame::GPUResourceOptions uboOptions;
        uboOptions.lifetime = frame::ResourceLifetimeType::Persistent;
        uboOptions.scope = frame::ResourceScope::View;
        uboOptions.viewHandle = ctx.view.handle;
        uboOptions.instanceType = frame::ResourceInstanceType::PerFrame;

        auto uboHandle = ctx.builder.createBuffer("ParticleBillboard/UBO", uboDesc, frame::ResourceSize::bufferAbsolute(sizeof(CameraUBO)), uboOptions);

        auto aliveListHandle = ctx.scene.particle.aliveList.current;
        auto emitterHandle = ctx.scene.particle.emitters;
        auto particleHandle = ctx.scene.particle.particles;
        auto drawArgsHandle = ctx.scene.particle.drawArgs;

        CameraUBO uboData{
            .view = ctx.request.camera.view,
            .proj = ctx.request.camera.proj,
            .params = {ctx.request.camera.nearPlane, ctx.request.camera.farPlane, 0.0f, 0.0f}};

        std::vector<rhi::RHIDescriptorBinding> bindings{
            {.type = rhi::RHIDescriptorBinding::Type::UniformBuffer,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Both,
             .binding = 0},
            {.type = rhi::RHIDescriptorBinding::Type::StorageBuffer,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Vertex,
             .binding = 1},
            {.type = rhi::RHIDescriptorBinding::Type::StorageBuffer,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Vertex,
             .binding = 2},
            {.type = rhi::RHIDescriptorBinding::Type::StorageBuffer,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Vertex,
             .binding = 3},
            {.type = rhi::RHIDescriptorBinding::Type::Sampler,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             .binding = 4},

        };

        auto layout = ctx.layouts.get(bindings);

        rhi::PipelineDesc pipelineDesc;

        rhi::RHIBlendDesc blendDesc;
        blendDesc.enabled = true;
        blendDesc.srcBlendFactor = rhi::RHIBlendDesc::BlendFactor::One;
        blendDesc.dstBlendFactor = rhi::RHIBlendDesc::BlendFactor::One;
        blendDesc.operation = rhi::RHIBlendDesc::BlendOp::Add;
        pipelineDesc.colorAttachments = {{rhi::TextureDesc::ImageFormat::ColorRGBA16, blendDesc}};
        pipelineDesc.cullMode = rhi::PipelineDesc::CullMode::None;
        pipelineDesc.depthWrite = false;
        pipelineDesc.depthTest = rhi::CompareOp::LessOrEqual;
        pipelineDesc.hasDepth = true;
        pipelineDesc.depthAttachmentFormat = rhi::TextureDesc::ImageFormat::Depth32Float;
        pipelineDesc.layouts = {layout->getHandle()};
        pipelineDesc.shaders.push_back(ctx.shaders.vertex("particles-billboard"));
        pipelineDesc.shaders.push_back(ctx.shaders.fragment("particles-billboard"));
        pipelineDesc.hasPushConstant = false;

        auto pipeline = ctx.pipelines.get(pipelineDesc);
        auto sampler = ctx.samplers.nearestClamp;
        ctx.builder.addRenderPass("Particle Billboard", [=](const frame::PassContext &p)
                                  {
                                      auto *ubo = p.resources.get(uboHandle);
                                      ubo->upload(&uboData, sizeof(CameraUBO));
                                      auto *descriptorSet = p.cmd.allocateDescriptorSet(layout);
                                      descriptorSet->writeBuffer(ubo, 0);
                                      descriptorSet->writeBuffer(p.resources.get(aliveListHandle), 1);
                                      descriptorSet->writeBuffer(p.resources.get(emitterHandle), 2);
                                      descriptorSet->writeBuffer(p.resources.get(particleHandle), 3);
auto* depthTex = p.resources.get(input.depth);

rhi::TextureBinding binding;
binding.texture = depthTex;
binding.sampler = sampler;

descriptorSet->writeTexture(binding,4,rhi::ImageLayout::DepthReadOnly);
                                      descriptorSet->commit();

                                      rhi::RenderingDesc renderPassDesc{};
                                      renderPassDesc.colors = {
                                          {{.texture = p.resources.get(input.scene),
                                            .load = rhi::LoadOp::Load,
                                            .store = rhi::StoreOp::Store}}};

                                      renderPassDesc.depth.texture = depthTex;
                                      renderPassDesc.depth.readOnly = true;
                                      renderPassDesc.depth.depthLoad = rhi::LoadOp::Load;
                                      renderPassDesc.depth.depthStore = rhi::StoreOp::None;


                                      p.cmd.beginRendering(renderPassDesc);
                                     p.cmd.bindPipeline(pipeline);
                                     p.cmd.bindDescriptorSet(descriptorSet,0);

                                     rhi::RHIViewport viewport;
                                      viewport.width = p.view().size.width;
                                      viewport.height = p.view().size.height;

                                      rhi::RHIScissor scissor;
                                      scissor.width = p.view().size.width;
                                      scissor.height = p.view().size.height;

                                      p.cmd.setViewPort(viewport);
                                      p.cmd.setScissor(scissor);

                                      p.cmd.drawIndirect(p.resources.get(drawArgsHandle));



                                      p.cmd.endRendering(); })
            .read(drawArgsHandle, rhi::ResourceState::IndirectDraw)
            .read(emitterHandle, rhi::ResourceState::ShaderRead)
            .read(aliveListHandle, rhi::ResourceState::ShaderRead)
            .read(particleHandle, rhi::ResourceState::ShaderRead)
            .write(input.scene, rhi::ResourceState::RenderTarget)
            .read(input.depth, rhi::ResourceState::DepthRead)
            .write(uboHandle, rhi::ResourceState::UniformBuffer);
    }
} // namespace nitro::renderer
