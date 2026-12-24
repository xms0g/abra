#pragma once
#include "event.hpp"

struct GuiPostProcessEvent : Event {
	explicit GuiPostProcessEvent(const uint32_t i, const bool e, const float exp, const float intens,
	                             const float focus, const float radius)
		: id(i),
		  enabled(e),
		  exposure(exp),
		  intensity(intens),
		  focusDistance(focus),
		  blurRadius(radius) {
	}

	uint32_t id;
	bool enabled;
	float exposure;
	float intensity;
	float focusDistance;
	float blurRadius;
};
