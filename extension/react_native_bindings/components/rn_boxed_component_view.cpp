#include "rn_boxed_component_view.h"

#include "rn_view_component_view.h"

using namespace facebook::react;

bool RNBoxedComponentView::needs_box() const {
	return layout_metrics.borderWidth != EdgeInsets{} || props->backgroundColor || !props->backgroundImage.empty() || !props->boxShadow.empty() || props->outlineWidth > 0;
}

void RNBoxedComponentView::_paint_box() {
	if (!box) {
		if (layout_metrics.frame.size == Size{} || !needs_box()) {
			return;
		}
		box = memnew(RNViewControl);
		box->set_draw_behind_parent(true);
		box->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
		RNAccessibility accessibility;
		accessibility.hidden = true;
		box->set_accessibility(accessibility);
		get_control()->add_child(box, false, Node::INTERNAL_MODE_FRONT);
		rn_inherit_clip(box);
		apply_overflow(props->getClipsContentToBounds());
	}
	const RNStyleBox::Paint paint = rn_view_paint(*props, layout_metrics, theme);
	raise_draw_reach(paint.extent());
	box->set_size(paint.border_box.rect.size);
	box->set_paint(paint);
}

// Godot's clip would also cut the shadows and the outline of the box.
void RNBoxedComponentView::apply_overflow(bool p_clips) {
	RNComponentView::apply_overflow(p_clips && !box);
}

void RNBoxedComponentView::update_props(const Props::Shared &p_old, const Props::Shared &p_new) {
	const std::shared_ptr<const ViewProps> old = props;
	RNComponentView::update_props(p_old, p_new);
	if (!old || rn_view_paint_changed(*old, *props, layout_metrics)) {
		_paint_box();
	}
}

void RNBoxedComponentView::update_layout(const LayoutMetrics &p_metrics) {
	const LayoutMetrics old = layout_metrics;
	RNComponentView::update_layout(p_metrics);
	if (props && (old.frame.size != p_metrics.frame.size || old.borderWidth != p_metrics.borderWidth || old.layoutDirection != p_metrics.layoutDirection)) {
		_paint_box();
	}
}
