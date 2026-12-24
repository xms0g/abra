#include "bloom.hpp"
#include "../../shader.hpp"
#include "../../graphicsEncoder.hpp"
#include "../../frameGraph.hpp"
#include "../../descriptorSet.hpp"
#include "../../buffers/frameBuffer.hpp"

Bloom::Bloom(const std::string& name, const bool enabled)
	: BasePostEffect(name, enabled) {
}

Bloom::~Bloom() = default;

void Bloom::configure(const FrameGraph& graph) {
	mBrightFilterPipeline = GraphicsPipeline::createFullscreenQuadPipeline("post-processing/bloom/brightFilter.frag", {
		.bindings = {
			{.name = "screenTexture", .type = DescriptorType::SampledImage, .binding = 0}
		}
	});

	mBlurPipeline = GraphicsPipeline::createFullscreenQuadPipeline("post-processing/bloom/blur.frag", {
		.bindings = {
			{.name = "screenTexture", .type = DescriptorType::SampledImage, .binding = 0}
		}
	});

	mCombinePipeline = GraphicsPipeline::createFullscreenQuadPipeline("post-processing/bloom/combine.frag", {
		.bindings = {
			{.name = "screenTexture", .type = DescriptorType::SampledImage, .binding = 0},
			{.name = "bloomBlur", .type = DescriptorType::SampledImage, .binding = 1}
		}
	});
	mRenderTargets = {&graph.getResource(graph.getResourceID("bloomPing")), &graph.getResource(graph.getResourceID("bloomPong"))};

	DescriptorSet pingDescSet{};
	pingDescSet.write(0, *mRenderTargets[0]->texture());

	DescriptorSet pongDescSet{};
	pongDescSet.write(0, *mRenderTargets[1]->texture());

	mRenderTargetsDescSets = {pingDescSet, pongDescSet};
}

DescriptorSet* Bloom::render(GraphicsEncoder& encoder,
                             DescriptorSet& dscSet,
                             DescriptorSet& renderTargetDscSet,
                             FrameBuffer* renderTarget) {
	(void) renderTarget;
	(void) renderTargetDscSet;
	bool toggle = false;

	DescriptorSet* inputDescSet = brightFilterPass(encoder, dscSet, toggle);
	inputDescSet = blurPass(encoder, *inputDescSet, toggle);
	inputDescSet = combinePass(encoder, dscSet, *inputDescSet, toggle);

	return inputDescSet;
}

void Bloom::updateFromEventImpl(const GuiPostProcessEvent& event) {
}

DescriptorSet* Bloom::brightFilterPass(GraphicsEncoder& encoder, const DescriptorSet& dscSet, bool& toggle) {
	encoder.bindFrameBuffer(*mRenderTargets[toggle]);
	encoder.clearFrameBuffer(ClearMask::Color);

	encoder.bindPipeline(mBrightFilterPipeline);
	encoder.bindDescriptorSet(mBrightFilterPipeline.layout().descriptorSets[0], dscSet);
	encoder.draw(3);

	DescriptorSet* renderTargetDescSet = &mRenderTargetsDescSets[toggle];
	toggle = !toggle;

	return renderTargetDescSet;
}

DescriptorSet* Bloom::blurPass(GraphicsEncoder& encoder, DescriptorSet& dscSet, bool& toggle) {
	DescriptorSet* renderTargetDescSet = &dscSet;

	encoder.bindPipeline(mBlurPipeline);
	for (int i = 0; i < 10; ++i) {
		encoder.bindFrameBuffer(*mRenderTargets[toggle]);
		encoder.setUniform("horizontal", (i & 1) == 0);
		encoder.bindDescriptorSet(mBlurPipeline.layout().descriptorSets[0], *renderTargetDescSet);
		encoder.draw(3);

		renderTargetDescSet = &mRenderTargetsDescSets[toggle];
		toggle = !toggle;
	}

	return renderTargetDescSet;
}

DescriptorSet* Bloom::combinePass(GraphicsEncoder& encoder,
                                  const DescriptorSet& dscSet,
                                  const DescriptorSet& blurDscSet,
                                  const bool& toggle) {
	DescriptorSet combineDescSet{};
	combineDescSet.write(0, dscSet[0]);
	combineDescSet.write(1, blurDscSet[0]);

	encoder.bindFrameBuffer(*mRenderTargets[toggle]);

	encoder.bindPipeline(mCombinePipeline);
	encoder.bindDescriptorSet(mCombinePipeline.layout().descriptorSets[0], combineDescSet);
	encoder.draw(3);

	return &mRenderTargetsDescSets[toggle];
}
