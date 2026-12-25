#pragma once
#include <memory>
#include <span>
#include "IPass.hpp"
#include "../graphicsPipeline.hpp"

class VertexBuffer;
struct RenderInstanceGroup;

class InstancedOpaquePass final : public IPass {
public:
	InstancedOpaquePass();

	~InstancedOpaquePass() override;

	void configure(const RenderContext& ctx,
	               const FrameGraph& graph,
	               GraphicsEncoder& encoder,
	               EventBus& eventBus) override;

	void execute(const RenderContext& ctx, const FrameGraph& graph, GraphicsEncoder& encoder) override;

private:
	void prepareInstanceBuffer(const RenderContext& ctx);

	void uploadInstanceData() const;

	GraphicsPipeline mPipeline{};
	std::unique_ptr<VertexBuffer> mVBO;
	std::span<RenderInstanceGroup> mObjects;
};
