#include "nitro-renderer/material-store.h"
#include "nitro-core/logs/logs.h"
namespace nitro::renderer
{
    MaterialStore::MaterialStore(rhi::RHIDevice &device) : m_device(device)
    {
        m_default = create(MaterialDesc{});

        std::vector<rhi::RHIDescriptorBinding> bindings{
            {.type = rhi::RHIDescriptorBinding::Type::Texture,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             .binding = 0,
             .isBindlessArray = true,
             .bindlessCount = kMaxMaterialTextures},
            {.type = rhi::RHIDescriptorBinding::Type::SingleSampler,
             .stage = rhi::RHIDescriptorBinding::ShaderStage::Fragment,
             .binding = 1},
        };

        m_descriptorLayout = m_device.create(bindings);
    }

    MaterialStore::~MaterialStore()
    {
        m_device.destroy(m_descriptorSet);
        m_device.destroy(m_descriptorLayout);
    }

    GPUMaterialHandle MaterialStore::create(const MaterialDesc &desc)
    {
        MaterialEntry entry;
        entry.textures = desc.textures;
        entry.parameters = desc.parameters;

        auto handle = m_entries.emplace(entry);

        markTextureChange();
        increaseVersion();
        return handle;
    }

    void MaterialStore::destroy(const GPUMaterialHandle handle)
    {
        if (handle == m_default || !contains(handle))
            return;
        m_entries.free(handle);

        markTextureChange();
        increaseVersion();
    }

    void MaterialStore::update(const GPUMaterialHandle handle, const MaterialDesc &desc)
    {
        if (!contains(handle))
            return;

        auto *material = m_entries.get(handle);

        if (material->textures != desc.textures)
        {
            material->textures = desc.textures;
            markTextureChange();
        }

        if (material->parameters != desc.parameters)
        {
            material->parameters = desc.parameters;
            markBufferChange();
        }
    }

    uint32_t MaterialStore::getSlot(std::unordered_map<rhi::RHITextureHandle, uint32_t, rhi::RHITextureHandleHash> &cache,
                                    std::vector<rhi::RHITexture *> &textures,
                                    const rhi::RHITextureHandle handle)
    {
        if (auto it = cache.find(handle); it != cache.end())
        {
            return it->second;
        }

        uint32_t slot = INVALID_RESOURCE_INDEX;

        if (textures.size() >= kMaxMaterialTextures)
            log::error(kLogCategory, "Too many material textures (max {})", kMaxMaterialTextures);
        else if (auto *texture = m_device.resolve(handle))
        {
            slot = uint32_t(textures.size());
            textures.push_back(texture);
        }

        cache[handle] = slot;
        return cache[handle];
    }
    void MaterialStore::flush(frame::ResourceManager &resourceManager, const frame::ResourceFrameInfo &info)
    {

        if (m_textureChanged)
        {

            std::vector<rhi::RHITexture *> textures;
            std::unordered_map<rhi::RHITextureHandle, uint32_t, rhi::RHITextureHandleHash> textureCache;

            m_entries.forEach([&](const GPUMaterialHandle handle, MaterialEntry &entry)
                              {
                                  entry.slot.albedo = getSlot(textureCache, textures, entry.textures.albedo);
                                  entry.slot.normalMap = getSlot(textureCache, textures, entry.textures.normalMap);
                                  entry.slot.occlusionMap = getSlot(textureCache, textures, entry.textures.occlusionMap);
                                  entry.slot.metallicRoughness = getSlot(textureCache, textures, entry.textures.metallicRoughness);
                                  entry.slot.emissive = getSlot(textureCache, textures, entry.textures.emissive); });

            m_device.destroy(m_descriptorSet);

            m_descriptorSet = m_device.create(m_descriptorLayout);

            auto *set = m_device.resolve(m_descriptorSet);
            if (!textures.empty())
                set->writeBindlessTextures(textures, 0);
            set->writeSampler(m_device.defaultSamplers().anisotropicRepeat, 1);
            set->commit();
            m_textureChanged = false;
        }

        if (m_materialCapacity < m_entries.capacity())
        {
            m_materialCapacity = 2 * m_entries.capacity();
            markBufferChange();
        }

        rhi::BufferDesc materialBufferDesc;
        materialBufferDesc.storage = rhi::BufferDesc::StorageMode::Shared;
        materialBufferDesc.usage = rhi::BufferDesc::Usage::Storage;

        frame::GPUResourceOptions options;
        options.scope = frame::ResourceScope::Global;
        options.instanceType = frame::ResourceInstanceType::PerFrame;
        options.lifetime = frame::ResourceLifetimeType::Persistent;

        m_materialBuffer = resourceManager.createBuffer("GPUMaterial Buffer", materialBufferDesc, frame::ResourceSize::bufferAbsolute(sizeof(GPUMaterial) * m_materialCapacity), options);
        resourceManager.build();

        if (m_dirty.test(info.rhiFrame))
        {

            auto *gpu = static_cast<GPUMaterial *>(resourceManager.get(m_materialBuffer, info)->mapped());
            m_entries.forEach([&](const GPUMaterialHandle handle, const MaterialEntry &entry)
                              {
                               GPUMaterial material;
                               material.parameters.albedo   = entry.parameters.albedo;     
                               material.parameters.emissive   = entry.parameters.emissive;     
                               material.parameters.roughness   = entry.parameters.roughness;     
                               material.parameters.metallic   = entry.parameters.metallic;  
                               
                               
                               material.textures = entry.slot;

                               gpu[handle.index] = material; });

            m_dirty.reset(info.rhiFrame);
        }
    }
} // namespace nitro::renderer
