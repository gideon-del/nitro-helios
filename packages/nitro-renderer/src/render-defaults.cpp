#include "nitro-renderer/renderer-defaults.h"
#include <random>
#include <glm/glm.hpp>
#include <glm/gtc/packing.hpp>

namespace nitro::renderer
{
    static std::vector<glm::vec4> generateAmbientSamples(uint32_t count = 8)
    {
        std::vector<glm::vec4> samples;
        samples.reserve(count);
        std::uniform_real_distribution<float> randomFloats(0.0f, 1.0f);
        std::default_random_engine generator;

        for (uint32_t i = 0; i < count; i++)
        {
            float scale = float(i) / float(count);
            scale = glm::mix(0.1, 1.0, scale * scale);

            glm::vec3 sample{
                randomFloats(generator) * 2.0f - 1.0f,
                randomFloats(generator) * 2.0f - 1.0f,
                randomFloats(generator)};

            sample = glm::normalize(sample) * randomFloats(generator);
            sample *= scale;

            samples.push_back(glm::vec4(sample, 1.0));
        }
        return samples;
    };

    static rhi::RHITextureHandle generateSSAONoiseTexture(rhi::RHIDevice &device)
    {
        std::vector<uint32_t> noiseSamples;
        std::uniform_real_distribution<float> randomFloats(0.0f, 1.0f);
        std::default_random_engine generator;
        for (int i = 0; i < 16; i++)
        {

            noiseSamples.push_back(glm::packHalf2x16({randomFloats(generator) * 2 - 1, randomFloats(generator) * 2 - 1}));
        }

        rhi::TextureDesc textureDesc;
        textureDesc.size = {4, 4};
        textureDesc.initialData = noiseSamples.data();
        textureDesc.format = rhi::TextureDesc::ImageFormat::ColorRG16F;
        textureDesc.usage = rhi::TextureDesc::Usage::ShaderRead;

        return device.create(textureDesc);
    }
    RendererDefaults::RendererDefaults(rhi::RHIDevice &device) : m_device(device)
    {

        auto ambientSamples = generateAmbientSamples(ssaoKernelCount);

        rhi::BufferDesc sampleBufferDesc;
        sampleBufferDesc.initialData = ambientSamples.data();
        sampleBufferDesc.size = sizeof(glm::vec4) * ambientSamples.size();
        sampleBufferDesc.storage = rhi::BufferDesc::StorageMode::GPU;
        sampleBufferDesc.usage = rhi::BufferDesc::Usage::Storage | rhi::BufferDesc::Usage::TransferDst;

        ssaoKernel = device.create(sampleBufferDesc);

        ssaoNoise = generateSSAONoiseTexture(m_device);

        const uint8_t blackData[4] = {0, 0, 0, 255};
        const uint8_t whiteData[4] = {255, 255, 255, 255};
        const uint8_t normalData[4] = {128, 128, 255, 255};

        rhi::TextureDesc textureDesc;
        textureDesc.format = rhi::TextureDesc::ImageFormat::ColorRGBA8;
        textureDesc.usage = rhi::TextureDesc::Usage::ShaderRead;
        textureDesc.initialData = blackData;
        textureDesc.size = {.width = 1, .height = 1};

        black = m_device.create(textureDesc);

        textureDesc.initialData = whiteData;
        white = m_device.create(textureDesc);
        textureDesc.initialData = normalData;
        flatNormal = m_device.create(textureDesc);

        textureDesc.format = rhi::TextureDesc::ImageFormat::ColorR32;
        const float hizData = 1.0f;
        textureDesc.initialData = &hizData;
        hizPlaceholder = m_device.create(textureDesc);
    }

    RendererDefaults::~RendererDefaults()
    {
        m_device.destroy(black);
        m_device.destroy(white);
        m_device.destroy(flatNormal);
        m_device.destroy(hizPlaceholder);
        m_device.destroy(ssaoKernel);
        m_device.destroy(ssaoNoise);
    }
} // namespace nitro::renderer
