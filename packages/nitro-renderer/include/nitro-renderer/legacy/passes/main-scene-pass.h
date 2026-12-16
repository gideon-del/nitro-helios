#pragma once
#include <nitro-rhi/rhi.h>
#include <nitro-renderer/panels.h>
#include <nitro-renderer/settings.h>
#include <nitro-renderer/legacy/render-graph.h>
#include <nitro-renderer/legacy/per-frame.h>
#include <nitro-renderer/legacy/single-texture-pass-resource.h>
#include <nitro-renderer/scene/particle-emitter-system.h>
#include "ImGuizmo.h"

namespace nitro::renderer
{
    class MainScenePass
    {
    public:
        MainScenePass(std::shared_ptr<rhi::RHIDevice> device,
                      std::shared_ptr<rhi::RHISwapchain> swapchain,
                      std::string shaderDir,
                      bool isMetal);
        ~MainScenePass();

        void execute(rhi::RHICommandBuffer *cmd, rhi::RHIRenderPassDesc &desc, RendererSettings &settings, rhi::RHITexture *inputTexture, RenderGraph &renderGraph, ParticleEmitterSystem &system, rhi::RHIBuffer *emitterBuffer, const RenderContext &ctx);

    private:
        ShadowPanel m_shadowPanel;
        LightPanel m_lightPanel;
        RendererPanel m_rendererPanel;
        StatPanel m_statsPanel;
        ToneMapPanel m_tonemapPanel;
        BloomPanel m_bloomPanel;
        ColorGradingPanel m_colorGradePanel;
        SSAOPanel m_ssaoPanel;
        EmitterPanel m_emitterPanel;
        InspectorPanel m_inspectorPanel;
        HierarchyPanel m_heirarchyPanel;
        std::shared_ptr<rhi::RHIDevice> m_device;
        std::shared_ptr<rhi::RHISwapchain> m_swapchain;
        rhi::RHIPipeline *m_pipeline;
        rhi::RHIDescriptorLayoutHandle m_descriptorLayout;
        PerFrame<SingleInputPassResource> m_resources;
        ImGuizmo::OPERATION m_gizmoOp = ImGuizmo::OPERATION::TRANSLATE;
        ImGuizmo::MODE m_gizmoMode = ImGuizmo::MODE::LOCAL;

        bool m_wasUsingGizmo;
        geometry::MeshTransformation m_dragStartTransform;
    };
} // namespace nitro::renderer
