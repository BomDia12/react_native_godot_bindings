#pragma once

#include "../mounting/rn_component_view.h"
#include "rn_view_control.h"

// A component whose Godot control draws only its content. The box that its view
// styles describe paints on a control behind it, once they describe one.
class RNBoxedComponentView : public RNComponentView {
	RNViewControl *box = nullptr;
	void _paint_box();

protected:
	// Whether the styles describe a box that the control doesn't draw itself.
	virtual bool needs_box() const;
	bool has_box() const { return box != nullptr; }
	void apply_overflow(bool p_clips) override;
	void theme_changed() override { _paint_box(); }

public:
	using RNComponentView::RNComponentView;
	void update_props(const facebook::react::Props::Shared &p_old, const facebook::react::Props::Shared &p_new) override;
	void update_layout(const facebook::react::LayoutMetrics &p_metrics) override;
};
