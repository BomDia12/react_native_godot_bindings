#include "rn_font.h"

#include "../godot_compat.h"

#include <godot_cpp/classes/font_file.hpp>
#include <godot_cpp/classes/font_variation.hpp>
#include <godot_cpp/classes/glyph.hpp>
#include <godot_cpp/classes/text_server.hpp>

Ref<Font> rn_load_font_family(const String &p_family, Dictionary &r_variation) {
	const Dictionary aliases = ProjectSettings::get_singleton()->get_setting("react_native/text/font_aliases", Dictionary());
	Variant resource = aliases.get(p_family, p_family);
	if (resource.get_type() == Variant::DICTIONARY) {
		r_variation = resource;
		resource = r_variation.get("font", Variant());
	}
	if (resource.get_type() == Variant::OBJECT) {
		return resource;
	}
	if (resource.get_type() != Variant::STRING) {
		return Ref<Font>();
	}
	const String path = resource;
	if (!path.begins_with("res://") || path.simplify_path() != path) {
		return Ref<Font>();
	}
	Ref<Font> font = ResourceLoader::get_singleton()->load(path, "Font");
	if (font.is_null() && (path.get_extension() == "ttf" || path.get_extension() == "otf")) {
		Ref<FontFile> file;
		file.instantiate();
		if (file->load_dynamic_font(path) == OK) {
			font = file;
		}
	}
	return font;
}

namespace {

// Follows a character that has a plain form too, to ask for its emoji.
constexpr char32_t EMOJI_VARIATION = 0xfe0f;
constexpr char32_t ZERO_WIDTH_JOINER = 0x200d;
constexpr int PROBE_SIZE = 16;

bool may_be_emoji(char32_t p_character) {
	return p_character == EMOJI_VARIATION || p_character == ZERO_WIDTH_JOINER || (p_character >= 0x2190 && p_character < 0x2c00) || (p_character >= 0x1f000 && p_character < 0x20000);
}

// A font of bitmaps scales the nearest one to the size, so its scale isn't 1.
bool draws_bitmaps(const Ref<Font> &p_font) {
	const TypedArray<RID> rids = p_font->get_rids();
	if (rids.is_empty()) {
		return false;
	}
	const RID font = rids[0];
	const Ref<TextServer> server = rn_text_server();
	return server->font_get_fixed_size(font) == 0 && !server->font_is_multichannel_signed_distance_field(font) && server->font_get_scale(font, PROBE_SIZE) != 1;
}

Ref<Font> styled_font(const Ref<Font> &p_base, const RNFontStyle &p_style, bool p_top_level) {
	if (p_base.is_null()) {
		return p_base;
	}
	const int64_t weight_tag = rn_text_server()->name_to_tag("wght");
	const bool variable = p_base->get_supported_variation_list().has(weight_tag);
	// A FontVariation author's own settings stay, and the style only adds to them.
	const Ref<FontVariation> authored = p_base;
	const bool keeps_authored_weight = authored.is_valid() && Dictionary(authored->get_variation_opentype()).has(weight_tag) && !p_style.weight_requested;
	// A variable font's default instance need not be regular, so one with a
	// weight axis gets the requested weight unless its author picked one.
	if (p_style.is_default() && (!variable || keeps_authored_weight)) {
		return p_base;
	}
	Ref<FontVariation> variation;
	if (authored.is_valid()) {
		variation = authored->duplicate();
	} else {
		variation.instantiate();
		variation->set_base_font(p_base);
	}
	Dictionary coordinates = Dictionary(variation->get_variation_opentype()).duplicate();
	if (!keeps_authored_weight) {
		coordinates[weight_tag] = p_style.weight;
	}
	variation->set_variation_opentype(coordinates);
	if (draws_bitmaps(p_base)) {
		variation->set_variation_embolden(0);
		variation->set_variation_transform(Transform2D());
	} else {
		if (p_style.weight > 400 && !variable) {
			variation->set_variation_embolden(variation->get_variation_embolden() + (p_style.weight - 400) / 250.0f);
		}
		if (p_style.italic) {
			variation->set_variation_transform(variation->get_variation_transform() * Transform2D(1, 0.2, 0, 1, 0, 0));
		}
	}
	variation->set_spacing(TextServer::SPACING_GLYPH, variation->get_spacing(TextServer::SPACING_GLYPH) + int(Math::round(p_style.letter_spacing)));
	Dictionary features = Dictionary(p_base->get_opentype_features()).duplicate();
	for (const String &feature : p_style.features) {
		features[rn_text_server()->name_to_tag(feature)] = 1;
	}
	variation->set_opentype_features(features);
	// A FontVariation without fallbacks of its own uses its base font's, or the
	// theme's when it has no base. Godot does this only for the font it draws
	// with; fonts in a fallback chain contribute their own fallbacks alone.
	TypedArray<Font> source = p_base->get_fallbacks();
	if (p_top_level && authored.is_valid() && source.is_empty()) {
		if (const Ref<Font> base = rn_base_font_or_default(authored); base.is_valid()) {
			source = base->get_fallbacks();
		}
	}
	TypedArray<Font> fallbacks;
	for (const Variant &fallback : source) {
		fallbacks.push_back(styled_font(Ref<Font>(fallback), p_style, false));
	}
	variation->set_fallbacks(fallbacks);
	return variation;
}

} // namespace

Ref<Font> rn_font_variation(const Ref<Font> &p_base, const RNFontStyle &p_style) {
	return styled_font(p_base, p_style, true);
}

bool rn_keep_color_glyphs(const Ref<Font> &p_font, const String &p_text) {
	const Ref<FontVariation> styled = p_font;
	if (styled.is_null() || (styled->get_variation_embolden() == 0 && styled->get_variation_transform() == Transform2D())) {
		return false;
	}
	String emoji;
	for (int64_t i = 0; i < p_text.length(); ++i) {
		const char32_t character = p_text[i];
		if (may_be_emoji(character) || (i + 1 < p_text.length() && p_text[i + 1] == EMOJI_VARIATION)) {
			emoji += String::chr(character);
		}
	}
	if (emoji.is_empty()) {
		return false;
	}
	const Ref<TextServer> server = rn_text_server();
	const auto draws = [&](const Glyph &p_glyph) {
		return server->font_get_glyph_texture_idx(p_glyph.font_rid, Vector2i(PROBE_SIZE, 0), p_glyph.index) >= 0;
	};
	const RID shaped = server->create_shaped_text();
	server->shaped_text_add_string(shaped, emoji, p_font->get_rids(), PROBE_SIZE);
	LocalVector<Glyph> glyphs;
	LocalVector<Glyph> ellipsis;
	rn_copy_glyphs(shaped, glyphs, ellipsis);
	server->free_rid(shaped);
	bool changed = false;
	for (const Glyph &glyph : glyphs) {
		const RID font = glyph.font_rid;
		if (!font.is_valid() || glyph.index == 0 || emoji[glyph.start] == EMOJI_VARIATION || emoji[glyph.start] == ZERO_WIDTH_JOINER) {
			continue;
		}
		const double embolden = server->font_get_embolden(font);
		const Transform2D transform = server->font_get_transform(font);
		if ((embolden == 0 && transform == Transform2D()) || draws(glyph)) {
			continue;
		}
		server->font_set_embolden(font, 0);
		server->font_set_transform(font, Transform2D());
		if (draws(glyph)) {
			changed = true;
		} else {
			server->font_set_embolden(font, embolden);
			server->font_set_transform(font, transform);
		}
	}
	return changed;
}
