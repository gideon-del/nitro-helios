#include "nitro-renderer/gpu-scene.h"
#include "nitro-core/logs/logs.h"

namespace nitro::renderer
{
    void GPUScene::upload(frame::ResourceManager &resources, const SceneSnapshot &snapshot,
                          const frame::ResourceFrameInfo &info, const MeshStore &meshStore, const MaterialStore &materialStore)
    {
        rhi::BufferDesc sharedDesc;
        sharedDesc.storage = rhi::BufferDesc::StorageMode::Shared;
        sharedDesc.usage = rhi::BufferDesc::Usage::Storage;

        frame::GPUResourceOptions perFrameOptions;
        perFrameOptions.scope = frame::ResourceScope::Global;
        perFrameOptions.instanceType = frame::ResourceInstanceType::PerFrame;
        perFrameOptions.lifetime = frame::ResourceLifetimeType::Persistent;

        if (snapshot.instances.size() > meshInstanceCapacity)
        {
            meshInstanceCapacity = snapshot.instances.size() * 2;
            m_meshInstance.dirty.set();
        }

        if (snapshot.pointLights.size() > pointLightCapacity)
        {
            pointLightCapacity = snapshot.pointLights.size() * 2;
            m_pointLight.dirty.set();
        }

        instances = resources.createBuffer("GPUScene/Instance", sharedDesc, frame::ResourceSize::bufferAbsolute(meshInstanceCapacity * sizeof(GPUMeshInstance)), perFrameOptions);
        pointLights = resources.createBuffer("GPUScene/PointLight", sharedDesc, frame::ResourceSize::bufferAbsolute(pointLightCapacity * sizeof(GPUPointLight)), perFrameOptions);

        resources.build();

        if (m_meshInstance.version != snapshot.meshInstanceVersion || m_meshVersion != meshStore.version() || m_materialVersion != materialStore.version())
        {
            m_meshInstance.dirty.set();
            m_meshInstance.version = snapshot.meshInstanceVersion;
            m_meshVersion = meshStore.version();
            m_materialVersion = materialStore.version();
        }
        if (m_pointLight.version != snapshot.pointLightVersion)
        {
            m_pointLight.dirty.set();
            m_pointLight.version = snapshot.pointLightVersion;
        }

        if (m_meshInstance.dirty.test(info.rhiFrame))
        {
            auto *gpuInstances = static_cast<GPUMeshInstance *>(resources.get(instances, info)->mapped());
            instanceCount = 0;
            for (auto &instanceData : snapshot.instances)
            {
                if (!meshStore.contains(instanceData.mesh))
                    continue;

                GPUMeshInstance meshInstance;
                meshInstance.meshId = instanceData.mesh.index;
                meshInstance.materialId = materialStore.indexOf(instanceData.material);
                meshInstance.modelTransform = instanceData.modelTransform;
                meshInstance.normalTransform = glm::transpose(glm::inverse(instanceData.modelTransform));

                *gpuInstances++ = meshInstance;
                instanceCount++;
            }
            m_meshInstance.dirty.reset(info.rhiFrame);
            log::info("renderer", "Uploaded GPU Instance buffer");
        }

        if (m_pointLight.dirty.test(info.rhiFrame))
        {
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

            m_pointLight.dirty.reset(info.rhiFrame);
            log::info("renderer", "Uploaded GPU Point light buffer");
        }

        pointLightCount = uint32_t(snapshot.pointLights.size());
    }
} // namespace nitro::renderer
