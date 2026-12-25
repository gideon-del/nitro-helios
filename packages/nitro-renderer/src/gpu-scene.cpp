#include "nitro-renderer/gpu-scene.h"

namespace nitro::renderer
{
    void GPUScene::upload(frame::ResourceManager &resources, const SceneSnapshot &snapshot,
                          const frame::ResourceFrameInfo &info)
    {
        rhi::BufferDesc sharedDesc;
        sharedDesc.storage = rhi::BufferDesc::StorageMode::Shared;
        sharedDesc.usage = rhi::BufferDesc::Usage::Storage;

        frame::GPUResourceOptions perFrameOptions;
        perFrameOptions.scope = frame::ResourceScope::Global;
        perFrameOptions.instanceType = frame::ResourceInstanceType::PerFrame;
        perFrameOptions.lifetime = frame::ResourceLifetimeType::Persistent;

        if (snapshot.instances.size() > meshInstanceCapacity)
            meshInstanceCapacity = snapshot.instances.size() * 2;

        if (snapshot.pointLights.size() > pointLightCapacity)
            pointLightCapacity = snapshot.pointLights.size() * 2;

        instances = resources.createBuffer("GPUScene/Instance", sharedDesc, frame::ResourceSize::bufferAbsolute(meshInstanceCapacity * sizeof(GPUMeshInstance)), perFrameOptions);
        pointLights = resources.createBuffer("GPUScene/PointLight", sharedDesc, frame::ResourceSize::bufferAbsolute(pointLightCapacity * sizeof(GPUPointLight)), perFrameOptions);

        resources.build();

        auto *gpuInstances = static_cast<GPUMeshInstance *>(resources.get(instances, info)->mapped());
        for (auto &instanceData : snapshot.instances)
        {

            GPUMeshInstance meshInstance;
            meshInstance.meshId = instanceData.mesh.index;
            meshInstance.materialId = instanceData.material.isValid() ? instanceData.material.index : INVALID_RESOURCE_INDEX;
            meshInstance.modelTransform = instanceData.modelTransform;
            meshInstance.normalTransform = glm::transpose(glm::inverse(instanceData.modelTransform));

            *gpuInstances++ = meshInstance;
        }

        instanceCount = uint32_t(snapshot.instances.size());

        auto *gpuPointLights = static_cast<GPUPointLight *>(resources.get(pointLights, info)->mapped());

        for (auto &pointLightData : snapshot.pointLights)
        {

            GPUPointLight pointLight;
            pointLight.position = pointLightData.position;
            pointLight.color = pointLightData.color;
            pointLight.intensity = pointLightData.intensity;
            pointLight.radius = pointLightData.radius;

            *gpuPointLights++ = pointLight;
        }

        pointLightCount = uint32_t(snapshot.pointLights.size());
    }
} // namespace nitro::renderer
