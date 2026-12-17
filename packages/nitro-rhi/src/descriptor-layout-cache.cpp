#include "nitro-rhi/descriptor-layout-cache.h"

namespace nitro::rhi
{

    DescriptorLayoutCache::~DescriptorLayoutCache()
    {
        for (auto &[key, layout] : m_cache)
            m_device.destroy(layout);
    }
    RHIDescriptorLayout *DescriptorLayoutCache::get(std::span<const RHIDescriptorBinding> bindings)
    {
        LayoutBindingKey key{bindings};

        if (auto it = m_cache.find(key);
            it != m_cache.end())
        {
            return m_device.resolve(it->second);
        }

        auto layoutHandle = m_device.create(key.bindings);
        m_cache.emplace(std::move(key), layoutHandle);
        return m_device.resolve(layoutHandle);
    }
} // namespace nitro::rhi
