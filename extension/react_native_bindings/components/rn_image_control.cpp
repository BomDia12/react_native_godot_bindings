#include "rn_image_control.h"

#include "../rn_godot.h"
#include "rn_accessibility.h"
#include "rn_paint_atlas.h"
#include "rn_shader_cache.h"
#include "rn_style_box.h"

#include <godot_cpp/classes/atlas_texture.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/shader_material.hpp>

// For the pictures that the shared textures have no silhouette of.
static const char *SILHOUETTE_SHADER = R"(
shader_type canvas_item;

varying vec3 tint;

void vertex() {
	tint = COLOR.rgb;
}

void fragment() {
	COLOR.rgb = tint;
}
)";

void RNImageControl::_bind_methods() {
	ClassDB::bind_method(D_METHOD("get_tint"), &RNImageControl::get_tint);
}

void RNImageControl::set_cut(const RNRoundedRect &p_border_box, const std::optional<RNRoundedRect> &p_cut) {
	border_box = p_border_box;
	cut = p_cut;
	queue_redraw();
}

void RNImageControl::set_tint(const std::optional<Color> &p_tint) {
	if (tint != p_tint) {
		tint = p_tint;
		_show_texture();
		queue_redraw();
	}
}

void RNImageControl::set_overlay_color(const Color &p_color) {
	if (overlay_color != p_color) {
		overlay_color = p_color;
		queue_redraw();
	}
}

// The rectangle that TextureRect's stretch modes draw the texture in.
static Rect2 stretched_rect(TextureRect::StretchMode p_mode, const Size2 &p_box, const Size2 &p_texture) {
	Size2 size = p_box;
	switch (p_mode) {
		case TextureRect::STRETCH_KEEP_ASPECT_COVERED:
			size = p_texture * MAX(p_box.x / p_texture.x, p_box.y / p_texture.y);
			break;
		case TextureRect::STRETCH_KEEP_ASPECT_CENTERED:
			size = p_texture * MIN(p_box.x / p_texture.x, p_box.y / p_texture.y);
			break;
		case TextureRect::STRETCH_KEEP_CENTERED:
			size = p_texture;
			break;
		case TextureRect::STRETCH_TILE:
			return Rect2(Point2(), p_texture);
		default:
			break;
	}
	return Rect2((p_box - size) / 2, size);
}

// What TextureRect draws, in the tint. Modulating the control would end Godot's
// draw batches.
void RNImageControl::_draw_tinted() {
	const Ref<Texture2D> texture = get_texture();
	if (texture.is_null() || !texture->get_size().x || !texture->get_size().y) {
		return;
	}
	const Rect2 box(Point2(), get_size());
	if (get_stretch_mode() == STRETCH_TILE) {
		texture->draw_rect(get_canvas_item(), box, true, *tint);
		return;
	}
	const Rect2 area = stretched_rect(get_stretch_mode(), box.size, texture->get_size());
	const Rect2 visible = get_stretch_mode() == STRETCH_KEEP_ASPECT_COVERED ? area.intersection(box) : area;
	const Vector2 scale = texture->get_size() / area.size;
	texture->draw_rect_region(get_canvas_item(), visible, Rect2((visible.position - area.position) * scale, visible.size * scale), *tint);
}

// A mesh instead of a shader, so that rounded images batch with what is drawn
// around them.
void RNImageControl::_draw_cut() {
	RNStyleBox::Batch overlay;
	if (border_box.has_radius() && overlay_color.a > 0) {
		RNRoundedRect square;
		square.rect = border_box.rect;
		::Vector<Point2> edge = border_box.grown(0.5).contour();
		for (Point2 &point : edge) {
			point = point.clamp(square.rect.position, square.rect.get_end());
		}
		overlay.ring(square.contour(), overlay_color, edge, overlay_color);
		overlay.ring(edge, overlay_color, border_box.grown(-0.5).contour(), Color(overlay_color, 0));
		RenderingServer::get_singleton()->canvas_item_add_triangle_array(get_canvas_item(), overlay.indices, overlay.points, overlay.colors);
	}
	Ref<Texture2D> texture = get_texture();
	if (texture.is_null() || !texture->get_size().x || !texture->get_size().y) {
		return;
	}
	Rect2 pixels(Point2(), texture->get_size());
	Rect2 area = stretched_rect(get_stretch_mode(), get_size(), pixels.size);
	// Triangles read the whole texture that an AtlasTexture shows a region of.
	if (const AtlasTexture *region = Object::cast_to<AtlasTexture>(*texture); region && region->get_atlas().is_valid()) {
		const Rect2 margin = region->get_margin();
		const Vector2 scale = area.size / pixels.size;
		pixels = Rect2(region->get_region().position, pixels.size - margin.size);
		area = Rect2(area.position + margin.position * scale, pixels.size * scale);
		texture = region->get_atlas();
	}
	const Vector2 texel = Vector2(1, 1) / texture->get_size();
	const bool tiles = get_stretch_mode() == STRETCH_TILE;
	const ::Vector<Point2> inner = cut->grown(-0.5).contour();
	const Color color = tint.value_or(Color(1, 1, 1));
	RNStyleBox::Batch picture;
	picture.convex(inner, color);
	picture.ring(cut->grown(0.5).contour(), Color(color, 0), inner, color);
	for (int i = 0; i < picture.points.size(); ++i) {
		Point2 &point = picture.points[i];
		point = tiles ? point : point.clamp(area.position, area.get_end());
		picture.uvs[i] = (pixels.position + (point - area.position) / area.size * pixels.size) * texel;
	}
	RenderingServer::get_singleton()->canvas_item_add_triangle_array(get_canvas_item(), picture.indices, picture.points, picture.colors, picture.uvs, PackedInt32Array(), PackedFloat32Array(), texture->get_rid());
}

void RNImageControl::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ACCESSIBILITY_UPDATE: {
			const RID element = get_accessibility_element();
			ERR_FAIL_COND(!element.is_valid());
			AccessibilityServer::get_singleton()->update_set_role(element, AccessibilityServer::ROLE_IMAGE);
			rn_hide_inside_grouped_view(this);
		} break;
		case NOTIFICATION_DRAW: {
			if (cut || tint) {
				// In place of what TextureRect has drawn.
				RenderingServer::get_singleton()->canvas_item_clear(get_canvas_item());
				cut ? _draw_cut() : _draw_tinted();
			}
		} break;
		case RN_NOTIFICATION_ATLAS_RENEWED: {
			_show_texture();
		} break;
	}
}

RNImageControl::RNImageControl() {
	set_expand_mode(EXPAND_IGNORE_SIZE);
}
void RNImageControl::set_resource(std::shared_ptr<const RNImageResource> p_resource) {
	resource = std::move(p_resource);
	shown = resource ? resource->texture : Ref<Texture2D>();
	_show_texture();
}

void RNImageControl::set_mode(StretchMode p_mode) {
	if (p_mode == get_stretch_mode()) {
		return;
	}
	set_stretch_mode(p_mode);
	set_texture_repeat(p_mode == STRETCH_TILE ? TEXTURE_REPEAT_ENABLED : TEXTURE_REPEAT_PARENT_NODE);
	_show_texture();
}

// Only a texture of its own repeats.
void RNImageControl::_show_texture() {
	set_texture(get_stretch_mode() == STRETCH_TILE ? shown : RNPaintAtlas::get_image(shown, tint.has_value()));
	if (tint && get_texture() == shown) {
		if (get_material().is_null()) {
			Ref<ShaderMaterial> material;
			material.instantiate();
			material->set_shader(rn_cached_shader(SILHOUETTE_SHADER));
			set_material(material);
		}
	} else {
		set_material(Ref<Material>());
	}
}
