#include "nitro-studio/application.h"
#include "nitro-studio/device-factory.h"
#include <random>
#include <string>
#include <ranges>
#include "nitro-studio/particle-presets.h"
#include "nitro-core/timers/scoped-timer.h"
#include "nitro-studio/constants.h"
#include <utility>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imnodes.h"
#include "nitro-studio/native-surface.h"
#include <stb_image.h>
#include "nitro-studio/passes/brush-ring-pass.h"
#include "nitro-studio/utils.h"
namespace nitro::studio
{

    static constexpr bool kOcclusionTestScene = false;
    static constexpr geometry::CameraBookmark kBenchmarkCamera{{-16.035f, -3.515f, 1.231f}, 1.3254f, -0.0628f, 24.600f};
    static constexpr glm::vec3 kLanterns[] = {
        {12.319f, 7.069f, 13.729f},
        {-2.831f, 7.132f, 16.071f},
        {-3.433f, 7.232f, 7.273f},
        {-15.420f, 6.882f, 3.364f},
        {-7.011f, 7.282f, -6.661f},
        {5.896f, 7.232f, -33.801f},
        {34.584f, 7.227f, 30.144f},
        {56.134f, 7.180f, 29.362f},
        {78.798f, 7.030f, 54.976f},
        {62.191f, 7.011f, 54.294f},
    };

    static void addRandomSpheres(uint32_t count, float areaSize, Scene &scene, renderer::GPUMeshHandle mesh, renderer::GPUMaterialHandle material)
    {
        std::mt19937 rng(50); // fixed seed
        std::uniform_real_distribution<float> pos(-areaSize, areaSize);

        for (uint32_t i = 0; i < count; i++)
        {

            auto transformation = geometry::MeshTransformation(glm::translate(glm::mat4(1.0f), glm::vec3(pos(rng), 10.0f, pos(rng))));

            scene.addMeshEntity(mesh, material, transformation, "Sphere");
        }
    }

    static GLFWwindow *createWindow(int width, int height, const char *title)
    {
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        GLFWwindow *window = glfwCreateWindow(width, height, title, nullptr, nullptr);
        if (!window)
            throw std::runtime_error("Failed to create window");
        return window;
    }

    static void addOcclusionTestScene(Scene &scene, renderer::GPUMeshHandle dense, renderer::GPUMeshHandle wall,
                                      renderer::GPUMaterialHandle material, uint32_t gridSize, float spacing, float radius)
    {
        scene.addMeshEntity(wall, material,
                            geometry::MeshTransformation(glm::translate(glm::mat4(1.0f), {0.0f, 8.0f, 0.0f})), "Wall");

        for (uint32_t ix = 0; ix < gridSize; ix++)
            for (uint32_t iz = 0; iz < gridSize; iz++)
            {
                float x = (ix - gridSize * 0.5f + 0.5f) * spacing;
                float z = -spacing - iz * spacing;
                scene.addMeshEntity(dense, material,
                                    geometry::MeshTransformation(glm::translate(glm::mat4(1.0f), {x, radius, z})), "Occludee");
            }
    }

    static void addLantern(IntentQueue &intents, glm::vec3 position, const renderer::GPUMeshHandle mesh, const renderer::GPUMaterialHandle material)
    {

        geometry::MeshTransformation transform;
        transform.setTranslation(position);
        transform.setScale(glm::vec3(0.2f));
        MeshInstance instance{
            .mesh = mesh,
            .material = material};

        PointLight light;
        light.radius = 8.0f;
        light.intensity = 30.0f;
        light.color = glm::vec4(1.0f, 0.6f, 0.2f, 1.0f);
        intents.post(CreateEntity{
            .name = "Lantern",
            .transform = transform,
            .mesh = instance,
            .light = light,
        });
    }

    static void addLanternLight(Scene &scene, EntityStore &store, glm::vec3 position)
    {
        auto handle = scene.addPointLightEntity(18.0f, 300.0f, glm::vec3(1.0f, 0.6f, 0.2f));
        if (auto *e = store.get(handle))
        {
            e->transformation.setTranslation(position);
            scene.updateEntity(handle);
        }
    }

    ImGuiContextOwner::ImGuiContextOwner()
    {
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
        ImNodes::CreateContext();
    }

    ImGuiContextOwner::~ImGuiContextOwner()
    {
        ImNodes::DestroyContext();

        ImGui::DestroyContext();
    }

    static constexpr bool kUseNewImGui = true;
    Application::Application()
        : m_window(createWindow(800, 600, "Nitro Studio")),
          m_backend(defaultBackend()),
          m_device(createDevice(m_backend, m_window.get())),
          m_renderer(*m_device.get(), std::string(SHADER_DIR), m_backend == Backend::Metal),
          m_assetManager(std::make_shared<assets::AssetManager>()),
          m_entityStore(std::make_shared<EntityStore>()),
          m_shaderLocator(std::string(SHADER_DIR), false),
          m_meshManager(std::make_shared<MeshManager>(m_entityStore)),
          m_lightManager(std::make_shared<LightManager>(m_entityStore)),
          m_renderAssets(*m_device.get(), m_renderer, *m_assetManager.get()),
          m_scene(m_renderAssets, m_meshManager, m_assetManager, m_entityStore, m_lightManager)

    {

        ImGui_ImplGlfw_InitForVulkan(m_window.get(), true);

        m_surface = m_device->createSurface(makeSurfaceDesc(m_window.get()));
        m_swapchain = m_device->createSwapchain(*m_surface);

        m_imguiRenderer.emplace(*m_device,
                                m_surface->getFormat(),
                                m_shaderLocator.vertex("imgui"),
                                m_shaderLocator.fragment("imgui"));
        if (!kUseNewImGui)
        {
            m_device->imguiInit(*m_surface);
        }
        m_view = m_renderer.createView({800, 600});
        m_viewportExtent = {800, 600};

        int w, h;

        glfwGetFramebufferSize(m_window.get(), &w, &h);
        m_swapchainExtent = {(uint32_t)w, (uint32_t)h};
        m_frameClock.time = glfwGetTime();

        auto sphereMesh = m_renderAssets.mesh(m_assetManager->registerMesh(std::make_unique<assets::Mesh>(geometry::MeshGenerator::createUVSphere(5, 10, 100))));

        auto material = std::make_unique<assets::Material>();
        material->parameters.roughness = 0.5f;
        material->parameters.metallic = 0.0f;

        assets::MaterialAssetHandle sphereMaterial = m_assetManager->registerMaterial(std::move(material), "Sphere Material");

        m_editorCamera.setFlipY(m_backend == Backend::Vulkan);
        m_editorCamera.setLens(60.0f, 0.1f, 1000.0f);

        m_rendererTimer = m_device->createTimer();

        if (!kOcclusionTestScene)
        {
            m_sponzaAABB = m_scene.loadGltfScene("./assets/gltf/Sponza/Sponza.gltf");
            // m_sponzaAABB = m_scene.loadGltfScene("./assets/gltf/Bistro-exterior/Bistro.gltf");

            auto sphere = geometry::MeshGenerator::createUVSphere(1.0f, 30, 50);
            auto sphereMaterial = std::make_unique<assets::Material>();
            sphereMaterial->parameters.roughness = 0.5f;
            sphereMaterial->parameters.metallic = 0.0f;
            sphereMaterial->parameters.albedo = glm::vec4(1.0f, 0.45f, 0.12f, 1.0f);
            sphereMaterial->parameters.emissive = glm::vec4(1.0f, 0.35f, 0.05f, 2.0f);

            assets::MaterialAssetHandle sphereAssetMaterial = m_assetManager->registerMaterial(std::move(sphereMaterial), "Cube Material");

            m_lanternMaterial = m_renderAssets.material(sphereAssetMaterial);
            m_lanternMesh = m_renderAssets.mesh(m_assetManager->registerMesh(std::make_unique<assets::Mesh>(sphere)));
        }
    }

    renderer::CameraData toCameraData(const geometry::OrbitalCamera &camera)
    {
        renderer::CameraData cameraData;

        cameraData.farPlane = camera.far();
        cameraData.nearPlane = camera.near();
        cameraData.invViewProj = camera.invViewProj();
        cameraData.proj = camera.proj();
        cameraData.view = camera.view();
        cameraData.viewProj = camera.viewProj();
        cameraData.position = camera.getEye();
        cameraData.aspect = float(camera.width()) / float(camera.height());
        cameraData.fovY = camera.fov();

        return cameraData;
    }
    Application::~Application()
    {
        m_device->waitIdle();
        m_device->destroyTimer(m_rendererTimer);
        ImGui_ImplGlfw_Shutdown();
    }

    void Application::run()
    {

        while (!glfwWindowShouldClose(m_window.get()))
        {
            glfwPollEvents();

            m_frameClock.tick(glfwGetTime());
            m_dispatcher.drain();
            ImGui_ImplGlfw_NewFrame();

            if (!kUseNewImGui)
            {
                m_device->beginImGuiFrame();
            };
            ImGui::NewFrame();
            handleCameraInput();
            handleResize();
            renderFrame();
        }
    }

    renderer::SceneSnapshot Application::flush()
    {

        auto snapshot = m_extractor.extract(m_scene, m_emitterManager);

        return snapshot;
    }

    void Application::handleCameraInput()
    {
        m_editorPrevCamera = m_editorCamera;
        const ImGuiIO &io = ImGui::GetIO();

        bool dragging = io.MouseDown[ImGuiMouseButton_Left] || io.MouseDown[ImGuiMouseButton_Right];
        if (m_viewport.hovered && (ImGui::IsMouseClicked(ImGuiMouseButton_Left) ||
                                   ImGui::IsMouseClicked(ImGuiMouseButton_Right)))
            m_cameraDragging = true;
        if (!dragging)
            m_cameraDragging = false;

        CameraInput input{};
        input.enabled = m_viewport.hovered || m_cameraDragging;
        input.mouseDelta = {io.MouseDelta.x, io.MouseDelta.y};
        input.orbit = m_cameraDragging && io.MouseDown[ImGuiMouseButton_Left];
        input.scroll = m_viewport.hovered ? io.MouseWheel : 0.0f;
        if (m_viewport.focused)
        {
            input.move.z = ImGui::IsKeyDown(ImGuiKey_W) - ImGui::IsKeyDown(ImGuiKey_S);
            input.move.x = ImGui::IsKeyDown(ImGuiKey_D) - ImGui::IsKeyDown(ImGuiKey_A);
            input.move.y = ImGui::IsKeyDown(ImGuiKey_E) - ImGui::IsKeyDown(ImGuiKey_Q);
        }
        m_cameraController.update(m_editorCamera, input, m_frameClock.dt);

        auto target = m_editorCamera.target();
        auto eye = m_editorCamera.getEye();
        auto forward = glm::normalize(target - eye);
        m_panelCtx.spawnPoint = eye + forward * 5.0f;
    }

    void Application::handleResize()
    {

        const auto wanted = m_viewport.extent;
        if (wanted != m_viewportExtent && wanted.width >= 8 && wanted.height >= 8)
        {

            m_renderer.resize(m_view, wanted);
            m_editorCamera.setViewPort(wanted.width, wanted.height);
            m_viewportExtent = wanted;
        }
        int w, h;
        glfwGetFramebufferSize(m_window.get(), &w, &h);

        Extent2D extent{uint32_t(w), uint32_t(h)};

        if (extent == m_swapchainExtent)
            return;

        updateSurfaceScale(m_window.get());
        m_swapchain->requestResize(extent.width, extent.height);
        m_swapchainExtent = extent;
    }

    void Application::renderFrame()
    {

        rhi::RHICommandBuffer *cmd = nullptr;

        {
            NITRO_SCOPED_TIMER("Begin Frame");
            cmd = m_device->beginFrame();
        }

        if (!cmd)
        {
            ImGui::EndFrame();
            glfwWaitEventsTimeout(0.1);
            return;
        }
        cmd->resetFrameStats();

        m_rendererTimer->beginFrame(cmd);

        const auto snapshot = flush();

        renderer::FrameParams frameInfo{
            .cmd = *cmd,
            .frameNumber = m_frameClock.frameNumber,
            .deltaTime = m_frameClock.dt,
            .simulationDeltaTime = m_frameClock.dt * m_timeScale,
            .time = m_frameClock.time,
            .timer = m_rendererTimer,
        };

        m_cpuFrameStats.push(m_frameClock.dt * 1000.0f);
        m_rendererTimer->begin(cmd, "frame-time");
        renderer::RenderRequest request{};

        request.camera = toCameraData(m_editorCamera);
        request.prevCamera = toCameraData(m_editorPrevCamera);
        request.pipelineSettings = m_viewSettings.pipeline;
        request.postSettings = m_viewSettings.post;
        request.lighting = m_viewSettings.lighting;

        renderer::SceneFrameResult sceneResult;
        {
            NITRO_SCOPED_TIMER("Prepare Frame");
            sceneResult = m_renderer.prepareFrame(snapshot, frameInfo);
        }
        renderer::RenderResult renderResult;

        {
            NITRO_SCOPED_TIMER("Render View");
            renderResult = m_renderer.render(m_view, request, frameInfo);
        }

        {
            NITRO_SCOPED_TIMER("ImGui Record");
            ImGui::DockSpaceOverViewport();

            m_viewport = m_viewportPanel.draw(rhi::imgui::toImTextureID(renderResult.output));
            m_hierarchyPanel.draw(m_panelCtx);
            m_inspectorPanel.draw(m_panelCtx);
            m_assetBrowserPanel.draw(m_panelCtx);
            m_emitterPanel.draw(m_panelCtx, m_timeScale, sceneResult.stats);
            ImGui::Begin("Camera");
            if (ImGui::Button("Copy camera"))
            {
                auto b = m_editorCamera.bookmark();
                const auto text = std::format("{{{{{:.3f}f, {:.3f}f, {:.3f}f}}, {:.4f}f, {:.4f}f, {:.3f}f}}",
                                              b.target.x, b.target.y, b.target.z, b.theta, b.phi, b.radius);
                ImGui::SetClipboardText(text.c_str());
                log::info(kLogCategory, "Camera copied to clipboard");
            }
            if (ImGui::Button("Benchmark camera"))
                m_editorCamera.apply(kBenchmarkCamera);
            ImGui::End();

            m_toolbarPanel.draw(m_intents, m_history.canUndo(), m_history.canRedo());
            m_settingPanel.draw(m_panelCtx);
            ImGui::Begin("Debug");
            ImGui::Text("Frame Timers");

            auto renderPassesTimes = m_rendererTimer->getAllResults();

            float cpuMs = m_cpuFrameStats.median();
            float gpuMs = std::max(m_rendererTimer->getResult("frame-time"), 0.0f);

            ImGui::Text("FPS: %.1f", cpuMs > 0.0f ? 1000.0f / cpuMs : 0.0f);
            ImGui::Text("Frame: %.2f ms (CPU)  |  GPU: %.2f ms", cpuMs, gpuMs);

            ImGui::Text("Render Passes");

            for (auto &entry : renderPassesTimes)
            {
                if (entry.name == "frame-time")
                    continue;

                ImGui::Text("%s : %.2f ms", std::string(entry.name).c_str(), entry.stats->median());
            }

            ImGui::SeparatorText("Culling Stats");
            if (renderResult.stats.cull)
            {
                const auto &s = *renderResult.stats.cull;
                ImGui::Text("Total Objects: %u", s.totalObjects);
                ImGui::Text("Frustum Culled: %u", s.frustumCulled);
                ImGui::Text("Occlusion Tested: %u", s.occlusionTested);
                ImGui::Text("Occlusion Culled: %u", s.hiZCulled);
                ImGui::Text("Draws Emitted: %u", s.drawsEmitted);
            }

            auto frameStats = cmd->getFrameStats();

            ImGui::Text("Barriers Calls: %u", frameStats.barrierCalls);
            ImGui::Text("Image Barriers: %u", frameStats.imageBarriers);
            ImGui::Text("Buffer Barriers: %u", frameStats.bufferBarriers);

            ImGui::SeparatorText("Point Lights");
            ImGui::DragFloat("Light Intensity", &m_lightSpawnSettings.intensity, 1.0f, 0.1f, 150.0f);
            ImGui::DragFloat("Light Radius", &m_lightSpawnSettings.radius, 0.05f, 0.5f, 15.0f);
            ImGui::DragInt("Light Count", &m_lightSpawnSettings.count, 1, 1, 4096);

            if (ImGui::Button("Spawn Light"))
            {

                SpawnLight spawnRequest;
                spawnRequest.bounds = m_sponzaAABB;
                spawnRequest.count = m_lightSpawnSettings.count;
                spawnRequest.radius = m_lightSpawnSettings.radius;
                spawnRequest.intensity = m_lightSpawnSettings.intensity;

                m_intents.post(spawnRequest);
            }

            if (ImGui::Button("Clear Light"))
            {
                m_intents.post(ClearLight{});
            }

            static float lanternHeight = 0.45f;
            ImGui::DragFloat("Lantern height", &lanternHeight, 0.05f, 0.0f, 10.0f);
            if (ImGui::Button("Place lantern at target"))
            {
                glm::vec3 p = m_editorCamera.target() + glm::vec3(0.0f, lanternHeight, 0.0f);
                log::info(kLogCategory, "{{{:.2f}f, {:.2f}f, {:.2f}f}}", p.x, p.y, p.z);
                addLantern(m_intents, p, m_lanternMesh, m_lanternMaterial);
            }

            ImGui::End();
            ImGui::Render();
        }

        auto *drawData = ImGui::GetDrawData();
        if (kUseNewImGui)
        {
            m_imguiRenderer->prepare(*cmd, *drawData);
        }

        m_rendererTimer->begin(cmd, "ImGui");
        auto *backbuffer = m_swapchain->getCurrentBackbuffer();

        cmd->discard(*backbuffer);
        rhi::TextureBarrier barrier;
        barrier.texture = backbuffer;
        barrier.to = rhi::ResourceState::RenderTarget;

        cmd->barrier({{barrier}});

        rhi::ColorAttachment colorAttachment;
        colorAttachment.clear = {0.0, 0.0f, 0.0f, 1.0f};
        colorAttachment.load = rhi::LoadOp::Clear;
        colorAttachment.store = rhi::StoreOp::Store;
        colorAttachment.texture = backbuffer;

        std::array colors{colorAttachment};

        rhi::RenderingDesc renderPassDesc;
        renderPassDesc.colors = colors;

        cmd->beginRendering(renderPassDesc);
        {
            NITRO_SCOPED_TIMER("Imgui Draw");
            if (!kUseNewImGui)
            {
                m_device->drawImGui(cmd);
            }
            else
            {
                m_imguiRenderer->draw(*cmd, *drawData);
            }
        }
        cmd->endRendering();
        barrier.to = rhi::ResourceState::Present;

        cmd->barrier({{barrier}});
        m_rendererTimer->end(cmd, "ImGui");
        m_rendererTimer->end(cmd, "frame-time");
        m_rendererTimer->endFrame();
        {
            NITRO_SCOPED_TIMER("Present");
            cmd->present();
        }

        {
            NITRO_SCOPED_TIMER("End Frame");
            m_device->endFrame(cmd);
        }
    }
} // namespace nitro::studio
