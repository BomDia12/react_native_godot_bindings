#pragma once
#include "../rn_godot.h"

#include <godot_cpp/classes/font.hpp>

Ref<Font> rn_load_font_family(const String &p_family, Dictionary &r_variation);
struct RNFontStyle {
	int weight = 400;
	// Text or its alias asked for a weight, which then replaces the one an
	// authored FontVariation chose, even when it is regular.
	bool weight_requested = false;
	bool italic = false;
	float letter_spacing = 0;
	// OpenType feature tags, such as "smcp" or "tnum", turned on.
	PackedStringArray features;

	bool is_default() const { return weight == 400 && !italic && letter_spacing == 0 && features.is_empty(); }
};

// p_base with p_style applied, including to every font in its fallback chain,
// so fallback glyphs match the requested weight, style and features.
Ref<Font> rn_font_variation(const Ref<Font> &p_base, const RNFontStyle &p_style);

// Godot draws no glyph of a color bitmap font, such as most systems' emoji, when
// it emboldens or slants the font, and measures it wrong. rn_font_variation leaves
// such fonts as they are, but it doesn't see the system font that Godot picks for
// a missing glyph, nor a FontVariation that a game emboldens itself. This resets
// the fonts of the emoji in p_text. Returns whether that changed one, after which
// text that was already shaped with it has to be shaped again.
bool rn_keep_color_glyphs(const Ref<Font> &p_font, const String &p_text);
