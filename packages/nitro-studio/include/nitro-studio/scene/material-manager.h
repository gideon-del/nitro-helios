#pragma once
#include <nitro-rhi/rhi.h>
#include <glm/glm.hpp>
#include "handles.h"
#include "nitro-assets/manager.h"
#include "nitro-studio/cache/gpu-resource-cache.h"
#include <nitro-rhi/rhi-constants.h>
#include "nitro-renderer/scene-renderer.h"
namespace nitro::studio
{

    class MaterialManager
    {
    public:
        MaterialManager(std::shared_ptr<assets::AssetManager> assetManager, std::shared_ptr<GPUResourceCache> gpuResourceCache, renderer::SceneRenderer &renderer);
        ~MaterialManager();
        renderer::GPUMaterialHandle addMaterial(const assets::MaterialAssetHandle &handle);
        const assets::Material *getAsset(const renderer::GPUMaterialHandle handle);
        void update(const renderer::GPUMaterialHandle handle, const assets::Material &asset);
        std::optional<assets::MaterialAssetHandle> getAssetHandle(const renderer::GPUMaterialHandle &handle);
        void clear();

    private:
        renderer::MaterialDesc createDesc(const assets::Material &asset);
        renderer::SceneRenderer &m_renderer;
        std::shared_ptr<assets::AssetManager> m_assetManager;
        std::shared_ptr<GPUResourceCache> m_gpuResourceCache;
        std::unordered_map<assets::MaterialAssetHandle, renderer::GPUMaterialHandle, assets::MaterialAssetHandleHash> m_assetToGpu;
        std::unordered_map<renderer::GPUMaterialHandle, assets::MaterialAssetHandle, renderer::GPUMaterialHandleHash> m_gpuToAsset;
    };

} // namespace nitro::studio
