#pragma once
#include <string_view>
#include <cstdint>
namespace nitro::renderer
{
    inline constexpr std::string_view kLogCategory = "renderer";
    static constexpr uint32_t INVALID_RESOURCE_INDEX = 0xFFFFFFFFu;
    static constexpr uint32_t kMaxMaterialTextures = 1024;
} // namespace nitro::renderer
