#pragma once
#include <glm/glm.hpp>
#include "nitro-rhi/rhi-buffer.h"
#include "nitro-rhi/rhi-texture.h"
#include "nitro-rhi/pipeline-cache.h"
#include "nitro-rhi/descriptor-layout-cache.h"
#include "nitro-frame/graph/render-graph.h"
#include "nitro-frame/view/render-view.h"
#include <span>
#include "nitro-renderer/shader-locator.h"
#include "nitro-renderer/renderer-defaults.h"
#include "nitro-renderer/particles/particle-resources.h"
namespace nitro::renderer
{

    struct EnvironmentData
    {

        rhi::RHITextureHandle environment, irradiance, prefiltered, brdfLut;
        uint32_t prefilterMipCount = 0;
        float intensity = 1.0f;

        glm::vec3 ambientColor{1.0f};
        float ambientIntensity = 0.03f;
        glm::vec3 skyColor{0.4f, 0.6f, 0.9f};

        bool valid() const { return environment.isValid(); }
    };

    struct CameraData
    {
        glm::mat4 view{1.0f}, proj{1.0f}, viewProj{1.0f}, invViewProj{1.0f};
        glm::vec3 position{0.0f};
        float nearPlane = 0.1f, farPlane = 1000.0f;
        float fovY = 0.0f;
        float aspect = 1.0f;
    };

    struct DirectionalLight
    {
        glm::mat4 view{1.0f};
        glm::vec3 direction{0.0f, -1.0f, 0.0f};
        glm::vec3 color = glm::vec3(1.0f);
        float intensity = 1.0f;
    };

    struct SceneRenderData
    {

        rhi::RHIBufferHandle vertexBuffer;
        rhi::RHIBufferHandle indexBuffer;
        rhi::RHIBufferHandle meshBuffer;
        rhi::RHIBufferHandle meshInstanceBuffer;
        size_t meshInstanceCount = 0;
        rhi::RHIBufferHandle sceneInstanceIdBuffer;

        std::span<const rhi::RHITextureHandle> materialTextures;
        rhi::RHIBufferHandle materialBuffer;
        rhi::RHIDescriptorLayout *materialTextureLayout = nullptr;
        rhi::RHIDescriptorSet *materialTextureSet = nullptr;

        DirectionalLight directionalLight;

        rhi::RHIBufferHandle lightBuffer;
        size_t lightCount = 0;

        EnvironmentData environment;
    };

    struct PipelineSettings
    {
        struct Shadow
        {

            float lambda = 0.85f;
            float distance = 50.0f;
            uint32_t resolution = 2048u;
            float casterMargin = 50.0f;
            float biasConstant = 0.0f;
            float biasSlope = 0.0f;
            bool enabled = true;
            float normalOffset = 1.5f;
        } shadow;

        struct SSAO
        {
            float radius = 2.0f;
            float depthBias = 0.18f;
            float depthSigma = 0.08f;
            int blurRadius = 2;
        } ssao;

        enum class DebugMode : uint32_t
        {
            Lit,
            Depth,
            Albedo,
            Normal,
            Material,
            Emissive,
            WorldPosition,
            HiZ,

            GGX,
            Fresnel,
            Geometry,
            Ambient,
            Direct,
            DiffuseIBL,
            SpecularIBL,
            Cascade,
            SSAO,
            TileLights
        } debugMode = DebugMode::Lit;

        struct Lighting
        {
            float ambient = 0.3f;
        } lighting;

        bool lodEnabled = true;
        bool frustumCullEnabled = true;
        bool occlusionCullEnabled = true;
        int32_t hizMip = 0;
        float depthRange = 30.0f;

        float emissiveScale = 1.0f;
    };

    struct PostSettings
    {
        struct Bloom
        {
            bool enabled = false;
            float strength = 0.04f;
            float radius = 1.0f;
            uint32_t levels = 6;
        } bloom;

        enum class ToneMapMode
        {
            Linear = 0,
            Reinhard = 1,
            ACES = 2,
        };
        struct ToneMap
        {
            float exposure = 0.4;
            ToneMapMode mode = ToneMapMode::ACES;

        } tonemap;

        struct AutoExposure
        {
            bool enabled = false;
            float minLog = -10.0f;
            float maxLog = 6.0f;
            float lowPercent = 0.5f;
            float highPercent = 0.95f;
            float minExposure = 0.03f;
            float maxExposure = 30.0f;
            float adaptToBright = 3.0f;
            float adaptToDark = 1.0f;
            float compensationEV = 0.0f;
        } autoExposure;

        struct ColorGrading
        {
            bool enabled = false;
            glm::vec3 lift = glm::vec3(0.0f);
            glm::vec3 gain = glm::vec3(1.0f);
            glm::vec3 gamma = glm::vec3(1.0f);

            float saturation = 1.0f;
            float temperature = 0.0f;
            float tint = 0.0f;
            float contrast = 1.0f;

        } colorGrading;

        struct FXAA
        {
            bool enabled = false;
            float edgeThreshold = 0.166f;
            float edgeThresholdMin = 0.0833f;
            float subpixelQuality = 0.75f;
        } fxaa;
    };

    struct RenderRequest
    {
        CameraData camera{};
        CameraData prevCamera{};

        PipelineSettings pipelineSettings;
        PostSettings postSettings;

        const SceneRenderData *sceneData = nullptr;
        float deltaTime = 0.0f;
        float time = 0.0f;
    };

    struct SceneGraphDefaults
    {
        frame::LogicalTextureHandle black;
        frame::LogicalTextureHandle white;
        frame::LogicalTextureHandle flatNormal;
        frame::LogicalTextureHandle hiZ;
        frame::LogicalTextureHandle ssaoNoise;

        frame::LogicalBufferHandle ssaoKernel;
        uint32_t ssaoKernelCount = 16;
    };
    struct SceneGraphResources
    {
        frame::LogicalBufferHandle vertices;
        frame::LogicalBufferHandle indices;
        frame::LogicalBufferHandle meshes;
        frame::LogicalBufferHandle instances;
        frame::LogicalBufferHandle sceneInstanceIds;
        frame::LogicalBufferHandle materials;
        frame::LogicalBufferHandle lights;

        frame::LogicalTextureHandle environment;
        frame::LogicalTextureHandle irradiance;
        frame::LogicalTextureHandle prefilter;
        frame::LogicalTextureHandle brdfLUT;

        SceneGraphDefaults defaults;
        ParticleResources particle;
    };

    struct RenderContext
    {
        frame::RenderGraphBuilder &builder;
        const frame::RenderView &view;
        const RenderRequest &request;
        rhi::PipelineCache &pipelines;
        rhi::DescriptorLayoutCache &layouts;
        const ShaderLocator &shaders;
        const SceneGraphResources &scene;
        const rhi::DefaultSamplers &samplers;
    };

} // namespace nitro::renderer
