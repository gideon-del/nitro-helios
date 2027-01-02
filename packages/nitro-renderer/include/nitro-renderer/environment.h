#pragma once
#include <cstddef>
#include <span>
#include "nitro-core/types/size.h"

namespace nitro::renderer
{

    struct EnvironmentDesc
    {
        std::span<const float> pixels;
        Extent2D size;
        uint32_t prefilterMipCount = 5;
    };
} // namespace nitro::renderer
