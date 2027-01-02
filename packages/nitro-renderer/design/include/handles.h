#pragma once
#include "nitro-core/types/handle.h"

namespace nitro::renderer
{
    struct GPUMeshTag
    {
    };

    using GPUMeshHandle = Handle<GPUMeshTag>;
    using GPUMeshHandleHash = HandleHash<GPUMeshTag>;

    struct GPUMaterialTag
    {
    };

    using GPUMaterialHandle = Handle<GPUMaterialTag>;
    using GPUMaterialHandleHash = HandleHash<GPUMaterialTag>;

    struct EnvironmentTag
    {
    };

    using EnvironmentHandle = Handle<EnvironmentTag>;
    using EnvironmentHandleHash = HandleHash<EnvironmentTag>;

} // namespace nitro::renderer
