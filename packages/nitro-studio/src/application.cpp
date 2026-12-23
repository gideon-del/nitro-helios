#include "nitro-studio/application.h"
#include "nitro-studio/device-factory.h"
#include <random>
#include "nitro-renderer/render-pipeline/deferred-pipeline.h"
#include <string>
#include <ranges>
#include "nitro-renderer/utils.h"
#include "nitro-renderer/scene-request.h"
#include "nitro-studio/particle-presets.h"
#include "nitro-core/timers/scoped-timer.h"
#include "nitro-studio/constants.h"
#include <utility>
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
    static void addRandomSpheres(uint32_t count, float areaSize, renderer::Scene &scene, renderer::GPUMeshHandle mesh, renderer::GPUMaterialHandle material)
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

    static glm::vec3 hsvToRgb(float h, float s, float v)
    {
        glm::vec3 k = glm::vec3(0.0f, 4.0f, 2.0f);
        glm::vec3 p = glm::abs(glm::mod(h * 6.0f + k, 6.0f) - 3.0f);
        glm::vec3 rgb = glm::clamp(p - 1.0f, 0.0f, 1.0f);
        return v * glm::mix(glm::vec3(1.0f), rgb, s);
    }

    static void addOcclusionTestScene(renderer::Scene &scene, renderer::GPUMeshHandle dense, renderer::GPUMeshHandle wall,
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

    static void addLantern(renderer::Scene &scene, renderer::EntityStore &entityStore, glm::vec3 position, const renderer::GPUMeshHandle mesh, const renderer::GPUMaterialHandle material)
    {

        geometry::MeshTransformation transform;
        transform.setTranslation(position);
        transform.setScale(glm::vec3(0.2f));

        scene.addMeshEntity(mesh, material, transform, "Lantern Mesh");

        auto entityHandle = scene.addPointLightEntity(8.0f, 30.0f, glm::vec3(1.0f, 0.6f, 0.2f));

        if (auto *entity = entityStore.get(entityHandle))
        {
            entity->transformation.setTranslation(position);
            scene.updateEntity(entityHandle);
        }
    }

    static void addLanternLight(renderer::Scene &scene, renderer::EntityStore &store, glm::vec3 position)
    {
        auto handle = scene.addPointLightEntity(18.0f, 300.0f, glm::vec3(1.0f, 0.6f, 0.2f));
        if (auto *e = store.get(handle))
        {
            e->transformation.setTranslation(position);
            scene.updateEntity(handle);
        }
    }

    Application::Application()
        : m_window(createWindow(800, 600, "Nitro Studio")),
          m_backend(defaultBackend()),
          m_device(createDevice(m_backend, m_window.get())),
          m_renderer(*m_device.get(), std::string(SHADER_DIR), m_backend == Backend::Metal),
          m_swapchain(m_device->createSwapchain(nullptr)),
          m_assetManager(std::make_shared<assets::AssetManager>()),
          m_entityStore(std::make_shared<renderer::EntityStore>()),
          m_gpuResourceCache(std::make_shared<renderer::GPUResourceCache>(m_device)),
          m_meshManager(std::make_shared<renderer::MeshManager>(m_device, m_assetManager, m_entityStore)),
          m_materialManager(std::make_shared<renderer::MaterialManager>(m_device, m_assetManager, m_gpuResourceCache)),
          m_lightManager(std::make_shared<renderer::LightManager>(m_device, m_entityStore)),
          m_scene(m_device, m_meshManager, m_materialManager, m_assetManager, m_entityStore, m_lightManager)

    {

        m_view = m_renderer.createView({800, 600}, std::make_unique<renderer::DeferredPipeline>());
        m_viewportExtent = {800, 600};
        int w, h;
        glfwGetFramebufferSize(m_window.get(), &w, &h);

        m_swapchainExtent = {(uint32_t)w, (uint32_t)h};
        m_frameClock.time = glfwGetTime();

        auto sphereMesh = m_meshManager->addMesh(geometry::MeshGenerator::createUVSphere(5, 10, 100));

        auto material = std::make_unique<assets::Material>();
        material->parameters.roughness = 0.5f;
        material->parameters.metallic = 0.0f;

        assets::MaterialAssetHandle sphereMaterial = m_assetManager->registerMaterial(std::move(material), "Sphere Material");

        if constexpr (kOcclusionTestScene)
        {
            auto wallMesh = m_meshManager->addMesh(geometry::MeshGenerator::createWallMesh(90.0f, 16.0f, 1.0f));
            auto denseMesh = m_meshManager->addMesh(geometry::MeshGenerator::createUVSphere(2, 128, 128));
            auto material = m_materialManager->addMaterial(sphereMaterial);
            addOcclusionTestScene(m_scene, denseMesh, wallMesh, material, 16, 6.0f, 2.0f);
        }
        else
        {
            // addRandomSpheres(100, 400, m_scene, sphereMesh, m_materialManager->addMaterial(sphereMaterial));
        }
        m_meshManager->buildMegaBuffers();
        m_materialManager->buildMegaMaterialBuffer();
        m_scene.buildSceneInstanceId();
        m_editorCamera.setFlipY(m_backend == Backend::Vulkan);
        m_editorCamera.setLens(60.0f, 0.1f, 1000.0f);

        scanEnvironments();

        m_rendererTimer = m_device->createTimer();

        if (!m_hdrFiles.empty())
        {
            bakeEnvironment(m_hdrFiles[m_selectedHdr]);
        }
        if (!kOcclusionTestScene)
        {
            m_sponzaAABB = m_scene.loadGltfScene("./assets/gltf/Sponza/Sponza.gltf", m_device);
            // m_sponzaAABB = m_scene.loadGltfScene("./assets/gltf/Bistro-exterior/Bistro.gltf", m_device);

            auto sphere = geometry::MeshGenerator::createUVSphere(1.0f, 30, 50);
            auto sphereMaterial = std::make_unique<assets::Material>();
            sphereMaterial->parameters.roughness = 0.5f;
            sphereMaterial->parameters.metallic = 0.0f;
            sphereMaterial->parameters.albedo = glm::vec4(1.0f, 0.45f, 0.12f, 1.0f);
            sphereMaterial->parameters.emissive = glm::vec4(1.0f, 0.35f, 0.05f, 2.0f);

            assets::MaterialAssetHandle sphereAssetMaterial = m_assetManager->registerMaterial(std::move(sphereMaterial), "Cube Material");

            m_lanternMaterial = m_materialManager->addMaterial(sphereAssetMaterial);
            m_lanternMesh = m_meshManager->addMesh(sphere);

            // renderer::ParticleEmitter embers{};
            // embers.spawnRate = 25;
            // embers.initialSpeed = 0.2f;
            // embers.spreadDegrees = 20;
            // embers.spawnAreaExtent = {0.1f, 0, 0.1f};
            // embers.minLifetime = 2;
            // embers.maxLifetime = 4;
            // embers.gravity = {0, 0.3f, 0};
            // embers.velocityRetention = 0.6f;
            // embers.swayAmplitude = 0.05f;
            // embers.swayFrequency = 0.8f;
            // embers.intensity = 10.0f;
            // embers.startColor = {1.0f, 0.4f, 0.067f, 1.0f};
            // embers.endColor = {0.267f, 0.033f, 0.0f, 0.0f};
            // embers.startSize = 0.015f;
            // embers.endSize = 0.02f;
            // for (int i = 0; i < 10; i++)
            // {
            //     addLanternLight(m_scene, *m_entityStore.get(), kLanterns[i]);

            //     if (i > 6)
            //     {
            //         embers.position = kLanterns[i] + glm::vec3(0, 0.3f, 0);
            //         addEmitter(embers, "Embers");
            //     }
            // }

            // renderer::ParticleEmitter fireflies{};
            // fireflies.spawnAreaExtent = {5.65, 0.5, 5.65};
            // fireflies.spawnRate = 10;
            // fireflies.initialSpeed = 0.1f;
            // fireflies.spreadDegrees = 180;
            // fireflies.minLifetime = 4;
            // fireflies.maxLifetime = 6;
            // fireflies.gravity = {0, 0, 0};
            // fireflies.velocityRetention = 0.3f;
            // fireflies.swayAmplitude = 0.3f;
            // fireflies.swayFrequency = 0.3f;
            // fireflies.intensity = 5.0f;
            // fireflies.startColor = {0.8f, 1.0f, 0.3f, 1.0f};
            // fireflies.endColor = {0.4f, 0.6f, 0.1f, 0.0f};
            // fireflies.startSize = fireflies.endSize = 0.02f;

            // fireflies.position = {71.784f, 2.0f, 39.615f};

            // addEmitter(fireflies, "FireFlies");

            // renderer::ParticleEmitter firework{};
            // firework.type = renderer::EmitterType::Burst;
            // firework.burstCount = 600;
            // firework.direction = {0, 1, 0};
            // firework.spreadDegrees = 180;
            // firework.initialSpeed = 6.0f;
            // firework.speedVariance = 1.0f;
            // firework.minLifetime = 1.5f;
            // firework.maxLifetime = 2.5f;
            // firework.gravity = {0, -9.8f, 0};
            // firework.velocityRetention = 0.7f;

            // firework.startSize = 0.012f;
            // firework.endSize = 0.004f;
            // firework.renderMode = renderer::ParticleRenderMode::VelocityStretched;
            // firework.stretchFactor = 0.08f;
            // firework.intensity = 3.0f;
            // firework.softDistance = 0.0f;

            // firework.position = {71.8f, 25.0f, 39.6f};

            // firework.startColor = {1.f, 0.5f, 0.1f, 1.0f};
            // firework.endColor = {0.3f, 0.05f, 0.0f, 0.0f};

            // addEmitter(firework, "Firework");

            // firework.position = {68.3f, 27.0f, 42.1f};

            // firework.startColor = {1.f, 0.15f, 0.1f, 1.0f};
            // firework.endColor = {0.3f, 0.0f, 0.0f, 0.0f};

            // addEmitter(firework, "Firework");

            // firework.position = {75.3f, 26.0f, 37.1f};

            // firework.startColor = {0.3f, 1.f, 0.2f, 1.0f};
            // firework.endColor = {0.0f, 0.2f, 0.0f, 0.0f};

            // addEmitter(firework, "Firework");
        }

        m_warm = {
            .lift = {0.02f, 0.01f, 0.0f},
            .gain = {1.05f, 1.0f, 0.92f},
            .gamma = {1.0f, 1.0f, 1.0f},
            .saturation = 1.1,
            .temperature = 0.3,
            .tint = 0.05,
            .contrast = 1.1};
        m_cold = {
            .lift = {0.0f, 0.01f, 0.03f},
            .gain = {0.95f, 0.98f, 1.05f},
            .gamma = {1.0f, 1.0f, 1.0f},
            .saturation = 0.85,
            .temperature = -0.35,
            .tint = 0.0,
            .contrast = 1.15};

        m_warm.enabled = m_cold.enabled = m_neutral.enabled = true;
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
        destroyEnvironment();
    }

    void Application::run()
    {

        while (!glfwWindowShouldClose(m_window.get()))
        {
            glfwPollEvents();

            m_frameClock.tick(glfwGetTime());
            m_device->beginImGuiFrame();
            handleCameraInput();
            handleResize();
            renderFrame();
        }
    }

    void Application::flush()
    {

        if (std::exchange(m_pendingLoad, false))
        {
            m_scene.load(std::filesystem::absolute(m_scenePath.data()));
        }
        if (std::exchange(m_pendingSave, false))
        {
            m_scene.serialize(std::filesystem::absolute(m_scenePath.data()));
            nitro::log::info(kLogCategory, "Saved scene to {}", std::filesystem::absolute(m_scenePath.data()).string());
        }

        m_meshManager->flusDirtyMeshInstances();
        m_materialManager->flush();
        m_lightManager->flush();
        m_scene.flush();

        m_sceneData.indexBuffer = m_meshManager->getIndexMegaBuffer()->getHandle();
        m_sceneData.vertexBuffer = m_meshManager->getVertexMegaBuffer()->getHandle();
        m_sceneData.meshBuffer = m_meshManager->descriptorBuffer()->getHandle();
        m_sceneData.meshInstanceBuffer = m_meshManager->instanceBuffer()->getHandle();
        m_sceneData.meshInstanceCount = m_meshManager->instanceCount();

        m_sceneData.materialBuffer = m_materialManager->getMaterialBuffer()->getHandle();
        m_sceneData.materialTextureLayout = m_materialManager->textureLayout();
        m_sceneData.materialTextureSet = m_materialManager->textureSet();

        m_sceneData.sceneInstanceIdBuffer = m_scene.sceneInstanceIdBuffer()->getHandle();

        m_sceneData.lightBuffer = m_lightManager->getPointLightBuffer()->getHandle();

        m_sceneData.lightCount = m_lightManager->pointLightCount();
        m_sceneData.directionalLight = m_sun;

        if (m_pendingEnvironment)
        {
            m_device->waitIdle();
            destroyEnvironment();
            bakeEnvironment(m_hdrFiles[m_selectedHdr]);
            m_pendingEnvironment = false;
        }
        m_sceneData.environment = m_environment;
    }

    void Application::handleCameraInput()
    {
        m_editorPrevCamera = m_editorCamera;
        const ImGuiIO &io = ImGui::GetIO();

        bool dragging = io.MouseDown[ImGuiMouseButton_Left] || io.MouseDown[ImGuiMouseButton_Right];
        if (m_viewportHovered && (ImGui::IsMouseClicked(ImGuiMouseButton_Left) ||
                                  ImGui::IsMouseClicked(ImGuiMouseButton_Right)))
            m_cameraDragging = true;
        if (!dragging)
            m_cameraDragging = false;

        CameraInput input{};
        input.enabled = m_viewportHovered || m_cameraDragging;
        input.mouseDelta = {io.MouseDelta.x, io.MouseDelta.y};
        input.orbit = m_cameraDragging && io.MouseDown[ImGuiMouseButton_Left];
        input.scroll = m_viewportHovered ? io.MouseWheel : 0.0f;
        if (m_viewportFocused)
        {
            input.move.z = ImGui::IsKeyDown(ImGuiKey_W) - ImGui::IsKeyDown(ImGuiKey_S);
            input.move.x = ImGui::IsKeyDown(ImGuiKey_D) - ImGui::IsKeyDown(ImGuiKey_A);
            input.move.y = ImGui::IsKeyDown(ImGuiKey_E) - ImGui::IsKeyDown(ImGuiKey_Q);
        }
        m_cameraController.update(m_editorCamera, input, m_frameClock.dt);
    }

    void Application::scanEnvironments()
    {
        m_hdrFiles.clear();

        for (const auto &entry : std::filesystem::directory_iterator("./assets/environments"))
        {
            if (entry.is_regular_file() && entry.path().extension() == ".hdr")
                m_hdrFiles.push_back(entry.path());
        }
        std::ranges::sort(m_hdrFiles);
    }

    void Application::bakeEnvironment(const std::filesystem::path &path)
    {
        auto hdriTexture = renderer::loadHDRImage(m_device, path.c_str());
        auto cubemapTexture = renderer::createCubeMap(m_device, hdriTexture, 512, std::string(SHADER_DIR), m_backend == Backend::Metal);
        auto irradianceTexture = renderer::generateIrradianceMap(m_device, cubemapTexture, 64, std::string(SHADER_DIR), m_backend == Backend::Metal);
        auto prefilteredTexture = renderer::generatePrefliteredMap(m_device, cubemapTexture, 512, std::string(SHADER_DIR), m_backend == Backend::Metal, 5);
        auto brdfLUT = renderer::generateBrdfLUT(m_device, 512, std::string(SHADER_DIR), m_backend == Backend::Metal);

        m_device->waitIdle();
        m_environment.environment = cubemapTexture->getHandle();
        m_environment.irradiance = irradianceTexture->getHandle();
        m_environment.prefiltered = prefilteredTexture->getHandle();
        m_environment.brdfLut = brdfLUT->getHandle();
        m_environment.prefilterMipCount = 5;

        m_device->destroy(hdriTexture->getHandle());
    }

    void Application::destroyEnvironment()
    {
        m_device->destroy(m_environment.environment);
        m_device->destroy(m_environment.irradiance);
        m_device->destroy(m_environment.prefiltered);
        m_device->destroy(m_environment.brdfLut);
    }

    void Application::spawnLight()
    {
        if (!m_sponzaAABB.isValid())
            return;
        std::mt19937 rng(1234);

        std::uniform_real_distribution<float> zDist(m_sponzaAABB.min.z, m_sponzaAABB.max.z);
        std::uniform_real_distribution<float> xDist(m_sponzaAABB.min.x, m_sponzaAABB.max.x);
        std::uniform_real_distribution<float> yDist(m_sponzaAABB.min.y, m_sponzaAABB.max.y);
        std::uniform_real_distribution<float> hueDist(0.0f, 1.0f);

        for (int32_t i = 0; i < m_lightSpawnSettings.count; i++)
        {
            float x = xDist(rng);
            float y = yDist(rng);
            float z = zDist(rng);
            glm::vec3 pos{x, y, z};

            glm::vec3 color = hsvToRgb(hueDist(rng), 1.0f, 1.0f);
            auto entityHandle = m_scene.addPointLightEntity(m_lightSpawnSettings.radius, m_lightSpawnSettings.intensity, color);

            if (auto *entity = m_entityStore->get(entityHandle))
            {
                entity->transformation.setTranslation(pos);
                m_scene.updateEntity(entityHandle);
            }
        }
    };
    void Application::handleResize()
    {

        if (m_pendingViewResize)
        {
            auto e = *m_pendingViewResize;
            m_renderer.resize(m_view, e);
            m_editorCamera.setViewPort(e.width, e.height);
            m_pendingViewResize = std::nullopt;
        }
        int w, h;
        glfwGetFramebufferSize(m_window.get(), &w, &h);

        if (w == 0 || h == 0)
            return;
        Extent2D extent{uint32_t(w), uint32_t(h)};

        if (extent == m_swapchainExtent)
            return;

        m_device->waitIdle();
        m_swapchain->resize(extent.width, extent.height);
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

        rhi::RHICommandBuffer *cmd;

        {
            NITRO_SCOPED_TIMER("Begin Frame");
            cmd = m_device->beginFrame();
        }

        cmd->resetFrameStats();

        m_rendererTimer->beginFrame(cmd);

        flush();

        frame::FrameInfo frameInfo{
            .cmd = *cmd,
            .frameIndex = m_device->getCurrentFrameIndex(),
            .frameNumber = m_frameClock.frameNumber,
            .timer = m_rendererTimer};

        m_cpuFrameStats.push(m_frameClock.dt * 1000.0f);
        m_rendererTimer->begin(cmd, "frame-time");
        renderer::RenderRequest request{};

        request.sceneData = &m_sceneData;
        request.camera = toCameraData(m_editorCamera);
        request.prevCamera = toCameraData(m_editorPrevCamera);
        request.pipelineSettings = m_pipelineSettings;
        request.postSettings = m_postSettings;
        request.deltaTime = m_frameClock.dt;
        request.time = m_frameClock.time;

        renderer::SceneRequest sceneRequest{
            .emitters = m_emitters,
            .deltaTime = m_frameClock.dt * m_timeScale,
            .resetParticles = std::exchange(m_resetParticlesRequested, false)};

        renderer::SceneFrameResult sceneResult;
        {
            NITRO_SCOPED_TIMER("Prepare Frame");
            sceneResult = m_renderer.prepareFrame(sceneRequest, frameInfo);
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
            ImGui::Begin("Viewport");

            ImVec2 size = ImGui::GetContentRegionAvail();

            ImGui::Image((ImTextureID)m_device->getImGuiTextureRef(renderResult.output), size);
            m_viewportHovered = ImGui::IsItemHovered();
            m_viewportFocused = ImGui::IsWindowFocused();

            float dpi = ImGui::GetWindowViewport()->DpiScale;
            Extent2D pixels{uint32_t(size.x * dpi), uint32_t(size.y * dpi)};
            if (pixels != m_viewportExtent && pixels.width >= 8 && pixels.height >= 8)
            {
                m_pendingViewResize = pixels;
                m_viewportExtent = pixels;
            }

            ImGui::End();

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

            ImGui::Begin("Toolbar");

            ImGui::InputText("Scene file", m_scenePath.data(), m_scenePath.size());
            if (ImGui::Button("Save"))
                m_pendingSave = true;
            if (ImGui::Button("Load"))
                m_pendingLoad = true;
            ImGui::End();
            ImGui::Begin("Settings");

            static constexpr const char *kModes[] = {
                "Lit",
                "Depth",
                "Albedo",
                "Normal",
                "Material",
                "Emissive",
                "World Position",
                "HiZ",
                "GGX (D)",
                "Fresnel (F)",
                "Geometry (G)",
                "Ambient",
                "Direct",
                "DiffuseIBL",
                "SpeculaIBL",
                "Shadow Cascade",
                "SSAO",
                "Tile Light",
            };
            static_assert(IM_ARRAYSIZE(kModes) == static_cast<int>(renderer::PipelineSettings::DebugMode::TileLights) + 1);

            int mode = static_cast<int>(m_pipelineSettings.debugMode);
            if (ImGui::Combo("View", &mode, kModes, IM_ARRAYSIZE(kModes)))
                m_pipelineSettings.debugMode = static_cast<renderer::PipelineSettings::DebugMode>(mode);

            ImGui::DragFloat("Depth Range", &m_pipelineSettings.depthRange, 0.05f, 10.0f, 1000.0f);
            ImGui::DragInt("Hiz Mip", &m_pipelineSettings.hizMip, 1, 1, 20);
            ImGui::DragFloat("Emission Scale", &m_pipelineSettings.emissiveScale, 0.05f, 0.04f, 20.0f);
            ImGui::SeparatorText("Sun");
            if (ImGui::DragFloat3("Direction", &m_sun.direction.x, 0.01f, -1.0f, 1.0f))
                if (glm::length(m_sun.direction) > 1e-4f)
                    m_sun.direction = glm::normalize(m_sun.direction);
            ImGui::ColorEdit3("Color", &m_sun.color.x);
            ImGui::DragFloat("Intensity", &m_sun.intensity, 0.05f, 0.0f, 20.0f);

            ImGui::SeparatorText("Tonemap");
            ImGui::BeginDisabled(m_postSettings.autoExposure.enabled);
            ImGui::DragFloat("Exposure", &m_postSettings.tonemap.exposure, 0.05f, 0.0f, 20.0f);
            ImGui::EndDisabled();

            static constexpr const char *kTonemapModes[] = {
                "Linear",
                "Reinhard",
                "ACES",
            };

            int tonemapMode = static_cast<int>(m_postSettings.tonemap.mode);
            if (ImGui::Combo("Mode", &tonemapMode, kTonemapModes, IM_ARRAYSIZE(kTonemapModes)))
                m_postSettings.tonemap.mode = static_cast<renderer::PostSettings::ToneMapMode>(tonemapMode);
            ImGui::PushID("Auto-Exposure");
            ImGui::SeparatorText("Auto Exposure");

            ImGui::Checkbox("Enabled", &m_postSettings.autoExposure.enabled);
            if (m_postSettings.autoExposure.enabled)
            {
                auto &ae = m_postSettings.autoExposure;
                ImGui::DragFloat("Compensation (EV)", &ae.compensationEV, 0.05f, -5.0f, 5.0f);
                ImGui::DragFloat("Min Log", &ae.minLog, 0.1f, -16.0f, ae.maxLog - 0.5f);
                ImGui::DragFloat("Max Log", &ae.maxLog, 0.1f, ae.minLog + 0.5f, 16.0f);
                ImGui::DragFloat("Low %", &ae.lowPercent, 0.01f, 0.0f, ae.highPercent - 0.01f);
                ImGui::DragFloat("High %", &ae.highPercent, 0.01f, ae.lowPercent + 0.01f, 1.0f);
                ImGui::DragFloat("Min Exposure", &ae.minExposure, 0.001f, 0.001f, ae.maxExposure - 1.0f, "%.3f",
                                 ImGuiSliderFlags_Logarithmic);
                ImGui::DragFloat("Max Exposure", &ae.maxExposure, 1.0f, ae.minExposure + 1.0f, 1000.0f, "%.3f",
                                 ImGuiSliderFlags_Logarithmic);
                ImGui::DragFloat("Adapt to bright", &ae.adaptToBright, 0.05f, 0.1f, 10.0f);
                ImGui::DragFloat("Adapt to dark", &ae.adaptToDark, 0.05f, 0.1f, 10.0f);
            }
            ImGui::PopID();
            ImGui::Separator();
            if (ImGui::BeginCombo("HDR", m_hdrFiles[m_selectedHdr].stem().string().c_str()))
            {
                for (int i = 0; i < m_hdrFiles.size(); ++i)
                    if (ImGui::Selectable(m_hdrFiles[i].stem().string().c_str(), i == m_selectedHdr))
                    {
                        m_selectedHdr = i;
                        m_pendingEnvironment = true;
                    }
                ImGui::EndCombo();
            }

            ImGui::DragFloat("Shadow Normal Bias", &m_pipelineSettings.shadow.normalOffset, 0.05f, 0.0f, 20.0f);
            ImGui::DragFloat("Shadow Lambda", &m_pipelineSettings.shadow.lambda, 0.05f, 0.0f, 1.0f);
            ImGui::DragFloat("Shadow Distance", &m_pipelineSettings.shadow.distance, 10.5f, 0.0f, 500.0f);
            ImGui::DragFloat("Shadow Cater Margin", &m_pipelineSettings.shadow.casterMargin, 0.5f, 0.0f, 200.0f);
            ImGui::DragFloat("Shadow Bias Slope", &m_pipelineSettings.shadow.biasSlope, 0.5f, 0.0f, 200.0f);

            ImGui::Separator();
            ImGui::DragFloat("Ambient Occlusion Radius", &m_pipelineSettings.ssao.radius, 0.005f, 0.0f, 20.0f);
            ImGui::DragFloat("Ambient Occlusion Depth Bias", &m_pipelineSettings.ssao.depthBias, 0.005f, 0.0f, 2.0f);
            ImGui::DragFloat("Ambient Occlusion Depth Sigma", &m_pipelineSettings.ssao.depthSigma, 0.005f, 0.01f, 2.0f);
            ImGui::DragInt("Ambient Occlusion Blur Radius", &m_pipelineSettings.ssao.blurRadius, 1, 1, 5);

            ImGui::PushID("Bloom");
            ImGui::SeparatorText("Bloom");

            ImGui::Checkbox("Enabled", &m_postSettings.bloom.enabled);
            ImGui::DragFloat("Radius", &m_postSettings.bloom.radius, 0.005f, 0.0f, 20.0f);
            ImGui::DragFloat("Strength", &m_postSettings.bloom.strength, 0.005f, 0.0f, 20.0f);
            static constexpr uint32_t kMinLevels = 1, kMaxLevels = 10;
            ImGui::SliderScalar("Levels", ImGuiDataType_U32, &m_postSettings.bloom.levels,
                                &kMinLevels, &kMaxLevels);
            ImGui::PopID();

            ImGui::PushID("Color Grading");
            ImGui::SeparatorText("Color Grading");
            auto &colorGrading = m_postSettings.colorGrading;
            ImGui::Checkbox("Enabled", &colorGrading.enabled);

            ImGui::BeginDisabled(!colorGrading.enabled);
            const auto flags = ImGuiColorEditFlags_Float | ImGuiColorEditFlags_HDR;
            ImGui::ColorEdit3("Lift", &colorGrading.lift.r, flags);
            ImGui::ColorEdit3("Gain", &colorGrading.gain.r, flags);
            if (ImGui::ColorEdit3("Gamma", &colorGrading.gamma.r, flags))
                colorGrading.gamma = glm::max(colorGrading.gamma, glm::vec3(0.1f));
            ImGui::DragFloat("Temperature", &colorGrading.temperature, 0.05f, -1.0f, 1.0f);
            ImGui::DragFloat("Tint", &colorGrading.tint, 0.05f, -1.0f, 1.0f);
            ImGui::DragFloat("Saturation", &colorGrading.saturation, 0.05f, 0.0f, 2.0f);
            ImGui::DragFloat("Contrast", &colorGrading.contrast, 0.05f, 0.5f, 2.0f);

            static const renderer::PostSettings::ColorGrading kPresets[] = {m_neutral, m_warm, m_cold};
            static const char *kPresetNames[] = {"Neutral", "Warm", "Cold"};
            for (int i = 0; i < 3; i++)
            {
                if (i)
                    ImGui::SameLine();
                if (ImGui::Button(kPresetNames[i]))
                    m_postSettings.colorGrading = kPresets[i];
            }
            ImGui::EndDisabled();
            ImGui::PopID();

            ImGui::PushID("FXAA");
            ImGui::SeparatorText("FXAA");
            auto &fxaa = m_postSettings.fxaa;
            ImGui::Checkbox("Enabled", &fxaa.enabled);
            ImGui::BeginDisabled(!fxaa.enabled);
            ImGui::DragFloat("Edge Threshold", &fxaa.edgeThreshold, 0.001f, 0.063f, 0.333f, "%.3f");
            ImGui::DragFloat("Edge Threshold Min", &fxaa.edgeThresholdMin, 0.001f, 0.0f, 0.0833f, "%.4f");
            ImGui::SliderFloat("Subpixel Quality", &fxaa.subpixelQuality, 0.0f, 1.0f, "%.2f"); // once step 7 exists
            ImGui::EndDisabled();
            ImGui::PopID();
            ImGui::Separator();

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

            ImGui::Checkbox("LOD", &m_pipelineSettings.lodEnabled);
            ImGui::Checkbox("Occlusion Culling", &m_pipelineSettings.occlusionCullEnabled);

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
                spawnLight();
            }

            if (ImGui::Button("Clear Light"))
            {
                m_scene.clearPointLights();
            }

            static float lanternHeight = 0.45f;
            ImGui::DragFloat("Lantern height", &lanternHeight, 0.05f, 0.0f, 10.0f);
            if (ImGui::Button("Place lantern at target"))
            {
                glm::vec3 p = m_editorCamera.target() + glm::vec3(0.0f, lanternHeight, 0.0f);
                log::info(kLogCategory, "{{{:.2f}f, {:.2f}f, {:.2f}f}}", p.x, p.y, p.z);
                addLantern(m_scene, *m_entityStore, p, m_lanternMesh, m_lanternMaterial);
            }

            ImGui::End();

            m_device->endImGuiFrame();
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
