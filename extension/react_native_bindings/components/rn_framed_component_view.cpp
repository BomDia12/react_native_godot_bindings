#include "rn_framed_component_view.h"

#include "rn_exact_rect.h"

using namespace facebook::react;

RNFramedComponentView::RNFramedComponentView(Tag p_tag, Control *p_content) :
		RNViewComponentView(p_tag), content(p_content) {
	get_styled_container()->add_child(content);
	auto *view = Object::cast_to<RNViewControl>(get_control());
	content->connect(SNAME("focus_entered"), callable_mp(view, &RNViewControl::report_focus).bind(true));
	content->connect(SNAME("focus_exited"), callable_mp(view, &RNViewControl::report_focus).bind(false));
	raise_draw_reach(INFINITY);
}

RNAccessibility RNFramedComponentView::get_accessibility() const {
	RNAccessibility accessibility;
	accessibility.hidden = rn_view_accessibility(*props).hidden;
	return accessibility;
}

void RNFramedComponentView::update_props(const Props::Shared &p_old, const Props::Shared &p_new) {
	RNViewComponentView::update_props(p_old, p_new);
	content->set_mouse_filter(get_control()->get_mouse_filter());
	// Focus belongs to the content.
	get_control()->set_focus_mode(Control::FOCUS_NONE);
}

void RNFramedComponentView::update_layout(const LayoutMetrics &p_metrics) {
	RNViewComponentView::update_layout(p_metrics);
	const Rect frame = p_metrics.getContentFrame();
	rn_set_exact_rect(content, Rect2(frame.origin.x, frame.origin.y, frame.size.width, frame.size.height));
}
