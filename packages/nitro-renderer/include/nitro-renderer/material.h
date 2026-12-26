#pragma once
#include "nitro-rhi/rhi-texture.h"
#include <glm/glm.hpp>
namespace nitro::renderer
{
    struct MaterialTextures
    {
        rhi::RHITextureHandle albedo,
            normalMap,
            metallicRoughness,
            occlusionMap,
            emissive;

        bool operator==(const MaterialTextures &o) const = default;
    };

    struct MaterialParameters
    {

        glm::vec4 albedo{1.0f, 0.0f, 0.0f, 1.0f};
        glm::vec4 emissive{0.0f, 0.0f, 0.0f, 1.0f};
        float metallic = 0.0f;
        float roughness = 0.5f;

        bool operator==(const MaterialParameters &o) const = default;
    };

    struct MaterialDesc
    {
        MaterialTextures textures;
        MaterialParameters parameters;
    };
} // namespace nitro::renderer
