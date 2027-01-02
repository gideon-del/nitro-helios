#include "nitro-rhi-backends/vulkan/vulkan-device.h"
#include <cstdio>
#include "nitro-core/logs/logs.h"
#include "nitro-core/logs/console-sink.h"
#include <cstdlib>
static int g_failures = 0;

#define CHECK(cond)                                                                \
    do                                                                             \
    {                                                                              \
        if (!(cond))                                                               \
        {                                                                          \
            std::fprintf(stderr, "FAILED %s:%d  %s\n", __FILE__, __LINE__, #cond); \
            ++g_failures;                                                          \
        }                                                                          \
    } while (0)
static void checkPixel(const uint8_t *pixels, int x, int y, const uint8_t (&expected)[4])
{
    const uint8_t *p = pixels + (y * 4 + x) * 4;
    bool ok = true;
    for (int c = 0; c < 4; c++)
        ok &= std::abs(int(p[c]) - int(expected[c])) <= 1;

    if (!ok)
        std::fprintf(stderr, "pixel (%d, %d): got %d %d %d %d, expected %d %d %d %d\n", x, y,
                     p[0], p[1], p[2], p[3], expected[0], expected[1], expected[2], expected[3]);
    CHECK(ok);
}
using namespace nitro;

void clearTexture(rhi::RHICommandBuffer &cmd, rhi::RHITexture &texture)
{

    rhi::TextureBarrier textureBarrier;
    textureBarrier.texture = &texture;
    textureBarrier.to = rhi::ResourceState::RenderTarget;

    cmd.barrier({{textureBarrier}});
    rhi::ColorAttachment color;
    color.texture = &texture;
    color.load = rhi::LoadOp::Clear;
    color.store = rhi::StoreOp::Store;

    color.clear[0] = 0.2f;
    color.clear[1] = 0.4f;
    color.clear[2] = 0.6f;
    color.clear[3] = 0.8f;

    rhi::RenderingDesc renderPassDesc;
    renderPassDesc.colors = std::span<const rhi::ColorAttachment>(&color, 1);

    cmd.beginRendering(renderPassDesc);

    cmd.endRendering();
}

void copyToReadback(rhi::RHICommandBuffer &cmd, rhi::RHITexture &texture, rhi::RHIBuffer &buffer)
{

    rhi::TextureBarrier textureBarrier;
    textureBarrier.texture = &texture;
    textureBarrier.to = rhi::ResourceState::CopySrc;

    rhi::BufferBarrier bufferBarrier;
    bufferBarrier.buffer = &buffer;
    bufferBarrier.to = rhi::ResourceState::CopyDst;

    cmd.barrier({{textureBarrier}}, {{bufferBarrier}});

    rhi::BufferTextureCopy bufferTextureCopy;
    bufferTextureCopy.imageExtent = {4, 4, 1};

    cmd.copyTextureToBuffer(texture, buffer, {{bufferTextureCopy}});

    bufferBarrier.to = rhi::ResourceState::HostRead;
    cmd.barrier({}, {{bufferBarrier}});
}
void testClearReadback(nitro::rhi::RHIDevice &device)
{
    nitro::rhi::TextureDesc textureDesc;
    textureDesc.format = rhi::TextureDesc::ImageFormat::ColorRGBA8;
    textureDesc.size = {4, 4};
    textureDesc.usage = rhi::TextureDesc::Usage::RenderTarget | rhi::TextureDesc::Usage::CopySrc;

    auto textureHandle = device.create(textureDesc);

    rhi::BufferDesc bufferDesc;
    bufferDesc.storage = rhi::BufferDesc::StorageMode::Dynamic;
    bufferDesc.size = rhi::getImageFormatSize(rhi::TextureDesc::ImageFormat::ColorRGBA8) * 4 * 4;
    bufferDesc.usage = rhi::BufferDesc::Usage::TransferDst;

    auto bufferHandle = device.create(bufferDesc);
    auto *cmd = device.beginFrame();

    clearTexture(*cmd, *device.resolve(textureHandle));
    copyToReadback(*cmd, *device.resolve(textureHandle), *device.resolve(bufferHandle));

    device.endFrame(cmd);
    device.waitIdle();

    auto *buffer = device.resolve(bufferHandle);

    const auto *pixels = static_cast<const uint8_t *>(buffer->mapped());
    uint8_t expectedValues[] = {51, 102, 153, 204};
    for (int y = 0; y < 4; y++)
    {
        for (int x = 0; x < 4; x++)
        {
            checkPixel(pixels, x, y, expectedValues);
        }
    }

    device.destroy(bufferHandle);
    device.destroy(textureHandle);
}

void testUploadPixel(rhi::RHIDevice &device)
{

    nitro::rhi::TextureDesc textureDesc;
    textureDesc.format = rhi::TextureDesc::ImageFormat::ColorRGBA8;
    textureDesc.size = {4, 4};
    textureDesc.usage = rhi::TextureDesc::Usage::RenderTarget | rhi::TextureDesc::Usage::CopySrc | rhi::TextureDesc::Usage::CopyDst;

    auto textureHandle = device.create(textureDesc);

    rhi::BufferDesc bufferDesc;
    bufferDesc.storage = rhi::BufferDesc::StorageMode::Dynamic;
    bufferDesc.size = rhi::getImageFormatSize(rhi::TextureDesc::ImageFormat::ColorRGBA8) * 4 * 4;
    bufferDesc.usage = rhi::BufferDesc::Usage::TransferDst;

    auto bufferHandle = device.create(bufferDesc);
    uint8_t uploaded[4] = {255, 0, 128, 255};
    rhi::BufferDesc stagingDesc;

    stagingDesc.storage = rhi::BufferDesc::StorageMode::Shared;
    stagingDesc.size = sizeof(uploaded);
    stagingDesc.initialData = uploaded;
    stagingDesc.usage = rhi::BufferDesc::Usage::Staging;

    auto stagingHandle = device.create(stagingDesc);

    auto *cmd = device.beginFrame();

    clearTexture(*cmd, *device.resolve(textureHandle));

    rhi::TextureBarrier textureBarrier;
    textureBarrier.texture = device.resolve(textureHandle);
    textureBarrier.to = rhi::ResourceState::CopyDst;

    rhi::BufferBarrier bufferBarrier;
    bufferBarrier.buffer = device.resolve(stagingHandle);
    bufferBarrier.to = rhi::ResourceState::CopySrc;

    cmd->barrier({{textureBarrier}}, {{bufferBarrier}});

    rhi::BufferTextureCopy bufferTextureCopy;
    bufferTextureCopy.imageOffset = {2, 1, 0};
    bufferTextureCopy.imageExtent = {1, 1, 1};

    cmd->copyBufferToTexture(*device.resolve(stagingHandle), *device.resolve(textureHandle), {{bufferTextureCopy}});

    copyToReadback(*cmd, *device.resolve(textureHandle), *device.resolve(bufferHandle));

    device.endFrame(cmd);
    device.waitIdle();

    auto *buffer = device.resolve(bufferHandle);

    const auto *pixels = static_cast<const uint8_t *>(buffer->mapped());
    uint8_t expectedValues[] = {51, 102, 153, 204};
    for (int y = 0; y < 4; y++)
    {
        for (int x = 0; x < 4; x++)
        {
            const bool isUploaded = (x == 2 && y == 1);
            checkPixel(pixels, x, y, isUploaded ? uploaded : expectedValues);
        }
    }

    device.destroy(stagingHandle);
    device.destroy(bufferHandle);
    device.destroy(textureHandle);
}
int main()
{
    {
        nitro::logger().addSink(std::make_unique<nitro::ConsoleSink>());
        nitro::rhi::vulkan::VulkanDevice device;
        std::printf("device created\n");

        for (int i = 0; i < 4; i++)
        {
            auto *cmd = device.beginFrame();

            device.endFrame(cmd);
        }
        device.waitIdle();
        testClearReadback(device);
        testUploadPixel(device);
    }
    std::printf(g_failures == 0 ? "all tests passed\n" : "%d checks failed\n", g_failures);

    return g_failures == 0 ? 0 : 1;
}