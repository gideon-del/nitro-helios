#pragma once
#include <span>
#include "nitro-geometry/vertex.h"
#include <cstdint>
#include <string_view>

namespace nitro::renderer
{
    struct MeshDesc
    {
        std::span<const geometry::Vertex> vertices;
        std::span<const uint32_t> indices;
        std::string_view debugName = "Mesh";
    };
} // namespace nitro::renderer
