#include <catch2/catch_test_macros.hpp>
#include "test-sink.h"
#include "nitro-core/logs/logger.h"
#include <thread>
#include <vector>
#include <algorithm>
TEST_CASE("Logger formats the message and passes it on")
{
    nitro::Logger logger;
    auto owner = std::make_unique<TestSink>();
    auto *sink = owner.get();

    logger.addSink(std::move(owner));
    logger.log(nitro::LogLevel::Info, "app", "{} + {}", 1, 2);

    REQUIRE(sink->records.size() == 1);
    CHECK(sink->records[0].category == "app");
    CHECK(sink->records[0].message == "1 + 2");
    CHECK(sink->records[0].level == nitro::LogLevel::Info);
}
TEST_CASE("Logger only logs from it's level upward")
{
    nitro::Logger logger;
    logger.setLevel(nitro::LogLevel::Warn);

    auto owner = std::make_unique<TestSink>();
    auto *sink = owner.get();

    logger.addSink(std::move(owner));
    logger.log(nitro::LogLevel::Info, "app", "{} + {}", 1, 2);

    CHECK(sink->records.size() == 0);

    logger.log(nitro::LogLevel::Warn, "app", "{} + {}", 1, 2);

    REQUIRE(sink->records.size() == 1);
    CHECK(sink->records[0].category == "app");
    CHECK(sink->records[0].message == "1 + 2");
}
TEST_CASE("Sink only logs from it's level upward")
{
    nitro::Logger logger;

    auto owner = std::make_unique<TestSink>();
    owner->setLevel(nitro::LogLevel::Error);
    auto *sink = owner.get();

    logger.addSink(std::move(owner));
    logger.log(nitro::LogLevel::Warn, "app", "{} + {}", 1, 2);

    CHECK(sink->records.size() == 0);

    logger.log(nitro::LogLevel::Error, "app", "{} + {}", 1, 2);

    REQUIRE(sink->records.size() == 1);
    CHECK(sink->records[0].category == "app");
    CHECK(sink->records[0].message == "1 + 2");
}
TEST_CASE("Category level overrides default level")
{
    nitro::Logger logger;
    logger.setLevel("vulkan", nitro::LogLevel::Warn);
    auto owner = std::make_unique<TestSink>();

    auto *sink = owner.get();

    logger.addSink(std::move(owner));
    logger.log(nitro::LogLevel::Info, "app", "{} + {}", 1, 2);
    logger.log(nitro::LogLevel::Info, "vulkan", "{} + {}", 1, 2);

    CHECK(sink->records.size() == 1);

    logger.log(nitro::LogLevel::Warn, "vulkan", "{} + {}", 1, 2);

    REQUIRE(sink->records.size() == 2);
    CHECK(sink->records[0].category == "app");
    CHECK(sink->records[0].message == "1 + 2");

    CHECK(sink->records[1].category == "vulkan");
    CHECK(sink->records[1].message == "1 + 2");
    CHECK(sink->records[1].level == nitro::LogLevel::Warn);
}
TEST_CASE("Category level overrides default level - logger at higher level")
{
    nitro::Logger logger;
    logger.setLevel(nitro::LogLevel::Warn);
    logger.setLevel("vulkan", nitro::LogLevel::Trace);
    auto owner = std::make_unique<TestSink>();

    auto *sink = owner.get();

    logger.addSink(std::move(owner));
    logger.log(nitro::LogLevel::Info, "app", "{} + {}", 1, 2);
    logger.log(nitro::LogLevel::Trace, "vulkan", "{} + {}", 1, 2);

    REQUIRE(sink->records.size() == 1);

    CHECK(sink->records[0].category == "vulkan");
    CHECK(sink->records[0].message == "1 + 2");
    CHECK(sink->records[0].level == nitro::LogLevel::Trace);
}
TEST_CASE(" Two Sink with different levels")
{
    nitro::Logger logger;

    auto firstOwner = std::make_unique<TestSink>();
    firstOwner->setLevel(nitro::LogLevel::Error);

    auto secondOwner = std::make_unique<TestSink>();
    secondOwner->setLevel(nitro::LogLevel::Warn);
    auto *firstSink = firstOwner.get();
    auto *secondSink = secondOwner.get();

    logger.addSink(std::move(firstOwner));
    logger.addSink(std::move(secondOwner));
    logger.log(nitro::LogLevel::Warn, "app", "{} + {}", 1, 2);

    CHECK(firstSink->records.size() == 0);
    REQUIRE(secondSink->records.size() == 1);

    CHECK(secondSink->records[0].category == "app");
    CHECK(secondSink->records[0].message == "1 + 2");

    logger.log(nitro::LogLevel::Error, "app", "{}", "Error Text");

    REQUIRE(firstSink->records.size() == 1);
    REQUIRE(secondSink->records.size() == 2);
    CHECK(firstSink->records[0].category == "app");
    CHECK(firstSink->records[0].message == "Error Text");

    CHECK(secondSink->records[1].category == "app");
    CHECK(secondSink->records[1].message == "Error Text");
}

TEST_CASE("Sink keeps every line when several threads log")
{
    nitro::Logger logger;
    auto owner = std::make_unique<TestSink>();
    auto *sink = owner.get();
    logger.addSink(std::move(owner));

    constexpr int kThreads = 4;
    constexpr int kLines = 1000;

    std::vector<std::thread> threads;
    for (int t = 0; t < kThreads; t++)
        threads.emplace_back([&logger, t]
                             {
            for (int i = 0; i < kLines; i++)
                logger.log(nitro::LogLevel::Info, "app", "{}:{}", t, i); });

    for (auto &thread : threads)
        thread.join();

    CHECK(sink->records.size() == kThreads * kLines);
}
TEST_CASE("Thread changing level and other thread read it")
{
    nitro::Logger logger;
    auto owner = std::make_unique<TestSink>();
    auto *sink = owner.get();
    logger.addSink(std::move(owner));

    constexpr int kThreads = 4;
    constexpr int kLines = 1000;

    std::vector<std::thread> threads;
    std::thread changer([&logger]
                        {
    for (int i = 0; i < kLines; i++)
        logger.setLevel("vulkan", i % 2 ? nitro::LogLevel::Warn : nitro::LogLevel::Trace); });
    for (int t = 0; t < kThreads; t++)
        threads.emplace_back([&logger, t]
                             {
            for (int i = 0; i < kLines; i++)
               {
                 logger.log(nitro::LogLevel::Info, "vulkan", "{}:{}", t, i);
                 logger.log(nitro::LogLevel::Info, "app", "{}:{}", t, i);
                
                } });

    for (auto &thread : threads)
        thread.join();
    changer.join();
    const auto appLines = std::ranges::count_if(sink->records,
                                                [](const Captured &r)
                                                { return r.category == "app"; });
    CHECK(appLines == kThreads * kLines);
}