#pragma once
#include "../native_modules/rn_image_service.h"
#include "../rn_godot.h"
#include "rn_rounded_rect.h"

#include <godot_cpp/classes/texture_rect.hpp>

#include <memory>
#include <optional>
class RNImageControl : public TextureRect {
	GDCLASS(RNImageControl, TextureRect);
	std::shared_ptr<const RNImageResource> resource;
	Ref<Texture2D> shown;
	RNRoundedRect border_box;
	std::optional<RNRoundedRect> cut;
	Color overlay_color = Color(0, 0, 0, 0);
	void _show_texture();
	void _draw_cut();

protected:
	static void _bind_methods() {}
	void _notification(int p_what);

public:
	RNImageControl();
	// Shows p_resource, keeping its texture and memory reservation alive.
	void set_resource(std::shared_ptr<const RNImageResource> p_resource);
	void set_mode(StretchMode p_mode);
	// Keeps showing the texture without counting it in the memory for images.
	void release_resource() { resource.reset(); }
	// Cuts the picture to p_cut, in local coordinates, when given.
	void set_cut(const RNRoundedRect &p_border_box, const std::optional<RNRoundedRect> &p_cut);
	// Fills what the corners of the border box cut off.
	void set_overlay_color(const Color &p_color);
};
