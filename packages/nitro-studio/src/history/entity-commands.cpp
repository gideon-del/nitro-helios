#include "nitro-studio/history/entity-commands.h"

namespace nitro::studio
{
    void CreateEntityCommand::execute(EditorContext &ctx)
    {

        if (m_handle.has_value() && !ctx.scene.entityStore()->get(*m_handle))
        {
            ctx.scene.reactivateEntitySlot(*m_handle, m_entity, m_meshInstance, m_light);
            return;
        }

        m_handle = ctx.scene.entityStore()->create(m_intent.name);
        auto *entity = ctx.scene.entityStore()->get(*m_handle);

        entity->transformation = m_intent.transform;
        ctx.scene.attachEntity(*m_handle, m_intent.mesh, m_intent.light);
        m_entity = *entity;
    }

    void CreateEntityCommand::undo(EditorContext &ctx)
    {
        if (!m_handle)
            return;

        auto *entity = ctx.scene.entityStore()->get(*m_handle);

        if (!entity)
            return;
        m_entity = *entity;

        if (entity->pointLight)
        {
            if (auto *light = ctx.scene.lights().getPointLight(*entity->pointLight))
            {
                m_light = *light;
            }
        }

        if (entity->meshInstance)
        {
            if (auto *instance = ctx.scene.meshes().getMeshInstance(*entity->meshInstance))
            {
                m_meshInstance = *instance;
            }
        }
        const auto &selected = ctx.scene.selectedEntity();

        if (selected.has_value() && selected == m_handle)
            ctx.scene.setSelectedEntity(std::nullopt);
        ctx.scene.deactivateEntitySlot(*m_handle);
    }
    void CreateEntityCommand::OnDiscard(EditorContext &ctx, DiscardFrom from)
    {
        if (from != DiscardFrom::Undone || !m_handle)
            return;

        if (m_entity.pointLight)
            ctx.scene.lightManager()->reclaimSlot(*m_entity.pointLight);
        if (m_entity.meshInstance)
            ctx.scene.meshManager->reclaimInstance(*m_entity.meshInstance);

        ctx.scene.reclaimEntitySlot(*m_handle);
    }

    void DeleteEntityCommand::execute(EditorContext &ctx)
    {
        auto *entity = ctx.scene.entityStore()->get(m_intent.entity);

        if (!entity)
            return;
        m_entity = *entity;

        if (entity->pointLight)
        {
            if (auto *light = ctx.scene.lights().getPointLight(*entity->pointLight))
            {
                m_light = *light;
            }
        }

        if (entity->meshInstance)
        {
            if (auto *instance = ctx.scene.meshes().getMeshInstance(*entity->meshInstance))
            {
                m_meshInstance = *instance;
            }
        }

        const auto &selected = ctx.scene.selectedEntity();

        if (selected.has_value() && *selected == m_intent.entity)
            ctx.scene.setSelectedEntity(std::nullopt);
        ctx.scene.deactivateEntitySlot(m_intent.entity);
    }
    void DeleteEntityCommand::undo(EditorContext &ctx)
    {
        if (!m_entity)
            return;
        ctx.scene.reactivateEntitySlot(m_intent.entity, *m_entity, m_meshInstance, m_light);
    }
    void DeleteEntityCommand::OnDiscard(EditorContext &ctx, DiscardFrom from)
    {
        if (!m_entity || from != DiscardFrom::Done)
            return;

        if (m_entity->pointLight)
            ctx.scene.lightManager()->reclaimSlot(*m_entity->pointLight);
        if (m_entity->meshInstance)
            ctx.scene.meshManager->reclaimInstance(*m_entity->meshInstance);
        ctx.scene.reclaimEntitySlot(m_intent.entity);
    }

} // namespace nitro::studio
