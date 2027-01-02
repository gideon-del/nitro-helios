#pragma once
#include <glm/glm.hpp>
#include <cstdint>

namespace nitro::renderer
{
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

            bool operator==(const Shadow &o) const = default;
        } shadow;

        struct SSAO
        {
            float radius = 2.0f;
            float depthBias = 0.18f;
            float depthSigma = 0.08f;
            int blurRadius = 2;
            bool operator==(const SSAO &o) const = default;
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

        bool lodEnabled = false;
        bool frustumCullEnabled = true;
        bool occlusionCullEnabled = true;
        int32_t hizMip = 0;
        float depthRange = 30.0f;

        float emissiveScale = 1.0f;

        bool operator==(const PipelineSettings &o) const = default;
    };

    struct PostSettings
    {
        struct Bloom
        {
            bool enabled = false;
            float strength = 0.04f;
            float radius = 1.0f;
            uint32_t levels = 6;

            bool operator==(const Bloom &o) const = default;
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

            bool operator==(const ToneMap &o) const = default;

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

            bool operator==(const AutoExposure &o) const = default;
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
            bool operator==(const ColorGrading &o) const = default;
        } colorGrading;

        struct FXAA
        {
            bool enabled = false;
            float edgeThreshold = 0.166f;
            float edgeThresholdMin = 0.0833f;
            float subpixelQuality = 0.75f;

            bool operator==(const FXAA &o) const = default;
        } fxaa;

        bool operator==(const PostSettings &o) const = default;
    };

    struct CameraData
    {
        glm::mat4 view{1.0f}, proj{1.0f}, viewProj{1.0f}, invViewProj{1.0f};
        glm::vec3 position{0.0f};
        float nearPlane = 0.1f, farPlane = 1000.0f;
        float fovY = 0.0f;
        float aspect = 1.0f;

        bool operator==(const CameraData &o) const = default;
    };
} // namespace nitro::renderer
