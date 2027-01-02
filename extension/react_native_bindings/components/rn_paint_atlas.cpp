#include "rn_paint_atlas.h"

#include "../godot_compat.h"
#include "../host/react_native_host.h"
#include "rn_rounded_rect.h"

#include <godot_cpp/classes/atlas_texture.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/text_server.hpp>
#include <godot_cpp/classes/time.hpp>

#include <utility>
#include <vector>

namespace {

// A new glyph or image uploads its whole page, so pages stay small.
constexpr int PAGE_SIZE = 512;
constexpr int MAX_PAGES = 8;
constexpr int MAX_GLYPH_SIZE = 96;
constexpr int MAX_IMAGE_SIZE = 64;
constexpr int MAX_CORNER_SIZE = 96;
// An animated radius asks for a new corner at each step, so sizes round to quarters of a pixel.
constexpr int CORNER_STEPS = 4;
// Content that fills new pages sooner than the first interval is larger than
// they are, so each renewal it causes waits twice as long as the one before.
constexpr uint64_t RENEWAL_INTERVAL_MSEC = 1000;
constexpr uint64_t MAX_RENEWAL_INTERVAL_MSEC = 64000;
// Bits of a glyph index under those that select its subpixel shift.
constexpr int64_t GLYPH_INDEX_MASK = 0xffffff;
constexpr int SUBPIXEL_SHIFT_BIT = 27;
// Above a glyph index, in this atlas alone, is how many pixels blur it.
constexpr int BLUR_BIT = 32;
constexpr int MAX_BLUR = 32;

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

struct CornerKey {
	Vector2i radius;
	Vector2i border;

	bool operator==(const CornerKey &p_other) const { return radius == p_other.radius && border == p_other.border; }
	static uint32_t hash(const CornerKey &p_key) { return godot::hash_murmur3_one_64(uint64_t(godot::HashMapHasherDefault::hash(p_key.radius)) << 32 | godot::HashMapHasherDefault::hash(p_key.border)); }
};

struct ImageRegion {
	// The AtlasTexture that views show, which frees its slot when they let it go.
	ObjectID texture;
	Slot slot;
	// The image has to draw from its own texture.
	bool rejected = false;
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
	// The images as they are, and their silhouettes.
	HashMap<ObjectID, ImageRegion> images[2];
	HashMap<CornerKey, Slot, CornerKey> corners;
	bool upload_queued = false;
	// What isn't in the pages yet draws from its own texture until they are renewed.
	bool full = false;
	bool renewal_queued = false;
	uint64_t filled_msec = 0;
	uint64_t renewed_msec = 0;
	uint64_t renewal_interval_msec = RENEWAL_INTERVAL_MSEC;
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

void copy_to(const Slot &p_slot, const Ref<Image> &p_pixels) {
	Page &page = atlas().pages.write[p_slot.page];
	page.image->blit_rect(p_pixels, Rect2i(Point2i(), p_slot.rect.size), p_slot.rect.position);
	page.dirty = true;
	if (!atlas().upload_queued) {
		atlas().upload_queued = true;
		callable_mp_static(&upload).call_deferred();
	}
}

void add_page() {
	Page page;
	page.image = Image::create_empty(PAGE_SIZE, PAGE_SIZE, false, Image::FORMAT_RGBA8);
	page.texture = ImageTexture::create_from_image(page.image);
	page.rid = page.texture->get_rid();
	atlas().pages.push_back(page);
	if (atlas().pages.size() == 1) {
		Slot &white = atlas().white;
		white.page = 0;
		place(atlas().pages.write[0], Size2i(3, 3), white.rect);
		const Ref<Image> pixels = Image::create_empty(3, 3, false, Image::FORMAT_RGBA8);
		pixels->fill(Color(1, 1, 1));
		copy_to(white, pixels);
	}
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
		add_page();
		place(pages.write[pages.size() - 1], p_size, slot.rect);
		slot.page = pages.size() - 1;
	} else if (!atlas().full) {
		atlas().full = true;
		atlas().filled_msec = Time::get_singleton()->get_ticks_msec();
	}
	return slot;
}

// Starts over with the images in use, and has the roots draw again, which brings
// back the glyphs in use.
void renew() {
	const Atlas old = std::exchange(atlas(), Atlas());
	atlas().renewed_msec = Time::get_singleton()->get_ticks_msec();
	if (old.renewed_msec > 0 && old.filled_msec - old.renewed_msec < RENEWAL_INTERVAL_MSEC) {
		atlas().renewal_interval_msec = MIN(old.renewal_interval_msec * 2, MAX_RENEWAL_INTERVAL_MSEC);
	}
	for (int kind = 0; kind < 2; ++kind) {
		for (const KeyValue<ObjectID, ImageRegion> &entry : old.images[kind]) {
			AtlasTexture *shown = Object::cast_to<AtlasTexture>(ObjectDB::get_instance(entry.value.texture));
			const Slot slot = shown ? reserve(entry.value.slot.rect.size) : Slot();
			if (slot.page < 0) {
				continue;
			}
			copy_to(slot, old.pages[entry.value.slot.page].image->get_region(entry.value.slot.rect));
			shown->set_atlas(atlas().pages[slot.page].texture);
			shown->set_region(Rect2(slot.rect.grow(-1)));
			atlas().images[kind][entry.key] = { entry.value.texture, slot };
		}
	}
	if (ReactNativeHost *host = ReactNativeHost::get_singleton()) {
		host->notify_roots(RN_NOTIFICATION_ATLAS_RENEWED);
	}
}

// Whether the pages can take more. Renewing them waits for the frame's drawing
// to end, as Godot ignores a redraw that an item asks for while it draws.
bool has_room() {
	if (!atlas().full) {
		return true;
	}
	const uint64_t renewed = atlas().renewed_msec;
	if (!atlas().renewal_queued && (renewed == 0 || Time::get_singleton()->get_ticks_msec() - renewed > atlas().renewal_interval_msec)) {
		atlas().renewal_queued = true;
		callable_mp_static(&renew).call_deferred();
	}
	return false;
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

// The distance from p_point to the edge of a box near its top-left corner,
// negative inside. The corner has the same straight segments as in the meshes.
float corner_distance(const Point2 &p_point, const Vector2 &p_radius) {
	float distance = -MIN(p_point.x, p_point.y);
	if (p_radius.x <= 0 || p_radius.y <= 0) {
		return distance;
	}
	for (int step = 0; step < RNRoundedRect::CORNER_SEGMENTS; ++step) {
		const Vector2 from = p_radius - p_radius * Vector2::from_angle(Math::PI * 0.5f * step / RNRoundedRect::CORNER_SEGMENTS);
		const Vector2 to = p_radius - p_radius * Vector2::from_angle(Math::PI * 0.5f * (step + 1) / RNRoundedRect::CORNER_SEGMENTS);
		distance = MAX(distance, (p_point - from).dot((to - from).orthogonal().normalized()));
	}
	return distance;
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

ObjectID first_texture(const RNPaintAtlas::Strike &p_strike) {
	const Ref<TextServer> server = rn_text_server();
	const Ref<Image> first = server->font_get_texture_count(p_strike.font, p_strike.size) > 0 ? server->font_get_texture_image(p_strike.font, p_strike.size, 0) : Ref<Image>();
	return first.is_valid() ? ObjectID(first->get_instance_id()) : ObjectID();
}

// The image with p_radius more pixels on each side, over which its opacity fades.
Ref<Image> blurred(const Ref<Image> &p_image, int p_radius) {
	const Size2i size = p_image->get_size() + Size2i(2, 2) * p_radius;
	std::vector<float> weights(2 * p_radius + 1);
	float total = 0;
	for (int i = -p_radius; i <= p_radius; ++i) {
		const float deviations = i / (p_radius / 2.0f);
		total += weights[i + p_radius] = Math::exp(-deviations * deviations / 2);
	}
	std::vector<float> rows(size.x * size.y);
	for (int y = 0; y < p_image->get_height(); ++y) {
		for (int x = 0; x < p_image->get_width(); ++x) {
			const float alpha = p_image->get_pixel(x, y).a / total;
			for (size_t i = 0; alpha > 0 && i < weights.size(); ++i) {
				rows[(y + p_radius) * size.x + x + i] += alpha * weights[i];
			}
		}
	}
	const Ref<Image> result = Image::create_empty(size.x, size.y, false, Image::FORMAT_RGBA8);
	for (int y = 0; y < size.y; ++y) {
		for (int x = 0; x < size.x; ++x) {
			float alpha = 0;
			for (int from = MAX(0, y - p_radius); from <= MIN(size.y - 1, y + p_radius); ++from) {
				alpha += rows[from * size.x + x] * weights[from - y + p_radius] / total;
			}
			result->set_pixel(x, y, Color(1, 1, 1, alpha));
		}
	}
	return result;
}

// Reading a glyph makes Godot keep the font's own cache for this size until the
// font goes, where it frees the ones that only an old oversampling used. Labels
// may draw from the same cache, so it isn't removed here.
AtlasGlyph rasterize(RNPaintAtlas::Strike &p_strike, int64_t p_index, int p_blur) {
	const Ref<TextServer> server = rn_text_server();
	AtlasGlyph glyph;
	const int64_t texture = server->font_get_glyph_texture_idx(p_strike.font, p_strike.size, p_index);
	if (texture < 0) {
		return glyph;
	}
	if (p_strike.source.is_null()) {
		p_strike.source = first_texture(p_strike);
	}
	const Rect2i source = server->font_get_glyph_uv_rect(p_strike.font, p_strike.size, p_index);
	const Ref<Image> image = server->font_get_texture_image(p_strike.font, p_strike.size, texture);
	if (image.is_null() || image->get_format() != Image::FORMAT_LA8 || MAX(source.size.x, source.size.y) + 2 * p_blur > MAX_GLYPH_SIZE) {
		glyph.drawable = false;
		return glyph;
	}
	glyph.slot = reserve(source.size + Size2i(2, 2) * p_blur);
	if (glyph.slot.page < 0) {
		return glyph;
	}
	Ref<Image> pixels = image->get_region(source);
	pixels->convert(Image::FORMAT_RGBA8);
	if (p_blur > 0) {
		pixels = blurred(pixels, p_blur);
	}
	copy_to(glyph.slot, pixels);
	glyph.offset = server->font_get_glyph_offset(p_strike.font, p_strike.size, p_index) - Vector2(p_blur, p_blur);
	glyph.size = server->font_get_glyph_size(p_strike.font, p_strike.size, p_index) + Vector2(2, 2) * p_blur;
	return glyph;
}

} // namespace

void RNPaintAtlas::draw_fill(RID p_canvas_item, const Rect2 &p_rect, const Color &p_color) {
	if (atlas().pages.is_empty()) {
		add_page();
	}
	const Slot &white = atlas().white;
	RenderingServer::get_singleton()->canvas_item_add_texture_rect_region(p_canvas_item, p_rect, atlas().pages[white.page].rid, Rect2(white.rect.position + Point2i(1, 1), Size2(1, 1)), p_color);
}

RNPaintAtlas::Strike *RNPaintAtlas::find_strike(RID p_font, int p_font_size, float p_oversampling) {
	// Glyphs without a font are boxes with the character's code, or views in the text.
	if (!p_font.is_valid() || p_oversampling == 0) {
		return nullptr;
	}
	const Ref<TextServer> server = rn_text_server();
	const double own = server->font_get_oversampling(p_font);
	// The TextServer keeps 64ths, and rasterizes at sizes its getters can't name when the product isn't whole.
	const float oversampling = MAX(1, int((own > 0 ? own : p_oversampling) * 64)) / 64.0f;
	const float raster_size = p_font_size * oversampling;
	if (raster_size != Math::floor(raster_size) || server->font_is_multichannel_signed_distance_field(p_font) || server->font_get_fixed_size(p_font) > 0 || server->font_get_generate_mipmaps(p_font) || server->font_get_antialiasing(p_font) == TextServer::FONT_ANTIALIASING_LCD || server->font_get_scale(p_font, int(raster_size)) != 1) {
		return nullptr;
	}
	Strike &strike = atlas().strikes[{ p_font, Vector2i(int(raster_size), p_font_size) }];
	strike.font = p_font;
	strike.size = Vector2i(int(raster_size), 0);
	strike.oversampling = oversampling;
	strike.steps = subpixel_steps(p_font, strike.size.x);
	if (const ObjectID source = first_texture(strike); source != strike.source) {
		strike.source = source;
		strike.glyphs.clear();
	}
	return &strike;
}

bool RNPaintAtlas::draw_glyph(Strike *p_strike, RID p_canvas_item, const Vector2 &p_position, int64_t p_index, const Color &p_color, float p_blur) {
	if (p_index == 0) {
		return true;
	}
	const int blur = Math::ceil(p_blur * p_strike->oversampling);
	if (blur > MAX_BLUR) {
		return false;
	}
	const int steps = p_strike->steps;
	const double x = steps > 1 ? p_position.x + 0.5 / steps : p_position.x;
	const int64_t shift = int64_t(Math::floor(steps * x) - steps * Math::floor(x));
	const int64_t index = (p_index & GLYPH_INDEX_MASK) | (shift << SUBPIXEL_SHIFT_BIT);
	const int64_t key = index | int64_t(blur) << BLUR_BIT;
	const AtlasGlyph *glyph = p_strike->glyphs.getptr(key);
	if (!glyph) {
		if (!has_room()) {
			return false;
		}
		const AtlasGlyph rasterized = rasterize(*p_strike, index, blur);
		if (atlas().full) {
			return false;
		}
		glyph = &p_strike->glyphs.insert(key, rasterized)->value;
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

bool RNPaintAtlas::find_corner(const Vector2 &p_radius, const Vector2 *p_border, Corner &r_corner) {
	r_corner.extent = p_border ? p_radius.max(*p_border + Vector2(0.5, 0.5)) : p_radius;
	if (MAX(r_corner.extent.x, r_corner.extent.y) > MAX_CORNER_SIZE) {
		return false;
	}
	const CornerKey key{ (p_radius * CORNER_STEPS).round(), p_border ? Vector2i((*p_border * CORNER_STEPS).round()) : Vector2i(-1, -1) };
	const Slot *slot = atlas().corners.getptr(key);
	if (!slot) {
		if (!has_room()) {
			return false;
		}
		const Vector2 radius = Vector2(key.radius) / CORNER_STEPS;
		const Vector2 border = Vector2(key.border) / CORNER_STEPS;
		// One more pixel has the edges that the corner joins.
		const Size2i size = Size2i((p_border ? radius.max(border + Vector2(0.5, 0.5)) : radius).ceil()) + Size2i(1, 1);
		const Ref<Image> pixels = Image::create_empty(size.x, size.y, false, Image::FORMAT_RGBA8);
		for (int y = 0; y < size.y; ++y) {
			for (int x = 0; x < size.x; ++x) {
				const Point2 center(x + 0.5f, y + 0.5f);
				const float distance = corner_distance(center, radius);
				// As in the meshes, a border fades outside its edges and covers those of the background.
				const float coverage = p_border ? CLAMP(1 - 2 * distance, 0.0f, 1.0f) * CLAMP(1 + 2 * corner_distance(center - border, (radius - border).maxf(0)), 0.0f, 1.0f) : CLAMP(0.5f - distance, 0.0f, 1.0f);
				pixels->set_pixel(x, y, Color(1, 1, 1, coverage));
			}
		}
		const Slot reserved = reserve(size + Size2i(2, 2));
		if (reserved.page < 0) {
			return false;
		}
		copy_to(reserved, with_repeated_edges(pixels));
		slot = &atlas().corners.insert(key, reserved)->value;
	}
	r_corner.page = atlas().pages[slot->page].rid;
	r_corner.region = Rect2(slot->rect.grow(-1));
	return true;
}

Ref<Texture2D> RNPaintAtlas::get_image(const Ref<Texture2D> &p_texture, bool p_silhouette) {
	if (p_texture.is_null() || MAX(p_texture->get_width(), p_texture->get_height()) > MAX_IMAGE_SIZE || !p_texture->is_class("CompressedTexture2D")) {
		return p_texture;
	}
	HashMap<ObjectID, ImageRegion> &images = atlas().images[p_silhouette];
	const ObjectID id(p_texture->get_instance_id());
	if (const ImageRegion *known = images.getptr(id)) {
		if (AtlasTexture *shown = Object::cast_to<AtlasTexture>(ObjectDB::get_instance(known->texture))) {
			return Ref<Texture2D>(shown);
		}
		if (known->rejected) {
			return p_texture;
		}
	}
	if (!has_room()) {
		return p_texture;
	}
	const Ref<Image> image = p_texture->get_image();
	if (image.is_null() || image->is_empty() || image->has_mipmaps() || image->is_compressed()) {
		images[id] = { ObjectID(), Slot(), true };
		return p_texture;
	}
	const Ref<Image> pixels = with_repeated_edges(image);
	for (int y = 0; p_silhouette && y < pixels->get_height(); ++y) {
		for (int x = 0; x < pixels->get_width(); ++x) {
			pixels->set_pixel(x, y, Color(1, 1, 1, pixels->get_pixel(x, y).a));
		}
	}
	Slot slot;
	for (const KeyValue<ObjectID, ImageRegion> &entry : images) {
		if (!entry.value.rejected && entry.value.slot.rect.size == pixels->get_size() && !ObjectDB::get_instance(entry.value.texture)) {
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
