#include "resolve.hpp"
#include "../frameGraph.hpp"
#include "../graphicsEncoder.hpp"

ResolvePass::ResolvePass() = default;

ResolvePass::~ResolvePass() = default;

void ResolvePass::configure(const RenderContext& ctx,
                            const FrameGraph& graph,
                            GraphicsEncoder& encoder,
                            EventBus& eventBus) {
}

void ResolvePass::execute(const RenderContext& ctx, const FrameGraph& graph, GraphicsEncoder& encoder) {
	const auto& sceneBuffer = graph.getResource(graph.getResourceID("sceneBuffer"));
	const auto& intermediateBuffer = graph.getResource(graph.getResourceID("intermediateBuffer"));
	encoder.blitFramebuffer(sceneBuffer, intermediateBuffer, BlitMask::Color);
}
