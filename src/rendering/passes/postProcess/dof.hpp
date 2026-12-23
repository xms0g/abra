#pragma once
#include "basePostEffect.hpp"

class Camera;

class DepthOfField final : public BasePostEffect {
public:
	explicit DepthOfField(const Camera& camera);

	void configure(const FrameGraph& graph) override;

	DescriptorSet* render(GraphicsEncoder& encoder,
	                      DescriptorSet& dscSet,
	                      DescriptorSet& renderTargetDscSet,
	                      FrameBuffer* renderTarget) override;

protected:
	void updateFromEventImpl(const GuiPostProcessEvent& event) override;

private:
	const Camera& mCamera;
	float mFocusDistance{5.0f};
	float mBlurRadius{6.0f};
};
