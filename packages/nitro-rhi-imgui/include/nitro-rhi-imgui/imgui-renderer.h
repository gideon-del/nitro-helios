#pragma once
#include "nitro-rhi/rhi-device.h"
#include "imgui.h"

namespace nitro::rhi::imgui
{
    inline ImTextureID toImTextureID(RHITextureHandle handle)
    {
        if (!handle.isValid())
            return 0;

        return (uint64_t(handle.generation) << 32) | (uint64_t(handle.index) + 1);
    };

    inline RHITextureHandle fromImTextureID(ImTextureID id)
    {
        if (id == 0)
            return {};
        RHITextureHandle handle;
        handle.index = uint32_t(id & 0xFFFFFFFF) - 1;
        handle.generation = uint32_t(id >> 32);
        return handle;
    }

    class ImGuiRenderer
    {
    public:
        ImGuiRenderer(RHIDevice &device, TextureDesc::ImageFormat colorFormat, const ShaderDesc &vertex, const ShaderDesc &fragment);
        ~ImGuiRenderer();
        ImGuiRenderer(const ImGuiRenderer &) = delete;
        ImGuiRenderer &operator=(const ImGuiRenderer &) = delete;
        void prepare(rhi::RHICommandBuffer &cmd, const ImDrawData &drawData);
        void draw(rhi::RHICommandBuffer &cmd, const ImDrawData &drawData);

    private:
        void updateTexture(rhi::RHICommandBuffer &cmd, ImTextureData *data);
        void destroyTexture(ImTextureData *data);

        void uploadRect(rhi::RHICommandBuffer &cmd, RHITextureHandle texture, ImTextureRect rect, ImTextureData *tex);
        RHIDevice &m_device;
        TextureDesc::ImageFormat m_colorFormat;
        PipelineHandle m_pipeline;
        RHIDescriptorLayoutHandle m_descriptorLayout;
    };
} // namespace nitro::rhi::imgui
