#pragma once

#include "scene/gui/control.h"

// Godot keeps a control at least as large as its own minimum size, but a
// maximum size below that minimum wins, which makes React Native's layout exact.
inline void rn_set_exact_rect(Control *p_control, const Rect2 &p_rect) {
	p_control->set_custom_maximum_size(p_rect.size);
	p_control->set_position(p_rect.position);
	p_control->set_size(p_rect.size);
}

// A control that fills its parent through anchors still keeps its own minimum
// size, so its maximum follows the parent's size.
inline void rn_fill_exactly(Control *p_child, const Control *p_parent) {
	p_child->set_custom_maximum_size(p_parent->get_size());
}
