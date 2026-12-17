#pragma once

#include "core/math/color.h"

#include <react/renderer/graphics/Color.h>

inline ::Color rn_godot_color(const facebook::react::SharedColor &p_color, const ::Color &p_default = ::Color(0, 0, 0, 0)) {
	if (!p_color) {
		return p_default;
	}
	const facebook::react::ColorComponents components = facebook::react::colorComponentsFromColor(p_color);
	return ::Color(components.red, components.green, components.blue, components.alpha);
}
