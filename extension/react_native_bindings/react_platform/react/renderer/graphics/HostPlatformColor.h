#pragma once

#include <react/renderer/graphics/ColorComponents.h>
#include <react/utils/hash_combine.h>

#include <cmath>
#include <cstdint>

namespace facebook::react {

struct Color {
	// The color as it was when parsed, which upstream code reads.
	int32_t argb = 0;
	// The PlatformColor names it follows, from rn_theme_color_item(), or 0.
	uint32_t theme_item = 0;
	// Zero is also transparent, a color of its own, so no color says so apart.
	bool undefined = false;
	// Whether a prop gave it. React Native gives text without a color an opaque
	// black, which otherwise looks the same as a black that the app asked for.
	bool given = false;

	constexpr Color(int32_t p_argb = 0, uint32_t p_theme_item = 0) :
			argb(p_argb), theme_item(p_theme_item) {}
	static constexpr Color make_undefined() {
		Color color;
		color.undefined = true;
		return color;
	}
	constexpr operator int32_t() const { return argb; }
	constexpr bool operator==(const Color &) const = default;
};

namespace HostPlatformColor {
constexpr facebook::react::Color UndefinedColor = facebook::react::Color::make_undefined();
}

inline Color hostPlatformColorFromRGBA(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
	return int32_t(uint32_t(a) << 24 | uint32_t(r) << 16 | uint32_t(g) << 8 | uint32_t(b));
}

inline Color hostPlatformColorFromComponents(ColorComponents components) {
	const auto channel = [](float value) { return static_cast<uint8_t>(std::round(value * 255)); };
	return hostPlatformColorFromRGBA(channel(components.red), channel(components.green), channel(components.blue), channel(components.alpha));
}

inline float alphaFromHostPlatformColor(Color color) {
	return float((color.argb >> 24) & 0xff);
}

inline float redFromHostPlatformColor(Color color) {
	return float((color.argb >> 16) & 0xff);
}

inline float greenFromHostPlatformColor(Color color) {
	return float((color.argb >> 8) & 0xff);
}

inline float blueFromHostPlatformColor(Color color) {
	return float(color.argb & 0xff);
}

// A view keeps its host while its theme color is transparent, as the next
// theme can show it.
inline bool hostPlatformColorIsColorMeaningful(Color color) noexcept {
	return color.theme_item != 0 || alphaFromHostPlatformColor(color) > 0;
}

inline ColorComponents colorComponentsFromHostPlatformColor(Color color) {
	return ColorComponents{
		.red = redFromHostPlatformColor(color) / 255,
		.green = greenFromHostPlatformColor(color) / 255,
		.blue = blueFromHostPlatformColor(color) / 255,
		.alpha = alphaFromHostPlatformColor(color) / 255
	};
}

} // namespace facebook::react

template <>
struct std::hash<facebook::react::Color> {
	size_t operator()(const facebook::react::Color &p_color) const {
		return facebook::react::hash_combine(p_color.argb, p_color.theme_item, p_color.undefined, p_color.given);
	}
};
