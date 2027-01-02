#include "nitro-studio/panels/settings-panel.h"

namespace nitro::studio
{
    SettingsPanel::SettingsPanel()
    {
        m_hdrFiles.clear();

        std::error_code ec;
        for (const auto &entry : std::filesystem::directory_iterator("./assets/environments", ec))
        {
            if (entry.is_regular_file() && entry.path().extension() == ".hdr")
                m_hdrFiles.push_back(entry.path());
        }
        std::ranges::sort(m_hdrFiles);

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
    };

    void SettingsPanel::draw(PanelContext &ctx)
    {
        auto pipeline = ctx.settings.pipeline;
        auto post = ctx.settings.post;
        auto lighting = ctx.settings.lighting;

        ImGui::Begin("Settings");
        drawLighting(lighting, ctx.intents, ctx.settings.environmentPath);
        drawPipeline(pipeline);
        drawPost(post);
        ImGui::End();

        if (pipeline != ctx.settings.pipeline)
            ctx.intents.post(SetPipelineSettings{pipeline});
        if (post != ctx.settings.post)
            ctx.intents.post(SetPostprocessSettings{post});
        if (lighting != ctx.settings.lighting)
            ctx.intents.post(SetViewLighting{lighting});
    }

    void SettingsPanel::drawLighting(renderer::ViewLighting &lighting, IntentQueue &intents, const std::filesystem::path &environmentPath)
    {

        ImGui::PushID("Lighting");
        ImGui::SeparatorText("Lighting");

        const auto previous = lighting.sun.direction;
        if (ImGui::DragFloat3("Direction", &lighting.sun.direction.x, 0.01f, -1.0f, 1.0f))
        {
            if (glm::length(lighting.sun.direction) > 1e-4f)
                lighting.sun.direction = glm::normalize(lighting.sun.direction);
            else
                lighting.sun.direction = previous;
        }
        ImGui::ColorEdit3("Color", &lighting.sun.color.x);
        ImGui::DragFloat("Intensity", &lighting.sun.intensity, 0.05f, 0.0f, 20.0f);

        ImGui::PopID();
        ImGui::PushID("Environment");

        ImGui::SeparatorText("Environment");
        ImGui::ColorEdit3("Sky", &lighting.sky.x);
        ImGui::ColorEdit3("Ambient", &lighting.ambient.x);
        ImGui::DragFloat("Intensity", &lighting.environmentIntensity, 0.05f, 0.0f, 20.0f);

        bool hasSelectedEnvironment = !m_hdrFiles.empty() && !environmentPath.empty();
        if (ImGui::BeginCombo("HDR", hasSelectedEnvironment ? environmentPath.stem().string().c_str() : "None"))
        {

            if (ImGui::Selectable("None", !hasSelectedEnvironment))
            {
                intents.post(SetEnvironment{});
            }

            for (int i = 0; i < m_hdrFiles.size(); ++i)
                if (ImGui::Selectable(m_hdrFiles[i].stem().string().c_str(), m_hdrFiles[i] == environmentPath))
                {
                    intents.post(SetEnvironment{m_hdrFiles[i]});
                }
            ImGui::EndCombo();
        }

        ImGui::PopID();
    }

    void SettingsPanel::drawPipeline(renderer::PipelineSettings &pipelineSettings)
    {
        ImGui::SeparatorText("Debug");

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

        int mode = static_cast<int>(pipelineSettings.debugMode);
        if (ImGui::Combo("View", &mode, kModes, IM_ARRAYSIZE(kModes)))
            pipelineSettings.debugMode = static_cast<renderer::PipelineSettings::DebugMode>(mode);

        ImGui::DragFloat("Depth Range", &pipelineSettings.depthRange, 0.05f, 10.0f, 1000.0f);
        ImGui::DragInt("Hiz Mip", &pipelineSettings.hizMip, 1, 0, 20);
        ImGui::DragFloat("Emission Scale", &pipelineSettings.emissiveScale, 0.05f, 0.04f, 20.0f);

        ImGui::SeparatorText("Shadows");

        ImGui::DragFloat("Normal Bias", &pipelineSettings.shadow.normalOffset, 0.05f, 0.0f, 20.0f);
        ImGui::DragFloat("Lambda", &pipelineSettings.shadow.lambda, 0.05f, 0.0f, 1.0f);
        ImGui::DragFloat("Distance", &pipelineSettings.shadow.distance, 10.5f, 0.0f, 500.0f);
        ImGui::DragFloat("Caster Margin", &pipelineSettings.shadow.casterMargin, 0.5f, 0.0f, 200.0f);
        ImGui::DragFloat("Bias Slope", &pipelineSettings.shadow.biasSlope, 0.5f, 0.0f, 200.0f);
        ImGui::SeparatorText("Ambient Occlusion");
        ImGui::DragFloat("AO Radius", &pipelineSettings.ssao.radius, 0.005f, 0.0f, 20.0f);
        ImGui::DragFloat("AO Depth Bias", &pipelineSettings.ssao.depthBias, 0.005f, 0.0f, 2.0f);
        ImGui::DragFloat("AO Depth Sigma", &pipelineSettings.ssao.depthSigma, 0.005f, 0.01f, 2.0f);
        ImGui::DragInt("AO Blur Radius", &pipelineSettings.ssao.blurRadius, 1, 1, 5);
        ImGui::Separator();
        ImGui::Checkbox("LOD", &pipelineSettings.lodEnabled);
        ImGui::Checkbox("Occlusion Culling", &pipelineSettings.occlusionCullEnabled);
    }

    void SettingsPanel::drawPost(renderer::PostSettings &postSettings)
    {
        ImGui::SeparatorText("Tonemap");
        ImGui::BeginDisabled(postSettings.autoExposure.enabled);
        ImGui::DragFloat("Exposure", &postSettings.tonemap.exposure, 0.05f, 0.0f, 20.0f);
        ImGui::EndDisabled();

        static constexpr const char *kTonemapModes[] = {
            "Linear",
            "Reinhard",
            "ACES",
        };

        int tonemapMode = static_cast<int>(postSettings.tonemap.mode);
        if (ImGui::Combo("Mode", &tonemapMode, kTonemapModes, IM_ARRAYSIZE(kTonemapModes)))
            postSettings.tonemap.mode = static_cast<renderer::PostSettings::ToneMapMode>(tonemapMode);

        ImGui::PushID("Auto-Exposure");
        ImGui::SeparatorText("Auto Exposure");

        ImGui::Checkbox("Enabled", &postSettings.autoExposure.enabled);
        if (postSettings.autoExposure.enabled)
        {
            auto &ae = postSettings.autoExposure;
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

        ImGui::PushID("Bloom");
        ImGui::SeparatorText("Bloom");

        ImGui::Checkbox("Enabled", &postSettings.bloom.enabled);
        ImGui::DragFloat("Radius", &postSettings.bloom.radius, 0.005f, 0.0f, 20.0f);
        ImGui::DragFloat("Strength", &postSettings.bloom.strength, 0.005f, 0.0f, 20.0f);
        static constexpr uint32_t kMinLevels = 1, kMaxLevels = 10;
        ImGui::SliderScalar("Levels", ImGuiDataType_U32, &postSettings.bloom.levels,
                            &kMinLevels, &kMaxLevels);
        ImGui::PopID();

        ImGui::PushID("Color Grading");
        ImGui::SeparatorText("Color Grading");
        auto &colorGrading = postSettings.colorGrading;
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
                postSettings.colorGrading = kPresets[i];
        }
        ImGui::EndDisabled();
        ImGui::PopID();

        ImGui::PushID("FXAA");
        ImGui::SeparatorText("FXAA");
        auto &fxaa = postSettings.fxaa;
        ImGui::Checkbox("Enabled", &fxaa.enabled);
        ImGui::BeginDisabled(!fxaa.enabled);
        ImGui::DragFloat("Edge Threshold", &fxaa.edgeThreshold, 0.001f, 0.063f, 0.333f, "%.3f");
        ImGui::DragFloat("Edge Threshold Min", &fxaa.edgeThresholdMin, 0.001f, 0.0f, 0.0833f, "%.4f");
        ImGui::SliderFloat("Subpixel Quality", &fxaa.subpixelQuality, 0.0f, 1.0f, "%.2f"); // once step 7 exists
        ImGui::EndDisabled();
        ImGui::PopID();
    }
} // namespace nitro::studio
