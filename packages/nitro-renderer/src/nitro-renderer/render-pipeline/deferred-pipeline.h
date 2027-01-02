#pragma once
#include "nitro-renderer/render-pipeline/render-pipeline.h"
#include <array>
#include "nitro-rhi/rhi-constants.h"
#include <bitset>
#include "nitro-renderer/render-result.h"
namespace nitro::renderer
{
    class DeferredPipeline : public IRenderPipeline
    {
    public:
        void declare(RenderContext &ctx) override;
        void readback(const ReadbackContext &ctx, ViewStats &stats) override;

    private:
        frame::PhysicalBufferHandle m_cullSateGeometryHandle;
        std::bitset<rhi::kMaxFramesInFlight> m_cullStatsWritten;
    };
} // namespace nitro::renderer
