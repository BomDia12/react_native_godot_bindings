#pragma once

#include "rn_view_component_view.h"

// A View around a Godot control that fills it inside the padding.
class RNFramedComponentView : public RNViewComponentView {
	Control *content;

protected:
	// Godot's control describes itself, so the frame only hides it.
	RNAccessibility get_accessibility() const override;

public:
	RNFramedComponentView(facebook::react::Tag p_tag, Control *p_content);
	Node *get_native_node() const override { return content; }
	Control *get_focus_control() const override { return content; }
	Vector<Control *> get_input_controls() const override { return { content }; }
	bool owns_input_control(Control *p_control) const override { return p_control == get_control() || p_control == content; }
	void update_props(const facebook::react::Props::Shared &p_old, const facebook::react::Props::Shared &p_new) override;
	void update_layout(const facebook::react::LayoutMetrics &p_metrics) override;
};
