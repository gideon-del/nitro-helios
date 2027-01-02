#include <catch2/catch_test_macros.hpp>
#include "nitro-core/logs/logger.h"
#include "nitro-core/logs/ring-buffer-sink.h"
#include <thread>
#include <vector>
#include <string>
#include <algorithm>
#include <memory>

TEST_CASE("Drops the oldest when full")
{
    nitro::Logger logger;

    constexpr int kCapacity = 3;
    auto owner = std::make_unique<nitro::RingBufferSink>(kCapacity);
    auto *sink = owner.get();

    logger.addSink(std::move(owner));

    auto pushLog = [&](int i)
    {
        logger.log(nitro::LogLevel::Info, "app", "{}", i);
    };

    for (int i = 1; i <= 5; i++)
    {
        pushLog(i);
    }

    auto snapshot = sink->snapshot();
    REQUIRE(snapshot.size() == kCapacity);

    CHECK(snapshot[0].message == "3");
    CHECK(snapshot[1].message == "4");
    CHECK(snapshot[2].message == "5");
}

TEST_CASE("Keeps everything when it isn't full")
{
    nitro::Logger logger;

    constexpr int kCapacity = 3;
    auto owner = std::make_unique<nitro::RingBufferSink>(kCapacity);
    auto *sink = owner.get();

    logger.addSink(std::move(owner));

    auto pushLog = [&](int i)
    {
        logger.log(nitro::LogLevel::Info, "app", "{}", i);
    };

    for (int i = 1; i <= 2; i++)
    {
        pushLog(i);
    }

    auto snapshot = sink->snapshot();
    REQUIRE(snapshot.size() == 2);

    CHECK(snapshot[0].message == "1");
    CHECK(snapshot[1].message == "2");
}

TEST_CASE("Safe to read while others write")
{
    nitro::Logger logger;

    constexpr int kCapacity = 100;
    auto owner = std::make_unique<nitro::RingBufferSink>(kCapacity);
    auto *sink = owner.get();

    logger.addSink(std::move(owner));

    constexpr int kThreads = 4;
    constexpr int kLines = 1000;

    std::vector<std::thread> threads;
    size_t maxSize = 0;
    std::thread checker([&sink, &maxSize]
                        {
    for (int i = 0; i < kLines; i++)
      maxSize =   std::max(sink->snapshot().size(), maxSize); });
    for (int t = 0; t < kThreads; t++)
    {
        threads.emplace_back([&logger, t]
                             {
 for (int i = 0; i < kLines; i++)
                logger.log(nitro::LogLevel::Info, "app", "{}:{}", t, i); });
    }

    for (auto &thread : threads)
        thread.join();
    checker.join();

    CHECK(maxSize <= kCapacity);
    CHECK(sink->snapshot().size() == kCapacity);
}