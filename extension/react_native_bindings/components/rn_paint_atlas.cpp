#include "rn_paint_atlas.h"

#include "../godot_compat.h"

#include <godot_cpp/classes/atlas_texture.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/text_server.hpp>

namespace {

// A new glyph or image uploads its whole page, so pages stay small.
constexpr int PAGE_SIZE = 512;
constexpr int MAX_PAGES = 8;
constexpr int MAX_GLYPH_SIZE = 96;
constexpr int MAX_IMAGE_SIZE = 64;
// Bits of a glyph index under those that select its subpixel shift.
constexpr int64_t GLYPH_INDEX_MASK = 0xffffff;
constexpr int SUBPIXEL_SHIFT_BIT = 27;

struct Page {
	struct Shelf {
		int top = 0;
		int height = 0;
		int used = 0;
	};
	Ref<Image> image;
	Ref<ImageTexture> texture;
	RID rid;
	::Vector<Shelf> shelves;
	int shelves_end = 0;
	bool dirty = false;
};

struct Slot {
	int page = -1;
	Rect2i rect;
};

struct AtlasGlyph {
	Slot slot;
	Vector2 offset;
	Vector2 size;
	bool drawable = true;
};

struct StrikeKey {
	RID font;
	Vector2i size;

	bool operator==(const StrikeKey &p_other) const { return font == p_other.font && size == p_other.size; }
	static uint32_t hash(const StrikeKey &p_key) { return godot::hash_murmur3_one_32(p_key.size.y, godot::hash_murmur3_one_32(p_key.size.x, godot::hash_one_uint64(p_key.font.get_id()))); }
};

struct ImageRegion {
	// The AtlasTexture that views show, which frees its slot when they let it go.
	ObjectID texture;
	Slot slot;
};

} // namespace

struct RNPaintAtlas::Strike {
	RID font;
	// The size the font is rasterized at, and how many of its pixels make one of the item's.
	Vector2i size;
	float oversampling = 1;
	// Glyph positions per pixel, as the font's subpixel positioning has them.
	int steps = 1;
	// The font's first own texture, which it replaces when its settings change.
	ObjectID source;
	HashMap<int64_t, AtlasGlyph> glyphs;
};

namespace {

struct Atlas {
	::Vector<Page> pages;
	Slot white;
	HashMap<StrikeKey, RNPaintAtlas::Strike, StrikeKey> strikes;
	HashMap<ObjectID, ImageRegion> images;
	bool upload_queued = false;
};

Atlas &atlas() {
	static Atlas instance;
	return instance;
}

void upload() {
	atlas().upload_queued = false;
	for (Page &page : atlas().pages) {
		if (page.dirty) {
			page.dirty = false;
			page.texture->update(page.image);
		}
	}
}

// Fills shelves of similar heights from left to right, with a clear pixel
// between neighbors, which linear filtering reads at their edges.
bool place(Page &r_page, const Size2i &p_size, Rect2i &r_rect) {
	const Size2i spaced = p_size + Size2i(1, 1);
	Page::Shelf *best = nullptr;
	for (Page::Shelf &shelf : r_page.shelves) {
		if (shelf.height >= spaced.y && shelf.used + spaced.x <= PAGE_SIZE && (!best || shelf.height < best->height)) {
			best = &shelf;
		}
	}
	const bool wasteful = best && best->height > spaced.y + spaced.y / 4 + 2;
	if ((!best || wasteful) && r_page.shelves_end + spaced.y <= PAGE_SIZE) {
		r_page.shelves.push_back({ r_page.shelves_end, spaced.y, 0 });
		r_page.shelves_end += spaced.y;
		best = &r_page.shelves.write[r_page.shelves.size() - 1];
	}
	if (!best) {
		return false;
	}
	r_rect = Rect2i(Point2i(best->used, best->top), p_size);
	best->used += spaced.x;
	return true;
}

Slot reserve(const Size2i &p_size) {
	Slot slot;
	::Vector<Page> &pages = atlas().pages;
	for (int i = pages.size() - 1; i >= 0; --i) {
		if (place(pages.write[i], p_size, slot.rect)) {
			slot.page = i;
			return slot;
		}
	}
	if (pages.size() < MAX_PAGES) {
		Page page;
		page.image = Image::create_empty(PAGE_SIZE, PAGE_SIZE, false, Image::FORMAT_RGBA8);
		page.texture = ImageTexture::create_from_image(page.image);
		page.rid = page.texture->get_rid();
		place(page, p_size, slot.rect);
		slot.page = pages.size();
		pages.push_back(page);
	}
	return slot;
}

void copy_to(const Slot &p_slot, const Ref<Image> &p_pixels) {
	Page &page = atlas().pages.write[p_slot.page];
	page.image->blit_rect(p_pixels, Rect2i(Point2i(), p_slot.rect.size), p_slot.rect.position);
	page.dirty = true;
	if (!atlas().upload_queued) {
		atlas().upload_queued = true;
		callable_mp_static(&upload).call_deferred();
	}
}

// Repeats the edge pixels around the image, as filtering reads past the edges
// of a texture of its own.
Ref<Image> with_repeated_edges(const Ref<Image> &p_image) {
	const Size2i size = p_image->get_size();
	const Ref<Image> result = Image::create_empty(size.x + 2, size.y + 2, false, Image::FORMAT_RGBA8);
	for (int y = 0; y < size.y + 2; ++y) {
		for (int x = 0; x < size.x + 2; ++x) {
			result->set_pixel(x, y, p_image->get_pixel(CLAMP(x - 1, 0, size.x - 1), CLAMP(y - 1, 0, size.y - 1)));
		}
	}
	return result;
}

int subpixel_steps(RID p_font, int p_raster_size) {
	switch (rn_text_server()->font_get_subpixel_positioning(p_font)) {
		case TextServer::SUBPIXEL_POSITIONING_ONE_QUARTER:
			return 4;
		case TextServer::SUBPIXEL_POSITIONING_ONE_HALF:
			return 2;
		case TextServer::SUBPIXEL_POSITIONING_AUTO:
			return p_raster_size <= TextServer::SUBPIXEL_POSITIONING_ONE_QUARTER_MAX_SIZE ? 4 : p_raster_size <= TextServer::SUBPIXEL_POSITIONING_ONE_HALF_MAX_SIZE ? 2
																																									: 1;
		default:
			return 1;
	}
}

AtlasGlyph rasterize(const RNPaintAtlas::Strike &p_strike, int64_t p_index) {
	const Ref<TextServer> server = rn_text_server();
	AtlasGlyph glyph;
	const int64_t texture = server->font_get_glyph_texture_idx(p_strike.font, p_strike.size, p_index);
	if (texture < 0) {
		return glyph;
	}
	const Rect2i source = server->font_get_glyph_uv_rect(p_strike.font, p_strike.size, p_index);
	const Ref<Image> image = server->font_get_texture_image(p_strike.font, p_strike.size, texture);
	if (image.is_null() || image->get_format() != Image::FORMAT_LA8 || image->has_mipmaps() || MAX(source.size.x, source.size.y) > MAX_GLYPH_SIZE) {
		glyph.drawable = false;
		return glyph;
	}
	glyph.slot = reserve(source.size);
	if (glyph.slot.page < 0) {
		glyph.drawable = false;
		return glyph;
	}
	const Ref<Image> pixels = image->get_region(source);
	pixels->convert(Image::FORMAT_RGBA8);
	copy_to(glyph.slot, pixels);
	glyph.offset = server->font_get_glyph_offset(p_strike.font, p_strike.size, p_index);
	glyph.size = server->font_get_glyph_size(p_strike.font, p_strike.size, p_index);
	return glyph;
}

} // namespace

void RNPaintAtlas::draw_fill(RID p_canvas_item, const Rect2 &p_rect, const Color &p_color) {
	Slot &white = atlas().white;
	if (white.page < 0) {
		white = reserve(Size2i(3, 3));
		const Ref<Image> pixels = Image::create_empty(3, 3, false, Image::FORMAT_RGBA8);
		pixels->fill(Color(1, 1, 1));
		copy_to(white, pixels);
	}
	RenderingServer::get_singleton()->canvas_item_add_texture_rect_region(p_canvas_item, p_rect, atlas().pages[white.page].rid, Rect2(white.rect.position + Point2i(1, 1), Size2(1, 1)), p_color);
}

RNPaintAtlas::Strike *RNPaintAtlas::find_strike(RID p_font, int p_font_size, float p_oversampling) {
	// Glyphs without a font are boxes with the character's code, or views in the text.
	if (!p_font.is_valid()) {
		return nullptr;
	}
	const Ref<TextServer> server = rn_text_server();
	const double own = server->font_get_oversampling(p_font);
	// The TextServer keeps 64ths, and rasterizes at sizes its getters can't name when the product isn't whole.
	const float oversampling = MAX(1, int((own > 0 ? own : p_oversampling) * 64)) / 64.0f;
	const float raster_size = p_font_size * oversampling;
	if (raster_size != Math::floor(raster_size) || server->font_is_multichannel_signed_distance_field(p_font) || server->font_get_fixed_size(p_font) > 0 || server->font_get_antialiasing(p_font) == TextServer::FONT_ANTIALIASING_LCD || server->font_get_scale(p_font, int(raster_size)) != 1) {
		return nullptr;
	}
	Strike &strike = atlas().strikes[{ p_font, Vector2i(int(raster_size), p_font_size) }];
	strike.font = p_font;
	strike.size = Vector2i(int(raster_size), 0);
	strike.oversampling = oversampling;
	strike.steps = subpixel_steps(p_font, strike.size.x);
	const Ref<Image> first = server->font_get_texture_count(p_font, strike.size) > 0 ? server->font_get_texture_image(p_font, strike.size, 0) : Ref<Image>();
	const ObjectID source = first.is_valid() ? ObjectID(first->get_instance_id()) : ObjectID();
	if (source != strike.source) {
		strike.source = source;
		strike.glyphs.clear();
	}
	return &strike;
}

bool RNPaintAtlas::draw_glyph(Strike *p_strike, RID p_canvas_item, const Vector2 &p_position, int64_t p_index, const Color &p_color) {
	if (p_index == 0) {
		return true;
	}
	const int steps = p_strike->steps;
	const double x = steps > 1 ? p_position.x + 0.5 / steps : p_position.x;
	const int64_t shift = int64_t(Math::floor(steps * x) - steps * Math::floor(x));
	const int64_t index = (p_index & GLYPH_INDEX_MASK) | (shift << SUBPIXEL_SHIFT_BIT);
	const AtlasGlyph *glyph = p_strike->glyphs.getptr(index);
	if (!glyph) {
		glyph = &p_strike->glyphs.insert(index, rasterize(*p_strike, index))->value;
	}
	if (!glyph->drawable) {
		return false;
	}
	if (glyph->slot.page >= 0) {
		Vector2 origin(x, p_position.y);
		if (p_strike->oversampling == 1) {
			origin = origin.floor();
		}
		const Rect2 rect(origin + glyph->offset / p_strike->oversampling, glyph->size / p_strike->oversampling);
		RenderingServer::get_singleton()->canvas_item_add_texture_rect_region(p_canvas_item, rect, atlas().pages[glyph->slot.page].rid, glyph->slot.rect, p_color, false, false);
	}
	return true;
}

Ref<Texture2D> RNPaintAtlas::get_image(const Ref<Texture2D> &p_texture) {
	if (p_texture.is_null() || MAX(p_texture->get_width(), p_texture->get_height()) > MAX_IMAGE_SIZE || !p_texture->is_class("CompressedTexture2D")) {
		return p_texture;
	}
	HashMap<ObjectID, ImageRegion> &images = atlas().images;
	const ObjectID id(p_texture->get_instance_id());
	if (const ImageRegion *known = images.getptr(id)) {
		if (AtlasTexture *shown = Object::cast_to<AtlasTexture>(ObjectDB::get_instance(known->texture))) {
			return Ref<Texture2D>(shown);
		}
	}
	const Ref<Image> image = p_texture->get_image();
	if (image.is_null() || image->is_empty() || image->has_mipmaps() || image->is_compressed()) {
		return p_texture;
	}
	const Ref<Image> pixels = with_repeated_edges(image);
	Slot slot;
	for (const KeyValue<ObjectID, ImageRegion> &entry : images) {
		if (entry.value.slot.rect.size == pixels->get_size() && !ObjectDB::get_instance(entry.value.texture)) {
			slot = entry.value.slot;
			images.erase(entry.key);
			break;
		}
	}
	if (slot.page < 0) {
		slot = reserve(pixels->get_size());
	}
	if (slot.page < 0) {
		return p_texture;
	}
	copy_to(slot, pixels);
	Ref<AtlasTexture> region;
	region.instantiate();
	region->set_atlas(atlas().pages[slot.page].texture);
	region->set_region(Rect2(slot.rect.grow(-1)));
	images[id] = { ObjectID(region->get_instance_id()), slot };
	return region;
}

void RNPaintAtlas::clear() {
	atlas() = Atlas();
}
