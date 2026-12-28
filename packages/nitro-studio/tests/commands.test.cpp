#include <catch2/catch_test_macros.hpp>
#include "nitro-studio/history/entity-commands.h"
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
    studio::EditorContext ctx{
        .scene = scene,
        .renderAssets = renderAssets};
};

struct FakeCommand : studio::ICommand
{
    std::string id;
    std::vector<std::string> &log;

    FakeCommand(std::string id, std::vector<std::string> &log) : id(std::move(id)), log(log) {}

    const char *name() const override { return "Fake"; }
    void execute(studio::EditorContext &) override { log.push_back("do " + id); }
    void undo(studio::EditorContext &) override { log.push_back("undo " + id); }
    void OnDiscard(studio::EditorContext &, studio::DiscardFrom from) override
    {
        log.push_back((from == studio::DiscardFrom::Done ? "done-drop " : "undone-drop ") + id);
    }
};
TEST_CASE("Commands can undo and redo")
{
    auto assetManager = std::make_shared<assets::AssetManager>();
    auto entityStore = std::make_shared<studio::EntityStore>();
    auto lightManager = std::make_shared<studio::LightManager>(entityStore);
    auto meshManager = std::make_shared<studio::MeshManager>(entityStore);

    rhi::vulkan::VulkanDevice device;
    renderer::SceneRenderer renderer(device, std::string(SHADER_DIR), false);
    studio::RenderAssets renderAssets(device, renderer, *assetManager.get());

    studio::Scene scene(renderAssets, meshManager, assetManager, entityStore, lightManager);

    studio::EditorContext ctx{
        .scene = scene,
        .renderAssets = renderAssets};

    studio::CreateEntity intent;
    intent.name = "Entity 1";
    intent.light = studio::PointLight{};

    studio::CreateEntityCommand command(intent);

    command.execute(ctx);

    CHECK(lightManager->pointLightCount() == 1);

    command.undo(ctx);

    CHECK(lightManager->pointLightCount() == 0);

    command.execute(ctx);

    CHECK(lightManager->pointLightCount() == 1);
};

TEST_CASE_METHOD(SceneFixtures, "Undo and redo keep the order")
{
    std::vector<std::string> log;
    studio::CommandHistory history(ctx, 10);

    history.push(std::make_unique<FakeCommand>("A", log));
    history.push(std::make_unique<FakeCommand>("B", log));
    history.undo();
    history.undo();
    history.redo();
    history.redo();

    CHECK(log == std::vector<std::string>{"do A", "do B", "undo B", "undo A", "do A", "do B"});
}

TEST_CASE_METHOD(SceneFixtures, "A delete can be undone after its create is forgotten")
{
    std::vector<std::string> log;
    studio::CommandHistory history(ctx, 2);

    studio::CreateEntity create;
    create.name = "Light";
    create.light = studio::PointLight{};

    auto command = std::make_unique<studio::CreateEntityCommand>(create);
    auto *created = command.get();
    history.push(std::move(command));
    const auto entity = *created->handle();

    history.push(std::make_unique<studio::DeleteEntityCommand>(studio::DeleteEntity{entity}));
    history.push(std::make_unique<FakeCommand>("A", log));

    history.undo();
    history.undo();

    CHECK(lightManager->pointLightCount() == 1);
    REQUIRE(entityStore->get(entity));
    CHECK(entityStore->get(entity)->name == "Light");
}