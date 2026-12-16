#include <nitro-renderer/panels.h>
#include <imgui.h>
#include "nitro-renderer/scene/editor-commands.h"
#include <nfd.hpp>
#include <iostream>
namespace nitro::renderer
{

    constexpr auto SCENE_ASSET_DIR = "./assets/scenes";
    void LightPanel::draw(LightingSettings &settings)
    {

        if (ImGui::CollapsingHeader("Light Camera"))
        {
            float phi = settings.lightCamera.phi();
            if (ImGui::SliderFloat("Phi", &phi, 0.0f, glm::two_pi<float>()))
                settings.lightCamera.setPhi(phi);

            float theta = settings.lightCamera.theta();
            if (ImGui::SliderFloat("Theta", &theta, 0.01f, glm::pi<float>() - 0.01f))
                settings.lightCamera.setTheta(theta);

            float radius = settings.lightCamera.radius();
            if (ImGui::SliderFloat("Radius", &radius, 0.1f, 100.0f))
                settings.lightCamera.setRadius(radius);
        }
    };

    void ShadowPanel::draw(ShadowSettings &settings)
    {
        if (ImGui::CollapsingHeader("Shadows"))
        {

            ImGui::SliderFloat(
                "Bias",
                &settings.bias,
                0.0f,
                0.02f);

            ImGui::SliderFloat(
                "Normal Bias",
                &settings.normalBias,
                0.0f,
                0.2f);

            ImGui::SliderFloat(
                "Lambda",
                &settings.lambda,
                0.0f,
                1.0f);

            ImGui::Checkbox(
                "Show Cascade Colors",
                &settings.showCascadeColors);
        }
    };

    void RendererPanel::draw(RendererSettings &settings)
    {
        const char *renderers[] =
            {
                "Forward",
                "Deferred",
                "TiledDeferred"};
        const char *debugItems[] = {
            "Lit",
            "Albedo",
            "Normal",
            "Depth",
            "World Position",
            "Cascade Colors",
            "Point Light",
            "Directional Light",
            "Point Light Heatmap",
            "Distribution Heatmap",
            "Fresnel Schlick",
            "Smith Geometry",
            "Diffuse IBL",
            "Specular IBL",
        };
        const char *lightModeLabels[] = {
            "Blinn Phong",
            "Lambert Diffuse",
            "Cook Torrance"};
        const char *scenes[] = {
            "Main",
            "PBR Grid",
            "Damaged Helmet"};
        int currentRenderer =
            static_cast<int>(settings.renderer);
        int currentDebugMode =
            static_cast<int>(settings.selectedDebugMode);
        int currentLightMode =
            static_cast<int>(settings.selectedLightMode);
        int currentScene =
            static_cast<int>(settings.selectedScene);

        if (ImGui::CollapsingHeader("Renderer"))
        {

            if (ImGui::Combo(
                    "Debug View",
                    &currentDebugMode,
                    debugItems,
                    IM_ARRAYSIZE(debugItems)))
            {
                settings.selectedDebugMode = static_cast<DebugMode>(currentDebugMode);
            }
            if (ImGui::Combo(
                    "Light Mode",
                    &currentLightMode,
                    lightModeLabels,
                    IM_ARRAYSIZE(lightModeLabels)))
            {
                settings.selectedLightMode = static_cast<LightMode>(currentLightMode);
            }
            if (ImGui::Combo(
                    "Scene",
                    &currentScene,
                    scenes,
                    IM_ARRAYSIZE(scenes)))
            {
                settings.selectedScene = static_cast<RendererScenes>(currentScene);
            }

            ImGui::Checkbox("Mesh LOD", &settings.lodEnabled);
            ImGui::Checkbox("Frustum Culling", &settings.frustumCullEnabled);
            ImGui::Checkbox("Occlusion Culling", &settings.occlusionCullEnabled);
            ImGui::Checkbox("Draw Debug Picking", &settings.debugDrawPicking);
            ImGui::Checkbox("Draw Debug Test Boxes", &settings.debugDrawTestedBoxes);
        }
    }
    void StatPanel::draw(StatSettings &stats)
    {
        if (ImGui::CollapsingHeader("Frame Stats"))
        {
            ImGui::Text("FPS: %.1f", stats.fps);
            ImGui::Text("Frame Time: %.2f ms", stats.frameTime);

            ImGui::Separator();

            ImGui::Text("Draw Calls: %u", stats.drawCalls);
            ImGui::Text("Triangles: %u", stats.triangles);
            ImGui::Text("Vertices: %u", stats.vertices);
            ImGui::Text("Barriers: %u", stats.barrierCalls);
            ImGui::Text("Image Barriers: %u", stats.imageBarriers);
            ImGui::Text("Buffer Barriers: %u", stats.bufferBarriers);

            ImGui::Separator();

            ImGui::Text("Render Passes");

            for (auto &entry : stats.perpassTimer)
            {
                if (entry.name == "frame-time")
                    continue;

                ImGui::Text("%s : %.2f ms", std::string(entry.name).c_str(), entry.stats->median());
            }
        }
    }

    void ToneMapPanel::draw(ToneMapSettings &settings)
    {

        const char *toneMapModes[] =
            {
                "Linear",
                "Reinhard",
                "ACES"};
        int currentMode =
            static_cast<int>(settings.mode);

        ImGui::PushID("Tonemap");
        if (ImGui::CollapsingHeader("Tonemap"))
        {
            ImGui::Checkbox("Auto Exposure", &settings.autoExposure);

            ImGui::SliderFloat(
                "Exposure",
                &settings.exposure,
                0.0f,
                1.0f);
            if (ImGui::Combo(
                    "Mode",
                    &currentMode,
                    toneMapModes,
                    IM_ARRAYSIZE(toneMapModes)))
            {
                settings.mode = static_cast<ToneMapMode>(currentMode);
            }
        }

        ImGui::PopID();
    }

    void BloomPanel::draw(BloomSettings &settings)
    {

        ImGui::PushID("Bloom");

        if (ImGui::CollapsingHeader("Bloom"))
        {
            ImGui::Checkbox("Enable", &settings.enable);
            ImGui::SliderFloat(
                "Brightness Threshold",
                &settings.threshold,
                0.0f,
                30.0f);
            ImGui::SliderFloat(
                "Intensity",
                &settings.intensity,
                0.0f,
                30.0f);
        }

        ImGui::PopID();
    }
    void ColorGradingPanel::draw(ColorGradingSettings &settings)
    {

        ImGui::PushID("Color Grading");
        if (ImGui::CollapsingHeader("Color Grading"))
        {
            ImGui::Checkbox("Enable", &settings.enable);
            ImGui::ColorEdit3("Lift", &settings.lift.x);
            ImGui::ColorEdit3("Gain", &settings.gain.x);
            ImGui::ColorEdit3("Gamma", &settings.gamma.x);
        }

        ImGui::PopID();
    }
    void SSAOPanel::draw(SSAOSettings &settings)
    {

        ImGui::PushID("SSAO");
        if (ImGui::CollapsingHeader("SSAO"))
        {
            ImGui::SliderFloat("Radius", &settings.radius, 0.0f, 3.0f);
            ImGui::SliderFloat("Depth Sigma", &settings.depthSigma, 0.0f, 2.0f);
        }
        ImGui::PopID();
    }

    void EmitterPanel::draw(ParticleEmitterSystem &system, rhi::RHIBuffer *emitterBuffer)
    {

        if (ImGui::CollapsingHeader("Emitters"))
        {
            const char *emitterTypes[] =
                {
                    "Continuous",
                    "Burst"};
            for (uint32_t i = 0; i < system.getEmitterCount(); i++)
            {
                EmitterDesc &emitter = system.getEmitter(i);
                std::string label = "Emitter " + std::to_string(i);
                ImGui::PushID(i);
                if (ImGui::CollapsingHeader(label.c_str()))
                {

                    if (ImGui::SliderFloat3("Position", &emitter.position.x, -100.0f, 100.0f))
                    {
                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, position),
                                              &emitter.position, sizeof(float) * 3);
                    }
                    if (ImGui::SliderFloat3("Direction", &emitter.direction.x, -1.01f, 1.0f))
                    {
                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, direction),
                                              &emitter.direction, sizeof(float) * 3);
                    }
                    if (ImGui::SliderFloat3("Gravity", &emitter.gravity.x, -30.0f, 30.0f))
                    {
                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, gravity),
                                              &emitter.gravity, sizeof(float) * 3);
                    }
                    if (ImGui::SliderFloat3("Wind", &emitter.wind.x, -30.0f, 30.0f))
                    {
                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, wind),
                                              &emitter.wind, sizeof(float) * 3);
                    }
                    if (ImGui::SliderFloat3("Spawn Area", &emitter.spawnAreaExtent.x, -200.0f, 200.0f))
                    {
                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, spawnAreaExtent),
                                              &emitter.spawnAreaExtent, sizeof(float) * 3);
                    }

                    if (ImGui::ColorEdit4("Start Color", &emitter.startColor.x))
                    {
                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, startColor),
                                              &emitter.startColor, sizeof(glm::vec4));
                    }
                    if (ImGui::ColorEdit4("End Color", &emitter.endColor.x))
                    {
                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, endColor),
                                              &emitter.endColor, sizeof(glm::vec4));
                    }

                    if (ImGui::SliderFloat("Start Size", &emitter.startSize, 0.0001f, 2.0f))
                    {
                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, startSize),
                                              &emitter.startSize, sizeof(float));
                    }
                    if (ImGui::SliderFloat("End Size", &emitter.endSize, 0.01f, 2.0f))
                    {
                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, endSize),
                                              &emitter.endSize, sizeof(float));
                    }

                    if (ImGui::SliderFloat("Sway Amplitude", &emitter.swayAmplitude, 0.0001f, 20.0f))
                    {
                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, swayAmplitude),
                                              &emitter.swayAmplitude, sizeof(float));
                    }
                    if (ImGui::SliderFloat("Sway Frequency", &emitter.swayFrequency, 0.0001f, 20.0f))
                    {
                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, swayFrequency),
                                              &emitter.swayFrequency, sizeof(float));
                    }
                    if (ImGui::SliderFloat("Min Lifetime", &emitter.minLifetime, 0.001f, 10.0f))
                    {
                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, minLifetime),
                                              &emitter.minLifetime, sizeof(float));
                    }
                    if (ImGui::SliderFloat("Max Lifetime", &emitter.maxLifetime, 0.009f, 70.0f))
                    {
                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, maxLifetime),
                                              &emitter.maxLifetime, sizeof(float));
                    }
                    if (ImGui::SliderFloat("Drag", &emitter.drag, 0.0f, 100.0f))
                    {
                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, drag),
                                              &emitter.drag, sizeof(float));
                    }
                    if (ImGui::SliderFloat("Spread", &emitter.spread, 0.01f, glm::pi<float>()))
                    {
                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, spread),
                                              &emitter.spread, sizeof(float));
                    }
                    if (ImGui::SliderFloat("Spawn Rate", &emitter.spawnRate, 10.0f, 10000.0f))
                    {
                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, spawnRate),
                                              &emitter.spawnRate, sizeof(float));
                    }
                    if (ImGui::SliderFloat("Initial Speed", &emitter.initialSpeed, 0.0f, 100.0f))
                    {
                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, initialSpeed),
                                              &emitter.initialSpeed, sizeof(float));
                    }
                    if (ImGui::SliderFloat("Speed Variance", &emitter.speedVariance, 1.0f, 100.0f))
                    {
                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, speedVariance),
                                              &emitter.speedVariance, sizeof(float));
                    }

                    int currentEmitterType = static_cast<int>(emitter.type);

                    if (ImGui::Combo(
                            "Emitter Type",
                            &currentEmitterType,
                            emitterTypes,
                            IM_ARRAYSIZE(emitterTypes)))
                    {
                        emitter.type = static_cast<EmitterType>(currentEmitterType);

                        system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, type),
                                              &emitter.type, sizeof(uint32_t));
                    }
                    if (emitter.type == EmitterType::Burst)
                    {
                        if (ImGui::SliderFloat("Burst Count", &emitter.burstCount, 1.0f, 10000.0f))
                        {
                            system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, burstCount),
                                                  &emitter.burstCount, sizeof(float));
                        }

                        if (ImGui::Button("Explode"))
                        {
                            float resetFire = 0.0f;
                            system.syncFieldToGPU(emitterBuffer, i, offsetof(EmitterDesc, hasFired),
                                                  &resetFire, sizeof(float));
                        }
                    }
                }
                ImGui::PopID();
            }

            if (ImGui::Button("Add Emitter"))
            {
                EmitterDesc newEmitter;
                newEmitter.position = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
                newEmitter.direction = glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);
                newEmitter.startColor = glm::vec4(1.0f, 0.9f, 0.3f, 1.0f);
                newEmitter.endColor = glm::vec4(0.8f, 0.15f, 0.0f, 1.0f);
                newEmitter.startSize = 0.1f;
                newEmitter.endSize = 0.02f;
                newEmitter.spawnRate = 200.0f;
                newEmitter.initialSpeed = 1.0f;
                newEmitter.speedVariance = 0.3f;
                newEmitter.spread = glm::radians(15.0f);
                newEmitter.gravity = glm::vec4(0.0, 9.8f, 0.0f, 0.0f);
                newEmitter.drag = 1.0;
                newEmitter.minLifetime = 0.8f;
                newEmitter.maxLifetime = 1.5f;

                system.addEmitter(newEmitter, emitterBuffer);
            }
        }
    }

    void InspectorPanel::draw(const RenderContext &ctx, ImGuizmo::OPERATION &gizmoOp, ImGuizmo::MODE &mode, geometry::MeshTransformation &m_editBefore, std::shared_ptr<rhi::RHIDevice> device)
    {
        ImGui::Begin("Inspector");

        if (ImGui::Button("Add Mesh"))
        {
            auto meshHandle = ctx.scene->meshManager->addMesh(geometry::MeshGenerator::createCube(40));

            assets::Material material;
            material.parameters.albedo = glm::vec4(0.0, 0.0, 1.0, 1.0);
            material.parameters.metallic = 0.9;
            material.parameters.roughness = 0.15;

            auto materialHandle = ctx.scene->materialManager->addMaterial(ctx.scene->assetManager()->registerMaterial(std::make_unique<Material>(material), "Runtime Material"));

            ctx.scene->pushCommand(
                std::make_unique<CreateMeshInstanceCommand>(meshHandle, materialHandle, geometry::MeshTransformation{}));
        }
        if (ImGui::Button("Add  Point Light"))
        {
            ctx.scene->pushCommand(
                std::make_unique<CreatePointLightCommand>());
        }
        auto &selectedEntity = ctx.scene->selectedEntity();

        if (!selectedEntity.has_value() || !selectedEntity.value().isValid())
        {
            ImGui::Text("Select an Object to Inspect");
            ImGui::End();
            return;
        }

        auto entity = ctx.scene->entityStore()->get(selectedEntity.value());

        // auto gpuMesh = ctx.scene->meshManager->getGPUMesh(instance->mesh);
        // auto mesh = ctx.scene->assetManager()->getAsset(gpuMesh->meshHandle);
        ImGui::Text("Entity: %s", entity->name.c_str());
        ImGui::Text("Entity ID %s", entity->id.toString().c_str());

        ImGui::Separator();

        ImGui::Text("Transform");
        ImGui::Text("Gizmo operation");

        if (ImGui::RadioButton("Translate", gizmoOp == ImGuizmo::OPERATION::TRANSLATE))
        {
            gizmoOp = ImGuizmo::OPERATION::TRANSLATE;
        }
        if (ImGui::RadioButton("Scale", gizmoOp == ImGuizmo::OPERATION::SCALE))
        {
            gizmoOp = ImGuizmo::OPERATION::SCALE;
        }
        if (ImGui::RadioButton("Rotation", gizmoOp == ImGuizmo::OPERATION::ROTATE))
        {
            gizmoOp = ImGuizmo::OPERATION::ROTATE;
        }
        auto translation = entity->transformation.baseTranslation();

        auto before = entity->transformation;
        if (ImGui::DragFloat3("Translation", &translation.x, 0.4f))
        {
            entity->transformation.setTranslation(translation);
            ctx.scene->updateEntity(*selectedEntity);
        }

        if (ImGui::IsItemActivated())
            m_editBefore = before;

        if (ImGui::IsItemDeactivatedAfterEdit())
            ctx.scene->pushCommand(std::make_unique<TransformCommand>(
                m_editBefore, entity->transformation, *selectedEntity));

        auto scale = entity->transformation.baseScale();

        if (ImGui::DragFloat3("Scale", &scale.x, 0.4f))
        {
            entity->transformation.setScale(scale);
            ctx.scene->updateEntity(*selectedEntity);
        }

        if (ImGui::IsItemActivated())
            m_editBefore = before;

        if (ImGui::IsItemDeactivatedAfterEdit())
            ctx.scene->pushCommand(std::make_unique<TransformCommand>(
                m_editBefore, entity->transformation, *selectedEntity));

        auto rotation = entity->transformation.baseRotationEuler();

        if (ImGui::DragFloat3("Rotation", &rotation.x, 0.4f))
        {
            entity->transformation.setRotationEuler(rotation);
            ctx.scene->updateEntity(*selectedEntity);
        }

        if (ImGui::IsItemActivated())
            m_editBefore = before;

        if (ImGui::IsItemDeactivatedAfterEdit())
            ctx.scene->pushCommand(std::make_unique<TransformCommand>(
                m_editBefore, entity->transformation, *selectedEntity));

        ImGui::Text("Transform Mode");

        if (ImGui::RadioButton("Local", mode == ImGuizmo::MODE::LOCAL))
        {
            mode = ImGuizmo::MODE::LOCAL;
        }
        if (ImGui::RadioButton("World", mode == ImGuizmo::MODE::WORLD))
        {
            mode = ImGuizmo::MODE::WORLD;
        }

        ImGui::Separator();
        ImGui::Text("World Bounds");

        const auto &mn = entity->worldAABBMin;
        const auto &mx = entity->worldAABBMax;
        glm::vec3 size = mx - mn;
        glm::vec3 center = (mn + mx) * 0.5f;

        ImGui::Text("Min    %.2f, %.2f, %.2f", mn.x, mn.y, mn.z);
        ImGui::Text("Max    %.2f, %.2f, %.2f", mx.x, mx.y, mx.z);
        ImGui::Text("Center %.2f, %.2f, %.2f", center.x, center.y, center.z);
        ImGui::Text("Size   %.2f, %.2f, %.2f", size.x, size.y, size.z);

        ImGui::Separator();
        ImGui::Text("Spatial Cells (%zu)", entity->cells.size());

        if (ImGui::BeginChild("cells", ImVec2(0, 80), true))
        {
            for (const auto &c : entity->cells)
                ImGui::Text("(%d, %d)", c.x, c.z);
        }
        ImGui::EndChild();

        ImGui::Separator();
        drawMeshInstancePanels(*selectedEntity, *entity, *ctx.scene, device);
        drawPointLightPanel(*selectedEntity, *entity, *ctx.scene);

        if (ImGui::Button("Focus"))
        {
            ctx.camera->focus(center, glm::length(size) * 0.5f);
        }

        if (ImGui::Button("Delete"))
        {

            ctx.scene->pushCommand(
                std::make_unique<DeleteEntityCommand>(*selectedEntity, *entity));
        }
        if (ImGui::Button("Reset Transform"))
        {
            geometry::MeshTransformation identity;
            ctx.scene->pushCommand(std::make_unique<TransformCommand>(
                entity->transformation, identity, *selectedEntity));
        }

        ImGui::End();
    }

    void InspectorPanel::drawMeshInstancePanels(const EntityHandle &handle, Entity &entity, Scene &scene, std::shared_ptr<rhi::RHIDevice> device)
    {

        if (!entity.meshInstance)
            return;

        auto instance = scene.meshManager->getMeshInstance(*entity.meshInstance);
        if (!instance)
            return;
        ImGui::Text("Material");

        auto uploadToSlot = [&](uint32_t &slotIndex, assets::TextureHandle &assetSlot, rhi::TextureDesc::ImageFormat format)
        {
            NFD::Guard g;
            NFD::UniquePath outPath;
            nfdfilteritem_t filters[2] = {{"PNG", "png"}, {"JPEG", "jpg,jpeg"}};
            if (NFD::OpenDialog(outPath, filters, 2) == NFD_OKAY)
            {
                auto texHandle = scene.assetManager()->import(outPath.get());
                assetSlot = texHandle;
                uint32_t newIndex = scene.materialManager->addTexture(texHandle, format);
                slotIndex = newIndex;
                scene.materialManager->markMaterialBufferAsDirty();
            }
        };

        auto textureSlot = [&](const char *label, uint32_t &texIndex, assets::TextureHandle &assetSlot, rhi::TextureDesc::ImageFormat format)
        {
            ImGui::PushID(label);
            ImGui::BeginGroup();
            ImGui::TextUnformatted(label);

            bool empty = (texIndex == INVALID_TEXTURE_INDEX);
            if (empty)
            {

                if (ImGui::Button("＋", ImVec2(64, 64)))
                {
                    uploadToSlot(texIndex, assetSlot, format);
                }
            }
            else
            {
                rhi::RHITexture *tex = scene.materialManager->getTexture(texIndex);

                if (tex)
                {
                    if (ImGui::ImageButton(label, (ImTextureID)device->getImGuiTextureRef(tex->getHandle()),
                                           ImVec2(64, 64)))
                    {
                        uploadToSlot(texIndex, assetSlot, format);
                    }
                }
            }
            ImGui::EndGroup();
            ImGui::PopID();
        };

        auto mat = scene.materialManager->getMaterial(instance->material);
        if (mat)
        {
            auto assetMat = scene.assetManager()->getAsset(mat->assetHandle);
            if (ImGui::ColorEdit4("Albedo", &mat->parameters.albedo.x))
                scene.materialManager->markMaterialBufferAsDirty();
            if (ImGui::DragFloat("Metallic", &mat->parameters.metallic, 0.01f, 0.0f, 1.0f))
                scene.materialManager->markMaterialBufferAsDirty();
            if (ImGui::DragFloat("Roughness", &mat->parameters.roughness, 0.01f, 0.0f, 1.0f))
                scene.materialManager->markMaterialBufferAsDirty();

            ImGui::Text("Textures");
            if (assetMat)
            {

                textureSlot("Albedo", mat->textures.albedo, assetMat->textures.albedo, rhi::TextureDesc::ImageFormat::ColorSRGB8);
                ImGui::SameLine();
                textureSlot("Normal", mat->textures.normalMap, assetMat->textures.normalMap, rhi::TextureDesc::ImageFormat::ColorRGBA8);
                ImGui::SameLine();
                textureSlot("MetalRoughness", mat->textures.metallicRoughness, assetMat->textures.metallicRoughness, rhi::TextureDesc::ImageFormat::ColorRGBA8);
                ImGui::SameLine();
                textureSlot("Occlusion", mat->textures.occlusionMap, assetMat->textures.occlusionMap, rhi::TextureDesc::ImageFormat::ColorRGBA8);
                ImGui::SameLine();
                textureSlot("Emissive", mat->textures.emissive, assetMat->textures.emissive, rhi::TextureDesc::ImageFormat::ColorRGBA8);
            }
        }
    };

    void InspectorPanel::drawPointLightPanel(const EntityHandle &handle, Entity &entity, Scene &scene)
    {

        if (!entity.pointLight)
            return;
        auto pointLight = scene.lightManager()->getPointLight(*entity.pointLight);

        if (!pointLight)
            return;

        auto color = pointLight->color;

        if (ImGui::ColorEdit3("Color", &color.r))
        {
            pointLight->color = color;
            scene.lightManager()->markPointLightDirty(*entity.pointLight);
        }

        auto radius = pointLight->radius;

        if (ImGui::DragFloat("Radius", &radius, 0.1f))
        {
            pointLight->radius = radius;
            scene.lightManager()->markPointLightDirty(*entity.pointLight);
            scene.updateEntity(handle);
        }

        auto intensity = pointLight->intensity;

        if (ImGui::DragFloat("Intensity", &intensity, 0.1f))
        {
            pointLight->intensity = intensity;
            scene.lightManager()->markPointLightDirty(*entity.pointLight);
        }
    }
    void HierarchyPanel::draw(const RenderContext &ctx, RendererSettings &settings)
    {
        ImGui::Begin("Hierarchy");

        auto &scene = *ctx.scene;
        const auto &selected = scene.selectedEntity();
        // const auto &ids = scene.instanceIds();
        if (ImGui::Button("Import glTF"))
        {
            NFD::Guard nfdGuard;
            NFD::UniquePath outPath;
            nfdfilteritem_t filters[1] = {{"glTF", "gltf"}};
            if (NFD::OpenDialog(outPath, filters, 1) == NFD_OKAY)
                settings.pendingImport = std::filesystem::path(outPath.get());
        }
        if (settings.currentScenePath)
        {
            if (ImGui::Button("Save"))
            {
                scene.serialize(*settings.currentScenePath);
            }
        }
        if (ImGui::Button("Save As"))
        {

            NFD::Guard nfdGuard;
            NFD::UniquePath outPath;
            nfdfilteritem_t filters[1] = {{"Nitro Scene", "scene"}};

            nfdresult_t result = NFD::SaveDialog(outPath, filters, 1, SCENE_ASSET_DIR, "untitled.scene");
            if (result == NFD_OKAY)
            {
                auto path = std::filesystem::path(outPath.get());
                scene.serialize(path);
                settings.currentScenePath = path;
            }
            else if (result == NFD_ERROR)
                std::cerr << "NFD SaveDialog error: " << NFD::GetError() << std::endl;
        }

        if (ImGui::Button("Load"))
        {
            NFD::Guard nfdGuard;
            NFD::UniquePath outPath;
            nfdfilteritem_t filters[1] = {{"Nitro Scene", "scene"}};

            nfdresult_t result = NFD::OpenDialog(outPath, filters, 1, SCENE_ASSET_DIR);
            if (result == NFD_OKAY)
                settings.pendingLoad = std::filesystem::path(outPath.get());
            else if (result == NFD_ERROR)
                std::cerr << "NFD OpenDialog error: " << NFD::GetError() << std::endl;
        }
        // ImGui::Text("%zu instances", ids.size());
        // ImGui::Separator();

        // ImGuiListClipper clipper;
        // clipper.Begin(static_cast<int>(ids.size()));
        // while (clipper.Step())
        // {
        //     for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
        //     {
        //         auto handle = ids[i];
        //         auto *instance = scene.meshManager->getMeshInstance(handle);
        //         if (!instance)
        //             continue;
        //         auto gpuMesh = scene.meshManager->getGPUMesh(instance->mesh);
        //         auto mesh = scene.assetManager()->getAsset(gpuMesh->meshHandle);

        //         const char *name = (mesh && !mesh->name.empty())
        //                                ? mesh->name.c_str()
        //                                : "(unnamed)";

        //         bool isSelected = selected.has_value() && selected.value().index == handle.index;

        //         ImGui::PushID(static_cast<int>(handle.index));
        //         if (ImGui::Selectable(name, isSelected))
        //             scene.setSelectedInstance(handle);

        //         if (isSelected && ImGui::IsWindowAppearing())
        //             ImGui::SetScrollHereY();
        //         ImGui::PopID();
        //     }
        // }

        ImGui::End();
    }
} // namespace nitro::renderer
