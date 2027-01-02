#include "nitro-studio/panels/toolbar-panel.h"
#include "imgui.h"
namespace nitro::studio
{
    void ToolbarPanel::draw(IntentQueue &intents, bool canUndo, bool canRedo)
    {

        ImGui::Begin("Toolbar");

        ImGui::InputText("Scene file", m_scenePath.data(), m_scenePath.size());
        if (ImGui::Button("Save"))
            intents.post(SaveScene{std::filesystem::absolute(m_scenePath.data())});
        if (ImGui::Button("Load"))
            intents.post(LoadScene{std::filesystem::absolute(m_scenePath.data())});

        ImGui::BeginDisabled(!canUndo);
        if (ImGui::Button("Undo"))
            intents.post(Undo{});
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!canRedo);
        if (ImGui::Button("Redo"))
            intents.post(Redo{});

        ImGui::EndDisabled();

        if (!ImGui::IsAnyItemActive())
        {
            if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Z))
                intents.post(Undo{});
            if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Z))
                intents.post(Redo{});
        }
        ImGui::End();
    }
} // namespace nitro::studio
