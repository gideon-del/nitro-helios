#include "nitro-rhi/pipeline-cache.h"

namespace nitro::rhi
{
    PipelineCache::~PipelineCache()
    {
        for (auto &[key, pipeline] : m_graphics)
            m_device.destroy(pipeline);
        for (auto &[key, pipeline] : m_compute)
            m_device.destroy(pipeline);
    }

    RHIPipeline *PipelineCache::get(const PipelineDesc &desc)
    {
        PipelineKey key{desc};

        auto it = m_graphics.find(key);

        if (it != m_graphics.end())
        {
            return m_device.resolve(it->second);
        }

        auto pipeline = m_device.create(key.desc);
        m_graphics.emplace(std::move(key), pipeline);

        return m_device.resolve(pipeline);
    }
    RHIComputePipeline *PipelineCache::get(const ComputePipelineDesc &desc)
    {

        auto it = m_compute.find(desc);

        if (it != m_compute.end())
        {
            return m_device.resolve(it->second);
        }

        auto pipeline = m_device.create(desc);

        m_compute[desc] = pipeline;

        return m_device.resolve(pipeline);
    }
} // namespace nitro::rhi
