// nitro-renderer/stage-outputs.h
#pragma once
#include "nitro-frame/resources/resource-types.h"
#include <optional>

namespace nitro::renderer
{
    // Published by a pipeline's declare(), read by post-process and the renderer.
    struct SceneColor
    {
        frame::LogicalTextureHandle texture;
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

}