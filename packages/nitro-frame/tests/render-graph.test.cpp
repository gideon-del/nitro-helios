#include <catch2/catch_test_macros.hpp>
#include "fake-texture.h"
#include "recording-command-buffer.h"
#include "nitro-frame/graph/render-graph.h"
#include "nitro-frame/graph/render-graph-executor.h"
#include "counting-device.h"
#include <ranges>

using namespace nitro;

static const frame::RenderPassExecute noop = [](const frame::PassContext &ctx) {};
TEST_CASE("RAW chain")
{
    tests::CountingDevice device;

    frame::ResourceManager resourceManager{device};
    frame::RenderGraphBuilder renderGraph{resourceManager};

    frame::RenderViewHandle viewHandle{1, 1};

    rhi::TextureDesc desc;

    frame::GPUResourceOptions options;
    options.lifetime = frame::ResourceLifetimeType::Transient;
    options.viewHandle = viewHandle;
    options.scope = frame::ResourceScope::View;

    auto X = renderGraph.createTexture("X", desc, frame::ResourceSize::textureViewRelative(), options);

    auto &a = renderGraph.addRenderPass("A", noop)
                  .write(X, rhi::ResourceState::ShaderWrite);

    auto &b = renderGraph.addRenderPass("B", noop)
                  .read(X, rhi::ResourceState::ShaderRead);

    REQUIRE_NOTHROW(renderGraph.compile());

    auto *logical = renderGraph.get(X);

    REQUIRE(logical->versions.size() == 1);

    CHECK(logical->versions[0].producer == (int)a.index());

    CHECK(std::ranges::find(logical->versions[0].consumers, (int)b.index()) != logical->versions[0].consumers.end());

    CHECK(renderGraph.orderOf("A") < renderGraph.orderOf("B"));
}
TEST_CASE("WAR chain")
{
    tests::CountingDevice device;

    frame::ResourceManager resourceManager{device};
    frame::RenderGraphBuilder renderGraph{resourceManager};

    frame::RenderViewHandle viewHandle{1, 1};

    rhi::TextureDesc desc;

    frame::GPUResourceOptions options;
    options.lifetime = frame::ResourceLifetimeType::Persistent;
    options.viewHandle = viewHandle;
    options.scope = frame::ResourceScope::View;

    auto X = renderGraph.createTexture("X", desc, frame::ResourceSize::textureViewRelative(), options);

    auto &b = renderGraph.addRenderPass("B", noop)
                  .read(X, rhi::ResourceState::ShaderRead);
    auto &a = renderGraph.addRenderPass("A", noop)
                  .write(X, rhi::ResourceState::ShaderWrite);

    REQUIRE_NOTHROW(renderGraph.compile());

    auto *logical = renderGraph.get(X);

    REQUIRE(logical->versions.size() == 2);

    CHECK(logical->versions[0].producer == frame::kExternalProducer);
    CHECK(logical->versions[1].producer == (int)a.index());

    CHECK(std::ranges::find(logical->versions[0].consumers, (int)b.index()) != logical->versions[0].consumers.end());
    auto orderA = renderGraph.orderOf("A");
    auto orderB = renderGraph.orderOf("B");

    CHECK(orderA > orderB);
}
TEST_CASE("WAW chain")
{
    tests::CountingDevice device;

    frame::ResourceManager resourceManager{device};
    frame::RenderGraphBuilder renderGraph{resourceManager};

    frame::RenderViewHandle viewHandle{1, 1};

    rhi::TextureDesc desc;

    frame::GPUResourceOptions options;
    options.lifetime = frame::ResourceLifetimeType::Transient;
    options.viewHandle = viewHandle;
    options.scope = frame::ResourceScope::View;

    auto X = renderGraph.createTexture("X", desc, frame::ResourceSize::textureViewRelative(), options);

    auto &a = renderGraph.addRenderPass("A", noop)
                  .write(X, rhi::ResourceState::ShaderWrite);
    auto &b = renderGraph.addRenderPass("B", noop)
                  .write(X, rhi::ResourceState::ShaderWrite);

    auto compiledGraph = renderGraph.compile();

    REQUIRE(compiledGraph.steps.size() == 2);

    auto *logical = renderGraph.get(X);

    REQUIRE(logical->versions.size() == 2);
    CHECK(logical->versions[0].producer == (int)a.index());
    CHECK(logical->versions[1].producer == (int)b.index());

    auto orderA = renderGraph.orderOf("A");
    auto orderB = renderGraph.orderOf("B");

    CHECK(orderA < orderB);
}
TEST_CASE("Same pass writes twice (different mips)")
{
    tests::CountingDevice device;

    frame::ResourceManager resourceManager{device};
    frame::RenderGraphBuilder renderGraph{resourceManager};

    frame::RenderViewHandle viewHandle{1, 1};

    rhi::TextureDesc desc;
    desc.mipmaps = 2;

    frame::GPUResourceOptions options;
    options.lifetime = frame::ResourceLifetimeType::Transient;
    options.viewHandle = viewHandle;
    options.scope = frame::ResourceScope::View;

    auto X = renderGraph.createTexture("X", desc, frame::ResourceSize::textureViewRelative(), options);

    renderGraph.addRenderPass("A", noop)
        .write(X, rhi::ResourceState::ShaderWrite, rhi::TextureSubresource{.baseMip = 0, .mipCount = 1})
        .write(X, rhi::ResourceState::ShaderWrite, rhi::TextureSubresource{.baseMip = 1, .mipCount = 1});

    frame::CompiledRenderGraph compiledGraph;
    REQUIRE_NOTHROW(compiledGraph = renderGraph.compile());

    auto *logical = renderGraph.get(X);
    REQUIRE(compiledGraph.steps.size() == 1);
    REQUIRE(logical->versions.size() == 1);

    CHECK(compiledGraph.steps[0].textureBarriers.size() == 2);
}
TEST_CASE("Read then write in one pass")
{
    tests::CountingDevice device;

    frame::ResourceManager resourceManager{device};
    frame::RenderGraphBuilder renderGraph{resourceManager};

    frame::RenderViewHandle viewHandle{1, 1};

    rhi::TextureDesc desc;
    desc.mipmaps = 2;

    frame::GPUResourceOptions options;
    options.lifetime = frame::ResourceLifetimeType::Persistent;
    options.viewHandle = viewHandle;
    options.scope = frame::ResourceScope::View;

    auto X = renderGraph.createTexture("X", desc, frame::ResourceSize::textureViewRelative(), options);

    auto &a = renderGraph.addRenderPass("A", noop)
                  .read(X, rhi::ResourceState::ShaderRead)
                  .write(X, rhi::ResourceState::ShaderWrite);

    REQUIRE_NOTHROW(renderGraph.compile());

    auto *logical = renderGraph.get(X);
    REQUIRE(logical->versions.size() == 2);
    CHECK(logical->versions[0].producer == frame::kExternalProducer);
    CHECK(logical->versions[1].producer == (int)a.index());
    CHECK(std::ranges::find(logical->versions[0].consumers, (int)a.index()) != logical->versions[0].consumers.end());
}

TEST_CASE("Cycle")
{
    tests::CountingDevice device;

    frame::ResourceManager resourceManager{device};
    frame::RenderGraphBuilder renderGraph{resourceManager};

    frame::RenderViewHandle viewHandle{1, 1};

    rhi::TextureDesc desc;
    desc.mipmaps = 2;

    frame::GPUResourceOptions options;
    options.lifetime = frame::ResourceLifetimeType::Transient;
    options.viewHandle = viewHandle;
    options.scope = frame::ResourceScope::View;

    auto X = renderGraph.createTexture("X", desc, frame::ResourceSize::textureViewRelative(), options);
    auto Y = renderGraph.createTexture("Y", desc, frame::ResourceSize::textureViewRelative(), options);

    auto &a = renderGraph.addRenderPass("A", noop)
                  .write(X, rhi::ResourceState::ShaderWrite);

    renderGraph.addRenderPass("B", noop)
        .read(X, rhi::ResourceState::ShaderRead)
        .write(Y, rhi::ResourceState::ShaderWrite);
    a.read(Y, rhi::ResourceState::ShaderRead);

    CHECK_THROWS_AS(renderGraph.compile(), std::runtime_error);
}
TEST_CASE("Transient lifetime")
{
    tests::CountingDevice device;

    frame::ResourceManager resourceManager{device};
    frame::RenderGraphBuilder renderGraph{resourceManager};

    frame::RenderViewHandle viewHandle{1, 1};

    rhi::TextureDesc desc;
    desc.mipmaps = 2;

    frame::GPUResourceOptions options;
    options.lifetime = frame::ResourceLifetimeType::Transient;
    options.viewHandle = viewHandle;
    options.scope = frame::ResourceScope::View;

    auto X = renderGraph.createTexture("X", desc, frame::ResourceSize::textureViewRelative(), options);
    auto Y = renderGraph.createTexture("Y", desc, frame::ResourceSize::textureViewRelative(), options);
    renderGraph.addRenderPass("A", noop)
        .write(X, rhi::ResourceState::ShaderWrite);
    renderGraph.addRenderPass("B", noop)
        .read(X, rhi::ResourceState::ShaderRead);
    renderGraph.addRenderPass("C", noop)
        .write(Y, rhi::ResourceState::ShaderWrite);

    frame::CompiledRenderGraph compiledGraph;
    REQUIRE_NOTHROW(compiledGraph = renderGraph.compile());

    auto lifetimes = compiledGraph.lifetimes;

    auto *logical = renderGraph.get(X);
    const auto &xLifetime = lifetimes.at(logical->physicalHandle);

    CHECK(xLifetime.createdAt == renderGraph.orderOf("A"));
    CHECK(xLifetime.lastUse == renderGraph.orderOf("B"));
}

TEST_CASE("Temporal previous doesn’t create an edge")
{
    tests::CountingDevice device;

    frame::ResourceManager resourceManager{device};
    frame::RenderGraphBuilder renderGraph{resourceManager};

    frame::RenderViewHandle viewHandle{1, 1};

    rhi::TextureDesc desc;
    desc.mipmaps = 2;

    frame::GPUResourceOptions options;
    options.lifetime = frame::ResourceLifetimeType::Persistent;
    options.viewHandle = viewHandle;
    options.scope = frame::ResourceScope::View;
    options.instanceType = frame::ResourceInstanceType::Temporal;
    options.historyCount = 2;

    auto hiz = renderGraph.createTemporalTexture("Hi-Z", desc, frame::ResourceSize::textureViewRelative(), options);

    auto &a = renderGraph.addRenderPass("A", noop)
                  .write(hiz.current, rhi::ResourceState::ShaderWrite);

    auto &b = renderGraph.addRenderPass("B", noop)
                  .read(hiz.previous, rhi::ResourceState::ShaderRead);

    frame::CompiledRenderGraph compiledGraph;
    REQUIRE_NOTHROW(compiledGraph = renderGraph.compile());

    CHECK(hiz.current != hiz.previous);

    auto *current = renderGraph.get(hiz.current);
    auto *previous = renderGraph.get(hiz.previous);

    REQUIRE(current->versions.size() == 2);
    CHECK(current->versions[1].producer == (int)a.index());
    CHECK(std::ranges::find(previous->versions[0].consumers, (int)b.index()) != previous->versions[0].consumers.end());

    CHECK(compiledGraph.steps.size() == 2);
}

TEST_CASE("Structure Hash")
{
    tests::CountingDevice device;

    frame::ResourceManager resourceManager{device};
    frame::RenderGraphBuilder firstRenderGraph{resourceManager};
    frame::RenderGraphBuilder secondRenderGraph{resourceManager};

    frame::RenderViewHandle viewHandle{1, 1};

    rhi::TextureDesc desc;
    desc.mipmaps = 2;

    frame::GPUResourceOptions options;
    options.lifetime = frame::ResourceLifetimeType::Transient;
    options.viewHandle = viewHandle;
    options.scope = frame::ResourceScope::View;

    auto firstX = firstRenderGraph.createTexture("X", desc, frame::ResourceSize::textureViewRelative(), options);
    auto firstY = firstRenderGraph.createTexture("Y", desc, frame::ResourceSize::textureViewRelative(), options);
    firstRenderGraph.addRenderPass("A", noop)
        .write(firstX, rhi::ResourceState::ShaderWrite);
    firstRenderGraph.addRenderPass("B", noop)
        .read(firstX, rhi::ResourceState::ShaderRead);
    firstRenderGraph.addRenderPass("C", noop)
        .write(firstY, rhi::ResourceState::ShaderWrite);

    auto secondX = secondRenderGraph.createTexture("X", desc, frame::ResourceSize::textureViewRelative(), options);
    auto secondY = secondRenderGraph.createTexture("Y", desc, frame::ResourceSize::textureViewRelative(), options);
    secondRenderGraph.addRenderPass("A", noop)
        .write(secondX, rhi::ResourceState::ShaderWrite);
    secondRenderGraph.addRenderPass("B", noop)
        .read(secondX, rhi::ResourceState::ShaderRead);
    secondRenderGraph.addRenderPass("C", noop)
        .write(secondY, rhi::ResourceState::ShaderWrite);

    CHECK(firstRenderGraph.structureHash() == secondRenderGraph.structureHash());
}

TEST_CASE("RAW vs WAW")
{
    tests::CountingDevice device;

    frame::ResourceManager resourceManager{device};
    frame::RenderGraphBuilder firstRenderGraph{resourceManager};
    frame::RenderGraphBuilder secondRenderGraph{resourceManager};

    frame::RenderViewHandle viewHandle{1, 1};

    rhi::TextureDesc desc;
    desc.mipmaps = 2;

    frame::GPUResourceOptions options;
    options.lifetime = frame::ResourceLifetimeType::Transient;
    options.viewHandle = viewHandle;
    options.scope = frame::ResourceScope::View;

    auto firstX = firstRenderGraph.createTexture("X", desc, frame::ResourceSize::textureViewRelative(), options);
    firstRenderGraph.addRenderPass("A", noop)
        .write(firstX, rhi::ResourceState::ShaderWrite);
    firstRenderGraph.addRenderPass("B", noop)
        .read(firstX, rhi::ResourceState::ShaderRead);

    auto secondX = secondRenderGraph.createTexture("X", desc, frame::ResourceSize::textureViewRelative(), options);

    secondRenderGraph.addRenderPass("A", noop)
        .write(secondX, rhi::ResourceState::ShaderWrite);
    secondRenderGraph.addRenderPass("B", noop)
        .write(secondX, rhi::ResourceState::ShaderWrite);

    CHECK(firstRenderGraph.structureHash() != secondRenderGraph.structureHash());
}
TEST_CASE("Texture resource range")
{
    tests::CountingDevice device;

    frame::ResourceManager resourceManager{device};
    frame::RenderGraphBuilder firstRenderGraph{resourceManager};
    frame::RenderGraphBuilder secondRenderGraph{resourceManager};

    frame::RenderViewHandle viewHandle{1, 1};

    rhi::TextureDesc desc;
    desc.mipmaps = 3;

    frame::GPUResourceOptions options;
    options.lifetime = frame::ResourceLifetimeType::Transient;
    options.viewHandle = viewHandle;
    options.scope = frame::ResourceScope::View;

    auto firstX = firstRenderGraph.createTexture("X", desc, frame::ResourceSize::textureViewRelative(), options);

    firstRenderGraph.addRenderPass("A", noop)
        .write(firstX, rhi::ResourceState::ShaderWrite, rhi::TextureSubresource{.baseMip = 0, .mipCount = 1})
        .write(firstX, rhi::ResourceState::ShaderWrite, rhi::TextureSubresource{.baseMip = 1, .mipCount = 1});

    auto secondX = secondRenderGraph.createTexture("X", desc, frame::ResourceSize::textureViewRelative(), options);

    secondRenderGraph.addRenderPass("A", noop)
        .write(secondX, rhi::ResourceState::ShaderWrite, rhi::TextureSubresource{.baseMip = 1, .mipCount = 1})
        .write(secondX, rhi::ResourceState::ShaderWrite, rhi::TextureSubresource{.baseMip = 2, .mipCount = 1});

    CHECK(firstRenderGraph.structureHash() != secondRenderGraph.structureHash());
}

void runFrame(frame::RenderGraphBuilder &builder, frame::ResourceManager &rm, rhi::RHICommandBuffer &cmd, frame::RenderView &view, frame::ResourceFrameInfo &frameInfo)
{

    auto compiledGraph = builder.compile();

    frame::ViewBuildInfo buildInfo{
        .handle = frameInfo.viewHandle,
        .extent = view.size,
        .structureHash = builder.structureHash(),
        .lifetimes = compiledGraph.lifetimes};

    rm.build();
    rm.buildViewResources(buildInfo);
    builder.execute(compiledGraph, {cmd, &view, frameInfo});
}
TEST_CASE("Pass execute run in order")
{

    tests::CountingDevice device;

    frame::ResourceManager resourceManager{device};
    frame::RenderGraphBuilder renderGraph(resourceManager);

    frame::RenderViewHandle viewHandle{1, 1};

    frame::RenderView view;
    view.historyValid = true;
    view.frameIdx = 0;
    view.size = {100, 100};

    rhi::TextureDesc desc;
    desc.mipmaps = 3;

    frame::GPUResourceOptions options;
    options.lifetime = frame::ResourceLifetimeType::Transient;
    options.viewHandle = viewHandle;
    options.scope = frame::ResourceScope::View;

    auto X = renderGraph.createTexture("X", desc, frame::ResourceSize::textureViewRelative(), options);

    std::vector<std::string> passNames;
    renderGraph.addRenderPass("A", [&](const frame::PassContext &ctx)
                              { passNames.push_back("A"); })
        .write(X, rhi::ResourceState::ShaderWrite);
    renderGraph.addRenderPass("B", [&](const frame::PassContext &ctx)
                              { passNames.push_back("B"); })
        .read(X, rhi::ResourceState::ShaderRead);
    renderGraph.addRenderPass("C", [&](const frame::PassContext &ctx)
                              { passNames.push_back("C"); })
        .write(X, rhi::ResourceState::ShaderWrite);

    tests::RecordingCommandBuffer cmd;

    frame::ResourceFrameInfo frameinfo;
    frameinfo.viewHandle = viewHandle;
    frameinfo.viewFrame = view.frameIdx;
    frameinfo.rhiFrame = 0;

    runFrame(
        renderGraph,
        resourceManager,
        cmd,
        view,
        frameinfo);

    REQUIRE(passNames.size() == 3);

    CHECK(cmd.barrierEmitCalls() == 3);

    for (int i = 0; i < (int)passNames.size(); i++)
    {
        CHECK((int)renderGraph.orderOf(passNames[i]) == i);
    }
}
TEST_CASE("Pass with no resource emit no call")
{

    tests::CountingDevice device;

    frame::ResourceManager resourceManager{device};
    frame::RenderGraphBuilder renderGraph(resourceManager);

    frame::RenderViewHandle viewHandle{1, 1};

    frame::RenderView view;
    view.historyValid = true;
    view.frameIdx = 0;
    view.size = {100, 100};

    std::vector<std::string> passNames;
    renderGraph.addRenderPass("A", [&](const frame::PassContext &ctx)
                              { passNames.push_back("A"); });

    tests::RecordingCommandBuffer cmd;

    frame::ResourceFrameInfo frameinfo;
    frameinfo.viewHandle = viewHandle;
    frameinfo.viewFrame = view.frameIdx;
    frameinfo.rhiFrame = 0;

    runFrame(
        renderGraph,
        resourceManager,
        cmd,
        view,
        frameinfo);

    REQUIRE(passNames.size() == 1);

    CHECK(cmd.barrierEmitCalls() == 0);
}
TEST_CASE("Discard over two frames")
{

    tests::CountingDevice device;

    frame::ResourceManager resourceManager{device};
    frame::RenderGraphBuilder firstGraph(resourceManager);

    frame::RenderViewHandle viewHandle{1, 1};

    frame::RenderView view;
    view.historyValid = true;
    view.frameIdx = 0;
    view.size = {100, 100};

    rhi::TextureDesc desc;
    desc.mipmaps = 3;

    frame::GPUResourceOptions options;
    options.lifetime = frame::ResourceLifetimeType::Transient;
    options.viewHandle = viewHandle;
    options.scope = frame::ResourceScope::View;

    auto firstX = firstGraph.createTexture("X", desc, frame::ResourceSize::textureViewRelative(), options);

    frame::GPUResourceOptions persistentOption;
    persistentOption.viewHandle = viewHandle;
    persistentOption.scope = frame::ResourceScope::View;

    auto firstP = firstGraph.createTexture("P", desc, frame::ResourceSize::textureViewRelative(), persistentOption);

    std::vector<std::string> passNames;
    firstGraph.addRenderPass("A", [&](const frame::PassContext &ctx)
                             { passNames.push_back("A"); })
        .write(firstX, rhi::ResourceState::ShaderWrite)
        .write(firstP, rhi::ResourceState::ShaderWrite);

    tests::RecordingCommandBuffer cmd;

    frame::ResourceFrameInfo frameinfo;
    frameinfo.viewHandle = viewHandle;
    frameinfo.viewFrame = view.frameIdx;
    frameinfo.rhiFrame = 0;

    runFrame(
        firstGraph,
        resourceManager,
        cmd,
        view,
        frameinfo);

    cmd.clearRecording();
    passNames.clear();

    view.frameIdx = 1;
    frameinfo.viewFrame = view.frameIdx;
    frameinfo.rhiFrame = 1;
    frame::RenderGraphBuilder secondGraph(resourceManager);

    auto secondX = secondGraph.createTexture("X", desc, frame::ResourceSize::textureViewRelative(), options);
    auto secondP = secondGraph.createTexture("P", desc, frame::ResourceSize::textureViewRelative(), persistentOption);

    secondGraph.addRenderPass("A", [&](const frame::PassContext &ctx)
                              { passNames.push_back("A"); })
        .write(secondX, rhi::ResourceState::ShaderWrite)
        .write(secondP, rhi::ResourceState::ShaderWrite);

    runFrame(
        secondGraph,
        resourceManager,
        cmd,
        view,
        frameinfo);
    REQUIRE(passNames.size() == 1);

    CHECK(device.getCreateCount() == 2);

    auto &textureBarriers = cmd.resolvedTextureBarriers();

    REQUIRE(textureBarriers.size() == 2);

    auto *logicalX = secondGraph.get(secondX);
    auto *logicalP = secondGraph.get(secondP);

    // Retain state for access mode in the backend
    CHECK(textureBarriers[0].from == rhi::ResourceState::ShaderWrite);
    CHECK(textureBarriers[0].discard);

    CHECK(textureBarriers[0].texture == resourceManager.get(logicalX->physicalHandle, frameinfo));

    CHECK(textureBarriers[1].from == rhi::ResourceState::ShaderWrite);
    CHECK(textureBarriers[1].texture == resourceManager.get(logicalP->physicalHandle, frameinfo));
}

TEST_CASE("Previous resolves to the other instance")
{

    tests::CountingDevice device;
    frame::ResourceManager resourceManager{device};
    frame::RenderGraphBuilder renderGraph(resourceManager);

    frame::RenderViewHandle viewHandle{1, 1};

    frame::RenderView view;
    view.historyValid = true;
    view.frameIdx = 0;
    view.size = {100, 100};

    rhi::TextureDesc desc;

    frame::GPUResourceOptions options;
    options.lifetime = frame::ResourceLifetimeType::Persistent;
    options.viewHandle = viewHandle;
    options.scope = frame::ResourceScope::View;
    options.instanceType = frame::ResourceInstanceType::Temporal;
    options.historyCount = 2;

    auto H = renderGraph.createTemporalTexture("H", desc, frame::ResourceSize::textureViewRelative(), options);

    renderGraph.addRenderPass("A", noop)
        .write(H.current, rhi::ResourceState::ShaderWrite);
    renderGraph.addRenderPass("B", noop)
        .read(H.previous, rhi::ResourceState::ShaderRead);

    tests::RecordingCommandBuffer cmd;

    frame::ResourceFrameInfo frameInfo;
    frameInfo.viewHandle = viewHandle;
    frameInfo.viewFrame = view.frameIdx;
    frameInfo.rhiFrame = 0;

    runFrame(renderGraph, resourceManager, cmd, view, frameInfo);

    auto physical = renderGraph.get(H.previous)->physicalHandle;
    auto *currentTex = resourceManager.get(physical, frameInfo);
    auto *previousTex = resourceManager.previous(physical, frameInfo);

    REQUIRE(currentTex != previousTex);

    auto &barriers = cmd.resolvedTextureBarriers();

    REQUIRE(barriers.size() == 2);
    auto readBarrier = std::ranges::find_if(barriers, [&](const auto &b)
                                            { return b.to == rhi::ResourceState::ShaderRead; });
    REQUIRE(readBarrier != barriers.end());
    CHECK(readBarrier->texture == previousTex);
    CHECK(readBarrier->texture != currentTex);

    auto writeBarrier = std::ranges::find_if(barriers, [&](const auto &b)
                                             { return b.to == rhi::ResourceState::ShaderWrite; });
    REQUIRE(writeBarrier != barriers.end());
    CHECK(writeBarrier->texture == currentTex);
}

TEST_CASE("Temporal rotation: current at N is previous at N+1")
{
    tests::CountingDevice device;
    frame::ResourceManager resourceManager{device};
    frame::RenderGraphBuilder renderGraph(resourceManager);

    frame::RenderViewHandle viewHandle{1, 1};

    frame::RenderView view;
    view.historyValid = true;
    view.frameIdx = 0;
    view.size = {100, 100};

    rhi::TextureDesc desc;

    frame::GPUResourceOptions options;
    options.lifetime = frame::ResourceLifetimeType::Persistent;
    options.viewHandle = viewHandle;
    options.scope = frame::ResourceScope::View;
    options.instanceType = frame::ResourceInstanceType::Temporal;
    options.historyCount = 2;

    auto H = renderGraph.createTemporalTexture("H", desc, frame::ResourceSize::textureViewRelative(), options);
    renderGraph.addRenderPass("A", noop)
        .write(H.current, rhi::ResourceState::ShaderWrite);

    tests::RecordingCommandBuffer cmd;

    frame::ResourceFrameInfo frameInfo;
    frameInfo.viewHandle = viewHandle;
    frameInfo.viewFrame = 0;
    frameInfo.rhiFrame = 0;

    runFrame(renderGraph, resourceManager, cmd, view, frameInfo);

    auto physical = renderGraph.get(H.current)->physicalHandle;

    frame::ResourceFrameInfo frameN = frameInfo;
    frameN.viewFrame = 1;

    frame::ResourceFrameInfo frameNext = frameInfo;
    frameNext.viewFrame = 2;

    CHECK(resourceManager.get(physical, frameN) != resourceManager.get(physical, frameNext));

    CHECK(resourceManager.get(physical, frameN) == resourceManager.previous(physical, frameNext));
}

TEST_CASE("Executor recompiles only on structure change")
{
    tests::CountingDevice device;
    frame::ResourceManager rm{device};
    frame::RenderGraphExecutor executor;
    tests::RecordingCommandBuffer cmd;

    frame::RenderViewHandle viewHandle{1, 1};
    frame::RenderView view;
    view.handle = viewHandle;
    view.size = {100, 100};

    frame::ResourceFrameInfo frameInfo;
    frameInfo.viewHandle = viewHandle;

    rhi::TextureDesc desc;

    frame::GPUResourceOptions options;
    options.lifetime = frame::ResourceLifetimeType::Transient;
    options.viewHandle = viewHandle;
    options.scope = frame::ResourceScope::View;
    options.instanceType = frame::ResourceInstanceType::Single;

    auto frame = [&](bool extraPass)
    {
        frame::RenderGraphBuilder graph{rm};

        auto X = graph.createTexture("X", desc, frame::ResourceSize::textureViewRelative(), options);

        graph.addRenderPass("A", noop)
            .write(X, rhi::ResourceState::ShaderWrite);
        graph.addRenderPass("B", noop)
            .read(X, rhi::ResourceState::ShaderRead);

        if (extraPass)
        {
            graph.addRenderPass("C", noop)
                .write(X, rhi::ResourceState::ShaderWrite);
        }
        frame::GraphExecuteInfo info{cmd, &view, frameInfo};
        executor.prepare(graph, rm, info);
        executor.run(graph, info);
    };

    frame(false);
    CHECK(executor.compileCount() == 1);
    frame(false);
    CHECK(executor.compileCount() == 1);
    frame(true);
    CHECK(executor.compileCount() == 2);
}

TEST_CASE("Scene stage without a view")
{
    tests::CountingDevice device;
    frame::ResourceManager rm{device};
    frame::RenderGraphExecutor executor;
    tests::RecordingCommandBuffer cmd;

    frame::ResourceFrameInfo frameInfo;

    rhi::BufferDesc desc;

    frame::GPUResourceOptions options;
    options.lifetime = frame::ResourceLifetimeType::Persistent;
    options.scope = frame::ResourceScope::Global;
    options.instanceType = frame::ResourceInstanceType::Single;

    int runs = 0;
    const frame::RenderView *seenView = reinterpret_cast<const frame::RenderView *>(0x1);
    auto frame = [&](bool hasPass)
    {
        frame::RenderGraphBuilder graph{rm};

        if (hasPass)
        {
            auto X = graph.createBuffer("X", desc, frame::ResourceSize::bufferAbsolute(2), options);

            graph.addRenderPass("A", [&](const frame::PassContext &p)
                                { ++runs;  seenView = p.viewPtr; })
                .write(X, rhi::ResourceState::ShaderWrite);
        }
        frame::GraphExecuteInfo info{cmd, nullptr, frameInfo};
        executor.prepare(graph, rm, info);
        executor.run(graph, info);
    };

    REQUIRE_NOTHROW(frame(false));
    CHECK(cmd.barrierEmitCalls() == 0);

    frame(true);

    CHECK(runs == 1);
    CHECK(seenView == nullptr);
}

TEST_CASE("Global temporal rotation without a view")
{
    tests::CountingDevice device;
    frame::ResourceManager resourceManager{device};
    frame::RenderGraphBuilder renderGraph(resourceManager);

    rhi::BufferDesc desc;

    frame::GPUResourceOptions options;
    options.lifetime = frame::ResourceLifetimeType::Persistent;
    options.scope = frame::ResourceScope::Global;
    options.instanceType = frame::ResourceInstanceType::Temporal;
    options.historyCount = 2;

    auto H = renderGraph.createTemporalBuffer("H", desc, frame::ResourceSize::bufferAbsolute(20), options);
    renderGraph.addRenderPass("A", noop)
        .write(H.current, rhi::ResourceState::ShaderWrite);

    tests::RecordingCommandBuffer cmd;

    frame::ResourceFrameInfo frameInfo;
    frameInfo.viewFrame = 0;
    frameInfo.rhiFrame = 0;
    frameInfo.globalFrame = 0;

    frame::RenderGraphExecutor executor;

    frame::GraphExecuteInfo info{cmd, nullptr, frameInfo};

    executor.prepare(renderGraph, resourceManager, info);
    executor.run(renderGraph, info);

    auto physical = renderGraph.get(H.current)->physicalHandle;

    frame::ResourceFrameInfo frameN = frameInfo;
    frameN.globalFrame = 1;

    frame::ResourceFrameInfo frameNext = frameInfo;
    frameNext.globalFrame = 2;

    CHECK(resourceManager.get(physical, frameN) != resourceManager.get(physical, frameNext));

    CHECK(resourceManager.get(physical, frameN) == resourceManager.previous(physical, frameNext));
}