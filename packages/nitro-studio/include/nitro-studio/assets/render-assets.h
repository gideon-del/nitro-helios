#pragma once
#include "nitro-renderer/handles.h"
#include "nitro-renderer/scene-renderer.h"
#include "nitro-assets/manager.h"
#include "nitro-core/utils.h"
#include "nitro-rhi/rhi-device.h"
#include <unordered_map>
#include <optional>
#include <filesystem>
namespace nitro::studio
{
    struct TextureKey
    {
        assets::TextureHandle handle;
        rhi::TextureDesc::ImageFormat format;

        bool operator==(const TextureKey &o) const = default;
    };

    struct TextureKeyHash
    {
        size_t operator()(const TextureKey &key) const
        {
            size_t seed = 0;
            hashCombine(seed, assets::TextureHandleHash{}(key.handle));
            hashCombine(seed, std::hash<uint64_t>{}(static_cast<uint64_t>(key.format)));

            return seed;
        }
    };
    struct RenderTextureInfo
    {
        std::string name;
        assets::TextureHandle asset;
        rhi::RHITextureHandle gpu;
    };

    class RenderAssets
    {
    public:
        RenderAssets(rhi::RHIDevice &device, renderer::SceneRenderer &renderer, assets::AssetManager &assetManager);
        ~RenderAssets();
        renderer::GPUMeshHandle mesh(const assets::MeshAssetHandle handle);
        renderer::GPUMaterialHandle material(const assets::MaterialAssetHandle handle);
        renderer::GPUEnvironmentHandle environment(const std::filesystem::path &path);
        void update(const assets::MaterialAssetHandle handle, const assets::Material &edited);
        void clear();
        void destroyCurrentEnvironment()
        {
            if (!m_currentEnvironment.isValid())
                return;

            m_renderer.destroyEnvironment(m_currentEnvironment);
            m_currentEnvironment = {};
        }

        std::optional<assets::MeshAssetHandle> assetOf(const renderer::GPUMeshHandle handle) const;
        std::optional<assets::MaterialAssetHandle> assetOf(const renderer::GPUMaterialHandle handle) const;

        std::optional<renderer::GPUMeshHandle> handleOf(const assets::MeshAssetHandle handle) const;
        std::optional<renderer::GPUMaterialHandle> handleOf(const assets::MaterialAssetHandle handle) const;
        std::optional<rhi::RHITextureHandle> findTexture(const assets::TextureHandle handle, const rhi::TextureDesc::ImageFormat format) const;

        std::vector<RenderTextureInfo> texturesWithFormat(const rhi::TextureDesc::ImageFormat format) const;

    private:
        renderer::MeshDesc createDesc(const assets::Mesh &mesh);
        renderer::MaterialDesc createDesc(const assets::Material &material);
        rhi::RHITextureHandle handleOf(const assets::TextureHandle handle, const rhi::TextureDesc::ImageFormat format);

        rhi::RHIDevice &m_device;
        renderer::SceneRenderer &m_renderer;
        assets::AssetManager &m_assetManager;

        std::unordered_map<renderer::GPUMeshHandle, assets::MeshAssetHandle, renderer::GPUMeshHandleHash> m_gpuMeshToAsset;
        std::unordered_map<assets::MeshAssetHandle, renderer::GPUMeshHandle, assets::MeshAssetHandleHash> m_assetToGPUMesh;

        std::unordered_map<renderer::GPUMaterialHandle, assets::MaterialAssetHandle, renderer::GPUMaterialHandleHash> m_gpuMaterialToAsset;
        std::unordered_map<assets::MaterialAssetHandle, renderer::GPUMaterialHandle, assets::MaterialAssetHandleHash> m_assetToGPUMaterial;

        std::unordered_map<TextureKey, rhi::RHITextureHandle, TextureKeyHash> m_textures;
        renderer::GPUEnvironmentHandle m_currentEnvironment;
    };
} // namespace nitro::studio
