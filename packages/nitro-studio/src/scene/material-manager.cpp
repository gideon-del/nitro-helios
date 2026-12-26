#include "nitro-studio/scene/material-manager.h"
#include "nitro-rhi/rhi-constants.h"

namespace nitro::studio
{
    MaterialManager::MaterialManager(std::shared_ptr<assets::AssetManager> assetManager, std::shared_ptr<GPUResourceCache> gpuResourceCache, renderer::SceneRenderer &renderer)
        : m_renderer(renderer),
          m_assetManager(std::move(assetManager)),
          m_gpuResourceCache(gpuResourceCache)
    {
    }

    MaterialManager::~MaterialManager() = default;

    renderer::MaterialDesc MaterialManager::createDesc(const assets::Material &asset)
    {

        renderer::MaterialDesc desc;

        auto handleOf = [&](assets::TextureHandle texture, rhi::TextureDesc::ImageFormat format)
        {
            auto *t = m_gpuResourceCache->get(texture, *m_assetManager, format);
            return t ? t->getHandle() : rhi::RHITextureHandle{};
        };
        desc.textures.albedo = handleOf(asset.textures.albedo, rhi::TextureDesc::ImageFormat::ColorSRGB8);
        desc.textures.normalMap = handleOf(asset.textures.normalMap, rhi::TextureDesc::ImageFormat::ColorRGBA8);
        desc.textures.occlusionMap = handleOf(asset.textures.occlusionMap, rhi::TextureDesc::ImageFormat::ColorRGBA8);
        desc.textures.metallicRoughness = handleOf(asset.textures.metallicRoughness, rhi::TextureDesc::ImageFormat::ColorRGBA8);
        desc.textures.emissive = handleOf(asset.textures.emissive, rhi::TextureDesc::ImageFormat::ColorSRGB8);

        desc.parameters.albedo = asset.parameters.albedo;
        desc.parameters.emissive = asset.parameters.emissive;
        desc.parameters.metallic = asset.parameters.metallic;
        desc.parameters.roughness = asset.parameters.roughness;

        return desc;
    }
    renderer::GPUMaterialHandle MaterialManager::addMaterial(const assets::MaterialAssetHandle &handle)
    {

        auto material = m_assetManager->getAsset(handle);
        if (!material)
        {
            return {};
        };
        if (auto it = m_assetToGpu.find(handle); it != m_assetToGpu.end())
        {
            return it->second;
        }

        auto gpuHandle = m_renderer.createMaterial(createDesc(*material));
        m_assetToGpu[handle] = gpuHandle;
        m_gpuToAsset[gpuHandle] = handle;
        return gpuHandle;
    };

    void MaterialManager::update(const renderer::GPUMaterialHandle handle, const assets::Material &asset)
    {
        auto assetHandle = getAssetHandle(handle);

        if (!assetHandle)
            return;

        auto *material = m_assetManager->getAsset(*assetHandle);

        if (!material)
            return;
        material->parameters = asset.parameters;
        material->textures = asset.textures;

        m_renderer.updateMaterial(handle, createDesc(*material));
    }

    const assets::Material *MaterialManager::getAsset(const renderer::GPUMaterialHandle handle)
    {
        auto assetHandle = getAssetHandle(handle);

        return assetHandle ? m_assetManager->getAsset(*assetHandle) : nullptr;
    }
    std::optional<assets::MaterialAssetHandle> MaterialManager::getAssetHandle(const renderer::GPUMaterialHandle &handle)
    {
        auto it = m_gpuToAsset.find(handle);
        return it == m_gpuToAsset.end() ? std::nullopt : std::optional{it->second};
    }

    void MaterialManager::clear()
    {

        m_assetToGpu.clear();
        for (auto &[gpuHandle, handle] : m_gpuToAsset)
            m_renderer.destroyMaterial(gpuHandle);

        m_gpuToAsset.clear();
        m_gpuResourceCache->clear();
    }
} // namespace nitro::studio
