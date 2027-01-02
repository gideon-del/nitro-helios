#pragma once
#include "nitro-renderer/render-request.h"
#include "nitro-frame/view/render-view.h"
#include "nitro-renderer/render-result.h"
#include "nitro-renderer/scene-snapshot.h"
#include "nitro-renderer/mesh.h"
#include "nitro-renderer/material.h"
#include "nitro-renderer/environment.h"
#include <memory>

namespace nitro::rhi
{
    class RHIDevice;
    class RHICommandBuffer;
    class RHITimer;
}
namespace nitro::renderer
{
    enum class PipelineKind
    {
        Deferred
    };

    struct FrameParams
    {
        rhi::RHICommandBuffer &cmd;
        uint64_t frameNumber = 0;
        float deltaTime = 0.0f;
        float simulationDeltaTime = 0.0f;
        double time = 0.0f;
        rhi::RHITimer *timer = nullptr;
    };
    class SceneRenderer
    {
    public:
        explicit SceneRenderer(rhi::RHIDevice &device, std::string shaderDir, bool isMetal);
        ~SceneRenderer();

        GPUMeshHandle createMesh(const MeshDesc &desc);
        void destroyMesh(const GPUMeshHandle handle);

        GPUMaterialHandle createMaterial(const MaterialDesc &desc);
        void destroyMaterial(const GPUMaterialHandle handle);
        void updateMaterial(const GPUMaterialHandle handle, const MaterialDesc &desc);

        GPUEnvironmentHandle createEnvironment(const EnvironmentDesc &desc);
        void destroyEnvironment(const GPUEnvironmentHandle handle);
        frame::RenderViewHandle createView(const Extent2D &extent, PipelineKind pipeline = PipelineKind::Deferred);
        void setViewPipeline(frame::RenderViewHandle view, PipelineKind pipeline);
        void resize(frame::RenderViewHandle view, const Extent2D &extent);

        void destroyView(frame::RenderViewHandle view);

        SceneFrameResult prepareFrame(const SceneSnapshot &snapshot, const FrameParams &frameInfo);
        RenderResult render(frame::RenderViewHandle view, const RenderRequest &request, const FrameParams &frameInfo);

        SceneRenderer(const SceneRenderer &) = delete;
        SceneRenderer &operator=(const SceneRenderer &) = delete;

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
} // namespace nitro::renderer
