#include <nitro-rhi-backends/metal/metal-device.h>
#include <nitro-rhi-backends/metal/metal-swapchain.h>
#include <nitro-rhi-backends/metal/metal-command-buffer.h>
#include <nitro-rhi-backends/metal/metal-pipeline.h>
#include <nitro-rhi-backends/metal/metal-buffer.h>
#include <nitro-rhi-backends/metal/metal-texture.h>
#include <nitro-rhi-backends/metal/metal-descriptor-set.h>
#include <nitro-rhi-backends/metal/metal-render-pass.h>
#include <nitro-rhi-backends/metal/metal-descriptor-layout.h>
#include <nitro-rhi-backends/metal/metal-compute-pipeline.h>

namespace nitro::rhi::metal
{
    MetalCommandBuffer::MetalCommandBuffer(MetalDevice *device, MetalSwapchain *swapchain) : m_device(device), swapchain(swapchain)
    {
        commandBuffer = m_device->commandQueue->commandBuffer();
    }

    MetalCommandBuffer::MetalCommandBuffer(MetalDevice *device) : m_device(device)
    {
        commandBuffer = m_device->commandQueue->commandBuffer();
    }

    void MetalCommandBuffer::beginRendering(const RenderingDesc &) { assert(false && "beginRendering: Metal implementation lands in card 5"); }
    void MetalCommandBuffer::endRendering() { assert(false && "endRendering: Metal implementation lands in card 5"); }
    void MetalCommandBuffer::beginRenderPass(const RHIRenderPassDesc &desc)
    {
        rpd = MTL::RenderPassDescriptor::alloc()->init();

        rpd->colorAttachments()->object(0)->setTexture(
            swapchain->currentDrawable->texture());
        rpd->colorAttachments()->object(0)->setLoadAction(MTL::LoadActionClear);
        rpd->colorAttachments()->object(0)->setStoreAction(MTL::StoreActionStore);
        rpd->colorAttachments()->object(0)->setClearColor(
            MTL::ClearColor(desc.clearColor[0], desc.clearColor[1],
                            desc.clearColor[2], desc.clearColor[3]));

        rpd->depthAttachment()->setTexture(swapchain->depthTexture->texture);
        rpd->depthAttachment()->setLoadAction(MTL::LoadActionClear);
        rpd->depthAttachment()->setStoreAction(MTL::StoreActionDontCare);
        rpd->depthAttachment()->setClearDepth(desc.clearDepth);

        encoder = commandBuffer->renderCommandEncoder(rpd);
    }
    void MetalCommandBuffer::beginRenderPass(RHIRenderPass *renderPass)
    {
        MetalRenderPass *metalRenderPass = reinterpret_cast<MetalRenderPass *>(renderPass);
        if (m_computeEncoder)
        {
            m_computeEncoder->endEncoding();
            m_computeEncoder = nullptr;
        }
        encoder = commandBuffer->renderCommandEncoder(metalRenderPass->renderPassDescriptor);
        encoder->setDepthBias(metalRenderPass->depthBiasConstant, metalRenderPass->depthBiasSlopScale, metalRenderPass->depthBiasSlopScale);
    }
    void MetalCommandBuffer::endRenderPass()
    {

        if (m_computeEncoder)
        {
            m_computeEncoder->endEncoding();

            m_computeEncoder = nullptr;
        }
        if (encoder)
        {
            encoder->endEncoding();

            encoder = nullptr;
        }
    }

    void MetalCommandBuffer::setViewPort(const RHIViewport &viewport)
    {
        MTL::Viewport metalViewport;
        metalViewport.originX = viewport.x;
        metalViewport.originY = viewport.y;
        metalViewport.width = viewport.width;
        metalViewport.height = viewport.height;
        metalViewport.zfar = viewport.maxDepth;
        metalViewport.znear = viewport.minDepth;

        encoder->setViewport(metalViewport);
    }

    void MetalCommandBuffer::setScissor(const RHIScissor &scissor)
    {
        MTL::ScissorRect metalScissor;
        metalScissor.x = scissor.x;
        metalScissor.y = scissor.y;
        metalScissor.width = scissor.width;
        metalScissor.height = scissor.height;
        encoder->setScissorRect(metalScissor);
    }
    void MetalCommandBuffer::bindPipeline(RHIPipeline *pipeline)
    {
        MetalPipeline *metalPipeline = reinterpret_cast<MetalPipeline *>(pipeline);

        encoder->setRenderPipelineState(metalPipeline->pipelineState);
        if (metalPipeline->hasDepth)
        {
            encoder->setDepthStencilState(
                metalPipeline->depthStencilState);

            const auto &pipelineDesc = metalPipeline->getDesc();
            encoder->setDepthBias(pipelineDesc.depthBias.constant, pipelineDesc.depthBias.slope, pipelineDesc.depthBias.clamp);
        }

        encoder->setCullMode(metalPipeline->cullMode);
        encoder->setFrontFacingWinding(metalPipeline->frontFace);
        m_pipeline = metalPipeline;
    }

    void MetalCommandBuffer::bindComputePipeline(RHIComputePipeline *pipeline)
    {
        MetalComputePipeline *computePipeline = reinterpret_cast<MetalComputePipeline *>(pipeline);
        if (m_computeEncoder == nullptr)
        {
            m_computeEncoder = commandBuffer->computeCommandEncoder();
        }

        m_computeEncoder->setComputePipelineState(computePipeline->pipelineState);
        m_computePipeline = computePipeline;
    }
    void MetalCommandBuffer::bindVertexBuffer(RHIBuffer *buffer, size_t offset)
    {
        MetalBuffer *metalBuffer = reinterpret_cast<MetalBuffer *>(buffer);
        encoder->setVertexBuffer(metalBuffer->buffer, NS::UInteger(offset), NS::UInteger(0));
    }

    void MetalCommandBuffer::bindIndexBuffer(RHIBuffer *buffer, size_t offset, IndexType type)
    {
        MetalBuffer *metalBuffer = reinterpret_cast<MetalBuffer *>(buffer);
        m_currentIndexBuffer = metalBuffer;
        m_currentIndexOffset = offset;
        m_currentIndextype = type;
    }

    void MetalCommandBuffer::bindUniformBuffer(RHIBuffer *buffer, uint32_t binding)
    {
        MetalBuffer *metalBuffer = reinterpret_cast<MetalBuffer *>(buffer);
        encoder->setVertexBuffer(metalBuffer->buffer, NS::UInteger(0), NS::UInteger(binding));
    }

    void MetalCommandBuffer::setPushConstant(const void *data, size_t size, uint32_t binding, bool isCompute)
    {
        if (isCompute && m_computeEncoder)
        {
            m_computeEncoder->setBytes(data, NS::UInteger(size), NS::UInteger(binding));
        }
        else
        {
            encoder->setVertexBytes(data, NS::UInteger(size), NS::UInteger(binding));
            encoder->setFragmentBytes(data, NS::UInteger(size), NS::UInteger(binding));
        }
    }
    void MetalCommandBuffer::setStencilReference(uint32_t reference)
    {
        encoder->setStencilReferenceValue(reference);
    };
    void MetalCommandBuffer::draw(uint32_t vertexCount, uint32_t instanceCount)
    {

        if (!m_pipeline)
        {
            throw std::runtime_error("Must bind pipeline for draws");
        }
        m_FrameStats.drawCalls += 1;
        m_FrameStats.triangles += vertexCount / 3;
        encoder->drawPrimitives(m_pipeline->topology, NS::UInteger(0), NS::UInteger(vertexCount), NS::UInteger(instanceCount), NS::UInteger(0));
    }
    void MetalCommandBuffer::drawIndirect(RHIBuffer *indirectBuffer, size_t offset)
    {
        if (!m_pipeline)
        {
            throw std::runtime_error("Must bind pipeline for draws");
        }

        auto *metalBuffer =
            static_cast<MetalBuffer *>(indirectBuffer);
        m_FrameStats.drawCalls += 1;
        encoder->drawPrimitives(
            m_pipeline->topology,
            metalBuffer->buffer,
            NS::UInteger(offset));
    }
    void MetalCommandBuffer::bindDescriptorSet(RHIDescriptorSet *set, uint32_t mainBinding)
    {
        MetalDescriptorSet *metalSet = reinterpret_cast<MetalDescriptorSet *>(set);

        for (auto &[buffer, binding] : metalSet->bufferBindings)
        {
            MetalBuffer *metalBuffer = reinterpret_cast<MetalBuffer *>(buffer);

            if (metalSet->descriptorLayout->bufferBindings[binding] == RHIDescriptorBinding::ShaderStage::Vertex || metalSet->descriptorLayout->bufferBindings[binding] == RHIDescriptorBinding::ShaderStage::Both)
            {
                encoder->setVertexBuffer(metalBuffer->buffer, 0, MetalDescriptorSet::s_getMetalBufferBinding(mainBinding, binding));
            }
            if (metalSet->descriptorLayout->bufferBindings[binding] == RHIDescriptorBinding::ShaderStage::Fragment || metalSet->descriptorLayout->bufferBindings[binding] == RHIDescriptorBinding::ShaderStage::Both)
            {

                encoder->setFragmentBuffer(metalBuffer->buffer, 0, MetalDescriptorSet::s_getMetalBufferBinding(mainBinding, binding));
            }
        }
        for (auto &[texture, binding] : metalSet->textureBindings)
        {
            MetalTexture *metalTex = reinterpret_cast<MetalTexture *>(texture);
            encoder->setFragmentTexture(metalTex->texture, MetalDescriptorSet::s_getMetalTextureBinding(mainBinding, binding));
            encoder->setFragmentSamplerState(metalTex->samplerState, mainBinding);
        }
        for (auto &[texture, binding] : metalSet->storageTextureBindings)
        {

            encoder->setFragmentTexture(texture, MetalDescriptorSet::s_getMetalTextureBinding(mainBinding, binding));
        }
    }
    void MetalCommandBuffer::bindComputeDescriptorSet(RHIDescriptorSet *set, uint32_t mainBinding)
    {
        MetalDescriptorSet *metalSet = reinterpret_cast<MetalDescriptorSet *>(set);

        if (!m_computeEncoder)
        {
            throw std::runtime_error("Must have compute encoder before binding descriptor set");
        }
        for (auto &[buffer, binding] : metalSet->bufferBindings)
        {
            MetalBuffer *metalBuffer = reinterpret_cast<MetalBuffer *>(buffer);
            m_computeEncoder->setBuffer(metalBuffer->buffer, 0, MetalDescriptorSet::s_getMetalBufferBinding(mainBinding, binding));
        }
        for (auto &[texture, binding] : metalSet->textureBindings)
        {
            MetalTexture *metalTex = reinterpret_cast<MetalTexture *>(texture);
            m_computeEncoder->setTexture(metalTex->texture, MetalDescriptorSet::s_getMetalTextureBinding(mainBinding, binding));
            m_computeEncoder->setSamplerState(metalTex->samplerState, mainBinding);
        }
        for (auto &[texture, binding] : metalSet->storageTextureBindings)
        {
            m_computeEncoder->setTexture(texture, MetalDescriptorSet::s_getMetalTextureBinding(mainBinding, binding));
        }
    }
    static MTL::IndexType convertToIndexType(IndexType type)
    {
        switch (type)
        {
        case IndexType::UInt16:
            return MTL::IndexTypeUInt16;

        case IndexType::UInt32:
            return MTL::IndexTypeUInt32;
        }

        assert(false && "Unhandled IndexType");
        return MTL::IndexTypeUInt32;
    }
    void MetalCommandBuffer::drawIndexed(uint32_t indexCount, uint32_t instanceCount, uint32_t firstIndex, int32_t vertexOffset)
    {
        if (!m_pipeline)
        {
            throw std::runtime_error("Must bind pipeline for draws");
        }

        m_FrameStats.drawCalls += 1;
        m_FrameStats.triangles += indexCount / 3;

        assert(false && "Need to work on offset calculation for index buffer");

        encoder->drawIndexedPrimitives(m_pipeline->topology,
                                       NS::UInteger(indexCount),
                                       convertToIndexType(m_currentIndextype),
                                       m_currentIndexBuffer->buffer,
                                       NS::UInteger(firstIndex),
                                       NS::UInteger(instanceCount),
                                       NS::Integer(vertexOffset),
                                       NS::UInteger(0));
    }
    void MetalCommandBuffer::dispatch(uint32_t x, uint32_t y, uint32_t z)
    {

        if (m_computePipeline == nullptr)
        {
            throw std::runtime_error("Metal Compute Pipeline must be bound before dispatch");
        }

        MTL::Size threadgroupsPerGrid(x, y, z);

        MTL::Size threadsPerThreadgroup(
            m_computePipeline->threadGroupSizeX,
            m_computePipeline->threadGroupSizeY,
            m_computePipeline->threadGroupSizeZ);

        m_computeEncoder->dispatchThreadgroups(threadgroupsPerGrid, threadsPerThreadgroup);
    };

    void MetalCommandBuffer::dispatchIndirect(
        RHIBuffer *indirectBuffer,
        size_t offset)
    {
        if (!m_computePipeline)
        {
            throw std::runtime_error(
                "Metal Compute Pipeline must be bound before dispatch");
        }

        auto *metalBuffer =
            static_cast<MetalBuffer *>(indirectBuffer);

        MTL::Size threadsPerThreadgroup(
            m_computePipeline->threadGroupSizeX,
            m_computePipeline->threadGroupSizeY,
            m_computePipeline->threadGroupSizeZ);

        m_computeEncoder->dispatchThreadgroups(
            metalBuffer->buffer,
            NS::UInteger(offset),
            threadsPerThreadgroup);
    }
    void MetalCommandBuffer::submit()
    {
    }
    void MetalCommandBuffer::present()
    {
        commandBuffer->presentDrawable(swapchain->currentDrawable);
    }
    MetalCommandBuffer::~MetalCommandBuffer()
    {
        if (encoder)
            encoder->release();
        if (commandBuffer)
            commandBuffer->release();
    }

    FrameStats MetalCommandBuffer::getFrameStats()
    {
        return m_FrameStats;
    }
    void MetalCommandBuffer::resetFrameStats()
    {
        m_FrameStats.drawCalls = 0;
        m_FrameStats.triangles = 0;
        m_FrameStats.vertices = 0;
    }
    void MetalCommandBuffer::updateVertexCount(uint32_t count)
    {
        m_FrameStats.vertices += count;
    }

    void MetalCommandBuffer::generateMipmaps(RHITexture *texture)
    {
        auto *metalTexture = static_cast<MetalTexture *>(texture);

        if (m_computeEncoder)
        {
            m_computeEncoder->endEncoding();
            m_computeEncoder = nullptr;
        }

        if (metalTexture->mipLevels <= 1)
            return;
        MTL::BlitCommandEncoder *blitCommandEncoder = commandBuffer->blitCommandEncoder();

        blitCommandEncoder->generateMipmaps(metalTexture->texture);
        blitCommandEncoder->endEncoding();
    }

    void MetalCommandBuffer::endEncoders()
    {
        if (m_computeEncoder)
        {
            m_computeEncoder->endEncoding();
            m_computeEncoder = nullptr;
        }
        if (encoder)
        {
            encoder->endEncoding();
            encoder = nullptr;
        }
    }

    void MetalCommandBuffer::fillBuffer(RHIBuffer *buffer, size_t offset, size_t size, uint32_t value)
    {
        MetalBuffer *metalBuffer = static_cast<MetalBuffer *>(buffer);
        MTL::BlitCommandEncoder *blitEncoder = commandBuffer->blitCommandEncoder();
        blitEncoder->fillBuffer(metalBuffer->buffer,
                                NS::Range(offset, size),
                                (uint8_t)value);
        blitEncoder->endEncoding();
    }

    void MetalCommandBuffer::copyTextureToTexture(RHITexture *src, RHITexture *dst)
    {
        MetalTexture *metalSrc = static_cast<MetalTexture *>(src);
        MetalTexture *metalDst = static_cast<MetalTexture *>(dst);

        MTL::BlitCommandEncoder *blitEncoder = commandBuffer->blitCommandEncoder();
        blitEncoder->copyFromTexture(metalSrc->texture, metalDst->texture);

        blitEncoder->endEncoding();
    }

    void MetalCommandBuffer::drawIndexedIndirect(RHIBuffer *indirectBuffer, size_t offset, uint32_t drawCount, uint32_t stride)
    {
        m_FrameStats.drawCalls += 1;
        auto *metalBuffer =
            static_cast<MetalBuffer *>(indirectBuffer);

        encoder->drawIndexedPrimitives(m_pipeline->topology,
                                       MTL::IndexTypeUInt32,
                                       m_currentIndexBuffer->buffer,
                                       NS::UInteger(0),
                                       metalBuffer->buffer,
                                       NS::UInteger(offset));
    }

    void MetalCommandBuffer::drawIndexedIndirectCount(RHIBuffer *indirectBuffer, size_t offset, RHIBuffer *countBuffer, size_t countOffset, uint32_t maxDrawCount, uint32_t stride)
    {
        // TODO: Metal has no direct drawIndexedIndirectCount equivalent.
        // Needs either Indirect Command Buffers (real GPU-driven path, matches Vulkan semantics)
        // or a CPU readback of countBuffer each frame (reintroduces the sync stall particles avoided).
        // Decide when Metal backend actually needs GPU-driven rendering.
        throw std::runtime_error("drawIndexedIndirectCount not yet implemented on Metal backend");
    }

    void MetalCommandBuffer::emitBarriers(std::span<const ResolvedTextureBarrier> textures, std::span<const ResolvedBufferBarrier> buffers)
    {
        // TODO(card 5): heap/untracked resources need MTLFence + memoryBarrier
    }

    void MetalCommandBuffer::emitCopyBufferToTexture(RHIBuffer &src, RHITexture &dst, std::span<const BufferTextureCopy> regions)
    {
        endEncoders();
        MetalBuffer &mtlBuffer = static_cast<MetalBuffer &>(src);
        MetalTexture &mtlTexture = static_cast<MetalTexture &>(dst);
        MTL::BlitCommandEncoder *blitEncoder = commandBuffer->blitCommandEncoder();

        for (auto &r : regions)
        {

            const uint32_t bpt = getImageFormatSize(dst.format());
            const uint32_t rowLen = r.bufferRowLength ? r.bufferRowLength : r.imageExtent.width;
            const uint32_t rows = r.bufferImageHeight ? r.bufferImageHeight : r.imageExtent.height;

            const uint64_t bytesPerRow = uint64_t(rowLen) * bpt;
            const uint64_t bytesPerImage = bytesPerRow * rows;

            auto resolved = r.range.resolve(mtlTexture.mipLevels, mtlTexture.totalLayers);

            for (uint32_t i = 0; i < resolved.layerCount; ++i)
            {
                blitEncoder->copyFromBuffer(mtlBuffer.buffer, r.bufferOffset + i * bytesPerImage,
                                            bytesPerRow, bytesPerImage,
                                            MTL::Size(r.imageExtent.width, r.imageExtent.height, r.imageExtent.depth), mtlTexture.texture,
                                            resolved.baseLayer + i, resolved.baseMip,
                                            MTL::Origin(r.imageOffset.x, r.imageOffset.y, r.imageOffset.z));
            }
        }
        blitEncoder->endEncoding();
    }
    void MetalCommandBuffer::emitCopyTextureToBuffer(RHITexture &src, RHIBuffer &dst, std::span<const BufferTextureCopy> regions)
    {
        assert(false && "Not yet implemented");
    }

    RHIDescriptorSet *MetalCommandBuffer::allocateDescriptorSet(RHIDescriptorLayout *layout)
    {
        assert(false && "Not yet implemented on Metal");
        return nullptr;
    }
} // namespace nitro::rhi::metal
