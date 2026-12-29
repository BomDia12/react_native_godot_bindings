#include "rn_style_box.h"

#include "../godot_compat.h"
#include "../mounting/rn_component_view.h"
#include "rn_paint_atlas.h"

#include <godot_cpp/classes/gradient.hpp>
#include <godot_cpp/classes/gradient_texture1_d.hpp>
#include <godot_cpp/classes/gradient_texture2d.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/viewport.hpp>

#include <algorithm>
#include <variant>

using namespace facebook::react;

namespace {

constexpr int GRADIENT_RESOLUTION = 256;
constexpr int MAX_TILES = 4096;
// Each corner's arc is split at its middle between the two edges it joins,
// as the diagonal join of CSS borders does.
constexpr Side CORNER_FIRST_EDGE[4] = { SIDE_LEFT, SIDE_TOP, SIDE_RIGHT, SIDE_BOTTOM };
constexpr Side CORNER_SECOND_EDGE[4] = { SIDE_TOP, SIDE_RIGHT, SIDE_BOTTOM, SIDE_LEFT };

::Color transparent(const ::Color &p_color) {
	return ::Color(p_color.r, p_color.g, p_color.b, 0);
}

real_t resolve(const ValueUnit &p_value, real_t p_reference) {
	return p_value.unit == UnitType::Percent ? p_value.value * p_reference / 100 : p_value.value;
}

struct Band {
	RNRoundedRect outer;
	RNRoundedRect inner;
	real_t widths[4] = {};
	::Color colors[4];
	BorderStyle styles[4] = {};
};

// Dashes and dots along one straight edge, between the outer segment a0-a1 and
// the inner segment b0-b1.
void segmented_edge(RNStyleBox::Batch &r_batch, const Point2 &p_a0, const Point2 &p_a1, const Point2 &p_b0, const Point2 &p_b1, real_t p_width, BorderStyle p_style, const ::Color &p_color) {
	const real_t length = p_a0.distance_to(p_a1);
	if (length <= 0 || p_width <= 0) {
		return;
	}
	if (p_style == BorderStyle::Dotted) {
		const int count = MAX(1, int(Math::round((length / p_width + 1) / 2)));
		const real_t radius = p_width / 2;
		for (int i = 0; i < count; ++i) {
			const real_t t = count == 1 ? 0.5f : (radius + i * (length - p_width) / (count - 1)) / length;
			const Point2 center = (p_a0.lerp(p_a1, t) + p_b0.lerp(p_b1, t)) / 2;
			::Vector<Point2> dot;
			for (int step = 0; step < 16; ++step) {
				const real_t angle = Math::TAU * step / 16;
				dot.push_back(center + Vector2(Math::cos(angle), Math::sin(angle)) * radius);
			}
			r_batch.convex(dot, p_color);
		}
		return;
	}
	const real_t dash = p_width * 3;
	const int count = MAX(1, int(Math::round((length / dash + 1) / 2)));
	const real_t step = 1.0f / (2 * count - 1);
	for (int i = 0; i < count; ++i) {
		const real_t from = 2 * i * step;
		const real_t to = from + step;
		r_batch.convex({ p_a0.lerp(p_a1, from), p_a0.lerp(p_a1, to), p_b0.lerp(p_b1, to), p_b0.lerp(p_b1, from) }, p_color);
	}
}

void band(RNStyleBox::Batch &r_batch, const Band &p_band) {
	bool visible = false;
	for (int side = 0; side < 4; ++side) {
		visible = visible || (p_band.widths[side] > 0 && p_band.colors[side].a > 0);
	}
	if (!visible) {
		return;
	}
	const ::Vector<Point2> outer = p_band.outer.contour();
	const ::Vector<Point2> inner = p_band.inner.contour();
	const ::Vector<Point2> outer_feather = p_band.outer.grown(0.5).contour();
	const ::Vector<Point2> inner_feather = p_band.inner.grown(-0.5).contour();
	const int per_corner = RNRoundedRect::CORNER_SEGMENTS + 1;
	const int count = outer.size();
	for (int i = 0; i < count; ++i) {
		const int next = (i + 1) % count;
		const int corner = i / per_corner;
		const int step = i % per_corner;
		const bool straight = step == RNRoundedRect::CORNER_SEGMENTS;
		const Side edge = straight ? CORNER_SECOND_EDGE[corner] : (step < RNRoundedRect::CORNER_SEGMENTS / 2 ? CORNER_FIRST_EDGE[corner] : CORNER_SECOND_EDGE[corner]);
		const ::Color color = p_band.colors[edge];
		if (p_band.widths[edge] <= 0 || color.a <= 0) {
			continue;
		}
		if (straight && p_band.styles[edge] != BorderStyle::Solid) {
			segmented_edge(r_batch, outer[i], outer[next], inner[i], inner[next], p_band.widths[edge], p_band.styles[edge], color);
			continue;
		}
		r_batch.convex({ outer[i], outer[next], inner[next], inner[i] }, color);
		const int a = r_batch.add(outer_feather[i], transparent(color));
		const int b = r_batch.add(outer_feather[next], transparent(color));
		const int c = r_batch.add(outer[next], color);
		const int d = r_batch.add(outer[i], color);
		r_batch.triangle(a, b, c);
		r_batch.triangle(a, c, d);
		const int e = r_batch.add(inner[i], color);
		const int f = r_batch.add(inner[next], color);
		const int g = r_batch.add(inner_feather[next], transparent(color));
		const int h = r_batch.add(inner_feather[i], transparent(color));
		r_batch.triangle(e, f, g);
		r_batch.triangle(e, g, h);
	}
}

void fill(RNStyleBox::Batch &r_batch, const RNRoundedRect &p_shape, const ::Color &p_color) {
	if (p_color.a <= 0 || p_shape.rect.size.x <= 0 || p_shape.rect.size.y <= 0) {
		return;
	}
	const ::Vector<Point2> inner = p_shape.grown(-0.5).contour();
	r_batch.convex(inner, p_color);
	r_batch.ring(p_shape.grown(0.5).contour(), transparent(p_color), inner, p_color);
}

Ref<Gradient> gradient_resource(const PackedFloat32Array &p_offsets, const PackedColorArray &p_colors) {
	Ref<Gradient> gradient;
	gradient.instantiate();
	gradient->set_offsets(p_offsets);
	gradient->set_colors(p_colors);
	return gradient;
}

// Maps a point inside a tile to the gradient texture's UV.
struct GradientMapping {
	Ref<Texture2D> texture;
	Transform2D tile_to_uv;
};

GradientMapping linear_gradient(const LinearGradient &p_gradient, const Size2 &p_tile, const RNThemeMetrics *p_theme) {
	real_t angle = 180;
	if (const Float *degrees = std::get_if<Float>(&p_gradient.direction)) {
		angle = *degrees;
	} else {
		const real_t corner = Math::rad_to_deg(Math::atan2(p_tile.y, p_tile.x));
		switch (std::get<GradientKeyword>(p_gradient.direction)) {
			case GradientKeyword::ToTopRight:
				angle = corner;
				break;
			case GradientKeyword::ToBottomRight:
				angle = 180 - corner;
				break;
			case GradientKeyword::ToBottomLeft:
				angle = 180 + corner;
				break;
			case GradientKeyword::ToTopLeft:
				angle = 360 - corner;
				break;
		}
	}
	const real_t radians = Math::deg_to_rad(angle);
	const Vector2 direction(Math::sin(radians), -Math::cos(radians));
	const real_t length = Math::abs(p_tile.x * direction.x) + Math::abs(p_tile.y * direction.y);
	PackedFloat32Array offsets;
	PackedColorArray colors;
	rn_resolve_color_stops(p_gradient.colorStops, length, p_theme, offsets, colors);
	Ref<GradientTexture1D> texture;
	texture.instantiate();
	texture->set_width(GRADIENT_RESOLUTION);
	texture->set_gradient(gradient_resource(offsets, colors));
	const Vector2 start = p_tile / 2 - direction * length / 2;
	// u is the distance along the gradient line, as a fraction of its length.
	const Vector2 u_axis = length > 0 ? direction / length : Vector2();
	Transform2D tile_to_uv(Vector2(u_axis.x, 0), Vector2(u_axis.y, 0), Vector2(-u_axis.dot(start), 0.5));
	return { texture, tile_to_uv };
}

GradientMapping radial_gradient(const RadialGradient &p_gradient, const Size2 &p_tile, const RNThemeMetrics *p_theme) {
	const RadialGradientPosition &position = p_gradient.position;
	Point2 center = p_tile / 2;
	if (position.left) {
		center.x = resolve(*position.left, p_tile.x);
	} else if (position.right) {
		center.x = p_tile.x - resolve(*position.right, p_tile.x);
	}
	if (position.top) {
		center.y = resolve(*position.top, p_tile.y);
	} else if (position.bottom) {
		center.y = p_tile.y - resolve(*position.bottom, p_tile.y);
	}
	const Vector2 closest_side(MIN(center.x, p_tile.x - center.x), MIN(center.y, p_tile.y - center.y));
	const Vector2 farthest_side(MAX(center.x, p_tile.x - center.x), MAX(center.y, p_tile.y - center.y));
	const bool circle = p_gradient.shape == RadialGradientShape::Circle;
	Vector2 radius;
	if (const auto *dimensions = std::get_if<RadialGradientSize::Dimensions>(&p_gradient.size.value)) {
		radius = Vector2(resolve(dimensions->x, p_tile.x), circle ? resolve(dimensions->x, p_tile.x) : resolve(dimensions->y, p_tile.y));
	} else {
		switch (std::get<RadialGradientSize::SizeKeyword>(p_gradient.size.value)) {
			case RadialGradientSize::SizeKeyword::ClosestSide:
				radius = circle ? Vector2(1, 1) * MIN(closest_side.x, closest_side.y) : closest_side;
				break;
			case RadialGradientSize::SizeKeyword::FarthestSide:
				radius = circle ? Vector2(1, 1) * MAX(farthest_side.x, farthest_side.y) : farthest_side;
				break;
			case RadialGradientSize::SizeKeyword::ClosestCorner:
				radius = circle ? Vector2(1, 1) * closest_side.length() : closest_side * Math::SQRT2;
				break;
			case RadialGradientSize::SizeKeyword::FarthestCorner:
				radius = circle ? Vector2(1, 1) * farthest_side.length() : farthest_side * Math::SQRT2;
				break;
		}
	}
	radius = radius.maxf(0.001f);
	PackedFloat32Array offsets;
	PackedColorArray colors;
	rn_resolve_color_stops(p_gradient.colorStops, radius.x, p_theme, offsets, colors);
	Ref<GradientTexture2D> texture;
	texture.instantiate();
	texture->set_width(GRADIENT_RESOLUTION);
	texture->set_height(GRADIENT_RESOLUTION);
	texture->set_fill(GradientTexture2D::FILL_RADIAL);
	texture->set_fill_from(Vector2(0.5, 0.5));
	texture->set_fill_to(Vector2(1, 0.5));
	texture->set_gradient(gradient_resource(offsets, colors));
	// The texture's circle of radius 0.5 is the gradient's ending shape.
	const Vector2 scale = Vector2(0.5f, 0.5f) / radius;
	return { texture, Transform2D(Vector2(scale.x, 0), Vector2(0, scale.y), Vector2(0.5f, 0.5f) - center * scale) };
}

struct Axis {
	real_t start = 0;
	real_t size = 0;
	real_t spacing = 0;
	bool repeats = false;
};

// One axis of background tiling: positioning area p_area, tile size p_tile.
Axis tile_axis(real_t p_area_start, real_t p_area, real_t p_tile, real_t p_offset, BackgroundRepeatStyle p_repeat) {
	Axis axis{ p_area_start + p_offset, p_tile, 0, p_repeat != BackgroundRepeatStyle::NoRepeat };
	if (p_repeat == BackgroundRepeatStyle::Round && p_tile > 0) {
		axis.size = p_area / MAX(1.0f, Math::round(p_area / p_tile));
		axis.start = p_area_start;
	} else if (p_repeat == BackgroundRepeatStyle::Space && p_tile > 0) {
		const int count = int(Math::floor(p_area / p_tile));
		if (count >= 2) {
			axis.start = p_area_start;
			axis.spacing = (p_area - count * p_tile) / (count - 1);
		} else {
			axis.repeats = false;
		}
	}
	return axis;
}

void tile_positions(const Axis &p_axis, real_t p_clip_start, real_t p_clip_end, ::Vector<real_t> &r_positions) {
	if (!p_axis.repeats) {
		r_positions.push_back(p_axis.start);
		return;
	}
	const real_t period = p_axis.size + p_axis.spacing;
	if (period <= 0) {
		return;
	}
	const real_t first = p_axis.start + Math::floor((p_clip_start - p_axis.start) / period) * period;
	for (real_t position = first; position < p_clip_end && r_positions.size() < MAX_TILES; position += period) {
		r_positions.push_back(position);
	}
}

// One piece of a background image, a convex polygon inside a tile. With p_edge
// its opacity falls over half a unit on both sides of that box's edge.
void image_piece(RNStyleBox::Batch &r_batch, const ::Vector<Point2> &p_polygon, const RNRoundedRect *p_edge, const Transform2D &p_to_uv) {
	const int first = r_batch.points.size();
	for (const Point2 &point : p_polygon) {
		r_batch.add(point, ::Color(1, 1, 1, p_edge ? CLAMP(0.5f - p_edge->signed_distance(point), 0.0f, 1.0f) : 1), p_to_uv.xform(point));
	}
	for (int i = 1; i + 1 < p_polygon.size(); ++i) {
		r_batch.triangle(first, first + i, first + i + 1);
	}
}

void background_image(RNStyleBox::Batch &r_batch, const RNStyleBox::Paint &p_paint, size_t p_index) {
	const Rect2 area = p_paint.padding_box().rect;
	Size2 tile = area.size;
	if (!p_paint.sizes.empty()) {
		if (const auto *lengths = std::get_if<BackgroundSizeLengthPercentage>(&p_paint.sizes[p_index % p_paint.sizes.size()])) {
			if (const ValueUnit *x = std::get_if<ValueUnit>(&lengths->x)) {
				tile.x = resolve(*x, area.size.x);
			}
			if (const ValueUnit *y = std::get_if<ValueUnit>(&lengths->y)) {
				tile.y = resolve(*y, area.size.y);
			}
		}
	}
	if (tile.x <= 0 || tile.y <= 0) {
		return;
	}
	Vector2 offset;
	if (!p_paint.positions.empty()) {
		const BackgroundPosition &position = p_paint.positions[p_index % p_paint.positions.size()];
		const Vector2 free_space = area.size - tile;
		if (position.left) {
			offset.x = resolve(*position.left, free_space.x);
		} else if (position.right) {
			offset.x = free_space.x - resolve(*position.right, free_space.x);
		}
		if (position.top) {
			offset.y = resolve(*position.top, free_space.y);
		} else if (position.bottom) {
			offset.y = free_space.y - resolve(*position.bottom, free_space.y);
		}
	}
	const BackgroundRepeat repeat = p_paint.repeats.empty() ? BackgroundRepeat() : p_paint.repeats[p_index % p_paint.repeats.size()];
	const Axis x_axis = tile_axis(area.position.x, area.size.x, tile.x, offset.x, repeat.x);
	const Axis y_axis = tile_axis(area.position.y, area.size.y, tile.y, offset.y, repeat.y);
	tile = Size2(x_axis.size, y_axis.size);

	const BackgroundImage &image = p_paint.images[p_index];
	const GradientMapping mapping = std::holds_alternative<LinearGradient>(image) ? linear_gradient(std::get<LinearGradient>(image), tile, p_paint.theme.get()) : radial_gradient(std::get<RadialGradient>(image), tile, p_paint.theme.get());
	r_batch.texture = mapping.texture;

	const RNRoundedRect &box = p_paint.border_box;
	const Rect2 bounds = box.rect;
	const ::Vector<Point2> inner = box.grown(-0.5).contour();
	const ::Vector<Point2> outer = box.grown(0.5).contour();
	::Vector<real_t> xs, ys;
	tile_positions(x_axis, bounds.position.x, bounds.get_end().x, xs);
	tile_positions(y_axis, bounds.position.y, bounds.get_end().y, ys);
	for (real_t y : ys) {
		for (real_t x : xs) {
			const Rect2 rect(x, y, tile.x, tile.y);
			const Transform2D to_uv = mapping.tile_to_uv * Transform2D(0, -rect.position);
			// A tile that ends at the box's edge also covers the edge's outer half.
			const auto ends_at = [](real_t p_a, real_t p_b) { return Math::is_equal_approx(p_a, p_b) ? 0.5f : 0.0f; };
			const Rect2 covered = rect.grow_individual(ends_at(rect.position.x, bounds.position.x), ends_at(rect.position.y, bounds.position.y), ends_at(rect.get_end().x, bounds.get_end().x), ends_at(rect.get_end().y, bounds.get_end().y));
			const ::Vector<Point2> corners = { covered.position, Point2(covered.get_end().x, covered.position.y), covered.get_end(), Point2(covered.position.x, covered.get_end().y) };
			for (const ::Vector<Point2> &polygon : rn_intersect_polygons(corners, inner)) {
				image_piece(r_batch, polygon, nullptr, to_uv);
			}
			for (int i = 0; i < inner.size(); ++i) {
				const int next = (i + 1) % inner.size();
				const ::Vector<Point2> edge = { inner[i], inner[next], outer[next], outer[i] };
				Rect2 edge_bounds(edge[0], Size2());
				for (const Point2 &point : edge) {
					edge_bounds.expand_to(point);
				}
				if (!covered.intersects(edge_bounds)) {
					continue;
				}
				for (const ::Vector<Point2> &polygon : rn_intersect_polygons(corners, edge)) {
					image_piece(r_batch, polygon, &box, to_uv);
				}
			}
		}
	}
}

// The part of a rect between these edges, which may leave nothing.
void fill_between(const RID &p_canvas_item, real_t p_left, real_t p_top, real_t p_right, real_t p_bottom, const ::Color &p_color) {
	if (p_right > p_left && p_bottom > p_top) {
		RNPaintAtlas::draw_fill(p_canvas_item, Rect2(p_left, p_top, p_right - p_left, p_bottom - p_top), p_color);
	}
}

// Draws parts of a corner's texture, mirrored for the corners that aren't at the top left.
struct CornerPainter {
	RID canvas_item;
	Rect2 box;
	::Color color;
	// How many pixels of the texture make one unit.
	float scale;

	// p_rect is where the part would be at the top left of the box.
	void draw(int p_corner, const RNPaintAtlas::Corner &p_texture, const Rect2 &p_rect, const Rect2 &p_source) const {
		const bool right = p_corner == 1 || p_corner == 2;
		const bool bottom = p_corner >= 2;
		const Point2 offset(right ? box.size.x - p_rect.get_end().x : p_rect.position.x, bottom ? box.size.y - p_rect.get_end().y : p_rect.position.y);
		// A region with a negative size mirrors. Without clip_uv its outer half pixels filter too.
		const Rect2 source(p_texture.region.position + p_source.position, p_source.size * Vector2(right ? -1 : 1, bottom ? -1 : 1));
		RenderingServer::get_singleton()->canvas_item_add_texture_rect_region(canvas_item, Rect2(box.position + offset, p_rect.size), p_texture.page, source, color, false, false);
	}
	void draw_corner(int p_corner, const RNPaintAtlas::Corner &p_texture) const {
		draw(p_corner, p_texture, Rect2(Point2(), p_texture.extent / scale), Rect2(Point2(), p_texture.extent));
	}
	// The edge from p_corner to p_next, which the texture's last row or column has across.
	void draw_edge(int p_corner, const RNPaintAtlas::Corner &p_texture, const RNPaintAtlas::Corner &p_next, real_t p_width) const {
		const bool vertical = p_corner == 1 || p_corner == 3;
		const int along = vertical ? Vector2::AXIS_Y : Vector2::AXIS_X;
		const int across = 1 - along;
		Rect2 rect;
		rect.position[along] = p_texture.extent[along] / scale;
		rect.size[along] = box.size[along] - (p_texture.extent[along] + p_next.extent[along]) / scale;
		rect.size[across] = p_width + 0.5f / scale;
		if (p_width <= 0 || rect.size[along] <= 0) {
			return;
		}
		Rect2 source;
		source.position[along] = p_texture.region.size[along] - 0.5f;
		source.size[along] = 0;
		source.size[across] = rect.size[across] * scale;
		draw(p_corner, p_texture, rect, source);
	}
};

// Both draw from the paint atlas, or return false without drawing when it can't.
bool fill_from_atlas(const RID &p_canvas_item, const RNRoundedRect &p_box, const ::Color &p_color, float p_scale) {
	RNPaintAtlas::Corner corners[4];
	Vector2 radii[4];
	for (int i = 0; i < 4; ++i) {
		if (p_box.radii[i].x <= 0 || p_box.radii[i].y <= 0) {
			continue;
		}
		radii[i] = p_box.radii[i];
	}
	const Point2 start = p_box.rect.position;
	const Point2 end = p_box.rect.get_end();
	const real_t left = start.x + MAX(radii[0].x, radii[3].x);
	const real_t right = end.x - MAX(radii[1].x, radii[2].x);
	// Opposite corners that reach past each other would draw twice there.
	if (left > right + 0.01f) {
		return false;
	}
	for (int i = 0; i < 4; ++i) {
		if (radii[i].x > 0 && !RNPaintAtlas::find_corner(radii[i] * p_scale, nullptr, corners[i])) {
			return false;
		}
	}
	const CornerPainter painter{ p_canvas_item, p_box.rect, p_color, p_scale };
	for (int i = 0; i < 4; ++i) {
		if (radii[i].x > 0) {
			painter.draw_corner(i, corners[i]);
		}
	}
	// Full height between the corners, and what the corners leave beside it.
	fill_between(p_canvas_item, left, start.y, right, end.y, p_color);
	fill_between(p_canvas_item, start.x, start.y + radii[0].y, left, end.y - radii[3].y, p_color);
	fill_between(p_canvas_item, right, start.y + radii[1].y, end.x, end.y - radii[2].y, p_color);
	fill_between(p_canvas_item, start.x + radii[0].x, start.y, left, start.y + radii[0].y, p_color);
	fill_between(p_canvas_item, right, start.y, end.x - radii[1].x, start.y + radii[1].y, p_color);
	fill_between(p_canvas_item, right, end.y - radii[2].y, end.x - radii[2].x, end.y, p_color);
	fill_between(p_canvas_item, start.x + radii[3].x, end.y - radii[3].y, left, end.y, p_color);
	return true;
}

bool band_from_atlas(const RID &p_canvas_item, const Band &p_band, const ::Color &p_color, float p_scale) {
	const Rect2 &rect = p_band.outer.rect;
	RNPaintAtlas::Corner corners[4];
	for (int i = 0; i < 4; ++i) {
		const Vector2 border = Vector2(p_band.widths[i == 1 || i == 2 ? SIDE_RIGHT : SIDE_LEFT], p_band.widths[i < 2 ? SIDE_TOP : SIDE_BOTTOM]) * p_scale;
		if (!RNPaintAtlas::find_corner(p_band.outer.radii[i] * p_scale, &border, corners[i])) {
			return false;
		}
	}
	for (int i = 0; i < 4; ++i) {
		// Wide borders that fade into each other would draw twice there.
		const int axis = i % 2 == 0 ? Vector2::AXIS_X : Vector2::AXIS_Y;
		if ((corners[i].extent[axis] + corners[(i + 1) % 4].extent[axis]) / p_scale > rect.size[axis] + 0.01f) {
			return false;
		}
	}
	const CornerPainter painter{ p_canvas_item, rect, p_color, p_scale };
	constexpr Side EDGES[4] = { SIDE_TOP, SIDE_RIGHT, SIDE_BOTTOM, SIDE_LEFT };
	for (int i = 0; i < 4; ++i) {
		painter.draw_corner(i, corners[i]);
		painter.draw_edge(i, corners[i], corners[(i + 1) % 4], p_band.widths[EDGES[i]]);
	}
	return true;
}

// The one color of a band's edges when they are all solid and share it.
std::optional<::Color> plain_color(const Band &p_band) {
	std::optional<::Color> color;
	for (int side = 0; side < 4; ++side) {
		if (p_band.widths[side] <= 0) {
			continue;
		}
		if (p_band.styles[side] != BorderStyle::Solid || (color && *color != p_band.colors[side])) {
			return std::nullopt;
		}
		color = p_band.colors[side];
	}
	return color;
}

} // namespace

bool rn_is_rotated(const CanvasItem *p_item) {
	const Transform2D transform = p_item->get_global_transform_with_canvas();
	return !Math::is_zero_approx(transform.columns[0].y) || !Math::is_zero_approx(transform.columns[1].x);
}

void rn_resolve_color_stops(const std::vector<ColorStop> &p_stops, real_t p_length, const RNThemeMetrics *p_theme, PackedFloat32Array &r_offsets, PackedColorArray &r_colors) {
	std::vector<std::pair<::Color, std::optional<real_t>>> stops;
	for (const ColorStop &stop : p_stops) {
		if (!stop.color) {
			continue;
		}
		std::optional<real_t> position;
		if (stop.position.unit != UnitType::Undefined) {
			position = p_length > 0 ? resolve(stop.position, p_length) / p_length : 0;
		}
		stops.push_back({ rn_godot_color(stop.color, p_theme), position });
	}
	if (stops.empty()) {
		return;
	}
	if (!stops.front().second) {
		stops.front().second = 0;
	}
	if (!stops.back().second) {
		stops.back().second = 1;
	}
	real_t previous = *stops.front().second;
	for (auto &stop : stops) {
		if (stop.second) {
			stop.second = MAX(*stop.second, previous);
			previous = *stop.second;
		}
	}
	for (size_t i = 1; i < stops.size(); ++i) {
		if (stops[i].second) {
			continue;
		}
		size_t end = i;
		while (!stops[end].second) {
			++end;
		}
		const real_t from = *stops[i - 1].second;
		const real_t to = *stops[end].second;
		for (size_t j = i; j < end; ++j) {
			stops[j].second = from + (to - from) * (j - i + 1) / (end - i + 1);
		}
	}
	auto push = [&](const ::Color &p_color, real_t p_offset) {
		r_offsets.push_back(CLAMP(p_offset, 0.0f, 1.0f));
		r_colors.push_back(p_color);
	};
	for (size_t i = 0; i < stops.size(); ++i) {
		const ::Color &color = stops[i].first;
		const real_t offset = *stops[i].second;
		if (color.a > 0) {
			push(color, offset);
			continue;
		}
		// CSS blends premultiplied colors, so the neighbors fade without taking the color of a transparent stop.
		if (i > 0) {
			push(::Color(stops[i - 1].first, 0), offset);
		}
		if (i + 1 < stops.size()) {
			push(::Color(stops[i + 1].first, 0), offset);
		}
	}
}

int RNStyleBox::Batch::add(const Point2 &p_point, const ::Color &p_color, const Point2 &p_uv) {
	points.push_back(p_point);
	colors.push_back(p_color);
	uvs.push_back(p_uv);
	return points.size() - 1;
}

void RNStyleBox::Batch::triangle(int p_a, int p_b, int p_c) {
	indices.push_back(p_a);
	indices.push_back(p_b);
	indices.push_back(p_c);
}

void RNStyleBox::Batch::convex(const ::Vector<Point2> &p_polygon, const ::Color &p_color) {
	const int first = points.size();
	for (const Point2 &point : p_polygon) {
		add(point, p_color);
	}
	for (int i = 1; i + 1 < p_polygon.size(); ++i) {
		triangle(first, first + i, first + i + 1);
	}
}

void RNStyleBox::Batch::ring(const ::Vector<Point2> &p_outer, const ::Color &p_outer_color, const ::Vector<Point2> &p_inner, const ::Color &p_inner_color) {
	const int count = p_outer.size();
	const int first = points.size();
	for (int i = 0; i < count; ++i) {
		add(p_outer[i], p_outer_color);
		add(p_inner[i], p_inner_color);
	}
	for (int i = 0; i < count; ++i) {
		const int outer = first + 2 * i;
		const int next = first + 2 * ((i + 1) % count);
		triangle(outer, next, next + 1);
		triangle(outer, next + 1, outer + 1);
	}
}

real_t RNStyleBox::Paint::extent() const {
	real_t extent = MAX(0, outline_offset + outline_width);
	for (const BoxShadow &shadow : shadows) {
		if (!shadow.inset) {
			extent = MAX(extent, shadow.blurRadius + MAX(0, shadow.spreadDistance) + MAX(Math::abs(shadow.offsetX), Math::abs(shadow.offsetY)));
		}
	}
	return Math::ceil(extent) + 1;
}

bool RNStyleBox::Paint::reaches_outside_padding_box() const {
	const bool outset_shadow = std::any_of(shadows.begin(), shadows.end(), [](const BoxShadow &p_shadow) { return !p_shadow.inset; });
	return widths[SIDE_LEFT] > 0 || widths[SIDE_TOP] > 0 || widths[SIDE_RIGHT] > 0 || widths[SIDE_BOTTOM] > 0 || outline_width > 0 || outset_shadow;
}

void RNStyleBox::_bind_methods() {
	ClassDB::bind_method(D_METHOD("get_bg_color"), &RNStyleBox::get_bg_color);
	ClassDB::bind_method(D_METHOD("get_border_color", "side"), &RNStyleBox::get_border_color);
	ClassDB::bind_method(D_METHOD("get_border_width", "side"), &RNStyleBox::get_border_width);
}

void RNStyleBox::set_paint(const Paint &p_paint) {
	paint = p_paint;
	images.clear();
	for (size_t i = paint.images.size(); i-- > 0;) {
		Batch image;
		background_image(image, paint, i);
		if (!image.indices.is_empty()) {
			images.push_back(image);
		}
	}
	emit_changed();
}

void RNStyleBox::_draw(const RID &p_canvas_item, const Rect2 &p_rect) const {
	const CanvasItem *item = get_current_item_drawn();
	const bool rotated = item && rn_is_rotated(item);
	const float raster_scale = item && item->is_inside_tree() ? item->get_viewport()->get_oversampling() : 1;
	const auto draw_mesh = [&](const Batch &p_batch, const Vector2 &p_offset = Vector2()) {
		if (p_batch.indices.is_empty()) {
			return;
		}
		PackedVector2Array points = p_batch.points;
		if (p_offset != Vector2()) {
			for (Point2 &point : points) {
				point += p_offset;
			}
		}
		RenderingServer::get_singleton()->canvas_item_add_triangle_array(p_canvas_item, p_batch.indices, points, p_batch.colors, p_batch.uvs, PackedInt32Array(), PackedFloat32Array(), p_batch.texture.is_valid() ? p_batch.texture->get_rid() : RID());
	};
	const auto draw_band = [&](Band &p_band) {
		p_band.outer = p_band.outer.translated(p_rect.position);
		p_band.inner = p_band.inner.translated(p_rect.position);
		const std::optional<::Color> color = plain_color(p_band);
		if (color && color->a <= 0) {
			return;
		}
		if (rotated || !color || !band_from_atlas(p_canvas_item, p_band, *color, raster_scale)) {
			Batch lines;
			band(lines, p_band);
			draw_mesh(lines);
		}
	};

	const RNRoundedRect box = paint.border_box.translated(p_rect.position);
	if (paint.background.a > 0 && box.rect.has_area() && (rotated || !fill_from_atlas(p_canvas_item, box, paint.background, raster_scale))) {
		Batch background;
		fill(background, box, paint.background);
		draw_mesh(background);
	}
	for (const Batch &image : images) {
		draw_mesh(image, p_rect.position);
	}
	Band border;
	border.outer = paint.border_box;
	border.inner = paint.padding_box();
	for (int side = 0; side < 4; ++side) {
		border.widths[side] = paint.widths[side];
		border.colors[side] = paint.colors[side];
		border.styles[side] = paint.styles[side];
	}
	draw_band(border);
	if (paint.outline_width > 0 && paint.outline_color.a > 0) {
		Band outline;
		outline.inner = paint.border_box.grown(paint.outline_offset);
		outline.outer = outline.inner.grown(paint.outline_width);
		for (int side = 0; side < 4; ++side) {
			outline.widths[side] = paint.outline_width;
			outline.colors[side] = paint.outline_color;
			outline.styles[side] = BorderStyle(paint.outline_style);
		}
		draw_band(outline);
	}
}

Rect2 RNStyleBox::_get_draw_rect(const Rect2 &p_rect) const {
	return p_rect.grow(paint.extent());
}
