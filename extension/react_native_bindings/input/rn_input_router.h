#pragma once

#include "../mounting/rn_component_view.h"
#include "../rn_godot.h"

#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>
#include <godot_cpp/classes/input_event_screen_drag.hpp>
#include <godot_cpp/classes/input_event_screen_touch.hpp>
#include <godot_cpp/classes/input_event_with_modifiers.hpp>

#include <functional>
#include <memory>

struct RNTouchTable;

// Translates Godot input on the control Godot picked into React Native touch,
// pointer and key events, sent through the target's upstream event emitter.
// One router serves one root; the contacts it reports live in the
// application's touch table.
class RNComponentViewRegistry;

class RNInputRouter {
public:
	struct Target {
		facebook::react::Tag tag = 0;
		std::shared_ptr<const facebook::react::TouchEventEmitter> emitter;
		ObjectID control;
		ObjectID focus;
		bool owns_activation = false;
		// Whether a view on the path from the target to its root listens to
		// pointer moves, or to the over, out, enter and leave events upstream
		// derives from them.
		bool listens_move = false;
		bool listens_hover = false;

		bool is_valid() const { return emitter != nullptr; }
	};

	// One pointer position: in the root's coordinates, on the screen, and in the
	// viewport of the control that received it.
	struct Position {
		Point2 page;
		Point2 screen;
		Point2 viewport;
	};

private:
	std::shared_ptr<RNTouchTable> table;
	ObjectID root;
	Target hover;
	Target mouse_pressed;
	// The focused view when Enter, Space or ui_accept went down.
	facebook::react::Tag accept_pressed = 0;
	int mouse_buttons = 0;
	// Where this root last saw the mouse, for its hover events.
	Position mouse_position;

	static facebook::react::Point point(const Point2 &p_point);
	static Point2 offset_in(const Target &p_target, const Position &p_position);
	static facebook::react::Touch touch(const Target &p_target, const Position &p_position, int p_identifier, float p_force);
	static facebook::react::PointerEvent pointer(const Target &p_target, const Position &p_position, int p_pointer_id, const char *p_type, int p_button, int p_buttons, float p_pressure, bool p_primary, const InputEventWithModifiers *p_modifiers);
	facebook::react::TouchEvent touch_event(const facebook::react::Touch &p_changed, bool p_ended) const;

	bool _hover(const Target &p_target, const Position &p_position, const InputEventWithModifiers *p_modifiers);
	void _mouse_motion(const Ref<InputEventMouseMotion> &p_motion, const Target &p_target, const Position &p_position);
	Control *_mouse_button(const Ref<InputEventMouseButton> &p_button, const Target &p_target, const Position &p_position);
	Control *_screen_touch(const Ref<InputEventScreenTouch> &p_touch, const Target &p_target, const Position &p_position);
	void _screen_drag(const Ref<InputEventScreenDrag> &p_drag, const Position &p_position);
	void _cancel(const Target &p_target, const Position &p_position, int p_touch, int p_pointer, const char *p_type, bool p_primary);
	// The mouse contact, when this root holds it.
	Target _mouse_active() const;
	void _set_mouse_active(const Target &p_target, const Position &p_position);
	void _cancel_touches(const std::function<bool(const Target &)> &p_matches);

public:
	RNInputRouter(std::shared_ptr<RNTouchTable> p_table, ObjectID p_root) :
			table(std::move(p_table)), root(p_root) {}

	static Target target_for(const RNComponentViewRegistry *p_views, const RNComponentView *p_view, const Point2 &p_local);
	// Pointer move, over, out, enter and leave events sent by every router.
	static uint64_t get_pointer_events_sent();

	// Returns the pressed view's focus control after a primary press.
	Control *route_pointer(const Ref<InputEvent> &p_event, const Target &p_target, const Position &p_position);
	void route_key(const Ref<InputEventKey> &p_key, const Target &p_target);
	// Clicks the focused view, for Enter, Space and a gamepad's ui_accept. Focus
	// can move while the button is down, so both ends must reach the same view.
	void route_accept(bool p_pressed, const Target &p_target);
	void view_destroyed(facebook::react::Tag p_tag);
	bool is_mouse_pressed() const { return mouse_buttons != 0; }
	void cancel_mouse();
	void cancel_all();
};
