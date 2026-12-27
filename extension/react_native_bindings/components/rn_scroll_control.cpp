#include "rn_scroll_control.h"

#include "../godot_compat.h"
#include "rn_accessibility.h"
#include "rn_paint_atlas.h"

#include <godot_cpp/classes/h_scroll_bar.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_pan_gesture.hpp>
#include <godot_cpp/classes/input_event_screen_drag.hpp>
#include <godot_cpp/classes/input_event_screen_touch.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/style_box.hpp>
#include <godot_cpp/classes/v_scroll_bar.hpp>

namespace {
// How far a finger moves before Android takes it for a scroll.
constexpr int TOUCH_SLOP = 8;

Rect2 viewport_for(Control *p_control, bool p_horizontal, bool p_indicator, const Size2 &p_size) {
	Ref<StyleBox> panel = p_control->get_theme_stylebox("panel", "ScrollContainer");
	Point2 origin(panel->get_margin(SIDE_LEFT), panel->get_margin(SIDE_TOP));
	Size2 size = p_size - panel->get_minimum_size();
	if (p_indicator) {
		if (p_horizontal) {
			size.y -= MAX(p_control->get_theme_stylebox("scroll", "HScrollBar")->get_minimum_size().y, p_control->get_theme_icon("increment", "HScrollBar")->get_height()) + MAX(0, p_control->get_theme_constant("padding_top", "HScrollBar")) + MAX(0, p_control->get_theme_constant("padding_bottom", "HScrollBar")) + p_control->get_theme_constant("scrollbar_v_separation", "ScrollContainer");
		} else {
			const float reserved = MAX(p_control->get_theme_stylebox("scroll", "VScrollBar")->get_minimum_size().x, p_control->get_theme_icon("increment", "VScrollBar")->get_width()) + MAX(0, p_control->get_theme_constant("padding_left", "VScrollBar")) + MAX(0, p_control->get_theme_constant("padding_right", "VScrollBar")) + p_control->get_theme_constant("scrollbar_h_separation", "ScrollContainer");
			size.x -= reserved;
			if (p_control->is_layout_rtl()) {
				origin.x += reserved;
			}
		}
	}
	return Rect2(origin, size.max(Vector2()));
}
} //namespace

RNScrollControl::RNScrollControl() {
	content = memnew(Control);
	content->set_mouse_filter(MOUSE_FILTER_PASS);
	content->set_h_size_flags(SIZE_EXPAND_FILL);
	content->set_v_size_flags(SIZE_EXPAND_FILL);
	add_child(content);
	get_h_scroll_bar()->connect("value_changed", callable_mp(this, &RNScrollControl::_scroll_changed));
	get_v_scroll_bar()->connect("value_changed", callable_mp(this, &RNScrollControl::_scroll_changed));
	connect("scroll_started", callable_mp(this, &RNScrollControl::_scroll_started));
	connect("scroll_ended", callable_mp(this, &RNScrollControl::_scroll_ended));
	// Without a deadzone, a tap that slips by a pixel scrolls instead.
	if (get_deadzone() == 0) {
		set_deadzone(TOUCH_SLOP);
	}
}
void RNScrollControl::_bind_methods() {
	ClassDB::bind_method(D_METHOD("yield_to_responder", "responder", "blocks"), &RNScrollControl::yield_to_responder);
}
Rect2 RNScrollControl::usable_viewport() const {
	const bool horizontal = get_horizontal_scroll_mode() != SCROLL_MODE_DISABLED;
	return viewport_for(const_cast<RNScrollControl *>(this), horizontal, (horizontal ? get_horizontal_scroll_mode() : get_vertical_scroll_mode()) == SCROLL_MODE_RESERVE, get_size());
}
void RNScrollControl::yield_to_responder(Object *p_responder, bool p_blocks) {
	Node *responder = Object::cast_to<Node>(p_responder);
	if (responder->is_ancestor_of(this) || (p_blocks && is_ancestor_of(responder))) {
		// ScrollContainer cancels its drag when its offset is set.
		set_v_scroll(get_v_scroll());
	}
}
void RNScrollControl::scroll_to(const Point2 &p_offset, bool p_animated) {
	_stop_animation();
	Point2 end(MIN(p_offset.x, MAX(0.0, get_h_scroll_bar()->get_max() - get_h_scroll_bar()->get_page())), MIN(p_offset.y, MAX(0.0, get_v_scroll_bar()->get_max() - get_v_scroll_bar()->get_page())));
	end = end.max(Point2());
	if (p_animated && is_inside_tree()) {
		scroll_tween = create_tween();
		scroll_tween->tween_property(this, NodePath("scroll_horizontal"), end.x, 0.25);
		scroll_tween->parallel()->tween_property(this, NodePath("scroll_vertical"), end.y, 0.25);
		scroll_tween->connect("finished", callable_mp(this, &RNScrollControl::_stop_animation));
	} else {
		set_h_scroll(int(end.x));
		set_v_scroll(int(end.y));
	}
}
void RNScrollControl::restore_visible_anchor() {
	auto *child = Object::cast_to<Control>(ObjectDB::get_instance(anchor));
	if (child && content->is_ancestor_of(child)) {
		const Point2 moved = _position_in_content(child) - anchor_position;
		if (moved != Point2()) {
			set_h_scroll(int(anchor_offset.x + moved.x));
			set_v_scroll(int(anchor_offset.y + moved.y));
		}
	}
	anchor = ObjectID();
}
void RNScrollControl::refresh_content() {
	Size2 extent;
	for (int i = 0; i < content->get_child_count(); ++i) {
		auto *child = Object::cast_to<Control>(content->get_child(i));
		if (child) {
			extent = extent.max(child->get_position() + child->get_size());
		}
	}
	set_content_extent(extent);
}
void RNScrollControl::set_content_extent(const Size2 &p_extent) {
	const Size2 extent = p_extent;
	const bool changed = content->get_custom_minimum_size() != extent;
	content->set_custom_minimum_size(extent);
	content->set_size(extent.max(usable_viewport().size));
	(void)get_minimum_size();
	notification(NOTIFICATION_SORT_CHILDREN);
	if (changed && callbacks.content_size_changed) {
		callbacks.content_size_changed(extent);
	}
	if (indicators) {
		indicators->follow_scroll();
	}
}
void RNScrollControl::_notification(int p_what) {
	if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		rn_hide_inside_grouped_view(this);
	}
	if ((p_what == NOTIFICATION_TRANSFORM_CHANGED || p_what == NOTIFICATION_RESIZED || p_what == NOTIFICATION_VISIBILITY_CHANGED) && indicators) {
		indicators->follow_scroll();
	}
	// Godot shows the content after it notifies the control around it.
	if (p_what == NOTIFICATION_VISIBILITY_CHANGED && is_visible_in_tree()) {
		callable_mp(this, &RNScrollControl::_shown).call_deferred();
	}
	if (p_what == NOTIFICATION_SORT_CHILDREN) {
		get_h_scroll_bar()->set_page(usable_viewport().size.x);
		get_v_scroll_bar()->set_page(usable_viewport().size.y);
		if (callbacks.geometry_changed) {
			callbacks.geometry_changed();
		}
	}
	if (p_what == NOTIFICATION_THEME_CHANGED && callbacks.theme_changed) {
		callbacks.theme_changed();
	}
}
void RNScrollControl::_shown() {
	if (callbacks.shown) {
		callbacks.shown();
	}
}
void RNScrollControl::_emit_scroll(const StringName &p_event) {
	if (!callbacks.event) {
		return;
	}
	callbacks.event(p_event);
	if (callbacks.geometry_changed) {
		callbacks.geometry_changed();
	}
	if (indicators) {
		indicators->follow_scroll();
	}
}
void RNScrollControl::_scroll_changed(double) {
	if (indicators) {
		indicators->follow_scroll();
	}
	_emit_scroll("topScroll");
}
void RNScrollControl::set_border(real_t p_left, real_t p_top, real_t p_right, real_t p_bottom) {
	const Vector4 widths(p_left, p_top, p_right, p_bottom);
	if (widths != border) {
		border = widths;
		if (indicators) {
			indicators->follow_scroll();
		}
	}
}
void RNScrollControl::set_overlay_indicators(bool p_horizontal, bool p_vertical) {
	set_horizontal_scroll_mode(settings.horizontal ? SCROLL_MODE_SHOW_NEVER : SCROLL_MODE_DISABLED);
	set_vertical_scroll_mode(settings.horizontal ? SCROLL_MODE_DISABLED : SCROLL_MODE_SHOW_NEVER);
	if (!indicators) {
		indicators = memnew(RNScrollIndicators(this));
		// Drawn after the content, and clipped with it by enclosing clips.
		add_child(indicators, false, INTERNAL_MODE_BACK);
		set_notify_transform(true);
	}
	indicators->horizontal = p_horizontal;
	indicators->vertical = p_vertical;
	indicators->follow_scroll();
}
RNScrollIndicators::RNScrollIndicators(RNScrollControl *p_scroll) :
		scroll(p_scroll) {
	set_mouse_filter(MOUSE_FILTER_IGNORE);
}
void RNScrollIndicators::follow_scroll() {
	if (scroll && scroll->is_inside_tree()) {
		const Rect2 area = scroll->get_padding_box();
		set_position(area.position);
		set_size(area.size);
		set_visible(scroll->is_visible_in_tree());
	}
	queue_redraw();
}
void RNScrollIndicators::_notification(int p_what) {
	// ScrollContainer fits internal children to the content too, sometimes in
	// a deferred call, so the indicators go back over the viewport after it.
	if (p_what == NOTIFICATION_RESIZED) {
		follow_scroll();
	}
	if (p_what == RN_NOTIFICATION_ATLAS_RENEWED) {
		queue_redraw();
	}
	if (p_what != NOTIFICATION_DRAW || !scroll) {
		return;
	}
	constexpr real_t THICKNESS = 3;
	constexpr real_t INSET = 2;
	constexpr real_t MINIMUM_LENGTH = 16;
	const ::Color color(0.5, 0.5, 0.5, 0.75);
	const Size2 viewport = get_size();
	const Size2 hidden = scroll->get_size() - viewport;
	const Size2 extent = scroll->get_content()->get_custom_minimum_size() - hidden;
	if (vertical && extent.y > viewport.y && viewport.y > 0) {
		const real_t length = MAX(MINIMUM_LENGTH, viewport.y * viewport.y / extent.y);
		const real_t travel = viewport.y - length - INSET * 2;
		const real_t y = INSET + travel * CLAMP(scroll->get_v_scroll() / (extent.y - viewport.y), 0.0, 1.0);
		RNPaintAtlas::draw_fill(get_canvas_item(), Rect2(viewport.x - THICKNESS - INSET, y, THICKNESS, length), color);
	}
	if (horizontal && extent.x > viewport.x && viewport.x > 0) {
		const real_t length = MAX(MINIMUM_LENGTH, viewport.x * viewport.x / extent.x);
		const real_t travel = viewport.x - length - INSET * 2;
		const real_t x = INSET + travel * CLAMP(scroll->get_h_scroll() / (extent.x - viewport.x), 0.0, 1.0);
		RNPaintAtlas::draw_fill(get_canvas_item(), Rect2(x, viewport.y - THICKNESS - INSET, length, THICKNESS), color);
	}
}
void RNScrollControl::_scroll_started() {
	dragging = true;
	release_pending = false;
	_stop_animation();
	if (callbacks.drag_started) {
		callbacks.drag_started();
	}
	_emit_scroll("topScrollBeginDrag");
}
// ScrollContainer ends a drag on a release without speed, and otherwise when
// its momentum stops or a press interrupts it.
void RNScrollControl::_scroll_ended() {
	release_pending = false;
	if (dragging) {
		dragging = false;
		_emit_scroll("topScrollEndDrag");
		if (_snap()) {
			momentum = true;
			_emit_scroll("topMomentumScrollBegin");
		}
	} else if (momentum && !_snap()) {
		_end_momentum();
	}
}
void RNScrollControl::_end_momentum() {
	if (momentum) {
		momentum = false;
		_emit_scroll("topMomentumScrollEnd");
	}
}
void RNScrollControl::_stop_animation() {
	wheel_step = 0;
	if (scroll_tween.is_valid()) {
		scroll_tween->kill();
		scroll_tween.unref();
		_end_momentum();
	}
}
// Without the scroll offset or the root's position, which would round the
// large coordinates some lists place their anchor at.
Point2 RNScrollControl::_position_in_content(const Control *p_row) const {
	return p_row->get_parent_control()->get_transform().xform(p_row->get_transform().get_origin());
}
void RNScrollControl::_capture_anchor() {
	anchor = ObjectID();
	if (!settings.maintain_visible_position || content->get_child_count() == 0) {
		return;
	}
	Control *rows = Object::cast_to<Control>(content->get_child(0));
	if (!rows) {
		return;
	}
	anchor_offset = Point2(get_h_scroll(), get_v_scroll());
	const int axis = settings.horizontal ? 0 : 1;
	const int minimum = MAX(0, settings.min_index_for_visible);
	for (int i = minimum; i < rows->get_child_count(); ++i) {
		auto *child = Object::cast_to<Control>(rows->get_child(i));
		if (!child || !child->is_visible()) {
			continue;
		}
		const Point2 position = _position_in_content(child);
		if (position[axis] + child->get_size()[axis] > anchor_offset[axis]) {
			anchor = child->get_instance_id();
			anchor_position = position;
			break;
		}
	}
}
// The offset to rest at: the nearest one that the props allow, or the next one
// after p_from in p_direction.
double RNScrollControl::_snap_target(double p_from, int p_direction) const {
	const double viewport = usable_viewport().size[settings.horizontal ? 0 : 1];
	if (!settings.snap_offsets.is_empty()) {
		std::optional<double> nearest;
		for (double candidate : settings.snap_offsets) {
			const double distance = candidate - p_from;
			if (p_direction != 0 && distance * p_direction < 1) {
				continue;
			}
			if (!nearest || Math::abs(distance) < Math::abs(*nearest - p_from)) {
				nearest = candidate;
			}
		}
		return nearest.value_or(p_from);
	}
	const double interval = settings.snap_interval > 0 ? settings.snap_interval : settings.paging ? viewport
																								  : 0;
	if (interval <= 0) {
		return p_from;
	}
	const double free_space = viewport - interval;
	const double shift = settings.snap_alignment == HORIZONTAL_ALIGNMENT_CENTER ? free_space / 2 : settings.snap_alignment == HORIZONTAL_ALIGNMENT_RIGHT ? free_space
																																						 : 0;
	// Scroll offsets are whole pixels, so one just short of a page is on it.
	const double tolerance = 1 / interval;
	const double page = (p_from + shift) / interval;
	const double next = p_direction > 0 ? Math::floor(page + tolerance) + 1 : p_direction < 0 ? Math::ceil(page - tolerance) - 1
																							  : Math::round(page);
	return next * interval - shift;
}
// Returns whether it scrolls.
bool RNScrollControl::_snap(int p_direction) {
	const int axis = settings.horizontal ? 0 : 1;
	const ScrollBar *bar = settings.horizontal ? static_cast<ScrollBar *>(get_h_scroll_bar()) : static_cast<ScrollBar *>(get_v_scroll_bar());
	Point2 offset(get_h_scroll(), get_v_scroll());
	const double target = CLAMP(_snap_target(offset[axis], p_direction), 0, MAX(0, bar->get_max() - bar->get_page()));
	if (Math::abs(target - offset[axis]) < 1) {
		return false;
	}
	offset[axis] = target;
	scroll_to(offset, true);
	return scroll_tween.is_valid();
}
// The way a wheel or a trackpad scrolls along the axis, or 0.
int RNScrollControl::_wheel_direction(const Ref<InputEvent> &p_event) const {
	if (Ref<InputEventPanGesture> pan = p_event; pan.is_valid()) {
		return Math::sign(pan->get_delta()[settings.horizontal ? 0 : 1]);
	}
	Ref<InputEventMouseButton> button = p_event;
	if (button.is_null() || !button->is_pressed() || (button->is_shift_pressed() && !settings.horizontal)) {
		return 0;
	}
	switch (button->get_button_index()) {
		case godot::MOUSE_BUTTON_WHEEL_UP:
			return -1;
		case godot::MOUSE_BUTTON_WHEEL_DOWN:
			return 1;
		case godot::MOUSE_BUTTON_WHEEL_LEFT:
			return settings.horizontal ? -1 : 0;
		case godot::MOUSE_BUTTON_WHEEL_RIGHT:
			return settings.horizontal ? 1 : 0;
		default:
			return 0;
	}
}
// ScrollContainer drags with touches only.
void RNScrollControl::_gui_input(const Ref<InputEvent> &p_event) {
	Ref<InputEventScreenTouch> touch = p_event;
	Ref<InputEventMouseButton> button = p_event;
	const int wheel_direction = _wheel_direction(p_event);
	const bool scrolls = (settings.horizontal ? get_horizontal_scroll_mode() : get_vertical_scroll_mode()) != SCROLL_MODE_DISABLED;
	if (wheel_direction != 0 && settings.snaps() && scrolls) {
		// A wheel stops between pages, so each step goes to the next one, and
		// steps the same way on the way there change nothing.
		if (wheel_step != wheel_direction) {
			_stop_animation();
			wheel_step = _snap(wheel_direction) ? wheel_direction : 0;
		}
		if (wheel_step != 0) {
			accept_event();
		}
		return;
	}
	if (Ref<InputEventScreenDrag> drag = p_event; drag.is_valid()) {
		const real_t moved = drag->get_relative()[settings.horizontal ? 0 : 1];
		drag_direction = moved == 0 ? drag_direction : -Math::sign(moved);
	}
	if ((touch.is_valid() && touch->is_pressed()) || (button.is_valid() && button->is_pressed()) || wheel_direction != 0) {
		_stop_animation();
	}
	if (touch.is_null()) {
		return;
	}
	if (touch->is_pressed()) {
		add_to_group(PRESSED_GROUP);
		return;
	}
	if (is_in_group(PRESSED_GROUP)) {
		remove_from_group(PRESSED_GROUP);
	}
	if (dragging) {
		release_pending = true;
		callable_mp(this, &RNScrollControl::_begin_momentum).call_deferred();
	} else {
		// The press can have stopped the list between pages.
		_snap();
	}
}

// Runs after ScrollContainer has handled the release. A drag still pending then
// had speed left, so ScrollContainer keeps scrolling.
void RNScrollControl::_begin_momentum() {
	if (!release_pending) {
		return;
	}
	release_pending = false;
	dragging = false;
	if (settings.paging) {
		// Setting the offset stops ScrollContainer, whose momentum would pass pages.
		set_v_scroll(get_v_scroll());
	}
	momentum = true;
	_emit_scroll("topScrollEndDrag");
	_emit_scroll("topMomentumScrollBegin");
	if (settings.paging && !_snap(drag_direction)) {
		_end_momentum();
	}
}
