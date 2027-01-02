#include "nitro-rhi-backends/vulkan/vulkan-device.h"
#include "nitro-renderer/scene-renderer.h"
#include "nitro-geometry/camera.h"
#include "nitro-geometry/mesh-generator.h"
#include <stb_image_write.h>
#include "nitro-core/logs/logs.h"
#include "nitro-core/logs/console-sink.h"
#include <catch2/catch_test_macros.hpp>
#include "error-sink.h"

using namespace nitro;

renderer::CameraData toCameraData(const geometry::OrbitalCamera &camera)
{
    renderer::CameraData cameraData;

    cameraData.farPlane = camera.far();
    cameraData.nearPlane = camera.near();
    cameraData.invViewProj = camera.invViewProj();
    cameraData.proj = camera.proj();
    cameraData.view = camera.view();
    cameraData.viewProj = camera.viewProj();
    cameraData.position = camera.getEye();
    cameraData.aspect = float(camera.width()) / float(camera.height());
    cameraData.fovY = camera.fov();

    return cameraData;
}
void testHeadless(rhi::RHIDevice &device, renderer::SceneRenderer &renderer)
{

    Extent2D viewSize{1600, 1200};
    auto view = renderer.createView(viewSize);

    rhi::BufferDesc bufferDesc;
    bufferDesc.size = rhi::getImageFormatSize(rhi::TextureDesc::ImageFormat::ColorRGBA8) * viewSize.width * viewSize.height;
    bufferDesc.storage = rhi::BufferDesc::StorageMode::Dynamic;
    bufferDesc.usage = rhi::BufferDesc::Usage::TransferDst;

    auto bufferHandle = device.create(bufferDesc);

    geometry::OrbitalCamera camera;

    camera.setViewPort(float(viewSize.width), float(viewSize.height));
    camera.moveForward(-3);
    camera.setFlipY(true);

    auto sphere = geometry::MeshGenerator::createUVSphere(4.0, 20, 20);
    renderer::MeshDesc meshDesc;
    meshDesc.vertices = sphere.vertices;
    meshDesc.indices = sphere.indices;

    auto gpuSphere = renderer.createMesh(meshDesc);

    renderer::InstanceData sphereInstance{
        .mesh = gpuSphere,
        .material = {},
    };

    renderer::SceneSnapshot snapshot;
    std::array instances{sphereInstance};
    snapshot.instances = instances;
    auto *readbackBuffer = device.resolve(bufferHandle);
    static constexpr uint64_t kFrameLoopCount = 4;
    for (uint64_t i = 0; i < kFrameLoopCount; i++)
    {
        auto *cmd = device.beginFrame();

        renderer::FrameParams frameParam{
            .cmd = *cmd,
            .frameNumber = i,
            .deltaTime = 0.1f,
            .simulationDeltaTime = 0.1f,
        };
        renderer.prepareFrame(snapshot, frameParam);

        renderer::RenderRequest request;
        request.postSettings.tonemap.mode = renderer::PostSettings::ToneMapMode::Linear;
        request.postSettings.tonemap.exposure = 1.0f;
        request.postSettings.bloom.enabled = false;
        request.postSettings.autoExposure.enabled = false;
        request.postSettings.colorGrading.enabled = false;
        request.postSettings.fxaa.enabled = false;

        request.camera = toCameraData(camera);
        request.prevCamera = request.camera;

        request.lighting.sky = glm::vec4(0.1f, 0.2f, 0.6f, 1.0f);
        request.lighting.ambient = glm::vec4(1.0f);

        auto result = renderer.render(view, request, frameParam);

        if (i == kFrameLoopCount - 1)
        {
            auto *outputTexture = device.resolve(result.output);
            rhi::TextureBarrier textureBarrier{
                .texture = outputTexture,
                .to = rhi::ResourceState::CopySrc};

            rhi::BufferBarrier bufferBarrier{
                .buffer = readbackBuffer,
                .to = rhi::ResourceState::CopyDst};

            cmd->barrier({{textureBarrier}}, {{bufferBarrier}});

            rhi::BufferTextureCopy range;
            range.imageExtent = outputTexture->extent();

            cmd->copyTextureToBuffer(*outputTexture, *readbackBuffer, {{range}});

            bufferBarrier.to = rhi::ResourceState::HostRead;

            cmd->barrier({}, {{bufferBarrier}});
        }

        device.endFrame(cmd);
    }

    device.waitIdle();

    auto *gpuReadback = static_cast<uint8_t *>(readbackBuffer->mapped());

    bool ok = stbi_write_png("./headless.png", viewSize.width, viewSize.height, 4, gpuReadback, viewSize.width * 4);

    REQUIRE(ok);

    auto pixel = [&](uint32_t x, uint32_t y)
    {
        return gpuReadback + (y * viewSize.width + x) * 4;
    };
    auto isSky = [](const uint8_t *p)
    {
        return std::abs(p[0] - 89) <= 2 && std::abs(p[1] - 124) <= 2 && std::abs(p[2] - 203) <= 2;
    };

    CHECK(isSky(pixel(0, 0)));
    CHECK(isSky(pixel(viewSize.width - 1, 0)));
    CHECK(isSky(pixel(0, viewSize.height - 1)));
    CHECK(isSky(pixel(viewSize.width - 1, viewSize.height - 1)));

    const uint8_t *centre = pixel(viewSize.width / 2, viewSize.height / 2);
    CHECK(centre[0] > centre[1] + 50);
    CHECK(centre[0] > centre[2] + 50);

    device.destroy(bufferHandle);
}

TEST_CASE("Sphere test")
{

    auto owner = std::make_unique<test::ErrorSink>();
    auto *errorSink = owner.get();
    logger().addSink(std::move(owner));
    logger().addSink(std::make_unique<ConsoleSink>());

    {
        rhi::vulkan::VulkanDevice device;

        renderer::SceneRenderer renderer(device, std::string(SHADER_DIR), false);

        testHeadless(device, renderer);
    }
    CHECK(errorSink->errorCount() == 0);
}
