#pragma once
#include <glm/glm.hpp>
#include "nitro-studio/scene/scene.h"
#include "nitro-studio/assets/render-assets.h"
#include "nitro-studio/intents/intent-queue.h"
#include "nitro-assets/manager.h"
#include "nitro-studio/settings.h"
#include "nitro-studio/utils.h"
#include "nitro-studio/scene/emitter-manager.h"
namespace nitro::studio
{
    struct PanelContext
    {
        IntentQueue &intents;
        const Scene &scene;
        const assets::AssetManager &assetManager;
        const RenderAssets &renderAssets;
        const EmitterManager &emitterManager;
        const ViewSettings &settings;
        const PreviewFn &previewFn;
        glm::vec3 spawnPoint;
    };
} // namespace nitro::studio
