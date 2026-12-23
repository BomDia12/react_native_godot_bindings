#include "rn_color.h"

#include "rn_theme_metrics.h"

::Color rn_godot_color(const facebook::react::SharedColor &p_color, const RNThemeMetrics *p_theme, const ::Color &p_default) {
	if (!p_color) {
		return p_default;
	}
	if (const uint32_t item = (*p_color).theme_item; item != 0 && p_theme) {
		return p_theme->find_color(item).value_or(::Color(0, 0, 0, 0));
	}
	const facebook::react::ColorComponents components = facebook::react::colorComponentsFromColor(p_color);
	return ::Color(components.red, components.green, components.blue, components.alpha);
}
