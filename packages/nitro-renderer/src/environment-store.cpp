#include "nitro-renderer/environment-store.h"
#include "nitro-core/logs/logs.h"
#include "nitro-renderer/constants.h"

namespace nitro::renderer
{
    constexpr uint32_t kIrradianceSize = 64;
    EnvironmentStore::EnvironmentStore(rhi::RHIDevice &device, rhi::PipelineCache &pipelineCache, rhi::DescriptorLayoutCache &descriptorLayoutCache, ShaderLocator &shaderLocator)
        : m_device(device),
          m_pipelineCache(pipelineCache),
          m_descriptorLayoutCache(descriptorLayoutCache),
          m_shaderLocator(shaderLocator)
    {
        auto *cmd = m_device.createCommandBuffer();
        recordBRDFLUT(*cmd);
        device.endCommandBuffer(cmd);
        std::vector<float> black{0.0f, 0.0f, 0.0f, 0.0f};
        EnvironmentDesc desc;
        desc.pixels = black;
        desc.size = {1, 1};
        desc.prefilterMipCount = 1;

        m_default = create(desc, 16);
    }
    EnvironmentStore::~EnvironmentStore()
    {
        m_entries.forEach([&](const GPUEnvironmentHandle handle, const EnvironmentEntry &entry)
                          {
           m_device.destroy(entry.cubemap);
           m_device.destroy(entry.irradianceMap);
           m_device.destroy(entry.prefilterMap); });

        m_entries.clear();
        m_device.destroy(m_brdfLUT);
    }

    GPUEnvironmentHandle EnvironmentStore::create(const EnvironmentDesc &desc, uint32_t size)
    {
        if (desc.pixels.size() != desc.size.width * desc.size.height * 4)
        {
            log::error(kLogCategory, "HDR pixels size does not match the count for the size. Expected {} got {}", desc.size.width * desc.size.height * 4, desc.pixels.size());

            return {};
        }
        auto hdrHandle = uploadHDR(desc);
        auto *cmd = m_device.createCommandBuffer();

        EnvironmentEntry entry;
        entry.prefilterMipCount = desc.prefilterMipCount;
        recordCubemap(*cmd, entry, hdrHandle, size);
        recordIrradianceMap(*cmd, entry, std::min(size, kIrradianceSize));
        recordPrefilterMap(*cmd, entry, size);

        m_device.endCommandBuffer(cmd);
        m_device.destroy(hdrHandle);

        return m_entries.emplace(entry);
    }

    void EnvironmentStore::destroy(GPUEnvironmentHandle handle)
    {
        if (!contains(handle) || m_default == handle)
            return;

        auto *entry = m_entries.get(handle);

        m_device.destroy(entry->cubemap);
        m_device.destroy(entry->irradianceMap);
        m_device.destroy(entry->prefilterMap);

        m_entries.free(handle);
    }

    const EnvironmentEntry &EnvironmentStore::get(GPUEnvironmentHandle handle) const
    {
        if (!contains(handle))
            return *m_entries.get(m_default);

        return *m_entries.get(handle);
    }
    rhi::RHITextureHandle EnvironmentStore::uploadHDR(const EnvironmentDesc &desc)
    {

        rhi::TextureDesc textureDesc;
        textureDesc.format = rhi::TextureDesc::ImageFormat::ColorRGBA32;
        textureDesc.initialData = desc.pixels.data();
        textureDesc.size = {desc.size.width, desc.size.height};
        textureDesc.usage = rhi::TextureDesc::Usage::ShaderRead;

        return m_device.create(textureDesc);
    }

    void EnvironmentStore::recordCubemap(rhi::RHICommandBuffer &cmd, EnvironmentEntry &entry, const rhi::RHITextureHandle hdrTextureHandle, uint32_t size)
    {
        auto *hdrTex = m_device.resolve(hdrTextureHandle);
        rhi::TextureDesc cubemapTextureDesc;
        cubemapTextureDesc.size = {size, size};
        cubemapTextureDesc.format = rhi::TextureDesc::ImageFormat::ColorRGBA16;
        cubemapTextureDesc.type = rhi::TextureDesc::Type::Cube;
        cubemapTextureDesc.usage = rhi::TextureDesc::Usage::Storage | rhi::TextureDesc::Usage::ShaderRead | rhi::TextureDesc::Usage::CopySrc | rhi::TextureDesc::Usage::CopyDst;
        cubemapTextureDesc.mipmaps = floor(log2(size)) + 1;

        entry.cubemap = m_device.create(cubemapTextureDesc);

        std::vector<rhi::RHIDescriptorBinding> binding{
            {rhi::RHIDescriptorBinding::Type::Sampler, rhi::RHIDescriptorBinding::ShaderStage::Compute, 2},
            {rhi::RHIDescriptorBinding::Type::StorageImage, rhi::RHIDescriptorBinding::ShaderStage::Compute, 3}};

        struct CubemapPushConstant
        {
            uint face;
            uint faceSize;
            float _pads[2];
        };

        auto *layout = m_descriptorLayoutCache.get(binding);

        rhi::ComputePipelineDesc computePipelineDesc;
        computePipelineDesc.hasPushConstant = true;
        computePipelineDesc.layouts = {layout->getHandle()};
        computePipelineDesc.pushConstantSize = sizeof(CubemapPushConstant);
        computePipelineDesc.shader = m_shaderLocator.compute("cube-map");

        auto *pipeline = m_pipelineCache.get(computePipelineDesc);

        auto *cubemapTexture = m_device.resolve(entry.cubemap);
        rhi::TextureBarrier textureBarrier{.texture = cubemapTexture,
                                           .to = rhi::ResourceState::ShaderWrite};

        cmd.barrier({{textureBarrier}});

        for (int face = 0; face < 6; face++)
        {

            rhi::RHIDescriptorSet *descriptorSet = m_device.resolve(m_device.create(layout->getHandle()));
            rhi::TextureBinding textureBinding;
            textureBinding.texture = hdrTex;
            textureBinding.sampler = m_device.defaultSamplers().linearRepeat;
            descriptorSet->writeTexture(textureBinding, 2, rhi::ImageLayout::ShaderReadOnly);
            rhi::TextureSubresource subresource{};
            subresource.baseMip = 0;
            subresource.baseLayer = face;
            descriptorSet->writeStorageImage(cubemapTexture, 3, rhi::ImageLayout::General, subresource);
            descriptorSet->commit();

            cmd.bindComputePipeline(pipeline);
            cmd.bindComputeDescriptorSet(descriptorSet, 0);
            CubemapPushConstant pc;
            pc.face = face;
            pc.faceSize = size;
            cmd.setPushConstant(&pc, sizeof(CubemapPushConstant), 1, true);
            uint32_t groups = (size + 15) / 16;
            cmd.dispatch(groups, groups, 1);

            m_device.destroy(descriptorSet->getHandle());
        }

        cmd.generateMipmaps(cubemapTexture);

        textureBarrier.to = rhi::ResourceState::ShaderRead;

        cmd.barrier({{textureBarrier}});
    }

    void EnvironmentStore::recordIrradianceMap(rhi::RHICommandBuffer &cmd, EnvironmentEntry &entry, uint32_t size)
    {
        auto *environment = m_device.resolve(entry.cubemap);
        rhi::TextureDesc irradianceMapTextureDesc;
        irradianceMapTextureDesc.size = {size, size};
        irradianceMapTextureDesc.format = rhi::TextureDesc::ImageFormat::ColorRGBA16;
        irradianceMapTextureDesc.type = rhi::TextureDesc::Type::Cube;
        irradianceMapTextureDesc.usage = rhi::TextureDesc::Usage::Storage | rhi::TextureDesc::Usage::ShaderRead;

        entry.irradianceMap = m_device.create(irradianceMapTextureDesc);

        auto *irradianceTexture = m_device.resolve(entry.irradianceMap);
        std::vector<rhi::RHIDescriptorBinding> binding{
            {rhi::RHIDescriptorBinding::Type::Sampler, rhi::RHIDescriptorBinding::ShaderStage::Compute, 2},
            {rhi::RHIDescriptorBinding::Type::StorageImage, rhi::RHIDescriptorBinding::ShaderStage::Compute, 3}};

        auto *layout = m_descriptorLayoutCache.get(binding);

        struct IrradiancePushConstant
        {
            uint face;
            uint faceSize;
            uint envFaceSize;
            float _pads;
        };

        rhi::ComputePipelineDesc computePipelineDesc;
        computePipelineDesc.hasPushConstant = true;
        computePipelineDesc.layouts = {layout->getHandle()};
        computePipelineDesc.pushConstantSize = sizeof(IrradiancePushConstant);
        computePipelineDesc.shader = m_shaderLocator.compute("irradiance-map");

        auto *pipeline = m_pipelineCache.get(computePipelineDesc);

        rhi::TextureBarrier textureBarrier{.texture = irradianceTexture,
                                           .to = rhi::ResourceState::ShaderWrite};

        cmd.barrier({{textureBarrier}});
        for (int face = 0; face < 6; face++)
        {
            rhi::TextureBinding textureBinding;
            textureBinding.texture = environment;
            textureBinding.sampler = m_device.defaultSamplers().linearClamp;

            rhi::RHIDescriptorSet *descriptorSet = m_device.resolve(m_device.create(layout->getHandle()));
            descriptorSet->writeTexture(textureBinding, 2, rhi::ImageLayout::ShaderReadOnly);
            rhi::TextureSubresource subresource{};
            subresource.baseMip = 0;
            subresource.baseLayer = face;
            descriptorSet->writeStorageImage(irradianceTexture, 3, rhi::ImageLayout::General, subresource);
            descriptorSet->commit();

            cmd.bindComputePipeline(pipeline);
            cmd.bindComputeDescriptorSet(descriptorSet, 0);
            IrradiancePushConstant pc;
            pc.face = face;
            pc.faceSize = size;
            pc.envFaceSize = environment->extent().width;
            cmd.setPushConstant(&pc, sizeof(IrradiancePushConstant), 1, true);
            uint32_t groups = (size + 15) / 16;
            cmd.dispatch(groups, groups, 1);

            m_device.destroy(descriptorSet->getHandle());
        }

        textureBarrier.to = rhi::ResourceState::ShaderRead;
        cmd.barrier({{textureBarrier}});
    }

    void EnvironmentStore::recordPrefilterMap(rhi::RHICommandBuffer &cmd, EnvironmentEntry &entry, uint32_t size)
    {
        auto *environment = m_device.resolve(entry.cubemap);
        rhi::TextureDesc cubemapTextureDesc;
        cubemapTextureDesc.size = {size, size};
        cubemapTextureDesc.format = rhi::TextureDesc::ImageFormat::ColorRGBA16;
        cubemapTextureDesc.type = rhi::TextureDesc::Type::Cube;
        cubemapTextureDesc.usage = rhi::TextureDesc::Usage::Storage | rhi::TextureDesc::Usage::ShaderRead;
        cubemapTextureDesc.mipmaps = entry.prefilterMipCount;

        entry.prefilterMap = m_device.create(cubemapTextureDesc);

        auto *prefilterMap = m_device.resolve(entry.prefilterMap);

        std::vector<rhi::RHIDescriptorBinding> binding{
            {rhi::RHIDescriptorBinding::Type::Sampler, rhi::RHIDescriptorBinding::ShaderStage::Compute, 2},
            {rhi::RHIDescriptorBinding::Type::StorageImage, rhi::RHIDescriptorBinding::ShaderStage::Compute, 3}};

        auto *layout = m_descriptorLayoutCache.get(binding);

        struct PrefilterPushConstant
        {
            uint face;
            uint faceSize;
            float roughness;
            uint resolution;
        };

        rhi::ComputePipelineDesc computePipelineDesc;
        computePipelineDesc.hasPushConstant = true;
        computePipelineDesc.layouts = {layout->getHandle()};
        computePipelineDesc.pushConstantSize = sizeof(PrefilterPushConstant);
        computePipelineDesc.shader = m_shaderLocator.compute("prefiltered-map");

        auto *pipline = m_pipelineCache.get(computePipelineDesc);

        rhi::TextureBarrier textureBarrier{.texture = prefilterMap,
                                           .to = rhi::ResourceState::ShaderWrite};

        cmd.barrier({{textureBarrier}});
        for (int mip = 0; mip < entry.prefilterMipCount; mip++)
        {
            for (int face = 0; face < 6; face++)
            {

                rhi::TextureBinding textureBinding;
                textureBinding.texture = environment;
                textureBinding.sampler = m_device.defaultSamplers().linearRepeat;
                rhi::RHIDescriptorSet *descriptorSet = m_device.resolve(m_device.create(layout->getHandle()));
                descriptorSet->writeTexture(textureBinding, 2, rhi::ImageLayout::ShaderReadOnly);
                rhi::TextureSubresource subresource{};
                subresource.baseMip = mip;
                subresource.baseLayer = face;
                descriptorSet->writeStorageImage(prefilterMap, 3, rhi::ImageLayout::General, subresource);
                descriptorSet->commit();

                cmd.bindComputePipeline(pipline);
                cmd.bindComputeDescriptorSet(descriptorSet, 0);
                PrefilterPushConstant pc;
                uint32_t mipSize = std::max(1u, size >> mip);
                pc.face = face;
                pc.faceSize = mipSize;
                pc.roughness = entry.prefilterMipCount > 1 ? mip / float(entry.prefilterMipCount - 1) : 0.0f;
                pc.resolution = environment->extent().width;

                log::info(kLogCategory, "Prefilter resolution {}", pc.resolution);
                cmd.setPushConstant(&pc, sizeof(PrefilterPushConstant), 1, true);
                uint32_t groups = (mipSize + 15) / 16;
                cmd.dispatch(groups, groups, 1);

                m_device.destroy(descriptorSet->getHandle());
            }
        }

        textureBarrier.to = rhi::ResourceState::ShaderRead;
        cmd.barrier({{textureBarrier}});
    }

    void EnvironmentStore::recordBRDFLUT(rhi::RHICommandBuffer &cmd)
    {

        uint32_t size = 512;
        rhi::TextureDesc brdfLutTextureDesc;
        brdfLutTextureDesc.size = {size, size};
        brdfLutTextureDesc.format = rhi::TextureDesc::ImageFormat::ColorRGBA16;
        brdfLutTextureDesc.usage = rhi::TextureDesc::Usage::Storage | rhi::TextureDesc::Usage::ShaderRead;

        m_brdfLUT = m_device.create(brdfLutTextureDesc);
        auto *brdfLutTexture = m_device.resolve(m_brdfLUT);
        std::vector<rhi::RHIDescriptorBinding> binding{
            {rhi::RHIDescriptorBinding::Type::StorageImage, rhi::RHIDescriptorBinding::ShaderStage::Compute, 2}};
        auto *layout = m_descriptorLayoutCache.get(binding);
        struct BRDFPushConstant
        {
            uint faceSize;
            float _pads[3];
        };
        rhi::ComputePipelineDesc computePipelineDesc;
        computePipelineDesc.hasPushConstant = true;
        computePipelineDesc.pushConstantSize = sizeof(BRDFPushConstant);
        computePipelineDesc.layouts = {layout->getHandle()};
        computePipelineDesc.shader = m_shaderLocator.compute("brdf-lut");

        auto *pipeline = m_pipelineCache.get(computePipelineDesc);

        auto *descriptorSet = m_device.resolve(m_device.create(layout->getHandle()));
        descriptorSet->writeStorageImage(brdfLutTexture, 2, rhi::ImageLayout::General, rhi::TextureSubresource{});
        descriptorSet->commit();
        rhi::TextureBarrier textureBarrier{
            .texture = brdfLutTexture,
            .to = rhi::ResourceState::ShaderWrite,
        };

        cmd.barrier({{textureBarrier}});

        cmd.bindComputePipeline(pipeline);
        cmd.bindComputeDescriptorSet(descriptorSet, 0);
        BRDFPushConstant pc;
        pc.faceSize = size;
        cmd.setPushConstant(&pc, sizeof(BRDFPushConstant), 1, true);
        uint32_t groups = (size + 15) / 16;
        cmd.dispatch(groups, groups, 1);

        textureBarrier.to = rhi::ResourceState::ShaderRead;

        cmd.barrier({{textureBarrier}});

        m_device.destroy(descriptorSet->getHandle());
    }
} // namespace nitro::renderer
