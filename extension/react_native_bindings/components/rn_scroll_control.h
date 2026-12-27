#pragma once

#include "../godot_compat.h"

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/scroll_container.hpp>
#include <godot_cpp/classes/tween.hpp>

#include <functional>
#include <memory>
#include <optional>

struct RNScrollSettings {
	bool horizontal = false;
	bool paging = false;
	double snap_interval = 0;
	Vector<double> snap_offsets;
	HorizontalAlignment snap_alignment = HORIZONTAL_ALIGNMENT_LEFT;
	bool maintain_visible_position = false;
	int min_index_for_visible = 0;

	bool snaps() const { return paging || snap_interval > 0 || !snap_offsets.is_empty(); }
};
struct RNScrollCallbacks {
	std::function<void(const StringName &)> event;
	std::function<void(const Size2 &)> content_size_changed;
	std::function<void()> geometry_changed;
	std::function<void()> theme_changed;
	std::function<void()> drag_started;
	std::function<void()> shown;
};
class RNScrollControl;

// React Native draws scroll indicators over the content instead of reserving
// layout space, so this internal child paints them above the ScrollContainer.
class RNScrollIndicators : public Control {
	GDCLASS(RNScrollIndicators, Control);
	RNScrollControl *scroll = nullptr;

protected:
	static void _bind_methods() {}
	void _notification(int p_what);

public:
	explicit RNScrollIndicators(RNScrollControl *p_scroll = nullptr);
	bool horizontal = false;
	bool vertical = false;
	void follow_scroll();
};

class RNScrollControl : public ScrollContainer {
	GDCLASS(RNScrollControl, ScrollContainer);
	Control *content = nullptr;
	RNScrollIndicators *indicators = nullptr;
	RNScrollSettings settings;
	RNScrollCallbacks callbacks;
	Vector4 border;
	Variant published_offset;
	Ref<Tween> scroll_tween;
	Point2 last_offset;
	bool dragging = false;
	bool momentum = false;
	bool release_pending = false;
	// The way along the axis that the finger last scrolled.
	int drag_direction = 0;
	// The way of the wheel step that the list is scrolling for, or 0.
	int wheel_step = 0;
	ObjectID anchor;
	Point2 anchor_position;
	Point2 anchor_offset;
	void _capture_anchor();
	Point2 _position_in_content(const Control *p_row) const;
	double _snap_target(double p_from, int p_direction) const;
	bool _snap(int p_direction = 0);
	void _stop_animation();
	void _end_momentum();
	int _wheel_direction(const Ref<InputEvent> &p_event) const;
	void _scroll_changed(double p_value);
	void _scroll_started();
	void _scroll_ended();
	void _begin_momentum();
	void _shown();
	void _emit_scroll(const StringName &p_event);

protected:
	static void _bind_methods();
	void _notification(int p_what);

public:
	void _gui_input(const Ref<InputEvent> &p_event) override;
	RNScrollControl();
	Control *get_content() const { return content; }
	Rect2 get_padding_box() const { return Rect2(Point2(), get_size()).grow_individual(-border.x, -border.y, -border.z, -border.w); }
	Rect2 usable_viewport() const;
	void set_settings(const RNScrollSettings &p_settings) { settings = p_settings; }
	void set_callbacks(RNScrollCallbacks p_callbacks) { callbacks = std::move(p_callbacks); }
	bool maintains_visible_position() const { return settings.maintain_visible_position; }
	void restore_visible_anchor();
	// The width of each side's border, which the indicators stay inside of.
	void set_border(real_t p_left, real_t p_top, real_t p_right, real_t p_bottom);
	void set_overlay_indicators(bool p_horizontal, bool p_vertical);
	void set_content_extent(const Size2 &p_extent);
	void refresh_content();
	void scroll_to(const Point2 &p_offset, bool p_animated);
	// The controls that received the press being held.
	static constexpr const char *PRESSED_GROUP = "_react_native_pressed_scroll";
	// Ends the drag of that press when p_responder is around this control, or
	// inside it and blocks native responders.
	void yield_to_responder(Object *p_responder, bool p_blocks);
	void prepare_anchor() { _capture_anchor(); }
};
