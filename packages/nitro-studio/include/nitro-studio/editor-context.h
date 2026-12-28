#pragma once
#include "nitro-studio/scene/scene.h"
#include "nitro-studio/assets/render-assets.h"
namespace nitro::studio
{
    struct EditorContext
    {
        Scene &scene;
        RenderAssets &renderAssets;
    };
} // namespace nitro::studio
