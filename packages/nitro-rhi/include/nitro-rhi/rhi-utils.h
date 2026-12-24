#pragma once

namespace nitro::rhi
{
    enum class ResourceState
    {
        Undefined,

        CopySrc,
        CopyDst,

        ShaderRead,
        ShaderWrite,

        RenderTarget,
        DepthWrite,
        DepthRead,
        DepthReadStencilWrite,

        IndirectDraw,
        Present,

        VertexBuffer,
        IndexBuffer,
        UniformBuffer,
        HostRead
    };
    enum class ImageLayout
    {
        Undefined,
        ColorAttachment,
        DepthStencilAttachment,
        DepthAttachmentStencilReadOnly,
        DepthReadOnlyStencilAttachment,
        DepthStencilReadOnly,
        ShaderReadOnly,
        TransferSrc,
        TransferDst,
        Present,
        General,
        DepthReadOnly
    };
} // namespace nitro::rhi
