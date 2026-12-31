#pragma once
#include "nitro-studio/scene/scene.h"
#include "nitro-studio/scene/emitter-manager.h"
#include "nitro-studio/assets/render-assets.h"
#include "nitro-assets/manager.h"
namespace nitro::studio
{
    struct EditorContext
    {
        Scene &scene;
        RenderAssets &renderAssets;
        assets::AssetManager &assetManager;
        EmitterManager &emitterManager;
    };
} // namespace nitro::studio
