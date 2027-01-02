#include "nitro-studio/application.h"
#include <cstdio>
#include "nitro-core/logs/logs.h"
#include "nitro-core/logs/console-sink.h"
int main()
{

    try
    {

        nitro::logger().addSink(std::make_unique<nitro::ConsoleSink>());
        nitro::logger().setLevel(nitro::LogLevel::Trace);
        nitro::logger().setLevel("vulkan", nitro::LogLevel::Warn);
        nitro::logger().setLevel("timer", nitro::LogLevel::Info);
        nitro::studio::Application app;
        app.run();
    }
    catch (const std::exception &e)
    {
        nitro::log::error("app", "fatal: {}", e.what());
        return 1;
    }
    return 0;
}