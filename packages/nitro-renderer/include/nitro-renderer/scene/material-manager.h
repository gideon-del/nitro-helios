#pragma once
#include <nitro-rhi/rhi.h>
#include <glm/glm.hpp>
#include "handles.h"
#include "nitro-renderer/per-frame.h"
#include "nitro-assets/manager.h"
#include "nitro-renderer/cache/gpu-resource-cache.h"
#include <nitro-rhi/rhi-constants.h>
#include "nitro-renderer/scene-renderer.h"
namespace nitro::renderer
{

    class MaterialManager
    {
    public:
        MaterialManager(std::shared_ptr<assets::AssetManager> assetManager, std::shared_ptr<GPUResourceCache> gpuResourceCache, SceneRenderer &renderer);
        ~MaterialManager();
        GPUMaterialHandle addMaterial(const assets::MaterialAssetHandle &handle);
        const assets::Material *getAsset(const GPUMaterialHandle handle);
        void update(const GPUMaterialHandle handle, const assets::Material &asset);
        std::optional<assets::MaterialAssetHandle> getAssetHandle(const GPUMaterialHandle &handle);
        void clear();

    private:
        MaterialDesc createDesc(const assets::Material &asset);
        SceneRenderer &m_renderer;
        std::shared_ptr<assets::AssetManager> m_assetManager;
        std::shared_ptr<GPUResourceCache> m_gpuResourceCache;
        std::unordered_map<assets::MaterialAssetHandle, GPUMaterialHandle, assets::MaterialAssetHandleHash> m_assetToGpu;
        std::unordered_map<GPUMaterialHandle, assets::MaterialAssetHandle, GPUMaterialHandleHash> m_gpuToAsset;
    };

} // namespace nitro::renderer
