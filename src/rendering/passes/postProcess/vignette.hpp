#pragma once
#include "basePostEffect.hpp"

class FrameBuffer;

class Vignette final : public BasePostEffect {
public:
	explicit Vignette(const std::string& name, bool enabled = false);

	void configure(const FrameGraph& graph) override;

	DescriptorSet* render(GraphicsEncoder& encoder,
	                      DescriptorSet& dscSet,
	                      DescriptorSet& renderTargetDscSet,
	                      FrameBuffer* renderTarget) override;

protected:
	void updateFromEventImpl(const GuiPostProcessEvent& event) override;

private:
	float mIntensity{0.5f};
	float mRadius{0.4f};
};
