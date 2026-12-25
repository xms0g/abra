#include "kernel.hpp"
#include "../../shader.hpp"
#include "../../descriptorSet.hpp"
#include "../../graphicsEncoder.hpp"
#include "../../frameGraph.hpp"
#include "../../buffers/frameBuffer.hpp"

Kernel::Kernel(const std::string& name, const std::array<float, KERNEL_SIZE>& kernel, const bool enabled)
	: BasePostEffect(name, enabled),
	  mKernel(kernel) {
}

void Kernel::configure(const FrameGraph& graph) {
	mPipeline = GraphicsPipeline::createFullscreenQuadPipeline("post-processing/kernel.frag", {
		.bindings = {
			{.name = "screenTexture", .type = DescriptorType::SampledImage, .binding = 0}
		}
	});
}

DescriptorSet* Kernel::render(GraphicsEncoder& encoder,
                              DescriptorSet& dscSet,
                              DescriptorSet& renderTargetDscSet,
                              FrameBuffer* renderTarget) {
	encoder.bindFrameBuffer(*renderTarget);
	encoder.clearFrameBuffer(ClearMask::Color);

	encoder.bindPipeline(mPipeline);
	encoder.setUniform("kernel", mKernel.data(), mKernel.size());
	encoder.bindDescriptorSet(mPipeline.layout().descriptorSets[0], dscSet);
	encoder.draw(3);

	return &renderTargetDscSet;
}

void Kernel::updateFromEventImpl(const GuiPostProcessEvent& event) {
}
