#pragma once
#include <array>
#include "basePostEffect.hpp"
#include "../../descriptorSet.hpp"

class LensFlare final : public BasePostEffect {
public:
	explicit LensFlare(const std::string& name, bool enabled = false);

	void configure(const FrameGraph& graph) override;

	DescriptorSet* render(GraphicsEncoder& encoder,
	                      DescriptorSet& dscSet,
	                      DescriptorSet& renderTargetDscSet,
	                      FrameBuffer* renderTarget) override;

protected:
	void updateFromEventImpl(const GuiPostProcessEvent& event) override;

private:
	void brightFilterPass(GraphicsEncoder& encoder, const DescriptorSet& dscSet);

	void blurPass(GraphicsEncoder& encoder, uint32_t iterations);

	void ghostPass(GraphicsEncoder& encoder);

	void combinePass(GraphicsEncoder& encoder, const DescriptorSet& dscSet, const FrameBuffer& renderTarget);

	// Draws into the current half resolution target and makes it the source of the next pass.
	void drawAndSwap(GraphicsEncoder& encoder);

	std::array<FrameBuffer*, 2> mRenderTargets{};
	std::array<DescriptorSet, 2> mRenderTargetsDescSets{};
	uint32_t mTarget{0};

	GraphicsPipeline mBrightFilterPipeline;
	GraphicsPipeline mBlurPipeline;
	GraphicsPipeline mGhostPipeline;
	GraphicsPipeline mCombinePipeline;

	float mIntensity{0.3f};
	float mThreshold{0.9f};
	float mHaloRadius{0.4f};
};
