#pragma once
#include "nitro-core/types/pool.h"
#include <glm/glm.hpp>
#include "texture.h"
namespace nitro::assets
{

    struct MaterialParameters
    {

        glm::vec4 albedo = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
        glm::vec4 emissive{0.0f, 0.0f, 0.0f, 1.0f};
        float metallic = 0.0f;
        float roughness = 0.0f;

        bool operator==(const MaterialParameters &o) const = default;
    };

    struct MaterialTextures
    {
        TextureHandle albedo{},
            normalMap{},
            metallicRoughness{},
            occlusionMap{},
            emissive{};
        bool operator==(const MaterialTextures &o) const = default;
    };

    struct Material
    {
        MaterialParameters parameters;
        MaterialTextures textures;

        bool operator==(const Material &o) const = default;
    };

    using MaterialAssetHandle = Handle<AssetEntry<Material>>;
    using MaterialAssetHandleHash = HandleHash<AssetEntry<Material>>;

} // namespace nitro::assets
