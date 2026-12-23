#include "postProcess.hpp"
#include "grayscale.hpp"
#include "sepia.hpp"
#include "bloom.hpp"
#include "ca.hpp"
#include "gamma.hpp"
#include "toneMapping.hpp"
#include "kernel.hpp"
#include "fxaa.hpp"
#include "dof.hpp"
#include "vignette.hpp"
#include "lensFlare.hpp"
#include "kernels.hpp"
#include "../../shader.hpp"
#include "../../graphicsEncoder.hpp"
#include "../../frameGraph.hpp"
#include "../../buffers/frameBuffer.hpp"
#include "../../../event/eventBus.hpp"
#include "../../../event/events/guiPostProcessEvent.hpp"
#include "../../context/renderContext.hpp"
#include "../../../config/configManager.hpp"

PostProcessPass::PostProcessPass() = default;

PostProcessPass::~PostProcessPass() = default;

void PostProcessPass::configure(const RenderContext& ctx,
                                const FrameGraph& graph,
                                GraphicsEncoder& encoder,
                                EventBus& eventBus) {
	mEffects = {
		std::make_shared<DepthOfField>(*ctx.camera),
		std::make_shared<Bloom>("Bloom", false),
		std::make_shared<LensFlare>("Lens Flare", false),
		std::make_shared<ToneMapping>("Tone Mapping", false),
		std::make_shared<Grayscale>("Grayscale", false),
		std::make_shared<Sepia>("Sepia", false),
		std::make_shared<Kernel>("Blur", blurKernel, false),
		std::make_shared<Kernel>("Edge Detection", edgeKernel, false),
		std::make_shared<Kernel>("Sharpen", sharpenKernel, false),
		std::make_shared<ChromaticAberration>("Chromatic Aberration", false),
		std::make_shared<Vignette>("Vignette", false),
		std::make_shared<Gamma>("Gamma Correction", true),
		std::make_shared<FXAA>("FXAA", false),
	};

	for (const auto& effect: mEffects) {
		effect->configure(graph);
	}

	std::vector<PipelineShaderStage> stages;
	stages.emplace_back(ShaderLoader::load("models/quad2.vert"), ShaderStageType::Vertex);
	stages.emplace_back(ShaderLoader::load("models/quad.frag"), ShaderStageType::Fragment);

	mPipeline = GraphicsPipeline::createFullscreenQuadPipeline(stages, {
		.bindings = {
			{.name = "screenTexture", .type = DescriptorType::SampledImage, .binding = 0}
		}
	});

	mIndexes.sceneBuffer = graph.getResourceID(CONFIG_MANAGER.get<bool>("msaa.enabled") ? "intermediateBuffer" : "sceneBuffer");
	mRenderTargets = {&graph.getResource(graph.getResourceID("ping")), &graph.getResource(graph.getResourceID("pong"))};

	DescriptorSet pingDescSet{};
	pingDescSet.write(0, *mRenderTargets[0]->texture());

	DescriptorSet pongDescSet{};
	pongDescSet.write(0, *mRenderTargets[1]->texture());

	mRenderTargetsDescSets = {pingDescSet, pongDescSet};
	eventBus.subscribeToEvent<PostProcessPass, GuiPostProcessEvent>(this, &PostProcessPass::onGuiUpdate);
}

void PostProcessPass::execute(const RenderContext& ctx, const FrameGraph& graph, GraphicsEncoder& encoder) {
	bool toggle = false;

	DescriptorSet sceneDescSet{};
	const auto& scene = graph.getResource(mIndexes.sceneBuffer);
	sceneDescSet.write(0, *scene.texture()).write(1, *scene.texture(1));

	DescriptorSet* dscSet = &sceneDescSet;
	for (const auto& effect: mEffects) {
		if (!effect->enabled())
			continue;

		dscSet = effect->render(encoder, *dscSet, mRenderTargetsDescSets[toggle], mRenderTargets[toggle]);
		toggle = !toggle;
	}

	encoder.bindFrameBuffer();
	encoder.bindPipeline(mPipeline);
	encoder.bindDescriptorSet(mPipeline.layout().descriptorSets[0], *dscSet);
	encoder.draw(3);
}

void PostProcessPass::onGuiUpdate(const GuiPostProcessEvent& event) {
	const auto& effect = mEffects[event.id];
	effect->updateFromEvent(event);
}
