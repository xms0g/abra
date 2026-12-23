#include "lensFlare.hpp"
#include "../../shader.hpp"
#include "../../graphicsEncoder.hpp"
#include "../../frameGraph.hpp"
#include "../../buffers/frameBuffer.hpp"

namespace {
GraphicsPipeline createPipeline(const std::string& fragmentShader, const std::vector<DescriptorBinding>& bindings) {
	std::vector<PipelineShaderStage> stages;
	stages.emplace_back(ShaderLoader::load("models/quad2.vert"), ShaderStageType::Vertex);
	stages.emplace_back(ShaderLoader::load(fragmentShader), ShaderStageType::Fragment);

	return GraphicsPipeline::createFullscreenQuadPipeline(stages, {.bindings = bindings});
}
}

LensFlare::LensFlare(const std::string& name, const bool enabled)
	: BasePostEffect(name, enabled) {
}

void LensFlare::configure(const FrameGraph& graph) {
	mBrightFilterPipeline = createPipeline("post-processing/lensFlare/brightFilter.frag", {
		{.name = "screenTexture", .type = DescriptorType::SampledImage, .binding = 0}
	});
	mBlurPipeline = createPipeline("post-processing/bloom/blur.frag", {
		{.name = "screenTexture", .type = DescriptorType::SampledImage, .binding = 0}
	});
	mGhostPipeline = createPipeline("post-processing/lensFlare/ghosts.frag", {
		{.name = "brightTexture", .type = DescriptorType::SampledImage, .binding = 0}
	});
	mCombinePipeline = createPipeline("post-processing/lensFlare/combine.frag", {
		{.name = "screenTexture", .type = DescriptorType::SampledImage, .binding = 0},
		{.name = "flareTexture", .type = DescriptorType::SampledImage, .binding = 1}
	});

	mRenderTargets = {
		&graph.getResource(graph.getResourceID("lensFlarePing")),
		&graph.getResource(graph.getResourceID("lensFlarePong"))
	};

	for (size_t i = 0; i < mRenderTargets.size(); ++i) {
		mRenderTargetsDescSets[i].write(0, *mRenderTargets[i]->texture());
	}
}

DescriptorSet* LensFlare::render(GraphicsEncoder& encoder,
                                 DescriptorSet& dscSet,
                                 DescriptorSet& renderTargetDscSet,
                                 FrameBuffer* renderTarget) {
	const auto& halfRes = *mRenderTargets[0];
	encoder.setViewport({.x = 0, .y = 0, .width = halfRes.width(), .height = halfRes.height()});

	mTarget = 0;
	brightFilterPass(encoder, dscSet);
	blurPass(encoder, 1); // the ghosts minify the image, so blur first to avoid shimmering
	ghostPass(encoder);
	blurPass(encoder, 3);

	encoder.setViewport({.x = 0, .y = 0, .width = renderTarget->width(), .height = renderTarget->height()});
	combinePass(encoder, dscSet, *renderTarget);

	return &renderTargetDscSet;
}

void LensFlare::updateFromEventImpl(const GuiPostProcessEvent& event) {
	mIntensity = event.intensity;
	mThreshold = event.flareThreshold;
	mHaloRadius = event.flareHaloRadius;
}

void LensFlare::brightFilterPass(GraphicsEncoder& encoder, const DescriptorSet& dscSet) {
	encoder.bindPipeline(mBrightFilterPipeline);
	encoder.setUniform("threshold", mThreshold);
	encoder.bindDescriptorSet(mBrightFilterPipeline.layout().descriptorSets[0], dscSet);
	drawAndSwap(encoder);
}

void LensFlare::blurPass(GraphicsEncoder& encoder, const uint32_t iterations) {
	encoder.bindPipeline(mBlurPipeline);
	for (uint32_t i = 0; i < iterations; ++i) {
		for (const bool horizontal: {true, false}) {
			encoder.setUniform("horizontal", horizontal);
			encoder.bindDescriptorSet(mBlurPipeline.layout().descriptorSets[0], mRenderTargetsDescSets[1 - mTarget]);
			drawAndSwap(encoder);
		}
	}
}

void LensFlare::ghostPass(GraphicsEncoder& encoder) {
	encoder.bindPipeline(mGhostPipeline);
	encoder.setUniform("haloRadius", mHaloRadius);
	encoder.bindDescriptorSet(mGhostPipeline.layout().descriptorSets[0], mRenderTargetsDescSets[1 - mTarget]);
	drawAndSwap(encoder);
}

void LensFlare::combinePass(GraphicsEncoder& encoder, const DescriptorSet& dscSet, const FrameBuffer& renderTarget) {
	DescriptorSet combineDescSet{};
	combineDescSet.write(0, dscSet[0]);
	combineDescSet.write(1, mRenderTargetsDescSets[1 - mTarget][0]);

	encoder.bindFrameBuffer(renderTarget);
	encoder.clearFrameBuffer(ClearMask::Color);

	encoder.bindPipeline(mCombinePipeline);
	encoder.setUniform("intensity", mIntensity);
	encoder.bindDescriptorSet(mCombinePipeline.layout().descriptorSets[0], combineDescSet);
	encoder.draw(3);
}

void LensFlare::drawAndSwap(GraphicsEncoder& encoder) {
	encoder.bindFrameBuffer(*mRenderTargets[mTarget]);
	encoder.clearFrameBuffer(ClearMask::Color);
	encoder.draw(3);
	mTarget = 1 - mTarget;
}
