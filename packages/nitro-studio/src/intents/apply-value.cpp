#include "nitro-studio/intents/apply-value.h"

namespace nitro::studio
{
    void applyValue(EditorContext &ctx, const SetLight &intent, const PointLight &value)
    {

        auto *entity = ctx.scene.entityStore()->get(intent.entity);
        if (!entity || !entity->pointLight)
            return;

        auto *light = ctx.scene.lightManager()->getPointLight(*entity->pointLight);
        if (!light)
            return;
        *light = value;
        light->entity = intent.entity;
        ctx.scene.updateEntity(intent.entity);
    }

    void applyValue(EditorContext &ctx, const SetTransform &intent, const geometry::MeshTransformation &value)
    {
        auto *entity = ctx.scene.entityStore()->get(intent.entity);

        if (!entity)
            return;

        entity->transformation = value;
        ctx.scene.updateEntity(intent.entity);
    }

    void applyValue(EditorContext &ctx, const SetMaterial &intent, const assets::Material &value)
    {
        ctx.renderAssets.update(intent.handle, value);
    }

    void applyValue(EditorContext &ctx, const SetMeshInstance &intent, const MeshInstance &value)
    {
        auto *entity = ctx.scene.entityStore()->get(intent.entity);
        if (!entity || !entity->meshInstance)
            return;

        auto *instance = ctx.scene.meshManager->getMeshInstance(*entity->meshInstance);

        if (!instance)
            return;

        *instance = value;
        instance->entity = intent.entity;
        ctx.scene.updateEntity(intent.entity);
    }
    void applyValue(EditorContext &ctx, const RenameEntity &intent, const std::string &value)
    {
        auto *entity = ctx.scene.entityStore()->get(intent.entity);
        if (!entity)
            return;

        entity->name = value;
    }
} // namespace nitro::studio
