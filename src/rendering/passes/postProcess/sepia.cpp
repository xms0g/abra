#include "sepia.hpp"
#include "../../shader.hpp"
#include "../../descriptorSet.hpp"
#include "../../graphicsEncoder.hpp"
#include "../../frameGraph.hpp"
#include "../../buffers/frameBuffer.hpp"

Sepia::Sepia(const std::string& name, const bool enabled)
	: BasePostEffect(name, enabled) {
}

void Sepia::configure(const FrameGraph& graph) {
	mPipeline = GraphicsPipeline::createFullscreenQuadPipeline("post-processing/sepia.frag", {
		.bindings = {
			{.name = "screenTexture", .type = DescriptorType::SampledImage, .binding = 0}
		}
	});
}

DescriptorSet* Sepia::render(GraphicsEncoder& encoder,
                             DescriptorSet& dscSet,
                             DescriptorSet& renderTargetDscSet,
                             FrameBuffer* renderTarget) {
	encoder.bindFrameBuffer(*renderTarget);
	encoder.clearFrameBuffer(ClearMask::Color);

	encoder.bindPipeline(mPipeline);
	encoder.bindDescriptorSet(mPipeline.layout().descriptorSets[0], dscSet);
	encoder.draw(3);

	return &renderTargetDscSet;
}

void Sepia::updateFromEventImpl(const GuiPostProcessEvent& event) {
}
