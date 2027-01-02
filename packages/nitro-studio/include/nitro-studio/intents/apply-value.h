#pragma once
#include "nitro-studio/intents/intent-queue.h"
#include "nitro-studio/editor-context.h"

namespace nitro::studio
{
    void applyValue(EditorContext &, const SetLight &, const PointLight &);
    void applyValue(EditorContext &, const SetTransform &, const geometry::MeshTransformation &);
    void applyValue(EditorContext &, const SetMaterial &, const assets::Material &);
    void applyValue(EditorContext &, const SetMeshInstance &, const MeshInstance &);
    void applyValue(EditorContext &, const RenameEntity &, const std::string &);
    void applyValue(EditorContext &, const RenameMaterial &, const std::string &);

    bool targetExists(EditorContext &, const EntityHandle);
    bool targetExists(EditorContext &, const assets::MaterialAssetHandle);
} // namespace nitro::studio
