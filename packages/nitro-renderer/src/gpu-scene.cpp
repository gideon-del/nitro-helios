#include "nitro-renderer/gpu-scene.h"

namespace nitro::renderer
{
    void GPUScene::upload(frame::ResourceManager &resources, const SceneSnapshot &snapshot,
                          const frame::ResourceFrameInfo &info)
    {
        rhi::BufferDesc instanceDesc;
        instanceDesc.storage = rhi::BufferDesc::StorageMode::Shared;
        instanceDesc.usage = rhi::BufferDesc::Usage::Storage;

        frame::GPUResourceOptions instanceOptions;
        instanceOptions.scope = frame::ResourceScope::Global;
        instanceOptions.instanceType = frame::ResourceInstanceType::PerFrame;
        instanceOptions.lifetime = frame::ResourceLifetimeType::Persistent;

        if (snapshot.instances.size() > meshInstanceCapacity)
            meshInstanceCapacity = snapshot.instances.size() * 2;

        instances = resources.createBuffer("GPUScene/Instance", instanceDesc, frame::ResourceSize::bufferAbsolute(meshInstanceCapacity * sizeof(GPUMeshInstance)), instanceOptions);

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
    }
} // namespace nitro::renderer
