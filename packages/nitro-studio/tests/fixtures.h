#pragma once
#include "nitro-studio/history/entity-commands.h"
#include "nitro-studio/intents/intent-queue.h"
#include "nitro-studio/intents/intent-dispatcher.h"
#include "nitro-studio/history/command-history.h"
#include "nitro-studio/editor-context.h"
#include "nitro-rhi-backends/vulkan/vulkan-device.h"
using namespace nitro;

struct SceneFixtures
{
    std::shared_ptr<assets::AssetManager> assetManager = std::make_shared<assets::AssetManager>();
    std::shared_ptr<studio::EntityStore> entityStore = std::make_shared<studio::EntityStore>();
    std::shared_ptr<studio::LightManager> lightManager = std::make_shared<studio::LightManager>(entityStore);
    std::shared_ptr<studio::MeshManager> meshManager = std::make_shared<studio::MeshManager>(entityStore);

    rhi::vulkan::VulkanDevice device;
    renderer::SceneRenderer renderer{device, std::string(SHADER_DIR), false};
    studio::RenderAssets renderAssets{device, renderer, *assetManager.get()};
    studio::Scene scene{renderAssets, meshManager, assetManager, entityStore, lightManager};
    studio::EmitterManager emitterManager;
    studio::EditorContext ctx{
        .scene = scene,
        .renderAssets = renderAssets,
        .assetManager = *assetManager.get(),
        .emitterManager = emitterManager};

    studio::IntentQueue intents;
    studio::CommandHistory history{ctx};
    studio::ViewSettings viewSettings;
    studio::IntentDispatcher intentDispatcher{ctx, history, intents, viewSettings};
};