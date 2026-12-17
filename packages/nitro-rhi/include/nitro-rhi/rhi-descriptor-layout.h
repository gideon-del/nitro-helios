#pragma once
#include <cstdint>
#include "nitro-core/types/handle.h"

namespace nitro::rhi
{

    struct RHIDescriptorLayoutTag
    {
    };

    using RHIDescriptorLayoutHandle = Handle<RHIDescriptorLayoutTag>;
    using RHIDescriptorLayoutHandleHash = HandleHash<RHIDescriptorLayoutTag>;
    struct RHIDescriptorBinding
    {
        enum class Type
        {
            UniformBuffer,
            Sampler,
            StorageBuffer,
            StorageImage,
            SingleSampler,
            Texture
        } type;

        enum class ShaderStage
        {
            Vertex,
            Fragment,
            Compute,
            Both
        } stage;

        uint32_t binding;
        bool isBindlessArray = false;
        uint32_t bindlessCount = 0;

        bool operator==(const RHIDescriptorBinding &) const = default;
    };

    class RHIDescriptorLayout
    {
        RHIDescriptorLayoutHandle m_handle;
        friend class RHIDevice;

    public:
        virtual ~RHIDescriptorLayout() = default;
        RHIDescriptorLayoutHandle getHandle() const { return m_handle; }
    };

} // namespace nitro::rhi
