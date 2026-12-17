#include "nitro-frame/graph/render-graph-executor.h"

namespace nitro::frame
{
    GraphPrepareResult RenderGraphExecutor::prepare(RenderGraphBuilder &graph, ResourceManager &rm, const GraphExecuteInfo &info)
    {

        auto hash = graph.structureHash();

        if (m_structureHash != hash || !m_compiled)
        {
            m_compiledGraph = graph.compile();
            m_compiled = true;
            m_structureHash = hash;
            ++m_compileCount;
        }

        rm.build();

        GraphPrepareResult result;
        if (info.view)
        {
            frame::ViewBuildInfo buildInfo{
                .handle = info.view->handle,
                .extent = info.view->size,
                .structureHash = hash,
                .lifetimes = m_compiledGraph.lifetimes};
            result.viewResourcesRebuilt = rm.buildViewResources(buildInfo);
        }
        else
        {
            assert(m_compiledGraph.lifetimes.empty() &&
                   "scene-stage graph declared a transient texture; not supported yet");
        }

        return result;
    }

    void RenderGraphExecutor::run(RenderGraphBuilder &graph, const GraphExecuteInfo &info)
    {
        graph.execute(m_compiledGraph, info);
    }
} // namespace nitro::frame
