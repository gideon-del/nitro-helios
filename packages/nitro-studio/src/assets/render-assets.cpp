#include "nitro-studio/assets/render-assets.h"
#include "nitro-studio/constants.h"
#include "nitro-core/logs/logs.h"
#include <stb_image.h>
#include <bit>
namespace nitro::studio
{
    RenderAssets::RenderAssets(rhi::RHIDevice &device, renderer::SceneRenderer &renderer, assets::AssetManager &assetManager) : m_device(device), m_renderer(renderer), m_assetManager(assetManager)
    {
    }

    RenderAssets::~RenderAssets()
    {
        clear();
    }

    renderer::GPUMeshHandle RenderAssets::mesh(const assets::MeshAssetHandle handle)
    {

        if (auto it = m_assetToGPUMesh.find(handle); it != m_assetToGPUMesh.end())
        {
            return it->second;
        }

        auto *mesh = m_assetManager.getAsset(handle);

        if (!mesh)
            return {};

        auto gpuHandle = m_renderer.createMesh(createDesc(*mesh));

        if (!gpuHandle.isValid())
            return gpuHandle;
        m_assetToGPUMesh[handle] = gpuHandle;
        m_gpuMeshToAsset[gpuHandle] = handle;

        return gpuHandle;
    }

    renderer::GPUMaterialHandle RenderAssets::material(const assets::MaterialAssetHandle handle)
    {
        if (auto it = m_assetToGPUMaterial.find(handle); it != m_assetToGPUMaterial.end())
        {
            return it->second;
        }

        auto *material = m_assetManager.getAsset(handle);
        if (!material)
            return {};

        auto gpuHandle = m_renderer.createMaterial(createDesc(*material));

        if (!gpuHandle.isValid())
            return gpuHandle;
        m_assetToGPUMaterial[handle] = gpuHandle;
        m_gpuMaterialToAsset[gpuHandle] = handle;

        return gpuHandle;
    }

    renderer::GPUEnvironmentHandle RenderAssets::environment(const std::filesystem::path &path)
    {

        int width, height, channels;
        float *raw = stbi_loadf(path.c_str(), &width, &height, &channels, STBI_rgb_alpha);

        if (!raw)
        {
            log::error(kLogCategory, "Could not load {}", path.string());
            return {};
        }

        renderer::EnvironmentDesc desc{};
        desc.pixels = {raw, size_t(width) * height * 4};
        desc.size = {uint32_t(width), uint32_t(height)};
        auto created = m_renderer.createEnvironment(desc);

        stbi_image_free(raw);

        if (!created.isValid())
            return {};

        m_renderer.destroyEnvironment(m_currentEnvironment);
        m_currentEnvironment = created;

        return created;
    }

    void RenderAssets::update(const assets::MaterialAssetHandle handle, const assets::Material &edited)
    {
        auto *material = m_assetManager.getAsset(handle);

        if (!material)
            return;

        material->parameters = edited.parameters;
        material->textures = edited.textures;

        if (auto it = m_assetToGPUMaterial.find(handle); it != m_assetToGPUMaterial.end())
        {
            m_renderer.updateMaterial(it->second, createDesc(*material));
        }
    }

    void RenderAssets::clear()
    {
        for (auto &[gpuHandle, handle] : m_gpuMeshToAsset)
            m_renderer.destroyMesh(gpuHandle);
        for (auto &[gpuHandle, handle] : m_gpuMaterialToAsset)
            m_renderer.destroyMaterial(gpuHandle);

        for (auto &[key, handle] : m_textures)
            m_device.destroy(handle);

        m_gpuMeshToAsset.clear();
        m_assetToGPUMesh.clear();
        m_gpuMaterialToAsset.clear();
        m_assetToGPUMaterial.clear();
        m_textures.clear();
    }

    std::optional<assets::MeshAssetHandle> RenderAssets::assetOf(const renderer::GPUMeshHandle handle) const
    {
        auto it = m_gpuMeshToAsset.find(handle);

        return it != m_gpuMeshToAsset.end() ? std::optional{it->second} : std::nullopt;
    }

    std::optional<assets::MaterialAssetHandle> RenderAssets::assetOf(const renderer::GPUMaterialHandle handle) const
    {
        auto it = m_gpuMaterialToAsset.find(handle);

        return it != m_gpuMaterialToAsset.end() ? std::optional{it->second} : std::nullopt;
    }
    std::optional<renderer::GPUMeshHandle> RenderAssets::handleOf(const assets::MeshAssetHandle handle) const
    {
        auto it = m_assetToGPUMesh.find(handle);

        return it != m_assetToGPUMesh.end() ? std::optional{it->second} : std::nullopt;
    }
    std::optional<renderer::GPUMaterialHandle> RenderAssets::handleOf(const assets::MaterialAssetHandle handle) const
    {
        auto it = m_assetToGPUMaterial.find(handle);

        return it != m_assetToGPUMaterial.end() ? std::optional{it->second} : std::nullopt;
    }
    std::optional<rhi::RHITextureHandle> RenderAssets::findTexture(const assets::TextureHandle handle, const rhi::TextureDesc::ImageFormat format) const
    {
        auto it = m_textures.find({handle, format});

        return it != m_textures.end() ? std::optional{it->second} : std::nullopt;
    }
    std::vector<RenderTextureInfo> RenderAssets::texturesWithFormat(const rhi::TextureDesc::ImageFormat format) const
    {
        std::vector<RenderTextureInfo> result;

        for (auto &[key, handle] : m_textures)
        {
            auto *texture = m_assetManager.getAsset(key.handle);
            if (!texture)
                continue;
            if (format != key.format)
                continue;
            result.push_back(RenderTextureInfo{
                .name = texture->name,
                .asset = key.handle,
                .gpu = handle});
        }

        return result;
    }

    renderer::MeshDesc RenderAssets::createDesc(const assets::Mesh &mesh)
    {
        renderer::MeshDesc desc;

        desc.vertices = mesh.vertices;
        desc.indices = mesh.indices;
        desc.debugName = mesh.name;

        return desc;
    }

    renderer::MaterialDesc RenderAssets::createDesc(const assets::Material &material)
    {

        renderer::MaterialDesc desc;
        desc.parameters.albedo = material.parameters.albedo;
        desc.parameters.emissive = material.parameters.emissive;
        desc.parameters.roughness = material.parameters.roughness;
        desc.parameters.metallic = material.parameters.metallic;

        desc.textures.albedo = handleOf(material.textures.albedo, rhi::TextureDesc::ImageFormat::ColorSRGB8);
        desc.textures.emissive = handleOf(material.textures.emissive, rhi::TextureDesc::ImageFormat::ColorSRGB8);
        desc.textures.normalMap = handleOf(material.textures.normalMap, rhi::TextureDesc::ImageFormat::ColorRGBA8);
        desc.textures.metallicRoughness = handleOf(material.textures.metallicRoughness, rhi::TextureDesc::ImageFormat::ColorRGBA8);
        desc.textures.occlusionMap = handleOf(material.textures.occlusionMap, rhi::TextureDesc::ImageFormat::ColorRGBA8);

        return desc;
    }

    rhi::RHITextureHandle RenderAssets::handleOf(const assets::TextureHandle handle, const rhi::TextureDesc::ImageFormat format)
    {

        TextureKey key{handle, format};

        if (auto it = m_textures.find(key); it != m_textures.end())
            return it->second;

        auto *assetTexture = m_assetManager.getAsset(handle);

        if (!assetTexture)
            return {};

        if (assetTexture->pixels.empty())
        {
            log::error(kLogCategory, "Asset Texture pixels already emptied");
            return {};
        }
        rhi::TextureDesc desc;
        desc.format = format;
        desc.initialData = assetTexture->pixels.data();
        desc.size = {uint32_t(assetTexture->width), uint32_t(assetTexture->height)};
        desc.mipmaps = std::bit_width(std::max(desc.size.width, desc.size.height));
        desc.usage = rhi::TextureDesc::Usage::ShaderRead | rhi::TextureDesc::Usage::CopySrc | rhi::TextureDesc::Usage::CopyDst;

        auto gpuHandle = m_device.create(desc);
        m_textures[key] = gpuHandle;

        std::vector<uint8_t>().swap(assetTexture->pixels);

        return gpuHandle;
    }

} // namespace nitro::studio
