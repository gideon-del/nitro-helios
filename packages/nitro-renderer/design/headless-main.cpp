#include "api.h"
#include "nitro-rhi-backends/vulkan/vulkan-device.h"
#include "nitro-geometry/mesh-generator.h"
#include <glm/gtc/matrix_transform.hpp>
#include <array>
using namespace nitro;
int main()
{

    rhi::vulkan::VulkanDevice device{nullptr};

    renderer::SceneRenderer renderer{device, renderer::RendererDesc{
                                                 .shaderDir = "",
                                                 .isMetal = false}};

    auto view = renderer.createView(renderer::ViewDesc{
        .extent = {100, 100},
        .pipeline = renderer::PipelineKind::Deferred});

    rhi::BufferDesc bufferDesc;
    bufferDesc.storage = rhi::BufferDesc::StorageMode::Shared;
    bufferDesc.size = (100 * 100 * 4);
    bufferDesc.usage = rhi::BufferDesc::Usage::TransferDst;

    auto readbackBuffer = device.create(bufferDesc);

    auto cubeMesh = geometry::MeshGenerator::createCube(1);

    auto cube = renderer.createMesh({.name = "Cube",
                                     .vertices = cubeMesh.vertices,
                                     .indices = cubeMesh.indices});

    auto material = renderer.createMaterial({.params = {.albedo = glm::vec4(0.8f, 0.2f, 0.2f, 1.0f),
                                                        .metallic = 0.0f,
                                                        .roughness = 0.5f}});

    std::array instances{renderer::InstanceData{
        .mesh = cube,
        .material = material}};

    std::array lights{renderer::PointLightData{
        .position = glm::vec4(2.0f, 2.0f, 2.0f, 1.0f),
        .color = glm::vec4(1.0f),
        .radius = 10.0f,
        .intensity = 5.0f}};

    renderer::SceneSnapshot snapshot;
    snapshot.instances = instances;
    snapshot.pointLights = lights;

    auto *cmd = device.beginFrame(); // ? must work with no swapchain

    renderer::FrameParams frameParams{
        .cmd = *cmd};
    renderer.prepareFrame(snapshot, frameParams);

    renderer::RenderRequest request;

    auto &cam = request.camera;
    cam.position = glm::vec3(2.0f, 2.0f, 3.0f);
    cam.fovY = glm::radians(60.0f);
    cam.view = glm::lookAt(cam.position, glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    cam.proj = glm::perspective(cam.fovY, cam.aspect, cam.nearPlane, cam.farPlane);
    cam.viewProj = cam.proj * cam.view;
    cam.invViewProj = glm::inverse(cam.viewProj);

    request.lighting.sun.direction = glm::normalize(glm::vec3(-0.5f, -1.0f, -0.3f));

    auto result = renderer.render(view, request, frameParams);

    cmd->copyTextureToBuffer(device.resolve(result.output), device.resolve(readbackBuffer)); // ?
    device.endFrame(cmd);
    device.waitIdle();

    // write PNG

    return 0;
}