#include "nitro-studio/panels/emitter-panel.h"
#include "nitro-studio/particle-presets.h"

#include "misc/cpp/imgui_stdlib.h"
namespace nitro::studio
{
    static const auto kEmitterPresets = emitterPresets();
    void EmitterPanel::draw(const PanelContext &ctx, float &timeScale, const renderer::SceneFrameStat &stats)
    {

        ImGui::Begin("Emitter");
        ImGui::SliderFloat("Time scale", &timeScale, 0.0f, 2.0f);
        ImGui::SeparatorText("Particles");
        if (stats.particle)
        {
            const auto &s = *stats.particle;
            ImGui::Text("Alive: %u  Dead: %u  Sum: %u / %u", s.alive, s.dead, s.alive + s.dead, s.capacity);
            if (s.alive + s.dead != s.capacity)
                ImGui::TextColored({1, 0.3f, 0.3f, 1}, "MISMATCH");
        }

        if (ImGui::Button("Reset particles"))
            ctx.intents.post(ResetParticles{});

        ctx.emitterManager.forEach([&](const EmitterHandle handle, const EmitterEntry &entry)
                                   {
                                       ImGui::PushID(handle.index);
                                       char label[128];
                                       std::snprintf(label, sizeof(label), "%d · %s", handle.index, entry.name.c_str());
                                       if (ImGui::Selectable(label, m_selected == handle))
                                           m_selected = handle;
                                       ImGui::PopID(); });

        if (ImGui::Button("Fire all bursts"))
        {
            ctx.emitterManager.forEach([&](const EmitterHandle handle, const EmitterEntry &entry)
                                       {
                                           if (entry.emitter.type == renderer::EmitterType::Burst)
                                               ctx.intents.post(FireBurst{handle});
                                       });
        }
        if (ImGui::BeginCombo("Preset", "Apply preset..."))
        {
            for (const auto &preset : kEmitterPresets)
                if (ImGui::Selectable(preset.name))
                {
                    auto e = preset.emitter;
                    e.position = ctx.spawnPoint;
                    ctx.intents.post(CreateEmitter{preset.name, e});
                }
            ImGui::EndCombo();
        }

        drawSelectedEmitter(ctx);

        ImGui::End();
    }

    void EmitterPanel::drawSelectedEmitter(const PanelContext &ctx)
    {

        auto *entry = ctx.emitterManager.get(m_selected);

        if (!entry)
            return;

        if (ImGui::Button("Duplicate"))
        {
            ctx.intents.post(CreateEmitter{entry->name + " copy", entry->emitter});
        }

        ImGui::SameLine();
        if (ImGui::Button("Remove"))
            ctx.intents.post(DeleteEmitter{m_selected});

        auto edited = *entry;
        bool changed = false;

        changed |= ImGui::InputText("Name", &edited.name);

        if (ImGui::Button("Place at camera target"))
        {
            edited.emitter.position = ctx.spawnPoint;
            changed = true;
        }
        changed |= ImGui::DragFloat3("Position", &edited.emitter.position.x, 0.05f);
        changed |= ImGui::DragFloat3("Direction", &edited.emitter.direction.x, 0.01f, -1.f, 1.f);
        changed |= ImGui::DragFloat3("Spawn extent", &edited.emitter.spawnAreaExtent.x, 0.01f, 0.f, 50.f);

        ImGui::SeparatorText("Emission");

        int type = int(edited.emitter.type);
        if (ImGui::Combo("Type", &type, "Continuous\0Burst\0"))
        {
            edited.emitter.type = renderer::EmitterType(type);
            changed = true;
        }

        if (edited.emitter.type == renderer::EmitterType::Burst)
        {
            int count = int(edited.emitter.burstCount);
            if (ImGui::DragInt("Burst count", &count, 1, 0, 65536))
            {
                edited.emitter.burstCount = uint32_t(count);
                changed = true;
            }
            if (ImGui::Button("Fire"))
                ctx.intents.post(FireBurst{m_selected});
        }
        else
        {
            changed |= ImGui::DragFloat("Spawn rate", &edited.emitter.spawnRate, 10.f, 0.f, 100000.f);
        }

        changed |= ImGui::DragFloat("Speed", &edited.emitter.initialSpeed, 0.05f, 0.f, 100.f);
        changed |= ImGui::DragFloat("Speed variance", &edited.emitter.speedVariance, 0.05f, 0.f, 100.f);
        changed |= ImGui::DragFloat("Spread (deg)", &edited.emitter.spreadDegrees, 0.5f, 0.f, 180.f);
        changed |= ImGui::DragFloatRange2("Lifetime", &edited.emitter.minLifetime, &edited.emitter.maxLifetime, 0.05f, 0.05f, 30.f);

        ImGui::SeparatorText("Forces");
        changed |= ImGui::DragFloat3("Gravity", &edited.emitter.gravity.x, 0.05f);
        changed |= ImGui::DragFloat3("Wind", &edited.emitter.wind.x, 0.05f);
        changed |= ImGui::DragFloat("Velocity retention", &edited.emitter.velocityRetention, 0.005f, 0.f, 1.f);
        changed |= ImGui::DragFloat("Sway Amplitude", &edited.emitter.swayAmplitude, 0.005f, 0.f, 2.f);
        changed |= ImGui::DragFloat("Sway Frequency", &edited.emitter.swayFrequency, 0.005f, 0.f, 3.f);

        ImGui::SeparatorText("Look");
        const auto hdr = ImGuiColorEditFlags_Float;
        changed |= ImGui::ColorEdit4("Start colour", &edited.emitter.startColor.r, hdr);
        changed |= ImGui::ColorEdit4("End colour", &edited.emitter.endColor.r, hdr);
        changed |= ImGui::DragFloat("Intensity", &edited.emitter.intensity, 0.05f, 0.f, 20.f);
        changed |= ImGui::DragFloat("Soft distance", &edited.emitter.softDistance, 0.005f, 0.f, 2.f);
        int renderMode = int(edited.emitter.renderMode);
        if (ImGui::Combo("Render mode", &renderMode, "Billboard\0Velocity stretched\0"))
        {
            edited.emitter.renderMode = renderer::ParticleRenderMode(renderMode);
            changed = true;
        }
        if (edited.emitter.renderMode == renderer::ParticleRenderMode::VelocityStretched)
            changed |= ImGui::DragFloat("Stretch factor", &edited.emitter.stretchFactor, 0.002f, 0.f, 1.f);
        changed |= ImGui::DragFloat("Start size", &edited.emitter.startSize, 0.005f, 0.f, 5.f);
        changed |= ImGui::DragFloat("End size", &edited.emitter.endSize, 0.005f, 0.f, 5.f);

        if (changed)
        {
            ctx.intents.post(SetEmitter{.target = m_selected, .after = edited});
        }
    }
} // namespace nitro::studio
