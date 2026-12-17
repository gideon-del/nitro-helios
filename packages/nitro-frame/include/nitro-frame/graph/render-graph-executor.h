#pragma once
#include "nitro-frame/graph/render-graph.h"

namespace nitro::frame
{
    struct GraphPrepareResult
    {
        bool viewResourcesRebuilt = false;
    };
    class RenderGraphExecutor
    {
    public:
        GraphPrepareResult prepare(RenderGraphBuilder &graph, ResourceManager &rm, const GraphExecuteInfo &info);
        void run(RenderGraphBuilder &graph, const GraphExecuteInfo &info);
        void reset()
        {
            m_compiled = false;
            m_structureHash = 0;
        }
        uint32_t compileCount() const { return m_compileCount; }

    private:
        CompiledRenderGraph m_compiledGraph;
        bool m_compiled = false;
        size_t m_structureHash = 0;
        uint32_t m_compileCount = 0;
    };
} // namespace nitro::frame
