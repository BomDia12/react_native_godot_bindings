#pragma once

#include "../rn_godot.h"
#include "rn_rounded_rect.h"

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/shader_material.hpp>

#include <optional>

// Rounded overflow clipping without canvas groups, so clips nest freely. A
// rounded clip's material discards outside its shape and the rounded clips
// above it; descendants inherit it through use_parent_material. Controls with
// a material of their own compose the same stack into their shader.

constexpr int RN_MAX_CLIPS = 8;
// Sent down a clip host's subtree when its shape changes, so controls that
// compose its stack refresh their uniforms.
constexpr int RN_NOTIFICATION_CLIP_CHANGED = 8800;

struct RNClip {
	Transform2D canvas_to_local;
	RNRoundedRect shape;
};

// What a control clips its descendants to. Square shapes use Godot's own
// rectangle clipping, which batches better, and rounded ones a material, which
// the host refreshes through update() as it moves.
class RNChildClip {
	std::optional<RNRoundedRect> shape;
	Ref<ShaderMaterial> material;
	bool reported_depth = false;

public:
	void set_shape(Control *p_host, const std::optional<RNRoundedRect> &p_shape);
	const std::optional<RNRoundedRect> &get_shape() const { return shape; }
	bool is_rounded() const { return shape && shape->has_radius(); }
	void update(const Control *p_host);
};

// Clips the children of a view whose paint reaches outside its padding box,
// which the view's own clip would cut.
class RNClipControl : public Control {
	GDCLASS(RNClipControl, Control);

	RNChildClip clip;

protected:
	static void _bind_methods() {}
	void _notification(int p_what);

public:
	RNClipControl();
	void set_shape(const RNRoundedRect &p_shape) { clip.set_shape(this, p_shape); }
	const RNChildClip &get_clip() const { return clip; }
};

// Rounded clips that apply to p_node, nearest first, up to the enclosing
// viewport. A clip host includes its own clip, which also cuts its own paint.
Vector<RNClip> rn_clip_stack(const Node *p_node);
bool rn_clip_contains(const Vector<RNClip> &p_stack, const Point2 &p_canvas_point);

// Shader source shared by every material that composes a clip stack. Call
// RN_CLIP_VERTEX in vertex() and multiply by rn_clip_coverage() in fragment().
String rn_clip_shader_code();
constexpr const char *RN_CLIP_VERTEX = "rn_canvas_position = (MODEL_MATRIX * vec4(VERTEX, 0.0, 1.0)).xy;";
void rn_set_clip_uniforms(ShaderMaterial *p_material, const Vector<RNClip> &p_stack);

// Points the canvas items of p_subtree at the nearest clip host's material
// when one encloses them, or back at their own.
void rn_inherit_clip(Control *p_subtree);
