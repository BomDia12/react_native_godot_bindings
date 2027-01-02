#pragma once
#include "../rn_godot.h"

#include <godot_cpp/classes/texture2d.hpp>

// Sent down every root when the atlas starts over. What draws from it draws again.
constexpr int RN_NOTIFICATION_ATLAS_RENEWED = 8802;

// The glyphs, solid fills, rounded corners and small images that React Native
// views draw, copied into shared textures. Godot starts a new draw call whenever
// the texture changes, which paint order makes a HUD do at almost every item: a
// panel, its label, a bar, an icon. From one texture they draw together in that order.
// When the textures are full they start over with what is drawn then.
// Everything here runs on the main thread.
class RNPaintAtlas {
public:
	// A font's glyphs at one size.
	struct Strike;

	static void draw_fill(RID p_canvas_item, const Rect2 &p_rect, const Color &p_color);

	// The strike to draw this font's glyphs from, or nullptr when only the
	// TextServer can draw them, as for distance fields and bitmap fonts.
	// p_oversampling is the one of the viewport that shows the item, or 0 when
	// the item has its own.
	static Strike *find_strike(RID p_font, int p_font_size, float p_oversampling);
	// Draws what TextServer::font_draw_glyph() would, or returns false without
	// drawing when only it can draw this glyph, as for color emoji.
	// p_blur softens it by a Gaussian of half that many of the item's pixels, as
	// blurred box shadows do.
	static bool draw_glyph(Strike *p_strike, RID p_canvas_item, const Vector2 &p_position, int64_t p_index, const Color &p_color, float p_blur = 0);

	// The top-left corner of a rounded box, white where the box covers it, on
	// a page of the atlas. The others are its mirror images. Sizes are in
	// pixels of the screen.
	struct Corner {
		RID page;
		// Its last row and column have the edges that the corner joins.
		Rect2 region;
		// How far the corner reaches. With a border it includes how that fades.
		Vector2 extent;
	};
	// p_border has the widths of the left and the top edge for the corner of a
	// border alone, or is null for the whole box. Returns false when the corner
	// is too large or the textures are full.
	static bool find_corner(const Vector2 &p_radius, const Vector2 *p_border, Corner &r_corner);

	// p_texture as a region of the atlas, or itself when it's too large or its
	// pixels can change. The region of a silhouette is white, with its alpha.
	static Ref<Texture2D> get_image(const Ref<Texture2D> &p_texture, bool p_silhouette = false);

	// Before the rendering server goes away.
	static void clear();
};
