#pragma once

#include "core/math/color.h"

#include <react/renderer/graphics/Color.h>

struct RNThemeMetrics;

// p_color as p_theme has it, for a PlatformColor, or p_default when unset.
// Without a theme, a PlatformColor keeps the value it was parsed with.
::Color rn_godot_color(const facebook::react::SharedColor &p_color, const RNThemeMetrics *p_theme, const ::Color &p_default = ::Color(0, 0, 0, 0));
