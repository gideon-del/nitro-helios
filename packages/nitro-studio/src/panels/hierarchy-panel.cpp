#include "nitro-studio/panels/hierarchy-panel.h"
#include "misc/cpp/imgui_stdlib.h"
namespace nitro::studio
{
    void HierarchyPanel::draw(PanelContext &ctx)
    {
        auto &entityStore = ctx.scene.entities();

        ImGui::Begin("Hierarchy");

        const auto &selected = ctx.scene.selectedEntity();
        entityStore.forEach([&](const EntityHandle handle, const Entity &entity)
                            {
                                ImGui::PushID(int(handle.index));

                                if (m_rename && m_rename->entity == handle)
                                {

                                    if(m_rename->focusNext){
                                        ImGui::SetKeyboardFocusHere();
                                        m_rename->focusNext =false;
                                    }


                                    ImGui::InputText("##rename", &m_rename->text);

                                     if (ImGui::IsItemDeactivated())
                                                {
                                                    if (!m_rename->text.empty())
                                                    {
                                                        ctx.intents.post(RenameEntity{
                                                            .target = handle,
                                                            .before = m_rename->before,
                                                            .after = m_rename->text,
                                                            .phase = EditPhase::Commit
                                                        });
                                                    }
                                                    m_rename.reset();
                                                }
                                    
                                }
                                else
                                {
                                    const bool isSelected = selected && *selected == handle;
                                    const char *label = entity.name.empty() ? "(no name)" : entity.name.c_str();
                                    if (ImGui::Selectable(label, isSelected, ImGuiSelectableFlags_AllowDoubleClick))
                                    {

                                        ctx.intents.post(SelectEntity{handle});

                                        if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                                        {
                                            m_rename = RenameState{
                                                .entity = handle,
                                                .before = entity.name,
                                                .text = entity.name,
                                                .focusNext = true
                                            };
                                        }
                                    }

                                    if (ImGui::BeginPopupContextItem("row-menu"))
                                    {
                                        if (ImGui::MenuItem("Duplicate"))
                                            ctx.intents.post(DuplicateEntity{handle});
                                        if (ImGui::MenuItem("Delete"))
                                            ctx.intents.post(DeleteEntity{handle});
                                        ImGui::EndPopup();
                                    }
                                }

                                ImGui::PopID(); });

        ImGui::End();
    }
} // namespace nitro::studio
