#pragma once
#include "nitro-rhi/rhi-texture.h"
#include "nitro-renderer/handles.h"
#include "nitro-renderer/environment.h"
#include "nitro-renderer/shader-locator.h"
#include "nitro-rhi/pipeline-cache.h"
#include "nitro-rhi/descriptor-layout-cache.h"
#include "nitro-rhi/rhi-device.h"
#include "nitro-rhi/rhi-command-buffer.h"
#include "nitro-core/types/pool.h"
namespace nitro::renderer
{
    struct EnvironmentEntry
    {
        rhi::RHITextureHandle cubemap, irradianceMap, prefilterMap;
        uint32_t prefilterMipCount = 5;
    };

    class EnvironmentStore
    {
    public:
        EnvironmentStore(rhi::RHIDevice &device, rhi::PipelineCache &pipelineCache, rhi::DescriptorLayoutCache &descriptorLayoutCache, ShaderLocator &shaderLocator);
        ~EnvironmentStore();

        GPUEnvironmentHandle create(const EnvironmentDesc &desc, uint32_t size = 512);
        void destroy(GPUEnvironmentHandle handle);

        bool contains(GPUEnvironmentHandle handle) const { return m_entries.get(handle) != nullptr; };
        const EnvironmentEntry &get(GPUEnvironmentHandle handle) const;
        rhi::RHITextureHandle brdfLUT() const { return m_brdfLUT; };

    private:
        rhi::RHITextureHandle uploadHDR(const EnvironmentDesc &desc);
        void recordCubemap(rhi::RHICommandBuffer &cmd, EnvironmentEntry &entry, const rhi::RHITextureHandle hdrTextureHandle, uint32_t size);
        void recordIrradianceMap(rhi::RHICommandBuffer &cmd, EnvironmentEntry &entry, uint32_t size);
        void recordPrefilterMap(rhi::RHICommandBuffer &cmd, EnvironmentEntry &entry, uint32_t size);

        void recordBRDFLUT(rhi::RHICommandBuffer &cmd);

        rhi::RHIDevice &m_device;
        rhi::PipelineCache &m_pipelineCache;
        rhi::DescriptorLayoutCache &m_descriptorLayoutCache;
        ShaderLocator &m_shaderLocator;

        ResourcePool<EnvironmentEntry, GPUEnvironmentTag> m_entries;

        GPUEnvironmentHandle m_default{};

        rhi::RHITextureHandle m_brdfLUT;
    };

} // namespace nitro::renderer
