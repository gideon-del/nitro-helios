#pragma once
#include "nitro-frame/graph/render-graph.h"
#include "nitro-renderer/render-settings.h"
#include "nitro-rhi/pipeline-cache.h"
#include "nitro-rhi/descriptor-layout-cache.h"
#include "nitro-rhi/rhi-texture.h"
#include "nitro-core/types/size.h"
#include "nitro-rhi/rhi-device.h"
#include <functional>
namespace nitro::renderer
{

    struct ExtensionPassContext
    {
        frame::RenderGraphBuilder &builder;
        rhi::PipelineCache &pipelineCache;
        rhi::DescriptorLayoutCache &layoutCache;
        const rhi::DefaultSamplers &samplers;
        frame::LogicalTextureHandle color;
        rhi::TextureDesc::ImageFormat colorFormat;
        frame::LogicalTextureHandle depth;
        rhi::TextureDesc::ImageFormat depthFormat;
        Extent2D extent;
        CameraData camera;
    };

    // Return a colour texture that is persistent and has CopySrc:
    // usually the newest version of `color`.
    using ExtensionPassFn = std::function<frame::LogicalTextureHandle(const ExtensionPassContext &context)>;
} // namespace nitro::renderer
