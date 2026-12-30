#pragma once
#include <memory>
#include "glm/glm.hpp"
#include "data.hpp"
#include "../../buffers/uniformBuffer.hpp"
#include "../../graphicsPipeline.hpp"

class GraphicsEncoder;
class FrameGraph;
class EventBus;
struct UpdateShadowMapEvent;
class DirectionalShadow;
class OmnidirectionalShadow;
class PerspectiveShadow;
struct RenderContext;

class ShadowSystem {
public:
	ShadowSystem();

	~ShadowSystem();

	void configure(const RenderContext& ctx, const FrameGraph& graph, GraphicsEncoder& encoder, EventBus& eventBus);

private:
	void directionalShadowPass();

	void omnidirectionalShadowPass();

	void perspectiveShadowPass();

	void onGuiUpdate(const UpdateShadowMapEvent& event);

	const RenderContext* mCtx{nullptr};
	const FrameGraph* mGraph{nullptr};
	GraphicsEncoder* mEncoder{nullptr};
	UniformBuffer mUBO;
	GraphicsPipeline mDirPipeline;
	GraphicsPipeline mOmnidirPipeline;
	GraphicsPipeline mPersPipeline;
	std::unique_ptr<DirectionalShadow> mDirShadow;
	std::unique_ptr<OmnidirectionalShadow> mOmnidirShadow;
	std::unique_ptr<PerspectiveShadow> mPersShadow;
};
