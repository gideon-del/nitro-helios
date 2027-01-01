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
    }

    ImGuiRenderer::~ImGuiRenderer()
    {
        m_device.destroy(m_pipeline);
        m_device.destroy(m_descriptorLayout);
    }

    void ImGuiRenderer::render(rhi::RHICommandBuffer &cmd, const ImDrawData &drawData)
    {
    }
} // namespace nitro::rhi::imgui
