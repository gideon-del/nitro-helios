#include <catch2/catch_test_macros.hpp>
#include "nitro-studio/history/entity-commands.h"
#include "fixtures.h"

namespace
{
    studio::CreateEntity fullEntity()
    {
        return {.name = "Entity",
                .transform = geometry::MeshTransformation{},
                .mesh = studio::MeshInstance{},
                .light = studio::PointLight{}};
    }
}

#define CHECK_NO_LEAKS()                      \
    CHECK(entityStore->inactiveCount() == 0); \
    CHECK(meshManager->inactiveCount() == 0); \
    CHECK(lightManager->inactiveCount() == 0)

TEST_CASE_METHOD(SceneFixtures, "Clearing the history frees a deleted entity")
{
    auto command = std::make_unique<studio::CreateEntityCommand>(fullEntity());
    auto *created = command.get();
    history.push(std::move(command));
    const auto handle = *created->handle();

    intents.post(studio::DeleteEntity{handle});
    intentDispatcher.drain();
    CHECK(entityStore->inactiveCount() == 1);

    history.clear();
    CHECK_NO_LEAKS();
}

TEST_CASE_METHOD(SceneFixtures, "Clearing the history keeps an entity that came back")
{
    auto command = std::make_unique<studio::CreateEntityCommand>(fullEntity());
    auto *created = command.get();
    history.push(std::move(command));
    const auto handle = *created->handle();

    intents.post(studio::DeleteEntity{handle});
    intentDispatcher.drain();
    history.undo();
    history.clear();

    const auto *entity = entityStore->get(handle);
    REQUIRE(entity);
    REQUIRE(entity->meshInstance);
    REQUIRE(entity->pointLight);
    CHECK(meshManager->getMeshInstance(*entity->meshInstance));
    CHECK(lightManager->getPointLight(*entity->pointLight));
    CHECK_NO_LEAKS();
}

TEST_CASE_METHOD(SceneFixtures, "A new command frees an undone create")
{
    const auto other = entityStore->create("Other");

    history.push(std::make_unique<studio::CreateEntityCommand>(fullEntity()));
    history.undo();
    CHECK(entityStore->inactiveCount() == 1);

    geometry::MeshTransformation before, after;
    after.setTranslation({1.0f, 0.0f, 0.0f});
    intents.post(studio::SetTransform{.target = other,
                                      .before = before,
                                      .after = after,
                                      .phase = studio::EditPhase::Commit});
    intentDispatcher.drain();

    CHECK(!history.canRedo());
    CHECK_NO_LEAKS();
}