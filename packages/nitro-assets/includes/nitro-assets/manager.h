#pragma once
#include "nitro-assets/importers/texture-importer.h"
#include "nitro-assets/registry.h"
#include "mesh.h"
#include "material.h"
#include "json.hpp"
#include <fstream>
#include "nitro-core/timers/scoped-timer.h"
#include <type_traits>

namespace nitro::assets
{

    using json = nlohmann::json;

    class AssetManager
    {
        AssetRegistry<Texture> m_textureRegistry;
        AssetRegistry<Mesh> m_meshRegistry;
        AssetRegistry<Material> m_materialRegistry;

    public:
        ~AssetManager()
        {
            clear();
        }
        TextureHandle import(const std::filesystem::path &path, const std::string_view name = "Texture")
        {
            return import(AssetId::generate(), path, name);
        };
        TextureHandle import(const AssetId &id, const std::filesystem::path &path, const std::string_view name = "Texture")
        {
            auto existingHandle = m_textureRegistry.getAssetHandle(path);

            if (existingHandle)
            {
                return *existingHandle;
            }

            TextureImporter importer;

            auto texture = importer.import(path);
            texture.name = std::string(name);

            return m_textureRegistry.registerAsset(id, path.filename(), OptionalAssetPath{path}, AssetType::Texture, std::make_unique<Texture>(std::move(texture)));
        };

        MeshAssetHandle registerMesh(std::unique_ptr<Mesh> mesh)
        {

            return registerMesh(AssetId::generate(), std::move(mesh));
        };
        MeshAssetHandle registerMesh(const AssetId &id, std::unique_ptr<Mesh> mesh)
        {
            mesh->computeBounds();
            auto name = mesh->name;
            return m_meshRegistry.registerAsset(
                id,
                name,
                std::nullopt,
                AssetType::Mesh,
                std::move(mesh));
        };

        MaterialAssetHandle registerMaterial(std::unique_ptr<Material> material, std::string name)
        {

            return registerMaterial(AssetId::generate(), std::move(material), name);
        }
        MaterialAssetHandle registerMaterial(const AssetId &id, std::unique_ptr<Material> material, std::string name)
        {

            return m_materialRegistry.registerAsset(
                id,
                name,
                std::nullopt,
                AssetType::Material,
                std::move(material));
        }

        const Texture *getAsset(const TextureHandle &handle) const
        {
            return m_textureRegistry.getAsset(handle);
        }
        const Mesh *getAsset(const MeshAssetHandle &handle) const
        {
            return m_meshRegistry.getAsset(handle);
        }
        const Material *getAsset(const MaterialAssetHandle &handle) const
        {
            return m_materialRegistry.getAsset(handle);
        }
        Texture *getAsset(const TextureHandle &handle)
        {
            return m_textureRegistry.getAsset(handle);
        }
        Mesh *getAsset(const MeshAssetHandle &handle)
        {
            return m_meshRegistry.getAsset(handle);
        }
        Material *getAsset(const MaterialAssetHandle &handle)
        {
            return m_materialRegistry.getAsset(handle);
        }

        void destroyAsset(const TextureHandle &handle)
        {
            m_textureRegistry.destroyAsset(handle);
        }
        void destroyAsset(const MeshAssetHandle &handle)
        {
            m_meshRegistry.destroyAsset(handle);
        }
        void destroyAsset(const MaterialAssetHandle &handle)
        {
            m_materialRegistry.destroyAsset(handle);
        }

        void forEach(std::function<void(const MaterialAssetHandle &, const Material &, const AssetInfo &)> &&cb) const
        {
            m_materialRegistry.forEachEntry([&](const MaterialAssetHandle &handle, const Material &material, const AssetInfo &info)
                                            { cb(handle, material, info); });
        }
        void forEach(std::function<void(const MeshAssetHandle &, const Mesh &, const AssetInfo &)> &&cb) const
        {
            m_meshRegistry.forEachEntry([&](const MeshAssetHandle &handle, const Mesh &mesh, const AssetInfo &info)
                                        { cb(handle, mesh, info); });
        }
        void forEach(std::function<void(const TextureHandle &handle, const Texture &, const AssetInfo &)> &&cb) const
        {
            m_textureRegistry.forEachEntry([&](const TextureHandle &handle, const Texture &texture, const AssetInfo &info)
                                           { cb(handle, texture, info); });
        }

        void clear(){

            {NITRO_SCOPED_TIMER("assets: textures");
        m_textureRegistry.clear();
    }
    {
        NITRO_SCOPED_TIMER("assets: meshes");
        m_meshRegistry.clear();
    }
    {
        NITRO_SCOPED_TIMER("assets: materials");
        m_materialRegistry.clear();
    }
};

void serialize(json &serializer, const std::filesystem::path &outputPath)
{

    auto binaryPath = outputPath;
    binaryPath.replace_extension(".bin");

    std::ofstream binary(binaryPath, std::ios::binary);

    if (!binary)
        throw std::runtime_error("Failed to create asset binary file");
    binary.exceptions(
        std::ios::failbit |
        std::ios::badbit);
    serializer["vertexStride"] = sizeof(geometry::Vertex);
    auto &assets = serializer["assets"];

    assets["textures"] = json::object();

    m_textureRegistry.forEachEntry(
        [&](const TextureHandle &h, const Texture &texture, const AssetInfo &info)
        {
            auto &asset = assets["textures"][info.id.toString()];

            asset["name"] = texture.name;

            if (info.path)
                asset["path"] = info.path->generic_string();
            else
                asset["path"] = nullptr;
        });

    assets["materials"] = json::object();

    m_materialRegistry.forEachEntry(
        [&](const MaterialAssetHandle &handle, const Material &material, const AssetInfo &info)
        {
            auto &asset = assets["materials"][info.id.toString()];

            asset["name"] = info.name;

            if (info.path)
                asset["path"] = info.path->generic_string();
            else
                asset["path"] = nullptr;

            asset["parameters"] = {
                {"albedo", {material.parameters.albedo.x, material.parameters.albedo.y, material.parameters.albedo.z, material.parameters.albedo.w}},
                {"emissive", {material.parameters.emissive.x, material.parameters.emissive.y, material.parameters.emissive.z, material.parameters.emissive.w}},
                {"metallic", material.parameters.metallic},
                {"roughness", material.parameters.roughness}};

            asset["textures"] = {
                {"albedo", assetIdToJSON(material.textures.albedo)},
                {"normal", assetIdToJSON(material.textures.normalMap)},
                {"occlusion", assetIdToJSON(material.textures.occlusionMap)},
                {"metallicRoughness", assetIdToJSON(material.textures.metallicRoughness)},
                {"emission", assetIdToJSON(material.textures.emissive)},
            };
        });

    assets["meshes"] = json::object();

    m_meshRegistry.forEachEntry(
        [&](const MeshAssetHandle &handle, const Mesh &mesh, const AssetInfo &info)
        {
            auto &asset = assets["meshes"][info.id.toString()];

            asset["name"] = info.name;

            if (info.path)
                asset["path"] = info.path->generic_string();
            else
                asset["path"] = nullptr;

            auto vertexOffset = static_cast<uint64_t>(binary.tellp());

            binary.write(
                reinterpret_cast<const char *>(mesh.vertices.data()),
                mesh.vertices.size() * sizeof(geometry::Vertex));

            auto indexOffset = static_cast<uint64_t>(binary.tellp());

            binary.write(
                reinterpret_cast<const char *>(mesh.indices.data()),
                mesh.indices.size() * sizeof(uint32_t));

            asset["vertices"] = {
                {"offset", vertexOffset},
                {"count", static_cast<uint64_t>(mesh.vertices.size())}};

            asset["indices"] = {
                {"offset", indexOffset},
                {"count", static_cast<uint64_t>(mesh.indices.size())}};

            asset["aabb"] = {
                {"min", {
                            mesh.aabbMin.x,
                            mesh.aabbMin.y,
                            mesh.aabbMin.z,
                        }},
                {"max", {
                            mesh.aabbMax.x,
                            mesh.aabbMax.y,
                            mesh.aabbMax.z,
                        }

                },

                {"radius", mesh.boundingSphereRadius}

            };
        });
};

void load(const json &serializer, const std::filesystem::path &path)
{

    auto vertexStride = serializer.at("vertexStride").get<uint64_t>();
    if (vertexStride !=
        sizeof(geometry::Vertex))
    {
        throw std::runtime_error(
            "Incompatible vertex format");
    }
    auto binaryPath = path;
    binaryPath.replace_extension(".bin");

    std::ifstream binary(binaryPath, std::ios::binary);

    if (!binary)
        throw std::runtime_error(
            "Failed to open asset binary file: " + binaryPath.string());
    binary.exceptions(
        std::ios::failbit |
        std::ios::badbit);
    const auto &assets = serializer.at("assets");

    const auto &textures = assets.at("textures");
    const auto &materials = assets.at("materials");
    const auto &meshes = assets.at("meshes");

    for (const auto &[id, asset] : textures.items())
    {

        auto textureId = AssetId::parse(id);

        if (!textureId)
            continue;

        if (!asset.at("path").is_null())
        {
            std::filesystem::path path =
                asset.at("path").get<std::string>();

            import(*textureId, path, asset.at("name").get<std::string>());
        }
    }

    for (const auto &[id, asset] : materials.items())
    {

        auto materialId = AssetId::parse(id);

        if (!materialId)
            continue;

        auto material = std::make_unique<Material>();

        const auto &parameters = asset.at("parameters");
        const auto &albedo = parameters.at("albedo");

        auto name = asset.at("name").get<std::string>();
        material->parameters.albedo = {
            albedo[0].get<float>(),
            albedo[1].get<float>(),
            albedo[2].get<float>(),
            albedo[3].get<float>(),
        };

        if (parameters.contains("emissive"))
        {
            const auto &emissive = parameters.at("emissive");
            material->parameters.emissive = {
                emissive[0].get<float>(),
                emissive[1].get<float>(),
                emissive[2].get<float>(),
                emissive[3].get<float>(),
            };
        }
        auto texHandle = [&](const char *key) -> TextureHandle
        {
            const auto &v = asset.at("textures").at(key);
            return v.is_null() ? TextureHandle{} : getTextureHandle(v.get<std::string>());
        };

        material->parameters.metallic = parameters.at("metallic").get<float>();
        material->parameters.roughness = parameters.at("roughness").get<float>();

        const auto &textures = asset.at("textures");

        material->textures.albedo = texHandle("albedo");
        material->textures.normalMap = texHandle("normal");
        material->textures.metallicRoughness = texHandle("metallicRoughness");
        material->textures.occlusionMap = texHandle("occlusion");
        material->textures.emissive = texHandle("emission");

        m_materialRegistry.registerAsset(
            *materialId,
            name,
            std::nullopt,
            AssetType::Material,
            std::move(material)

        );
    }

    for (const auto &[id, asset] : meshes.items())
    {

        auto meshId = AssetId::parse(id);

        if (!meshId)
            continue;

        auto mesh = std::make_unique<Mesh>();
        mesh->name = asset.at("name").get<std::string>();

        // Vertices
        const auto &vertexInfo = asset.at("vertices");

        uint64_t vertexOffset =
            vertexInfo.at("offset").get<uint64_t>();

        uint64_t vertexCount =
            vertexInfo.at("count").get<uint64_t>();

        binary.seekg(vertexOffset, std::ios::beg);

        mesh->vertices.resize(vertexCount);

        binary.read(
            reinterpret_cast<char *>(mesh->vertices.data()),
            vertexStride * vertexCount);

        // Indices
        const auto &indexInfo = asset.at("indices");

        uint64_t indexOffset =
            indexInfo.at("offset").get<uint64_t>();

        uint64_t indexCount =
            indexInfo.at("count").get<uint64_t>();

        binary.seekg(indexOffset, std::ios::beg);

        mesh->indices.resize(indexCount);
        binary.read(
            reinterpret_cast<char *>(mesh->indices.data()),
            sizeof(uint32_t) * indexCount);

        const auto &aabb = asset.at("aabb");

        const auto &min = aabb.at("min");
        const auto &max = aabb.at("max");

        mesh->aabbMin = {
            min[0].get<float>(),
            min[1].get<float>(),
            min[2].get<float>()};

        mesh->aabbMax = {
            max[0].get<float>(),
            max[1].get<float>(),
            max[2].get<float>()};

        mesh->boundingSphereRadius =
            aabb.at("radius").get<float>();

        m_meshRegistry.registerAsset(
            *meshId,
            mesh->name,
            std::nullopt,
            AssetType::Mesh,
            std::move(mesh));
    }
};

json assetIdToJSON(const TextureHandle &handle)
{
    auto id = m_textureRegistry.idOf(handle);

    if (!id)
        return json(nullptr);

    return json(id->toString());
}
json assetIdToJSON(const MaterialAssetHandle &handle)
{
    auto id = m_materialRegistry.idOf(handle);
    if (!id)
        return json(nullptr);

    return json(id->toString());
}
json assetIdToJSON(const MeshAssetHandle &handle)
{
    auto id = m_meshRegistry.idOf(handle);

    if (!id)
        return json(nullptr);

    return json(id->toString());
}
std::optional<MeshAssetHandle> meshHandle(const AssetId &id)
{
    return m_meshRegistry.getAssetHandle(id);
}
std::optional<MaterialAssetHandle> materialHandle(const AssetId &id)
{
    return m_materialRegistry.getAssetHandle(id);
}

template <typename T>
bool rename(const Handle<AssetEntry<T>> &h, std::string name)
{
    return registry<T>().rename(h, std::move(name));
}
template <typename T>
const AssetInfo *info(const Handle<AssetEntry<T>> &h) const
{
    return registry<T>().info(h);
}

private:
template <typename T>
auto &registry()
{
    if constexpr (std::is_same_v<T, Texture>)
        return m_textureRegistry;
    else if constexpr (std::is_same_v<T, Mesh>)
        return m_meshRegistry;
    else
        return m_materialRegistry;
}
template <typename T>
const auto &registry() const
{
    if constexpr (std::is_same_v<T, Texture>)
        return m_textureRegistry;
    else if constexpr (std::is_same_v<T, Mesh>)
        return m_meshRegistry;
    else
        return m_materialRegistry;
}
TextureHandle getTextureHandle(const std::string_view uuidString)
{
    auto id = AssetId::parse(uuidString);

    if (!id)
    {
        return TextureHandle{};
    }

    auto handle = m_textureRegistry.getAssetHandle(*id);

    return handle.has_value() ? *handle : TextureHandle{};
}
}
;

} // namespace nitro::assets
