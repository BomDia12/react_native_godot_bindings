#pragma once
#include "../rn_godot.h"

#include <godot_cpp/classes/control.hpp>

// Godot keeps a control at least as large as its own minimum size, but a
// maximum size below that minimum wins, which makes React Native's layout exact.
// Out of the tree, Godot doesn't refresh the maximum size it cached, so set_size()
// can clamp to an older layout's size and keep that in the offsets. The offsets
// take the whole rect, which Godot lays the control out from as it enters the
// tree, with its maximum size refreshed.
inline void rn_set_exact_rect(Control *p_control, const Rect2 &p_rect) {
	p_control->set_custom_maximum_size(p_rect.size);
	p_control->set_position(p_rect.position);
	p_control->set_size(p_rect.size);
	const Size2 clamped = p_rect.size - p_control->get_size();
	p_control->set_offset(SIDE_RIGHT, p_control->get_offset(SIDE_RIGHT) + clamped.x);
	p_control->set_offset(SIDE_BOTTOM, p_control->get_offset(SIDE_BOTTOM) + clamped.y);
}

// A control that fills its parent through anchors still keeps its own minimum
// size. Godot lays it out against a resized parent before the parent hears of
// the resize, so the parent bounds it and lays it out again right away.
inline void rn_fill_exactly(Control *p_child, const Control *p_parent) {
	rn_set_exact_rect(p_child, Rect2(Point2(), p_parent->get_size()));
}
