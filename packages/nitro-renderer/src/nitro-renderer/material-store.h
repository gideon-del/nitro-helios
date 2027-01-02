#pragma once
#include "nitro-renderer/material.h"
#include "nitro-renderer/constants.h"
#include "nitro-frame/resources/resource-types.h"
#include "nitro-frame/resources/resource-manager.h"
#include "nitro-rhi/rhi-device.h"
#include "nitro-rhi/rhi-descriptor-set.h"
#include "nitro-rhi/rhi-descriptor-layout.h"
#include "nitro-rhi/rhi-texture.h"
#include "nitro-renderer/handles.h"
#include <glm/glm.hpp>
#include <cstdint>
#include <bitset>
#include <unordered_map>
namespace nitro::renderer
{

    struct GPUMaterialTexture
    {
        uint32_t albedo = INVALID_RESOURCE_INDEX,
                 normalMap = INVALID_RESOURCE_INDEX,
                 metallicRoughness = INVALID_RESOURCE_INDEX,
                 occlusionMap = INVALID_RESOURCE_INDEX,
                 emissive = INVALID_RESOURCE_INDEX;
        uint32_t _pads[3];
    };

    struct GPUMaterialParameters
    {
        glm::vec4 albedo{0.0f, 0.0f, 0.0f, 1.0f};
        glm::vec4 emissive{0.0f, 0.0f, 0.0f, 1.0f};
        float metallic = 0.0f;
        float roughness = 0.0f;
        float _pads[2];
    };

    struct GPUMaterial
    {
        GPUMaterialTexture textures;
        GPUMaterialParameters parameters;
    };
    static_assert(sizeof(GPUMaterial) == 80);
    struct MaterialEntry
    {
        MaterialTextures textures;
        MaterialParameters parameters;
        GPUMaterialTexture slot;
    };

    class MaterialStore
    {
    public:
        explicit MaterialStore(rhi::RHIDevice &device);
        ~MaterialStore();

        GPUMaterialHandle create(const MaterialDesc &desc);
        void update(const GPUMaterialHandle handle, const MaterialDesc &desc);
        void destroy(const GPUMaterialHandle handle);

        void flush(frame::ResourceManager &resourceManager, const frame::ResourceFrameInfo &info);

        bool contains(const GPUMaterialHandle handle) const { return m_entries.get(handle) != nullptr; }

        const rhi::DescriptorSetHandle descriptorSetHandle() const { return m_descriptorSet; }
        const rhi::RHIDescriptorLayoutHandle descriptorLayoutHandle() const { return m_descriptorLayout; }
        rhi::RHIDescriptorSet *descriptorSet() const { return m_device.resolve(m_descriptorSet); }
        const frame::PhysicalBufferHandle materialBuffer() const { return m_materialBuffer; }
        uint64_t version() const { return m_version; }
        uint32_t indexOf(GPUMaterialHandle h) const
        {
            return contains(h) ? h.index : m_default.index;
        }

    private:
        void markBufferChange()
        {
            m_dirty.set();
        }

        void markTextureChange()
        {
            m_textureChanged = true;
            markBufferChange();
        }
        void increaseVersion()
        {
            m_version++;
        }

        uint32_t getSlot(std::unordered_map<rhi::RHITextureHandle, uint32_t, rhi::RHITextureHandleHash> &cache, std::vector<rhi::RHITexture *> &textures, const rhi::RHITextureHandle handle);
        rhi::RHIDevice &m_device;

        ResourcePool<MaterialEntry, GPUMaterialTag> m_entries;

        GPUMaterialHandle m_default;

        frame::PhysicalBufferHandle m_materialBuffer{};
        size_t m_materialCapacity = 1024;

        rhi::RHIDescriptorLayoutHandle m_descriptorLayout;
        rhi::DescriptorSetHandle m_descriptorSet;

        bool m_textureChanged = false;
        uint64_t m_version = 1;
        std::bitset<rhi::kMaxFramesInFlight> m_dirty;
    };
} // namespace nitro::renderer
