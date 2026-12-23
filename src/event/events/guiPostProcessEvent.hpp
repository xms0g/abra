#pragma once
#include "event.hpp"

struct GuiPostProcessEvent : Event {
	explicit GuiPostProcessEvent(const uint32_t i, const bool e, const float exp, const float intens,
	                             const float focus, const float radius, const float vigRadius,
	                             const float flareThresh, const float haloRadius)
		: id(i),
		  enabled(e),
		  exposure(exp),
		  intensity(intens),
		  focusDistance(focus),
		  blurRadius(radius),
		  vignetteRadius(vigRadius),
		  flareThreshold(flareThresh),
		  flareHaloRadius(haloRadius) {
	}

	uint32_t id;
	bool enabled;
	float exposure;
	float intensity;
	float focusDistance;
	float blurRadius;
	float vignetteRadius;
	float flareThreshold;
	float flareHaloRadius;
};
