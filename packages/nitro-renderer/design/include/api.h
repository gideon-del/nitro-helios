#pragma once
#include <glm/glm.hpp>
#include <span>
#include <cstdint>
#include "nitro-renderer/particles/particle-type.h"
#include "nitro-core/types/handle.h"
#include "nitro-core/types/size.h"
#include "handles.h"
#include "nitro-renderer/render-settings.h"
#include <nitro-geometry/vertex.h>
#include <string>
#include "nitro-rhi/rhi-texture.h"        // ?
#include "nitro-frame/view/render-view.h" // ?
#include <filesystem>
#include <memory>
#include <cstddef>
#include <optional>

namespace nitro::rhi
{
    class RHICommandBuffer;
    class RHIDevice;
    class RHITimer;

}

namespace nitro::renderer
{

    struct FrameParams
    {
        rhi::RHICommandBuffer &cmd;
        uint64_t frameNumber = 0;
        float deltaTime = 0.0f;
        float simulationDeltaTime = 0.0f;
        float time = 0.0f;
        rhi::RHITimer *timer = nullptr;
    };

    struct MeshDesc
    {
        std::string name;
        std::span<const geometry::Vertex> vertices;
        std::span<const uint32_t> indices;
    };

    struct MaterialParams
    {
        glm::vec4 albedo = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
        glm::vec4 emissive{0.0f, 0.0f, 0.0f, 1.0f};
        float metallic = 0.0f;
        float roughness = 0.5f;
    };
    struct MaterialTextures
    {
        rhi::RHITextureHandle albedo, normalMap, metallicRoughness, occlusionMap, emissive;
    };
    struct MaterialDesc
    {
        MaterialTextures textures;
        MaterialParams params;
    };

    enum class PipelineKind
    {
        Deferred
    };
    struct ViewDesc
    {
        Extent2D extent;
        PipelineKind pipeline = PipelineKind::Deferred;
    };

    struct InstanceData
    {
        GPUMeshHandle mesh;
        GPUMaterialHandle material{};
        glm::mat4 modelTransform = glm::mat4(1.0f);
    };

    struct PointLightData
    {
        glm::vec4 position{glm::vec3{0.0f}, 1.0f};
        glm::vec4 color{1.0f};
        float radius = 1.0f;
        float intensity = 2.0f;
    };

    struct CullStats
    {
        uint32_t totalObjects;
        uint32_t frustumCulled;
        uint32_t occlusionTested;
        uint32_t hiZCulled;
        uint32_t lodCounts[4];
        uint32_t drawsEmitted;
    };

    static_assert(sizeof(CullStats) == 36);

    struct ViewStats
    {
        std::optional<CullStats> cull;
    };

    struct RenderResult
    {
        rhi::RHITextureHandle output;
        ViewStats stats;
    };

    struct ParticleStats
    {
        uint32_t alive = 0;
        uint32_t dead = 0;
        uint32_t capacity = 0;
    };

    static_assert(sizeof(ParticleStats) == 12);

    struct SceneFrameStat
    {
        std::optional<ParticleStats> particle;
    };
    struct SceneFrameResult
    {
        SceneFrameStat stats;
    };

    struct SceneSnapshot
    {
        std::span<const InstanceData> instances;
        uint64_t meshInstanceVersion = 1;

        std::span<const PointLightData> pointLights;
        uint64_t pointLightVersion = 1;

        std::span<const ParticleEmitter> emitters;
        bool resetParticles = false;
    };

    struct DirectionalLightData
    {
        glm::vec3 direction{0.0f, -1.0f, 0.0f};
        glm::vec3 color = glm::vec3(1.0f);
        float intensity = 1.0f;
    };
    struct ViewLighting
    {
        EnvironmentHandle environment;
        float environmentIntensity = 1.0f;
        DirectionalLightData sun;
    };

    struct CameraData
    {
        glm::mat4 view{1.0f}, proj{1.0f}, viewProj{1.0f}, invViewProj{1.0f};
        glm::vec3 position{0.0f};
        float nearPlane = 0.1f, farPlane = 1000.0f;
        float fovY = 0.0f;
        float aspect = 1.0f;
    };
    struct RenderRequest
    {
        CameraData camera;
        ViewLighting lighting;
        PipelineSettings pipeline;
        PostSettings post;
    };

    struct RendererDesc
    {
        std::string shaderDir;
        bool isMetal = false;
    };

    struct EnvironmentDesc
    {
        std::span<const float> pixels; // Linear RGBA, row by row
        Extent2D size;
    };
    class SceneRenderer
    {

    public:
        SceneRenderer(rhi::RHIDevice &device, const RendererDesc &desc);
        ~SceneRenderer();

        frame::RenderViewHandle createView(const ViewDesc &desc);
        void setViewPipeline(frame::RenderViewHandle view, PipelineKind pipeline);
        void resize(frame::RenderViewHandle view, const Extent2D &extent);
        void destroyView(frame::RenderViewHandle view);

        SceneFrameResult prepareFrame(const SceneSnapshot &snapshot, const FrameParams &frameParams);
        RenderResult render(frame::RenderViewHandle view, const RenderRequest &request, const FrameParams &frameInfo);

        GPUMeshHandle createMesh(const MeshDesc &desc);
        void destroyMesh(const GPUMeshHandle handle);

        GPUMaterialHandle createMaterial(const MaterialDesc &desc);
        void updateMaterial(const GPUMaterialHandle handle, const MaterialDesc &desc);
        void destroyMaterial(const GPUMaterialHandle handle);

        EnvironmentHandle createEnvironment(const EnvironmentDesc &desc);
        void destroyEnvironment(const EnvironmentHandle handle);

        void resetView(const frame::RenderViewHandle view);

    private:
        struct Impl;

        std::unique_ptr<Impl> m_impl;
    };

    // Spans are only valid until the call they're passed to returns.

    // ? editor passes: how does Studio add gizmos, the grid and outlines?
    // ? multiple scenes: one prepareFrame per frame (S4 material preview)
    // ? stable emitter id
    // ? jobs::WorkerPool &workers (card 4)
} // namespace nitro::renderer
