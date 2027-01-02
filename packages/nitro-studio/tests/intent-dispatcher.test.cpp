#include <catch2/catch_test_macros.hpp>
#include "nitro-studio/history/entity-commands.h"
#include "nitro-studio/history/set-command.h"
#include "fixtures.h"

TEST_CASE_METHOD(SceneFixtures, "A drag is one undo step")
{
    auto startingPosition = glm::vec3{0.0f};
    geometry::MeshTransformation transform;
    transform.setTranslation(startingPosition);
    auto prevTransform = transform;

    auto entityHandle = entityStore->create("Entity");
    auto *entity = entityStore->get(entityHandle);
    entity->transformation = transform;
    for (int i = 1; i <= 3; i++)
    {

        transform.setTranslation(glm::vec3(float(i), 0.0f, 0.0f));
        intents.post(studio::SetTransform{
            .target = entityHandle,
            .before = prevTransform,
            .after = transform,
            .phase = i == 3 ? studio::EditPhase::Commit : studio::EditPhase::Live});
        intentDispatcher.drain();
    }

    CHECK(entity->transformation.baseTranslation().x == 3.0f);

    history.undo();

    CHECK(entity->transformation.baseTranslation().x == 0.0f);

    CHECK(!history.canUndo());

    history.redo();
    CHECK(entity->transformation.baseTranslation().x == 3.0f);
}
TEST_CASE_METHOD(SceneFixtures, "A Commit that changes nothing is not added to history")
{

    auto entityHandle = entityStore->create("Entity");
    auto *entity = entityStore->get(entityHandle);

    intents.post(studio::SetTransform{
        .target = entityHandle,
        .before = entity->transformation,
        .after = entity->transformation,
        .phase = studio::EditPhase::Commit});
    intentDispatcher.drain();

    CHECK(!history.canUndo());
}

TEST_CASE_METHOD(SceneFixtures, "Loading a wrong scene keeps everything")
{

    geometry::MeshTransformation transform;
    transform.setTranslation(glm::vec3(0.0f));
    auto owner = std::make_unique<studio::CreateEntityCommand>(studio::CreateEntity{
        .name = "Entity",
        .transform = transform,
        .mesh = std::nullopt,
        .light = studio::PointLight{}});

    auto *createCommand = owner.get();
    history.push(std::move(owner));
    auto entityHandle = *createCommand->handle();

    auto prevTransform = transform;
    transform.setTranslation(glm::vec3(3.0f, 0.0f, 0.0f));
    intents.post(studio::SetTransform{
        .target = entityHandle,
        .before = prevTransform,
        .after = transform,
        .phase = studio::EditPhase::Commit});
    intentDispatcher.drain();

    REQUIRE(history.canUndo());

    const auto brokenPath = std::filesystem::temp_directory_path() / "nitro-broken.json";
    std::ofstream(brokenPath) << "{ this is not a scene";
    const auto missingPath = std::filesystem::temp_directory_path() / "missing.json";
    const auto emptyPath = std::filesystem::temp_directory_path() / "nitro-empty.json";
    std::ofstream(emptyPath) << "{\"version\": " << std::to_string(studio::Scene::s_VERSION) << "}";

    CHECK(entityStore->get(entityHandle));

    for (const auto &badPath : {brokenPath, missingPath, emptyPath})
    {
        intents.post(studio::LoadScene{.path = badPath});
        intentDispatcher.drain();

        CHECK(history.canUndo());
        REQUIRE(entityStore->get(entityHandle));
        CHECK(entityStore->get(entityHandle)->transformation.baseTranslation().x == 3.0f);
    }

    assetManager->registerMaterial(std::make_unique<assets::Material>(), "Gold");
    auto savedPath = std::filesystem::temp_directory_path() / "nitro.json";

    intents.post(studio::SaveScene{savedPath});

    intentDispatcher.drain();

    intents.post(studio::LoadScene{savedPath});
    intentDispatcher.drain();

    CHECK(!history.canUndo());
    CHECK(!entityStore->get(entityHandle));

    int entities = 0;
    entityStore->forEach([&](const studio::Entity &e)
                         {
    ++entities;
    CHECK(e.name == "Entity");
    CHECK(e.pointLight);
    CHECK(e.transformation.baseTranslation().x == 3.0f); });
    CHECK(entities == 1);

    int materials = 0;
    assetManager->forEach([&](const assets::MaterialAssetHandle &, const assets::Material &, const assets::AssetInfo &info)
                          {
    ++materials;
    CHECK(info.name == "Gold"); });
    CHECK(materials == 1);
}

TEST_CASE_METHOD(SceneFixtures, "Editing a deleted entity does nothing")
{

    geometry::MeshTransformation transform;
    transform.setTranslation(glm::vec3(0.0f));
    auto owner = std::make_unique<studio::CreateEntityCommand>(studio::CreateEntity{
        .name = "Entity",
        .transform = transform});

    auto *createCommand = owner.get();
    history.push(std::move(owner));
    auto entityHandle = *createCommand->handle();

    intents.post(studio::DeleteEntity{entityHandle});
    intentDispatcher.drain();

    CHECK(!entityStore->get(entityHandle));

    auto prevTransform = transform;
    transform.setTranslation(glm::vec3(5.0f, 0.0f, 0.0f));
    intents.post(studio::SetTransform{
        .target = entityHandle,
        .before = prevTransform,
        .after = transform,
        .phase = studio::EditPhase::Commit});
    intentDispatcher.drain();

    history.undo();

    REQUIRE(entityStore->get(entityHandle));
    CHECK(entityStore->get(entityHandle)->transformation.baseTranslation().x == 0.0f);
}