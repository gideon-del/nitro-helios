#include "nitro-rhi-imgui/imgui-renderer.h"
#include <glm/glm.hpp>
namespace
{
    struct ImguiPushConstant
    {
        glm::vec2 translate{0.0f};
        glm::vec2 scale{0.0f};
    };
} // namespace

namespace nitro::rhi::imgui
{
    ImGuiRenderer::ImGuiRenderer(RHIDevice &device, TextureDesc::ImageFormat colorFormat, const ShaderDesc &vertex, const ShaderDesc &fragment)
        : m_device(device),
          m_colorFormat(colorFormat)
    {
        std::vector<RHIDescriptorBinding> bindings{
            {.type = RHIDescriptorBinding::Type::Sampler,
             .stage = RHIDescriptorBinding::ShaderStage::Fragment,
             .binding = 0}};

        m_descriptorLayout = m_device.create(bindings);
        rhi::PipelineDesc pipelineDesc;
        pipelineDesc.shaders.push_back(vertex);
        pipelineDesc.shaders.push_back(fragment);
        pipelineDesc.hasPushConstant = true;
        pipelineDesc.pushConstantSize = sizeof(ImguiPushConstant);

        RHIBlendDesc blendDesc;
        blendDesc.enabled = true;
        blendDesc.dstBlendFactor = rhi::RHIBlendDesc::BlendFactor::OneMinusSrcAlpha;
        blendDesc.srcBlendFactor = rhi::RHIBlendDesc::BlendFactor::One;

        pipelineDesc.colorAttachments.push_back({colorFormat, blendDesc});

        pipelineDesc.hasDepth = false;
        pipelineDesc.cullMode = PipelineDesc::CullMode::None;
        pipelineDesc.depthTest = CompareOp::None;
        pipelineDesc.depthWrite = false;
        pipelineDesc.layouts = {m_descriptorLayout};
        pipelineDesc.vertexLayout.stride = sizeof(ImDrawVert);
        pipelineDesc.vertexLayout.attributes = {
            {0, offsetof(ImDrawVert, pos), RHIVertexLayout::Attributes::Format::Float2},
            {1, offsetof(ImDrawVert, uv), RHIVertexLayout::Attributes::Format::Float2},
            {2, offsetof(ImDrawVert, col), RHIVertexLayout::Attributes::Format::UByte4Norm},
        };

        m_pipeline = m_device.create(pipelineDesc);

        auto &io = ImGui::GetIO();

        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures | ImGuiBackendFlags_RendererHasVtxOffset;
    }

    ImGuiRenderer::~ImGuiRenderer()
    {
        m_device.destroy(m_pipeline);
        m_device.destroy(m_descriptorLayout);

        for (ImTextureData *tex : ImGui::GetPlatformIO().Textures)
            if (tex->RefCount == 1)
                destroyTexture(tex);
    }

    void ImGuiRenderer::destroyTexture(ImTextureData *data)
    {
        auto handle = fromImTextureID(data->TexID);

        m_device.destroy(handle);
        data->SetStatus(ImTextureStatus_Destroyed);
        data->SetTexID(ImTextureID_Invalid);
    }

    void ImGuiRenderer::uploadRect(rhi::RHICommandBuffer &cmd, RHITextureHandle texture, ImTextureRect r, ImTextureData *tex)
    {

        const size_t rowBytes = r.w * tex->BytesPerPixel;

        auto upload = cmd.allocateUpload(rowBytes * r.h, UploadUsage::CopySrc);

        for (int y = 0; y < r.h; ++y)
            std::memcpy(static_cast<std::byte *>(upload.cpu) + y * rowBytes,
                        tex->GetPixelsAt(r.x, r.y + y),
                        rowBytes);

        TextureBarrier textureBarrier;

        textureBarrier.texture = m_device.resolve(texture);
        textureBarrier.to = ResourceState::CopyDst;

        cmd.barrier({{textureBarrier}});

        BufferTextureCopy region;
        region.bufferOffset = upload.offset;
        region.imageExtent = {r.w, r.h, 1};
        region.imageOffset = {r.x, r.y, 0};

        cmd.copyBufferToTexture(*upload.buffer, *m_device.resolve(texture), {{region}});

        textureBarrier.to = ResourceState::ShaderRead;
        cmd.barrier({{textureBarrier}});

        tex->SetStatus(ImTextureStatus_OK);
    }

    void ImGuiRenderer::updateTexture(rhi::RHICommandBuffer &cmd, ImTextureData *tex)
    {
        if (tex->Status == ImTextureStatus_WantCreate)
        {
            TextureDesc textureDesc;
            textureDesc.format = TextureDesc::ImageFormat::ColorRGBA8;
            textureDesc.mipmaps = 1;
            textureDesc.usage = TextureDesc::Usage::ShaderRead | TextureDesc::Usage::CopyDst;
            textureDesc.size = {uint32_t(tex->Width), uint32_t(tex->Height)};

            auto texture = m_device.create(textureDesc);

            ImTextureRect rect;
            rect.x = 0;
            rect.y = 0;
            rect.w = uint32_t(tex->Width);
            rect.h = uint32_t(tex->Height);

            uploadRect(cmd, texture, rect, tex);
            tex->SetTexID(toImTextureID(texture));
        }
        if (tex->Status == ImTextureStatus_WantUpdates)
        {
            const ImTextureRect r = tex->UpdateRect;
            auto texture = fromImTextureID(tex->TexID);
            uploadRect(cmd, texture, r, tex);
        }

        if (tex->Status == ImTextureStatus_WantDestroy && tex->UnusedFrames > 0)
        {
            destroyTexture(tex);
        }
    }

    void ImGuiRenderer::prepare(rhi::RHICommandBuffer &cmd, const ImDrawData &drawData)
    {
        if (drawData.Textures)
        {

            for (int i = 0; i < drawData.Textures->Size; i++)
            {
                updateTexture(cmd, drawData.Textures->Data[i]);
            }
        }
    }
    void ImGuiRenderer::draw(rhi::RHICommandBuffer &cmd, const ImDrawData &drawData)
    {

        const ImVec2 size = drawData.DisplaySize;
        const ImVec2 scale = drawData.FramebufferScale;

        const float fbWidth = size.x * scale.x;
        const float fbHeight = size.y * scale.y;
        if (drawData.TotalVtxCount == 0 || fbWidth <= 0 || fbHeight <= 0)
            return;

        auto vertexAllocation = cmd.allocateUpload(sizeof(ImDrawVert) * drawData.TotalVtxCount, UploadUsage::Vertex);
        auto indexAllocation = cmd.allocateUpload(sizeof(ImDrawIdx) * drawData.TotalIdxCount, UploadUsage::Index);

        size_t vertexOffset = 0;
        size_t indexOffset = 0;
        for (int i = 0; i < drawData.CmdListsCount; i++)
        {
            auto *drawList = drawData.CmdLists.Data[i];
            memcpy(static_cast<std::byte *>(vertexAllocation.cpu) + vertexOffset, drawList->VtxBuffer.Data, drawList->VtxBuffer.Size * sizeof(ImDrawVert));
            memcpy(static_cast<std::byte *>(indexAllocation.cpu) + indexOffset, drawList->IdxBuffer.Data, drawList->IdxBuffer.Size * sizeof(ImDrawIdx));

            vertexOffset += drawList->VtxBuffer.Size * sizeof(ImDrawVert);
            indexOffset += drawList->IdxBuffer.Size * sizeof(ImDrawIdx);
        }

        cmd.bindPipeline(m_device.resolve(m_pipeline));
        RHIViewport viewport;
        viewport.width = fbWidth;
        viewport.height = fbHeight;

        cmd.setViewPort(viewport);
        cmd.bindVertexBuffer(vertexAllocation.buffer, vertexAllocation.offset);
        cmd.bindIndexBuffer(indexAllocation.buffer, indexAllocation.offset, IndexType::UInt16);

        auto displayPos = drawData.DisplayPos;
        ImguiPushConstant pc;
        pc.scale = {2.0f / drawData.DisplaySize.x, 2.0f / drawData.DisplaySize.y};
        pc.translate = {-1.0f - displayPos.x * pc.scale.x, -1.0f - displayPos.y * pc.scale.y};

        cmd.setPushConstant(&pc, sizeof(ImguiPushConstant), 1);

        uint32_t globalIdx = 0;
        uint32_t globalVtx = 0;

        ImTextureID lastTexture = ImTextureID_Invalid;

        for (int i = 0; i < drawData.CmdListsCount; i++)
        {

            auto *drawList = drawData.CmdLists.Data[i];

            for (const ImDrawCmd &pcmd : drawList->CmdBuffer)
            {
                if (pcmd.ElemCount == 0 || pcmd.UserCallback)
                    continue;

                ImVec2 clipOffset{(pcmd.ClipRect.x - displayPos.x) * scale.x, (pcmd.ClipRect.y - displayPos.y) * scale.y};
                ImVec2 clipExtent{(pcmd.ClipRect.z - displayPos.x) * scale.x, (pcmd.ClipRect.w - displayPos.y) * scale.y};

                if (clipOffset.x < 0.0f)
                {
                    clipOffset.x = 0.0f;
                }
                if (clipOffset.y < 0.0f)
                {
                    clipOffset.y = 0.0f;
                }
                if (clipExtent.x > (float)fbWidth)
                {
                    clipExtent.x = (float)fbWidth;
                }
                if (clipExtent.y > (float)fbHeight)
                {
                    clipExtent.y = (float)fbHeight;
                }

                if (clipExtent.x <= clipOffset.x || clipExtent.y <= clipOffset.y)
                    continue;

                RHIScissor scissor;
                scissor.width = (uint32_t)(clipExtent.x - clipOffset.x);
                scissor.height = (uint32_t)(clipExtent.y - clipOffset.y);
                scissor.x = (int32_t)clipOffset.x;
                scissor.y = (int32_t)clipOffset.y;

                cmd.setScissor(scissor);

                if (lastTexture != pcmd.GetTexID())
                {
                    lastTexture = pcmd.GetTexID();
                    auto handle = fromImTextureID(lastTexture);
                    auto *set = cmd.allocateDescriptorSet(m_device.resolve(m_descriptorLayout));

                    rhi::TextureBinding binding;
                    binding.texture = m_device.resolve(handle);
                    binding.sampler = m_device.defaultSamplers().linearClamp;

                    set->writeTexture(binding, 0, ImageLayout::ShaderReadOnly);
                    set->commit();

                    cmd.bindDescriptorSet(set, 0);
                }

                cmd.drawIndexed(pcmd.ElemCount, 1, pcmd.IdxOffset + globalIdx, pcmd.VtxOffset + globalVtx);
            }

            globalIdx += drawList->IdxBuffer.Size;
            globalVtx += drawList->VtxBuffer.Size;
        }
    }
} // namespace nitro::rhi::imgui
