#pragma once

#include "nitro-core/logs/sink.h"
#include <vector>
struct Captured
{
    nitro::LogLevel level;
    std::string category;
    std::string message;
};

class TestSink : public nitro::ISink
{
public:
    std::vector<Captured> records;

private:
    void onWrite(const nitro::LogRecord &r) override
    {
        records.push_back({r.level, std::string(r.category), std::string(r.message)});
    }
};