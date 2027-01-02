#include <catch2/catch_test_macros.hpp>
#include "nitro-studio/intents/intent-queue.h"
#include "nitro-studio/intents/intent-dispatcher.h"

using namespace nitro::studio;
TEST_CASE("An intent posted during a drain waits for the next one")
{
    IntentQueue queue;
    int count = 0;
    auto apply = [&](const auto &)
    {
        if (count++ == 0)
            queue.post(Redo{});
    };

    queue.post(Undo{});
    queue.drain(apply);
    CHECK(count == 1);

    queue.drain(apply);
    CHECK(count == 2);
}

TEST_CASE("Intents run in the order they were posted")
{
    IntentQueue queue;
    queue.post(Undo{});
    queue.post(ClearLight{});
    queue.post(Redo{});

    std::vector<size_t> seen;
    queue.drain([&](const auto &intent)
                { seen.push_back(Intent{intent}.index()); });

    CHECK(seen == std::vector<size_t>{Intent{Undo{}}.index(),
                                      Intent{ClearLight{}}.index(),
                                      Intent{Redo{}}.index()});
}

TEST_CASE("Loading a scene drops everything posted after it")
{
    IntentQueue queue;
    queue.post(Undo{});
    queue.post(LoadScene{});
    queue.post(Redo{});

    int count = 0;
    auto apply = [&](const auto &intent)
    {
        count++;
        if constexpr (std::is_same_v<std::decay_t<decltype(intent)>, LoadScene>)
            queue.discardRest();
    };

    queue.drain(apply);
    CHECK(count == 2);

    queue.drain(apply);
    CHECK(count == 2);
}
