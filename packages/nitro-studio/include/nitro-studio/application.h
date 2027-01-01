#pragma once
#include "nitro-rhi/rhi-device.h"
#include "nitro-studio/scene/light-manager.h"
#include "nitro-studio/scene/mesh-manager.h"
#include "nitro-studio/scene/entity-store.h"
#include "nitro-studio/scene/scene.h"
#include "nitro-assets/manager.h"
#include "nitro-geometry/camera.h"
#include "nitro-geometry/aabb.h"
#include "nitro-core/types/size.h"
#include "nitro-studio/camera-controller.h"
#include "nitro-renderer/scene-renderer.h"
#include "nitro-renderer/particles/particle-type.h"
#include "nitro-studio/device-factory.h"
#include "nitro-studio/scene-extractor.h"
#include "nitro-studio/assets/render-assets.h"
#include "nitro-studio/shader-locator.h"
#include "nitro-studio/passes/brush-ring-pass.h"
#include "nitro-studio/intents/intent-dispatcher.h"
#include "nitro-studio/editor-context.h"
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <filesystem>
#include <array>
#include "nitro-studio/panels/toolbar-panel.h"
#include "nitro-studio/panels/settings-panel.h"
#include "nitro-studio/panels/viewport-panel.h"
#include "nitro-studio/panels/hierarchy-panel.h"
#include "nitro-studio/panels/inspector-panel.h"
#include "nitro-studio/panels/asset-browser-panel.h"
#include "nitro-studio/panels/emitter-panel.h"
#include "nitro-studio/panels/panel-context.h"
#include "nitro-studio/scene/emitter-manager.h"
#include "nitro-studio/utils.h"
#include "nitro-rhi-imgui/imgui-renderer.h"

namespace nitro::studio
{
    struct GlfwContext
    {
        GlfwContext()
        {
            if (!glfwInit())
                throw std::runtime_error("GLFW init failed");
        }
        ~GlfwContext() { glfwTerminate(); }
    };
    struct WindowDeleter
    {
        void operator()(GLFWwindow *w) const { glfwDestroyWindow(w); }
    };

    struct FrameClock
    {
        double time = 0.0;
        float dt = 0.0f;
        uint64_t frameNumber = 0;

        void tick(double now)
        {
            dt = static_cast<float>(std::min(now - time, 0.1));
            time = now;
            ++frameNumber;
        }
    };

    struct ImGuiContextOwner
    {
        ImGuiContextOwner();
        ~ImGuiContextOwner();
    };
    struct LightSpawnSettings
    {
        float radius = 2.0f;
        int32_t count = 10.0f;
        float intensity = 15.0f;
    };

    renderer::CameraData toCameraData(const geometry::OrbitalCamera &camera);
    class Application
    {

    public:
        Application();
        ~Application();

        void run();

        Application(const Application &) = delete;
        Application &operator=(const Application &) = delete;

    private:
        void handleInput();
        void handleResize();
        void renderFrame();
        renderer::SceneSnapshot flush();
        void handleCameraInput();

    private:
        GlfwContext m_glfw;
        std::unique_ptr<GLFWwindow, WindowDeleter> m_window;

        const Backend m_backend;
        ImGuiContextOwner m_imgui;
        std::shared_ptr<rhi::RHIDevice> m_device;

        renderer::SceneRenderer m_renderer;
        rhi::RHISurface *m_surface = nullptr;
        rhi::RHISwapchain *m_swapchain = nullptr;

        std::shared_ptr<assets::AssetManager> m_assetManager;
        std::shared_ptr<EntityStore> m_entityStore;

        ShaderLocator m_shaderLocator;

        std::optional<rhi::imgui::ImGuiRenderer> m_imguiRenderer;
        std::shared_ptr<MeshManager> m_meshManager;
        std::shared_ptr<LightManager> m_lightManager;
        EmitterManager m_emitterManager;
        RenderAssets m_renderAssets;
        Scene m_scene;

        EditorContext m_editorContext{.scene = m_scene, .renderAssets = m_renderAssets, .assetManager = *m_assetManager.get(), .emitterManager = m_emitterManager};
        IntentQueue m_intents;
        CommandHistory m_history{m_editorContext};
        ViewSettings m_viewSettings;
        IntentDispatcher m_dispatcher{m_editorContext, m_history, m_intents, m_viewSettings};

        SceneExtractor m_extractor;

        geometry::OrbitalCamera m_editorCamera;
        geometry::OrbitalCamera m_editorPrevCamera;

        CameraController m_cameraController;
        FrameClock m_frameClock;

        Extent2D m_swapchainExtent;
        frame::RenderViewHandle m_view;

        Extent2D m_viewportExtent;
        bool m_cameraDragging = false;

        rhi::RHITimer *m_rendererTimer = nullptr;

        LightSpawnSettings m_lightSpawnSettings;
        geometry::AABB m_sponzaAABB;
        renderer::GPUMeshHandle m_lanternMesh;
        renderer::GPUMaterialHandle m_lanternMaterial;

        float m_timeScale = 1.0f;
        rhi::TimerStats m_cpuFrameStats;
        PreviewFn m_previewFn = [this](rhi::RHITextureHandle handle) -> TexturePreview
        {
    auto *texture = handle.isValid() ? m_device->resolve(handle) : nullptr;
    if (!texture)
        return {};

    const auto size = texture->extent();
    return {(ImTextureID)m_device->getImGuiTextureRef(handle),
            float(size.width), float(size.height)}; };

        BrushRingParams m_brushRingParams;
        PanelContext m_panelCtx{
            .intents = m_intents,
            .scene = m_scene,
            .assetManager = *m_assetManager.get(),
            .renderAssets = m_renderAssets,
            .emitterManager = m_emitterManager,
            .settings = m_viewSettings,
            .previewFn = m_previewFn,
            .spawnPoint = glm::vec3{0.0f}

        };

        ToolbarPanel m_toolbarPanel;
        SettingsPanel m_settingPanel;
        ViewportPanel m_viewportPanel;
        HierarchyPanel m_hierarchyPanel;
        InspectorPanel m_inspectorPanel;
        AssetBrowserPanel m_assetBrowserPanel;
        EmitterPanel m_emitterPanel;
        ViewportState m_viewport;
    };
} // namespace nitro::studio
