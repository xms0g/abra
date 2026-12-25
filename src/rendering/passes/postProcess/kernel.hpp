#pragma once
#include "basePostEffect.hpp"
#include "kernels.hpp"

class Kernel final : public BasePostEffect {
public:
	Kernel(const std::string& name, const std::array<float, KERNEL_SIZE	>& kernel, bool enabled = false);

	void configure(const FrameGraph& graph) override;

	DescriptorSet* render(GraphicsEncoder& encoder,
	                      DescriptorSet& dscSet,
	                      DescriptorSet& renderTargetDscSet,
	                      FrameBuffer* renderTarget) override;

protected:
	void updateFromEventImpl(const GuiPostProcessEvent& event) override;

private:
	const std::array<float, KERNEL_SIZE>& mKernel;
};
