#include "ca.hpp"
#include "../../descriptorSet.hpp"
#include "../../graphicsEncoder.hpp"
#include "../../../event/events/guiPostProcessEvent.hpp"

ChromaticAberration::ChromaticAberration(const std::string& name, const bool enabled)
	: BasePostEffect(name, enabled) {
}

void ChromaticAberration::configure(const FrameGraph& graph) {
	std::vector<PipelineShaderStage> stages;
	stages.emplace_back(ShaderLoader::load("models/quad2.vert"), ShaderStageType::Vertex);
	stages.emplace_back(ShaderLoader::load("post-processing/ca.frag"), ShaderStageType::Fragment);

	mPipeline = GraphicsPipeline::createFullscreenQuadPipeline(stages,  {
		.bindings = {
			{.name = "screenTexture", .type = DescriptorType::SampledImage, .binding = 0}
		}
	});
}

DescriptorSet* ChromaticAberration::render(GraphicsEncoder& encoder,
                          DescriptorSet& dscSet,
                          DescriptorSet& renderTargetDscSet,
                          FrameBuffer* renderTarget) {
	encoder.bindFrameBuffer(*renderTarget);
	encoder.clearFrameBuffer(ClearMask::Color);

	encoder.bindPipeline(mPipeline);
	encoder.setUniform("intensity", mIntensity);
	encoder.bindDescriptorSet(mPipeline.layout().descriptorSets[0], dscSet);
	encoder.draw(3);

	return &renderTargetDscSet;
}

void ChromaticAberration::updateFromEventImpl(const GuiPostProcessEvent& event) {
	mIntensity = event.intensity;
}
