#include "dof.hpp"
#include "../../../core/camera.hpp"
#include "../../descriptorSet.hpp"
#include "../../graphicsEncoder.hpp"
#include "../../../event/events/guiPostProcessEvent.hpp"

DepthOfField::DepthOfField(const Camera& camera)
	: BasePostEffect("Depth of Field", false), mCamera(camera) {
}

void DepthOfField::configure(const FrameGraph& graph) {
	std::vector<PipelineShaderStage> stages;
	stages.emplace_back(ShaderLoader::load("models/quad2.vert"), ShaderStageType::Vertex);
	stages.emplace_back(ShaderLoader::load("post-processing/dof.frag"), ShaderStageType::Fragment);

	mPipeline = GraphicsPipeline::createFullscreenQuadPipeline(stages,  {
		.bindings = {
			{.name = "screenTexture", .type = DescriptorType::SampledImage, .binding = 0},
			{.name = "sceneDepth", .type = DescriptorType::SampledImage, .binding = 1}
		}
	});
}

DescriptorSet* DepthOfField::render(GraphicsEncoder& encoder,
									DescriptorSet& dscSet,
									DescriptorSet& renderTargetDscSet,
									FrameBuffer* renderTarget) {
	encoder.bindFrameBuffer(*renderTarget);
	encoder.clearFrameBuffer(ClearMask::Color);

	encoder.bindPipeline(mPipeline);
	encoder.setUniform("nearPlane", mCamera.znear());
	encoder.setUniform("farPlane", mCamera.zfar());
	encoder.setUniform("focusDistance", mFocusDistance);
	encoder.setUniform("blurRadius", mBlurRadius);
	encoder.bindDescriptorSet(mPipeline.layout().descriptorSets[0], dscSet);
	encoder.draw(3);

	return &renderTargetDscSet;
}

void DepthOfField::updateFromEventImpl(const GuiPostProcessEvent& event) {
	mFocusDistance = event.focusDistance;
	mBlurRadius = event.blurRadius;
}
