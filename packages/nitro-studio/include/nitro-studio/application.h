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
        void scanEnvironments();

        void bakeEnvironment(const std::filesystem::path &path);

        void addEmitter(const renderer::ParticleEmitter &emitter, std::string name);
        void removeEmitter(int index);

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

        std::shared_ptr<MeshManager> m_meshManager;
        std::shared_ptr<LightManager> m_lightManager;
        RenderAssets m_renderAssets;
        Scene m_scene;

        EditorContext m_editorContext{.scene = m_scene, .renderAssets = m_renderAssets};
        IntentQueue m_intents;
        CommandHistory m_history{m_editorContext};
        IntentDispatcher m_dispatcher{m_editorContext, m_history, m_intents};

        renderer::ViewLighting m_lighting;

        SceneExtractor m_extractor;

        geometry::OrbitalCamera m_editorCamera;
        geometry::OrbitalCamera m_editorPrevCamera;

        CameraController m_cameraController;
        FrameClock m_frameClock;

        Extent2D m_swapchainExtent;
        frame::RenderViewHandle m_view;

        std::optional<Extent2D> m_pendingViewResize = std::nullopt;
        Extent2D m_viewportExtent;
        renderer::PipelineSettings m_pipelineSettings{};
        renderer::PostSettings m_postSettings;

        bool m_viewportHovered = false;
        bool m_viewportFocused = false;
        bool m_cameraDragging = false;

        renderer::DirectionalLight m_sun{
            .direction = glm::normalize(glm::vec3(-0.3f, -1.0f, -0.5f)),
            .color = glm::vec3(1.0f),
            .intensity = 3.0f,
        };

        std::vector<std::filesystem::path> m_hdrFiles;
        int m_selectedHdr = 0;

        bool m_pendingEnvironment = false;

        rhi::RHITimer *m_rendererTimer = nullptr;

        LightSpawnSettings m_lightSpawnSettings;
        geometry::AABB m_sponzaAABB;
        renderer::GPUMeshHandle m_lanternMesh;
        renderer::GPUMaterialHandle m_lanternMaterial;

        // Presets

        renderer::PostSettings::ColorGrading m_neutral;
        renderer::PostSettings::ColorGrading m_warm;
        renderer::PostSettings::ColorGrading m_cold;

        bool m_resetParticlesRequested = false;
        std::vector<renderer::ParticleEmitter> m_emitters;
        std::vector<std::string> m_emitterNames;

        int m_selectedEmitter = -1;
        float m_timeScale = 1.0f;
        rhi::TimerStats m_cpuFrameStats;

        BrushRingParams m_brushRingParams;

        ToolbarPanel m_toolbarPanel;

        ImVec2 m_viewportOrigin;
    };
} // namespace nitro::studio
