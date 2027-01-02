#include "rn_scroll_component_view.h"

#include "rn_exact_rect.h"

#include <react/renderer/components/scrollview/ScrollViewEventEmitter.h>
#include <react/renderer/components/scrollview/ScrollViewProps.h>
#include <react/renderer/components/scrollview/ScrollViewState.h>
#include <react/renderer/core/ConcreteState.h>

using namespace facebook::react;

namespace {
std::shared_ptr<const ScrollViewState> scrolled_state(const ScrollViewState &p_current, Point p_offset) {
	if (p_current.contentOffset == p_offset) {
		return nullptr;
	}
	auto scrolled = std::make_shared<ScrollViewState>(p_current);
	scrolled->contentOffset = p_offset;
	return scrolled;
}
} //namespace

RNScrollComponentView::RNScrollComponentView(Tag p_tag) :
		RNViewComponentView(p_tag), scroll(memnew(RNScrollControl)) {
	// The View clips, to the padding box and its rounded corners.
	scroll->set_clip_contents(false);
	get_styled_container()->add_child(scroll);
	raise_draw_reach(INFINITY);
}

void RNScrollComponentView::update_props(const Props::Shared &p_old, const Props::Shared &p_new) {
	RNViewComponentView::update_props(p_old, p_new);
	scroll->set_mouse_filter(get_control()->get_mouse_filter());
	const auto &next = static_cast<const ScrollViewProps &>(*p_new);
	RNScrollSettings settings;
	settings.horizontal = next.horizontal;
	// ScrollView.godot.js asks for pages with a negative interval.
	settings.paging = next.snapToInterval < 0;
	settings.snap_interval = next.snapToInterval;
	for (Float offset : next.snapToOffsets) {
		settings.snap_offsets.push_back(offset);
	}
	settings.snap_alignment = next.snapToAlignment == ScrollViewSnapToAlignment::Center ? HORIZONTAL_ALIGNMENT_CENTER : next.snapToAlignment == ScrollViewSnapToAlignment::End ? HORIZONTAL_ALIGNMENT_RIGHT
																																											   : HORIZONTAL_ALIGNMENT_LEFT;
	settings.maintain_visible_position = next.maintainVisibleContentPosition.has_value();
	settings.min_index_for_visible = next.maintainVisibleContentPosition ? next.maintainVisibleContentPosition->minIndexForVisible : 0;
	scroll->set_settings(settings);
	scroll->set_overlay_indicators(next.horizontal && next.showsHorizontalScrollIndicator, !next.horizontal && next.showsVerticalScrollIndicator);
	if (!next.scrollEnabled) {
		scroll->set_horizontal_scroll_mode(ScrollContainer::SCROLL_MODE_DISABLED);
		scroll->set_vertical_scroll_mode(ScrollContainer::SCROLL_MODE_DISABLED);
	}
	scroll->set_follow_focus(true);
	const auto previous = std::static_pointer_cast<const ScrollViewProps>(p_old);
	if (previous && previous->contentOffset != next.contentOffset) {
		scroll->scroll_to(Point2(next.contentOffset.x, next.contentOffset.y), false);
	}
}

void RNScrollComponentView::update_state(const State::Shared &p_state) {
	RNViewComponentView::update_state(p_state);
	_update_extent();
}

void RNScrollComponentView::update_layout(const LayoutMetrics &p_metrics) {
	RNViewComponentView::update_layout(p_metrics);
	rn_set_exact_rect(scroll, Rect2(Point2(), get_control()->get_size()));
	const EdgeInsets &border = p_metrics.borderWidth;
	scroll->set_border(border.left, border.top, border.right, border.bottom);
	_update_extent();
}

// Yoga offsets the content by the start of the padding and border, and nothing
// says that they also follow its end.
void RNScrollComponentView::_update_extent() {
	const auto concrete = std::static_pointer_cast<const ConcreteState<ScrollViewState>>(state);
	if (concrete) {
		const Size content = concrete->getData().getContentSize();
		const EdgeInsets &insets = layout_metrics.contentInsets;
		scroll->set_content_extent(Size2(content.width + insets.right, content.height + insets.bottom));
	}
}

// A right-to-left row starts at its right end, so what it shows keeps its
// distance from there when the content's width changes, as on Android.
void RNScrollComponentView::_follow_content() {
	const auto &scroll_props = static_cast<const ScrollViewProps &>(*props);
	const bool from_right = scroll_props.horizontal && layout_metrics.layoutDirection == LayoutDirection::RightToLeft;
	const real_t previous_width = content_width;
	content_width = scroll->get_content()->get_size().x;
	if (!opened) {
		opened = true;
		// Godot knows how far the content scrolls only once it is in the tree.
		_update_extent();
		const Point &offset = scroll_props.contentOffset;
		scroll->scroll_to(Point2(from_right && offset.x == 0 ? content_width : offset.x, offset.y), false);
	} else if (from_right && content_width != previous_width) {
		scroll->set_h_scroll(scroll->get_h_scroll() + int(content_width - previous_width));
	}
}

void RNScrollComponentView::mounting_did_finish() {
	_follow_content();
	scroll->restore_visible_anchor();
	if (_outermost_list() == this) {
		cull_children(EVERYWHERE);
	}
}

// Only the outermost list knows what shows of the lists inside it.
RNScrollComponentView *RNScrollComponentView::_outermost_list() {
	RNScrollComponentView *outermost = this;
	for (RNComponentView *view = get_parent(); view; view = view->get_parent()) {
		if (auto *list = dynamic_cast<RNScrollComponentView *>(view)) {
			outermost = list;
		}
	}
	return outermost;
}

// Godot visits every item in the tree at each frame and draws those that the
// ScrollContainer's clip cuts away, so the rows out of view leave the renderer.
Rect2 RNScrollComponentView::area_of_children(const Rect2 &p_area) {
	const Rect2 area = props->getClipsContentToBounds() ? p_area.intersection(Rect2(Point2(), scroll->get_size())) : p_area;
	return Rect2(area.position - scroll->usable_viewport().position + Point2(scroll->get_h_scroll(), scroll->get_v_scroll()), area.size);
}

void RNScrollComponentView::_emit(const StringName &p_event) {
	auto emitter = std::static_pointer_cast<const ScrollViewEventEmitter>(event_emitter);
	if (!emitter) {
		return;
	}
	ScrollEvent event;
	event.contentOffset = { .x = Float(scroll->get_h_scroll()), .y = Float(scroll->get_v_scroll()) };
	const Size2 content = scroll->get_content()->get_size();
	event.contentSize = { .width = content.x, .height = content.y };
	const Size2 viewport = scroll->usable_viewport().size;
	event.containerSize = { .width = viewport.x, .height = viewport.y };
	event.zoomScale = 1;
	if (p_event == StringName("topScroll")) {
		if (auto concrete = std::static_pointer_cast<const ConcreteState<ScrollViewState>>(state)) {
			// The mounted state can be older than the latest commit, so a scroll moves
			// only the offset of whichever state is current when the update applies.
			concrete->updateState([offset = event.contentOffset](const ScrollViewState &p_current) { return scrolled_state(p_current, offset); });
		}
		emitter->onScroll(event);
	} else if (p_event == StringName("topScrollBeginDrag")) {
		emitter->onScrollBeginDrag(event);
	} else if (p_event == StringName("topScrollEndDrag")) {
		emitter->onScrollEndDrag(ScrollEndDragEvent(event));
	} else if (p_event == StringName("topMomentumScrollBegin")) {
		emitter->onMomentumScrollBegin(event);
	} else if (p_event == StringName("topMomentumScrollEnd")) {
		emitter->onMomentumScrollEnd(event);
	}
}

RNScrollComponentView::~RNScrollComponentView() {
	if (has_control()) {
		scroll->set_callbacks({});
	}
}

void RNScrollComponentView::update_event_emitter(const EventEmitter::Shared &p_emitter) {
	RNViewComponentView::update_event_emitter(p_emitter);
	RNScrollCallbacks callbacks;
	callbacks.event = [this](const StringName &p_event) {
		if (p_event == StringName("topScroll")) {
			_outermost_list()->cull_children(EVERYWHERE);
		}
		_emit(p_event);
	};
	callbacks.shown = [this] {
		forget_culling();
		_outermost_list()->cull_children(EVERYWHERE);
	};
	scroll->set_callbacks(callbacks);
}

void RNScrollComponentView::handle_command(const std::string &p_name, const folly::dynamic &p_args) {
	if (p_name == "scrollTo" && p_args.size() == 3) {
		scroll->scroll_to(Point2(p_args[0].asDouble(), p_args[1].asDouble()), p_args[2].asBool());
	} else if (p_name == "scrollToEnd" && p_args.size() == 1) {
		scroll->scroll_to(scroll->get_content()->get_size(), p_args[0].asBool());
	} else if (p_name == "flashScrollIndicators") {
		scroll->get_h_scroll_bar()->queue_redraw();
		scroll->get_v_scroll_bar()->queue_redraw();
	} else {
		RNViewComponentView::handle_command(p_name, p_args);
	}
}

bool RNScrollComponentView::owns_input_control(Control *p_control) const {
	return p_control == get_control() || p_control == scroll || p_control == scroll->get_content() || p_control == scroll->get_h_scroll_bar() || p_control == scroll->get_v_scroll_bar();
}
