#include <nitro-rhi-backends/metal/metal-device.h>
#include <nitro-rhi-backends/metal/metal-command-buffer.h>
#include <nitro-rhi-backends/metal/metal-swapchain.h>
#include <nitro-rhi-backends/metal/metal-pipeline.h>
#include <nitro-rhi-backends/metal/metal-buffer.h>
#include <nitro-rhi-backends/metal/metal-texture.h>
#include <nitro-rhi-backends/metal/metal-descriptor-layout.h>
#include <nitro-rhi-backends/metal/metal-descriptor-set.h>
#include <nitro-rhi-backends/metal/metal-render-pass.h>
#include <nitro-rhi-backends/metal/metal-descriptor-layout.h>
#include <nitro-rhi-backends/metal/metal-timer.h>
#include <nitro-rhi-backends/metal/metal-compute-pipeline.h>
#include <nitro-rhi-backends/metal/metal-heap.h>
#include <imgui_impl_glfw.h>
#ifndef IMGUI_IMPL_METAL_CPP
#define IMGUI_IMPL_METAL_CPP
#endif
#include <imgui_impl_metal.h>
#include <imnodes.h>
#include <GLFW/glfw3.h>
#include "ImGuizmo.h"
namespace nitro::rhi::metal
{
    MetalDevice::MetalDevice(void *window) : m_window(window)
    {
        device = MTL::CreateSystemDefaultDevice();
        commandQueue = device->newCommandQueue();

        m_deviceLimits.minUniformBufferOffsetAlignment = 256;
        m_deviceLimits.minStorageBufferOffsetAlignment = 256;
        m_deviceLimits.maxUniformBufferRange = 64 * 1024;
        m_deviceLimits.maxStorageBufferRange = 128 * 1024 * 1024;
        m_deviceLimits.maxPushConstantSize = 4096;
        m_frameEvent = device->newSharedEvent();

        m_uploadAllocator = std::make_unique<FrameUploadAllocator>(*this);
        m_defaultSamplers.anisotropicRepeat = create(RHISamplerDesc::AnisotropicRepeat());
        m_defaultSamplers.linearClamp = create(RHISamplerDesc::LinearClamp());
        m_defaultSamplers.linearRepeat = create(RHISamplerDesc::LinearRepeat());
        m_defaultSamplers.nearestClamp = create(RHISamplerDesc::NearestClamp());
        m_defaultSamplers.nearestRepeat = create(RHISamplerDesc::NearestRepeat());
        m_defaultSamplers.shadow = create(RHISamplerDesc::Shadow());

        float main_scale = ImGui_ImplGlfw_GetContentScaleForMonitor(glfwGetPrimaryMonitor());
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO &io = ImGui::GetIO();
        (void)io;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

        ImGui::StyleColorsDark();

        ImGuiStyle &style = ImGui::GetStyle();
        style.ScaleAllSizes(main_scale);
        style.FontScaleDpi = main_scale;

        GLFWwindow *glfwWindow = reinterpret_cast<GLFWwindow *>(window);
        ImGui_ImplGlfw_InitForOther(glfwWindow, true);
        ImGui_ImplMetal_Init(device);
        ImNodes::CreateContext();
    }
    MetalDevice::~MetalDevice()
    {
        waitIdle();

        m_textures.clear();

        m_uploadAllocator.reset();
        m_buffers.clear();

        m_heaps.clear();

        m_computePipelines.clear();
        m_pipelines.clear();
        m_descriptorSets.clear();
        m_descriptorLayouts.clear();

        ImNodes::DestroyContext();
        ImGui_ImplMetal_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();

        commandQueue->release();
        m_frameEvent->release();

        device->release();
    }

    RHIBufferHandle MetalDevice::create(const BufferDesc &desc)
    {
        assert(desc.size > 0 && "BufferDesc::size must be set (graph buffers get it from ResourceSize)");
        auto handle = m_buffers.add(std::make_unique<MetalBuffer>(this, desc));
        auto buffer = m_buffers.get(handle);

        assignHandle(*buffer, handle);

        return handle;
    }
    RHIBuffer *MetalDevice::resolve(const RHIBufferHandle &handle)
    {
        return m_buffers.get(handle);
    }

    RHITextureHandle MetalDevice::create(const TextureDesc &desc)
    {
        assert(desc.size.width > 0 && desc.size.height > 0);
        auto handle = m_textures.add(std::make_unique<MetalTexture>(this, desc));
        auto texture = m_textures.get(handle);

        assignHandle(*texture, handle);

        return handle;
    }

    RHITexture *MetalDevice::resolve(const RHITextureHandle &handle)
    {
        return m_textures.get(handle);
    }

    RHIDescriptorLayoutHandle MetalDevice::create(std::span<const RHIDescriptorBinding> bindings)
    {
        auto handle = m_descriptorLayouts.add(std::make_unique<MetalDescriptorLayout>(this, bindings));
        auto layout = m_descriptorLayouts.get(handle);

        assignHandle(*layout, handle);
        return handle;
    }

    RHIDescriptorLayout *MetalDevice::resolve(const RHIDescriptorLayoutHandle &handle)
    {
        return m_descriptorLayouts.get(handle);
    }

    void MetalDevice::destroy(const RHIDescriptorLayoutHandle &handle)
    {
        m_descriptorLayouts.retire(handle, retireAt());
    }
    DescriptorSetHandle MetalDevice::create(const RHIDescriptorLayoutHandle &layoutHandle)
    {
        auto *metalLayout = m_descriptorLayouts.get(layoutHandle);

        assert(metalLayout && "Stale or Invalid handle");

        auto handle = m_descriptorSets.add(std::make_unique<MetalDescriptorSet>(this, metalLayout));

        assignHandle(*resolve(handle), handle);

        return handle;
    }
    RHIDescriptorSet *MetalDevice::resolve(const DescriptorSetHandle &handle)
    {
        return m_descriptorSets.get(handle);
    }

    void MetalDevice::destroy(const DescriptorSetHandle &handle)
    {
        m_descriptorSets.retire(handle, retireAt());
    }

    RHIRenderPass *MetalDevice::createRenderPass(const RenderPassDesc &desc)
    {
        return new MetalRenderPass(this, desc);
    };
    void MetalDevice::destroyRenderPass(RHIRenderPass *renderPass)
    {
        delete renderPass;
    }

    PipelineHandle MetalDevice::create(const PipelineDesc &desc)
    {
        auto handle = m_pipelines.add(std::make_unique<MetalPipeline>(this, desc));
        assignHandle(*resolve(handle), handle);
        return handle;
    }

    RHIPipeline *MetalDevice::resolve(const PipelineHandle &handle)
    {
        return m_pipelines.get(handle);
    }

    void MetalDevice::destroy(const PipelineHandle &handle)
    {

        m_pipelines.retire(handle, retireAt());
    }

    ComputePipelineHandle MetalDevice::create(const ComputePipelineDesc &desc)
    {
        auto handle = m_computePipelines.add(std::make_unique<MetalComputePipeline>(this, desc));
        assignHandle(*resolve(handle), handle);
        return handle;
    }

    RHIComputePipeline *MetalDevice::resolve(const ComputePipelineHandle &handle)
    {
        return m_computePipelines.get(handle);
    }

    void MetalDevice::destroy(const ComputePipelineHandle &handle)
    {

        m_computePipelines.retire(handle, retireAt());
    }

    RHITimer *MetalDevice::createTimer()
    {
        return new MetalTimer(this);
    }
    void MetalDevice::destroyTimer(RHITimer *timer)
    {
        if (!timer)
            return;
        delete timer;
    }
    void MetalDevice::destroy(const RHIBufferHandle &handle)
    {
        m_buffers.retire(handle, retireAt());
    }

    void MetalDevice::destroy(const RHITextureHandle &handle)
    {
        m_textures.retire(handle, retireAt());
    }

    RHISwapchain *MetalDevice::createSwapchain(RHISurface *surface)
    {
        MetalSwapchain *swapchain = new MetalSwapchain(this, m_window);

        m_swapchain = swapchain;

        return swapchain;
    }
    RHICommandBuffer *MetalDevice::beginFrame()
    {
        waitForFrame();
        if (!m_swapchain)
        {
            throw std::runtime_error("Metal Swapchain not found");
        }
        if (m_swapchain->currentDrawable)
        {
            m_swapchain->currentDrawable->release();
        }
        m_swapchain->currentDrawable = m_swapchain->layer->nextDrawable();

        collectGarbage();
        m_uploadAllocator->reset(m_frameNumber % kMaxFramesInFlight);

        m_currentCommandBuffer = new MetalCommandBuffer(this, m_swapchain);

        bindAllocator(*m_currentCommandBuffer);
        return m_currentCommandBuffer;
    }

    void MetalDevice::collectGarbage()
    {

        auto completed = getFrameCompleted();

        m_textures.collect(completed);
        m_buffers.collect(completed);
        m_heaps.collect(completed);
        m_computePipelines.collect(completed);
        m_pipelines.collect(completed);
        m_descriptorSets.collect(completed);
        m_descriptorLayouts.collect(completed);
    }
    RHICommandBuffer *MetalDevice::createCommandBuffer()
    {

        m_currentCommandBuffer = new MetalCommandBuffer(this);
        return m_currentCommandBuffer;
    }

    RHISamplerHandle MetalDevice::create(const RHISamplerDesc &desc)
    {
        return RHISamplerHandle{};
    };
    void MetalDevice::destroy(const RHISamplerHandle &handle)
    {
    }
    void MetalDevice::endFrame(RHICommandBuffer *cmd)
    {
        MetalCommandBuffer *metalCmd = reinterpret_cast<MetalCommandBuffer *>(cmd);
        metalCmd->commandBuffer->encodeSignalEvent(m_frameEvent, m_frameNumber + 1);
        metalCmd->commandBuffer->commit();

        m_frameNumber++;
        delete cmd;
    }
    void MetalDevice::endCommandBuffer(RHICommandBuffer *cmd)
    {
        MetalCommandBuffer *metalCmd = reinterpret_cast<MetalCommandBuffer *>(cmd);
        metalCmd->endEncoders();
        metalCmd->commandBuffer->commit();
        metalCmd->commandBuffer->waitUntilCompleted();
        delete cmd;
    }
    void MetalDevice::waitIdle()
    {
        m_frameEvent->waitUntilSignaledValue(m_frameNumber, UINT64_MAX);
    };

    uint32_t MetalDevice::getCurrentFrameIndex() const
    {
        return m_frameNumber % kMaxFramesInFlight;
    }
    void MetalDevice::beginImGuiFrame()
    {
        if (!m_currentCommandBuffer)
        {
            throw std::runtime_error("Must begin frame first befor imgui frame");
        }
        if (!m_currentCommandBuffer->rpd)
        {
            throw std::runtime_error("Must call in main render pass");
        }
        ImGui_ImplMetal_NewFrame(m_currentCommandBuffer->rpd);
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        ImGuizmo::BeginFrame();
    }
    void MetalDevice::endImGuiFrame()
    {
        ImGui::Render();
    }
    void MetalDevice::drawImGui(RHICommandBuffer *cmd)
    {
        MetalCommandBuffer *metalCmd = reinterpret_cast<MetalCommandBuffer *>(cmd);

        ImGui_ImplMetal_RenderDrawData(ImGui::GetDrawData(), metalCmd->commandBuffer, metalCmd->encoder);
    }

    void *MetalDevice::getImGuiTextureRef(RHITextureHandle handle)
    {
        auto *mtlTex = m_textures.get(handle);

        assert(mtlTex && "Stale or Invalid Texture Handle");
        return (void *)mtlTex->texture;
    }

    MemoryRequirements MetalDevice::textureMemoryRequirements(const TextureDesc &desc)
    {
        MTL::TextureDescriptor *textureDesc = makeMTLTextureDescriptor(desc);
        MTL::SizeAndAlign sizeAndAlign = device->heapTextureSizeAndAlign(textureDesc);

        size_t size = sizeAndAlign.size;
        size_t alignment = sizeAndAlign.align;

        textureDesc->release();

        return MemoryRequirements{
            size,
            alignment, 0};
    }

    RHIHeapHandle MetalDevice::create(const HeapDesc &desc)
    {
        MTL::HeapDescriptor *heapDesc = MTL::HeapDescriptor::alloc()->init();
        heapDesc->setSize(desc.sizeBytes);
        heapDesc->setStorageMode(MTL::StorageModePrivate);

        auto handle = m_heaps.add(std::make_unique<MetalHeap>());
        auto heap = m_heaps.get(handle);

        assignHandle(*heap, handle);
        heap->heap = device->newHeap(heapDesc);
        heapDesc->release();
        return handle;
    }
    RHIHeap *MetalDevice::resolve(const RHIHeapHandle &handle)
    {
        return m_heaps.get(handle);
    }

    void MetalDevice::destroy(const RHIHeapHandle &handle)
    {
        m_heaps.retire(handle, retireAt());
    }

    RHITextureHandle MetalDevice::createTextureFromHeap(const RHIHeapHandle &heapHandle, const TextureDesc &desc, size_t offset)
    {
        auto mtlHeap = m_heaps.get(heapHandle);
        assert(mtlHeap && "Heap not found");

        MTL::TextureDescriptor *textureDesc = makeMTLTextureDescriptor(desc); // your shared desc-building function
        MTL::Texture *texture = mtlHeap->heap->newTexture(textureDesc, offset);
        auto handle = m_textures.add(std::make_unique<MetalTexture>(this, texture, desc));
        auto mtlTexture = m_textures.get(handle);

        assignHandle(*mtlTexture, handle);
        textureDesc->release();

        return handle;
    }

} // namespace nitro::rhi::metal
