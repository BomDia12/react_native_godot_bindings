#include "rn_text_shaper.h"

#include "../godot_compat.h"
#include "../host/rn_runtime_telemetry.h"
#include "rn_color.h"
#include "rn_font.h"

#include <react/renderer/graphics/Color.h>

#include <cmath>

namespace {

using namespace facebook::react;

// Every span has a size, at least React's default, so with a theme type that
// default counts as unset.
float effective_font_size(const TextAttributes &p_attributes, float p_default_size, const std::string &p_theme_type = "") {
	const bool unset = std::isnan(p_attributes.fontSize) || (!p_theme_type.empty() && p_attributes.fontSize == TextAttributes::defaultTextAttributes().fontSize);
	const float size = unset ? p_default_size : p_attributes.fontSize;
	if (!p_attributes.allowFontScaling.value_or(true) || std::isnan(p_attributes.fontSizeMultiplier)) {
		return size;
	}
	float multiplier = p_attributes.fontSizeMultiplier;
	if (!std::isnan(p_attributes.maxFontSizeMultiplier) && p_attributes.maxFontSizeMultiplier >= 1) {
		multiplier = std::min(multiplier, p_attributes.maxFontSizeMultiplier);
	}
	return size * multiplier;
}

float font_multiplier(const TextAttributes &p_attributes, float p_size) {
	return std::isnan(p_attributes.fontSize) || p_attributes.fontSize == 0 ? 1 : p_size / p_attributes.fontSize;
}

// Every span has a color, at least React's default, so with a theme type that
// default counts as unset.
::Color themed_color(const SharedColor &p_color, const RNThemeMetrics &p_metrics, const RNThemeTypeMetrics &p_type) {
	return p_color && p_color != TextAttributes::defaultTextAttributes().foregroundColor ? rn_godot_color(p_color, &p_metrics, p_type.color) : p_type.color;
}

// Natural, start and end follow the layout direction, as I18nManager RTL
// applications expect. Left and right swap in right-to-left layouts too, as
// iOS's RCTResolveTextAlignment and Android's text layout do.
HorizontalAlignment horizontal_alignment(std::optional<TextAlignment> p_alignment, bool p_rtl_layout) {
	switch (p_alignment.value_or(TextAlignment::Natural)) {
		case TextAlignment::Center:
			return HORIZONTAL_ALIGNMENT_CENTER;
		case TextAlignment::Left:
			return p_rtl_layout ? HORIZONTAL_ALIGNMENT_RIGHT : HORIZONTAL_ALIGNMENT_LEFT;
		case TextAlignment::Right:
			return p_rtl_layout ? HORIZONTAL_ALIGNMENT_LEFT : HORIZONTAL_ALIGNMENT_RIGHT;
		case TextAlignment::Justified:
			return HORIZONTAL_ALIGNMENT_FILL;
		case TextAlignment::End:
			return p_rtl_layout ? HORIZONTAL_ALIGNMENT_LEFT : HORIZONTAL_ALIGNMENT_RIGHT;
		default:
			return p_rtl_layout ? HORIZONTAL_ALIGNMENT_RIGHT : HORIZONTAL_ALIGNMENT_LEFT;
	}
}

TextServer::OverrunBehavior overrun(EllipsizeMode p_mode) {
	return p_mode == EllipsizeMode::Clip ? TextServer::OVERRUN_TRIM_CHAR : TextServer::OVERRUN_TRIM_ELLIPSIS;
}

RNParagraphLayout::EllipsisPosition ellipsis_position(EllipsizeMode p_mode) {
	switch (p_mode) {
		case EllipsizeMode::Head:
			return RNParagraphLayout::ELLIPSIS_HEAD;
		case EllipsizeMode::Middle:
			return RNParagraphLayout::ELLIPSIS_MIDDLE;
		default:
			return RNParagraphLayout::ELLIPSIS_TAIL;
	}
}

RNParagraphLayout::DecorationStyle decoration_style(std::optional<TextDecorationStyle> p_style) {
	switch (p_style.value_or(TextDecorationStyle::Solid)) {
		case TextDecorationStyle::Double:
			return RNParagraphLayout::DECORATION_DOUBLE;
		case TextDecorationStyle::Dotted:
			return RNParagraphLayout::DECORATION_DOTTED;
		case TextDecorationStyle::Dashed:
			return RNParagraphLayout::DECORATION_DASHED;
		default:
			return RNParagraphLayout::DECORATION_SOLID;
	}
}

PackedStringArray font_features(std::optional<FontVariant> p_variant) {
	PackedStringArray features;
	const int variant = int(p_variant.value_or(FontVariant::Default));
	const std::pair<FontVariant, const char *> named[] = {
		{ FontVariant::SmallCaps, "smcp" },
		{ FontVariant::OldstyleNums, "onum" },
		{ FontVariant::LiningNums, "lnum" },
		{ FontVariant::TabularNums, "tnum" },
		{ FontVariant::ProportionalNums, "pnum" },
	};
	for (const auto &[flag, tag] : named) {
		if (variant & int(flag)) {
			features.push_back(tag);
		}
	}
	for (int set = 1; set <= 20; ++set) {
		if (variant & (int(FontVariant::StylisticOne) << (set - 1))) {
			features.push_back(vformat("ss%02d", set));
		}
	}
	return features;
}

// Godot's case mapping is one character to one character, so indices into the
// attributed string stay valid for hit testing and selection.
String transformed(const String &p_text, std::optional<TextTransform> p_transform) {
	switch (p_transform.value_or(TextTransform::None)) {
		case TextTransform::Uppercase:
			return p_text.to_upper();
		case TextTransform::Lowercase:
			return p_text.to_lower();
		case TextTransform::Capitalize: {
			String result = p_text;
			const PackedInt32Array words = rn_text_server()->string_get_word_breaks(p_text);
			for (int i = 0; i + 1 < words.size(); i += 2) {
				result[words[i]] = String::chr(p_text[words[i]]).to_upper()[0];
			}
			return result;
		}
		default:
			return p_text;
	}
}

} // namespace

RNTextShaper::RNTextShaper(std::shared_ptr<const RNThemeMetricsStore> p_theme, size_t p_max_fonts) :
		theme(std::move(p_theme)), max_fonts(MAX(p_max_fonts, size_t(1))) {
}

Ref<Font> RNTextShaper::_cached(const FontKey &p_key) const {
	std::lock_guard lock(mutex);
	auto found = fonts.find(p_key);
	if (found == fonts.end()) {
		return Ref<Font>();
	}
	recent.splice(recent.begin(), recent, found->second);
	return found->second->font;
}

// Two threads can build the same font at once, and the first one kept wins.
// Evicting drops only the cache's reference; text that uses a font keeps it.
Ref<Font> RNTextShaper::_remember(const FontKey &p_key, const Ref<Font> &p_font) const {
	std::lock_guard lock(mutex);
	auto [found, inserted] = fonts.try_emplace(p_key, recent.end());
	if (!inserted) {
		return found->second->font;
	}
	recent.push_front({ p_key, p_font });
	found->second = recent.begin();
	if (recent.size() > max_fonts) {
		fonts.erase(recent.back().key);
		recent.pop_back();
	}
	return p_font;
}

Ref<Font> RNTextShaper::_font(const TextAttributes &p_attributes, const RNThemeMetrics &p_metrics) const {
	// Zero keys text that asks for no weight apart from text that asks for regular.
	const int weight = p_attributes.fontWeight ? int(*p_attributes.fontWeight) : 0;
	const bool italic = p_attributes.fontStyle.value_or(FontStyle::Normal) != FontStyle::Normal;
	const int spacing = std::isnan(p_attributes.letterSpacing) ? 0 : int(Math::round(p_attributes.letterSpacing));
	const int variant = int(p_attributes.fontVariant.value_or(FontVariant::Default));
	const RNThemedFontFamily themed = RNThemedFontFamily::parse(p_attributes.fontFamily);
	const Ref<Font> theme_font = themed.theme_type.empty() ? p_metrics.text_font : p_metrics.get_type("RichTextLabel", themed.theme_type).font;
	const FontKey key(uint64_t(theme_font.is_valid() ? theme_font->get_instance_id() : ObjectID()), p_attributes.fontFamily, weight, italic, spacing, variant);
	if (const Ref<Font> cached = _cached(key); cached.is_valid()) {
		return cached;
	}
	if (retired) {
		return theme_font;
	}
	// Loading a font file and creating variations work off the main thread:
	// loads defer their signal connections to it, and connecting takes the
	// object's signal lock.
	Ref<Font> base = theme_font;
	Dictionary variation;
	if (!themed.family.empty()) {
		base = rn_load_font_family(String::utf8(themed.family.c_str()), variation);
	}
	if (base.is_null()) {
		// "System" is React Native's name for the platform's own font.
		if (themed.family != "System") {
			ERR_PRINT(vformat("fontFamily '%s' did not resolve to a registered alias or a res:// Godot Font.", String::utf8(themed.family.c_str())));
		}
		base = theme_font;
	}
	const String variation_weight = variation.get("weight", "normal");
	const int alias_weight = variation_weight == "bold" ? 700 : variation_weight.is_valid_int() ? variation_weight.to_int()
																								: 400;
	const bool alias_italic = String(variation.get("style", "normal")) == "italic";
	RNFontStyle style;
	style.weight = p_attributes.fontWeight ? weight : alias_weight;
	style.weight_requested = p_attributes.fontWeight.has_value() || variation.has("weight");
	style.italic = p_attributes.fontStyle ? italic : alias_italic;
	style.letter_spacing = spacing;
	style.features = font_features(p_attributes.fontVariant);
	const Ref<Font> font = rn_font_variation(base, style);
	return font.is_null() ? theme_font : _remember(key, font);
}

size_t RNTextShaper::font_count() const {
	std::lock_guard lock(mutex);
	return fonts.size();
}

void RNTextShaper::trim() const {
	std::lock_guard lock(mutex);
	fonts.clear();
	recent.clear();
}

SurfaceId RNTextShaper::surface_of(const AttributedString &p_string) {
	const auto &fragments = p_string.getFragments();
	return fragments.empty() ? -1 : fragments.front().parentShadowView.surfaceId;
}

Ref<Font> RNTextShaper::resolve_font(const TextAttributes &p_attributes, SurfaceId p_surface, int &r_size, ::Color &r_color) const {
	const std::shared_ptr<const RNThemeMetrics> metrics = theme->get(p_surface);
	const std::string theme_type = RNThemedFontFamily::parse(p_attributes.fontFamily).theme_type;
	const RNThemeTypeMetrics &type = metrics->get_type("RichTextLabel", theme_type);
	r_size = MAX(1, int(Math::round(effective_font_size(p_attributes, theme_type.empty() ? metrics->text_font_size : type.font_size, theme_type))));
	r_color = theme_type.empty() ? rn_godot_color(p_attributes.foregroundColor, metrics.get(), metrics->text_color) : themed_color(p_attributes.foregroundColor, *metrics, type);
	return _font(p_attributes, *metrics);
}

void RNTextShaper::_shape(const AttributedString &p_string, const ParagraphAttributes &p_paragraph, float p_width, float p_scale, SurfaceId p_surface, RNParagraphLayout &r_layout) const {
	if (telemetry) {
		telemetry->text_shapes.fetch_add(1, std::memory_order_relaxed);
	}
	const std::shared_ptr<const RNThemeMetrics> metrics = theme->get(p_surface);
	::Vector<RNParagraphLayout::Fragment> fragments;
	std::optional<TextAlignment> alignment;
	std::optional<WritingDirection> direction;
	std::optional<LayoutDirection> layout_direction;
	int attachments = 0;
	for (const AttributedString::Fragment &fragment : p_string.getFragments()) {
		const TextAttributes &attributes = fragment.textAttributes;
		alignment = alignment ? alignment : attributes.alignment;
		direction = direction ? direction : attributes.baseWritingDirection;
		layout_direction = layout_direction ? layout_direction : attributes.layoutDirection;
		RNParagraphLayout::Fragment output;
		output.text = transformed(String::utf8(fragment.string.c_str()), attributes.textTransform);
		output.font = _font(attributes, *metrics);
		const std::string theme_type = RNThemedFontFamily::parse(attributes.fontFamily).theme_type;
		const RNThemeTypeMetrics &type = metrics->get_type("RichTextLabel", theme_type);
		const float size = effective_font_size(attributes, theme_type.empty() ? metrics->text_font_size : type.font_size, theme_type);
		output.font_size = MAX(1, int(Math::round(size * p_scale)));
		output.color = theme_type.empty() ? rn_godot_color(attributes.foregroundColor, metrics.get(), metrics->text_color) : themed_color(attributes.foregroundColor, *metrics, type);
		if (fragment.isAttachment()) {
			const Size view = fragment.parentShadowView.layoutMetrics.frame.size;
			output.object = attachments++;
			output.object_size = Size2(view.width, view.height);
			fragments.push_back(output);
			continue;
		}
		output.background = rn_godot_color(attributes.backgroundColor, metrics.get(), ::Color(0, 0, 0, 0));
		output.line_height = std::isnan(attributes.lineHeight) ? 0 : attributes.lineHeight * font_multiplier(attributes, size) * p_scale;
		const TextDecorationLineType decoration = attributes.textDecorationLineType.value_or(TextDecorationLineType::None);
		if (decoration == TextDecorationLineType::Underline || decoration == TextDecorationLineType::UnderlineStrikethrough) {
			output.decorations |= RNParagraphLayout::DECORATION_UNDERLINE;
		}
		if (decoration == TextDecorationLineType::Strikethrough || decoration == TextDecorationLineType::UnderlineStrikethrough) {
			output.decorations |= RNParagraphLayout::DECORATION_STRIKETHROUGH;
		}
		output.decoration_color = rn_godot_color(attributes.textDecorationColor, metrics.get(), output.color);
		output.decoration_style = decoration_style(attributes.textDecorationStyle);
		if (attributes.textShadowColor || attributes.textShadowOffset) {
			output.shadow_color = rn_godot_color(attributes.textShadowColor, metrics.get(), ::Color(0, 0, 0, 1.0f / 3));
			const Size offset = attributes.textShadowOffset.value_or(Size{});
			output.shadow_offset = Vector2(offset.width, offset.height) * p_scale;
			output.shadow_radius = std::isnan(attributes.textShadowRadius) ? 0 : attributes.textShadowRadius * p_scale;
		}
		fragments.push_back(output);
	}
	const bool rtl_layout = layout_direction == LayoutDirection::RightToLeft;
	RNParagraphLayout::Attributes attributes;
	attributes.width = p_width;
	attributes.max_lines = p_paragraph.maximumNumberOfLines;
	attributes.overrun = overrun(p_paragraph.ellipsizeMode);
	attributes.ellipsis = ellipsis_position(p_paragraph.ellipsizeMode);
	attributes.alignment = horizontal_alignment(alignment, rtl_layout);
	attributes.direction = direction == WritingDirection::RightToLeft ? TextServer::DIRECTION_RTL : direction == WritingDirection::LeftToRight ? TextServer::DIRECTION_LTR
																																			   : TextServer::DIRECTION_AUTO;
	r_layout.shape(fragments, attributes);
}

void RNTextShaper::shape(const AttributedString &p_string, const ParagraphAttributes &p_paragraph, const Size2 &p_available, SurfaceId p_surface, RNParagraphLayout &r_layout) const {
	const float width = std::isfinite(p_available.x) && p_available.x > 0 ? p_available.x : -1;
	_shape(p_string, p_paragraph, width, 1, p_surface, r_layout);
	if (!p_paragraph.adjustsFontSizeToFit) {
		return;
	}
	auto fits = [&]() {
		return !r_layout.is_truncated() && (!std::isfinite(p_available.y) || r_layout.get_size().y <= p_available.y);
	};
	if (fits()) {
		return;
	}
	// Searches hundredths of the scale between minimumFontScale and 1.
	const float minimum = std::isnan(p_paragraph.minimumFontScale) ? 0.01f : CLAMP(p_paragraph.minimumFontScale, 0.01f, 1.0f);
	int low = int(Math::round(minimum * 100));
	int high = 99;
	while (low < high) {
		const int middle = (low + high + 1) / 2;
		_shape(p_string, p_paragraph, width, middle / 100.0f, p_surface, r_layout);
		if (fits()) {
			low = middle;
		} else {
			high = middle - 1;
		}
	}
	_shape(p_string, p_paragraph, width, low / 100.0f, p_surface, r_layout);
}
