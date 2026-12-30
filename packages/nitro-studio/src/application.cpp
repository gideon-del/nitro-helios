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
    static const auto kEmitterPresets = emitterPresets();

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
        // scene.addMeshEntity(mesh, material, transform, "Lantern Mesh");

        // auto entityHandle = scene.addPointLightEntity(8.0f, 30.0f, glm::vec3(1.0f, 0.6f, 0.2f));

        // if (auto *entity = entityStore.get(entityHandle))
        // {
        //     entity->transformation.setTranslation(position);
        //     scene.updateEntity(entityHandle);
        // }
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
        m_device->imguiInit(*m_surface);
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
            m_device->beginImGuiFrame();
            ImGui::NewFrame();
            handleCameraInput();
            handleResize();
            renderFrame();
        }
    }

    renderer::SceneSnapshot Application::flush()
    {

        auto snapshot = m_extractor.extract(m_scene, m_emitters);

        snapshot.resetParticles = std::exchange(m_resetParticlesRequested, false);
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
    void Application::addEmitter(const renderer::ParticleEmitter &e, std::string name)
    {

        m_emitters.push_back(e);
        m_emitterNames.push_back(std::move(name));
        m_selectedEmitter = int(m_emitters.size()) - 1;
    }
    void Application::removeEmitter(int i)
    {
        m_emitters.erase(m_emitters.begin() + i);
        m_emitterNames.erase(m_emitterNames.begin() + i);
        m_selectedEmitter = std::min(m_selectedEmitter, int(m_emitters.size()) - 1);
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

        rhi::RHIRenderPassDesc rpDesc{};
        rpDesc.clearColor[0] = 0.0f;
        rpDesc.clearColor[1] = 1.0f;
        rpDesc.clearColor[2] = 1.0f;
        rpDesc.clearColor[3] = 1.0f;
        rpDesc.clearDepth = 1.0f;
        rpDesc.hasDepth = true;

        cmd->beginRenderPass(rpDesc);

        {
            NITRO_SCOPED_TIMER("ImGui Record");
            ImGui::DockSpaceOverViewport();

            m_viewport = m_viewportPanel.draw((ImTextureID)m_device->getImGuiTextureRef(renderResult.output));
            m_hierarchyPanel.draw(m_intents, m_scene);
            m_inspectorPanel.draw(m_intents, m_scene, m_renderAssets, *m_assetManager.get(), [this](rhi::RHITextureHandle handle) -> TexturePreview
                                  {
    auto *texture = handle.isValid() ? m_device->resolve(handle) : nullptr;
    if (!texture)
        return {};

    const auto size = texture->extent();
    return {(ImTextureID)m_device->getImGuiTextureRef(handle),
            float(size.width), float(size.height)}; });
            m_assetBrowserPanel.draw(m_intents, *m_assetManager.get(), m_renderAssets, [this](rhi::RHITextureHandle handle) -> TexturePreview
                                     {
    auto *texture = handle.isValid() ? m_device->resolve(handle) : nullptr;
    if (!texture)
        return {};

    const auto size = texture->extent();
    return {(ImTextureID)m_device->getImGuiTextureRef(handle),
            float(size.width), float(size.height)}; });

            ImGui::Begin("Emitter");
            ImGui::SliderFloat("Time scale", &m_timeScale, 0.0f, 2.0f);
            ImGui::SeparatorText("Particles");
            if (sceneResult.stats.particle)
            {
                const auto &s = *sceneResult.stats.particle;
                ImGui::Text("Alive: %u  Dead: %u  Sum: %u / %u", s.alive, s.dead, s.alive + s.dead, s.capacity);
                if (s.alive + s.dead != s.capacity)
                    ImGui::TextColored({1, 0.3f, 0.3f, 1}, "MISMATCH");
            }

            if (ImGui::Button("Reset particles"))
                m_resetParticlesRequested = true;

            for (int i = 0; i < int(m_emitters.size()); i++)
            {
                ImGui::PushID(i);
                char label[128];
                std::snprintf(label, sizeof(label), "%d · %s", i, m_emitterNames[i].c_str());
                if (ImGui::Selectable(label, m_selectedEmitter == i))
                    m_selectedEmitter = i;
                ImGui::PopID();
            }
            if (m_selectedEmitter >= 0)
            {
                if (ImGui::Button("Duplicate"))
                    addEmitter(m_emitters[m_selectedEmitter], m_emitterNames[m_selectedEmitter] + " copy");
                ImGui::SameLine();
                if (ImGui::Button("Remove"))
                    removeEmitter(m_selectedEmitter);
            }

            if (ImGui::BeginCombo("Preset", "Apply preset..."))
            {
                for (const auto &preset : kEmitterPresets)
                    if (ImGui::Selectable(preset.name))
                    {
                        auto e = preset.emitter;
                        e.position = m_editorCamera.target();
                        addEmitter(e, preset.name);
                    }
                ImGui::EndCombo();
            }
            if (!m_emitters.empty())
                if (ImGui::Button("Fire all bursts"))
                    for (auto &e : m_emitters)
                        if (e.type == renderer::EmitterType::Burst)
                            e.burstTrigger++;
            if (!m_emitters.empty() && m_selectedEmitter >= 0)
            {
                auto &e = m_emitters[m_selectedEmitter];

                char buf[64];
                std::snprintf(buf, sizeof(buf), "%s", m_emitterNames[m_selectedEmitter].c_str());
                if (ImGui::InputText("Name", buf, sizeof(buf)))
                    m_emitterNames[m_selectedEmitter] = buf;
                if (ImGui::Button("Place at camera target"))
                    e.position = m_editorCamera.target();
                ImGui::DragFloat3("Position", &e.position.x, 0.05f);
                ImGui::DragFloat3("Direction", &e.direction.x, 0.01f, -1.f, 1.f);
                ImGui::DragFloat3("Spawn extent", &e.spawnAreaExtent.x, 0.01f, 0.f, 50.f);

                ImGui::SeparatorText("Emission");

                int type = int(e.type);
                if (ImGui::Combo("Type", &type, "Continuous\0Burst\0"))
                    e.type = renderer::EmitterType(type);

                if (e.type == renderer::EmitterType::Burst)
                {
                    int count = int(e.burstCount);
                    if (ImGui::DragInt("Burst count", &count, 1, 0, 65536))
                        e.burstCount = uint32_t(count);
                    if (ImGui::Button("Fire"))
                        e.burstTrigger++;
                }
                else
                {
                    ImGui::DragFloat("Spawn rate", &e.spawnRate, 10.f, 0.f, 100000.f);
                }

                ImGui::DragFloat("Speed", &e.initialSpeed, 0.05f, 0.f, 100.f);
                ImGui::DragFloat("Speed variance", &e.speedVariance, 0.05f, 0.f, 100.f);
                ImGui::DragFloat("Spread (deg)", &e.spreadDegrees, 0.5f, 0.f, 180.f);
                ImGui::DragFloatRange2("Lifetime", &e.minLifetime, &e.maxLifetime, 0.05f, 0.05f, 30.f);

                ImGui::SeparatorText("Forces");
                ImGui::DragFloat3("Gravity", &e.gravity.x, 0.05f);
                ImGui::DragFloat3("Wind", &e.wind.x, 0.05f);
                ImGui::DragFloat("Velocity retention", &e.velocityRetention, 0.005f, 0.f, 1.f);
                ImGui::DragFloat("Sway Amplitude", &e.swayAmplitude, 0.005f, 0.f, 2.f);
                ImGui::DragFloat("Sway Frequency", &e.swayFrequency, 0.005f, 0.f, 3.f);

                ImGui::SeparatorText("Look");
                const auto hdr = ImGuiColorEditFlags_Float;
                ImGui::ColorEdit4("Start colour", &e.startColor.r, hdr);
                ImGui::ColorEdit4("End colour", &e.endColor.r, hdr);
                ImGui::DragFloat("Intensity", &e.intensity, 0.05f, 0.f, 20.f);
                ImGui::DragFloat("Soft distance", &e.softDistance, 0.005f, 0.f, 2.f);
                int renderMode = int(e.renderMode);
                if (ImGui::Combo("Render mode", &renderMode, "Billboard\0Velocity stretched\0"))
                    e.renderMode = renderer::ParticleRenderMode(renderMode);
                if (e.renderMode == renderer::ParticleRenderMode::VelocityStretched)
                    ImGui::DragFloat("Stretch factor", &e.stretchFactor, 0.002f, 0.f, 1.f);
                ImGui::DragFloat("Start size", &e.startSize, 0.005f, 0.f, 5.f);
                ImGui::DragFloat("End size", &e.endSize, 0.005f, 0.f, 5.f);
            }
            ImGui::End();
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
            m_settingPanel.draw(m_intents, m_viewSettings);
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

            if (ImGui::Button("Create material"))
            {
                m_intents.post(CreateMaterial{
                    .name = "Material",
                    .material = assets::Material{}});
            }
            ImGui::End();
            ImGui::Render();
        }
        {
            NITRO_SCOPED_TIMER("Imgui Draw");
            m_device->drawImGui(cmd);
        }
        cmd->endRenderPass();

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
