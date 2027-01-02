#include "nitro-studio/intents/apply-value.h"

namespace nitro::studio
{
    bool targetExists(EditorContext &ctx, const EntityHandle handle)
    {
        return ctx.scene.entityStore()->get(handle) != nullptr;
    }
    bool targetExists(EditorContext &ctx, const assets::MaterialAssetHandle handle)
    {
        return ctx.assetManager.getAsset(handle) != nullptr;
    }
    void applyValue(EditorContext &ctx, const SetLight &intent, const PointLight &value)
    {

        auto *entity = ctx.scene.entityStore()->get(intent.target);
        if (!entity || !entity->pointLight)
            return;

        auto *light = ctx.scene.lightManager()->getPointLight(*entity->pointLight);
        if (!light)
            return;
        *light = value;
        light->entity = intent.target;
        ctx.scene.updateEntity(intent.target);
    }

    void applyValue(EditorContext &ctx, const SetTransform &intent, const geometry::MeshTransformation &value)
    {
        auto *entity = ctx.scene.entityStore()->get(intent.target);

        if (!entity)
            return;

        entity->transformation = value;
        ctx.scene.updateEntity(intent.target);
    }

    void applyValue(EditorContext &ctx, const SetMaterial &intent, const assets::Material &value)
    {
        ctx.renderAssets.update(intent.target, value);
    }

    void applyValue(EditorContext &ctx, const SetMeshInstance &intent, const MeshInstance &value)
    {
        auto *entity = ctx.scene.entityStore()->get(intent.target);
        if (!entity || !entity->meshInstance)
            return;

        auto *instance = ctx.scene.meshManager->getMeshInstance(*entity->meshInstance);

        if (!instance)
            return;

        *instance = value;
        instance->entity = intent.target;
        ctx.scene.updateEntity(intent.target);
    }
    void applyValue(EditorContext &ctx, const RenameEntity &intent, const std::string &value)
    {
        auto *entity = ctx.scene.entityStore()->get(intent.target);
        if (!entity)
            return;

        entity->name = value;
    }
    void applyValue(EditorContext &ctx, const RenameMaterial &intent, const std::string &value)
    {
        ctx.assetManager.rename(intent.target, value);
    }
} // namespace nitro::studio
