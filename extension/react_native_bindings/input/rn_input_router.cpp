#include "rn_input_router.h"

#include "../godot_compat.h"
#include "../mounting/rn_component_view_registry.h"
#include "rn_touch_table.h"

#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/time.hpp>
#include <react/renderer/components/view/HostPlatformViewEventEmitter.h>

#include <atomic>

using namespace facebook::react;

namespace {

constexpr int MOUSE_POINTER_ID = 1;
constexpr int MOUSE_TOUCH_ID = 0;

int mouse_button(MouseButton p_button) {
	switch (p_button) {
		case MOUSE_BUTTON_LEFT:
			return 0;
		case MOUSE_BUTTON_MIDDLE:
			return 1;
		case MOUSE_BUTTON_RIGHT:
			return 2;
		default:
			return -1;
	}
}

int mouse_button_mask(MouseButton p_button) {
	switch (p_button) {
		case MOUSE_BUTTON_LEFT:
			return 1;
		case MOUSE_BUTTON_RIGHT:
			return 2;
		case MOUSE_BUTTON_MIDDLE:
			return 4;
		default:
			return 0;
	}
}

struct KeyNames {
	Key key;
	const char *name;
	const char *code;
};

const KeyNames *special_key_names(Key p_key) {
	static constexpr KeyNames keys[] = {
		{ KEY_ENTER, "Enter", "Enter" },
		{ KEY_KP_ENTER, "Enter", "Enter" },
		{ KEY_SPACE, " ", "Space" },
		{ KEY_ESCAPE, "Escape", "Escape" },
		{ KEY_TAB, "Tab", "Tab" },
		{ KEY_BACKSPACE, "Backspace", "Backspace" },
		{ KEY_DELETE, "Delete", "Delete" },
		{ KEY_LEFT, "ArrowLeft", "ArrowLeft" },
		{ KEY_RIGHT, "ArrowRight", "ArrowRight" },
		{ KEY_UP, "ArrowUp", "ArrowUp" },
		{ KEY_DOWN, "ArrowDown", "ArrowDown" },
		{ KEY_HOME, "Home", "Home" },
		{ KEY_END, "End", "End" },
		{ KEY_PAGEUP, "PageUp", "PageUp" },
		{ KEY_PAGEDOWN, "PageDown", "PageDown" },
	};
	for (const KeyNames &entry : keys) {
		if (entry.key == p_key) {
			return &entry;
		}
	}
	return nullptr;
}

std::string key_name(const Ref<InputEventKey> &p_key) {
	if (const KeyNames *names = special_key_names(p_key->get_keycode())) {
		return names->name;
	}
	if (p_key->get_unicode() != 0) {
		return String::chr(p_key->get_unicode()).utf8().get_data();
	}
	const String value = OS::get_singleton()->get_keycode_string(p_key->get_keycode());
	return value.is_empty() ? "Unidentified" : value.utf8().get_data();
}

std::string code_name(const Ref<InputEventKey> &p_key) {
	const Key physical = p_key->get_physical_keycode() == KEY_NONE ? p_key->get_keycode() : p_key->get_physical_keycode();
	const int code = int(physical);
	if (code >= int(KEY_A) && code <= int(KEY_Z)) {
		return std::string("Key") + char(code);
	}
	if (code >= int(KEY_0) && code <= int(KEY_9)) {
		return std::string("Digit") + char(code);
	}
	if (const KeyNames *names = special_key_names(physical)) {
		return names->code;
	}
	const String value = OS::get_singleton()->get_keycode_string(physical);
	return value.is_empty() ? "Unidentified" : value.utf8().get_data();
}

std::shared_ptr<const HostPlatformViewEventEmitter> view_emitter(const RNInputRouter::Target &p_target) {
	return std::dynamic_pointer_cast<const HostPlatformViewEventEmitter>(p_target.emitter);
}

std::atomic<uint64_t> pointer_events_sent = 0;

void count_pointer_event() {
	pointer_events_sent.fetch_add(1, std::memory_order_relaxed);
}

} // namespace

uint64_t RNInputRouter::get_pointer_events_sent() {
	return pointer_events_sent.load(std::memory_order_relaxed);
}

RNInputRouter::Target RNInputRouter::target_for(const RNComponentViewRegistry *p_views, const RNComponentView *p_view, const Point2 &p_local) {
	if (!p_view) {
		return Target();
	}
	const RNTouchTarget touch_target = p_view->touch_target_at(p_local);
	Control *focus = p_view->get_focus_control();
	Target target{ touch_target.tag, touch_target.emitter, ObjectID(p_view->get_control()->get_instance_id()), focus ? ObjectID(focus->get_instance_id()) : ObjectID(), p_view->owns_activation() };
	using Offset = ViewEvents::Offset;
	for (Node *node = p_view->get_control(); node; node = node->get_parent()) {
		const RNComponentView *view = node->has_meta(RNComponentView::TAG_META) && p_views ? p_views->find(int(node->get_meta(RNComponentView::TAG_META))) : nullptr;
		if (!view || view->get_control() != node) {
			continue;
		}
		target.listens_move = target.listens_move || view->listens_to(Offset::PointerMove) || view->listens_to(Offset::PointerMoveCapture);
		target.listens_hover = target.listens_hover || view->listens_to(Offset::PointerOver) || view->listens_to(Offset::PointerOverCapture) || view->listens_to(Offset::PointerOut) ||
				view->listens_to(Offset::PointerOutCapture) || view->listens_to(Offset::PointerEnter) || view->listens_to(Offset::PointerEnterCapture) ||
				view->listens_to(Offset::PointerLeave) || view->listens_to(Offset::PointerLeaveCapture);
		if (p_views->is_root(view->get_tag())) {
			break;
		}
	}
	return target;
}

Point RNInputRouter::point(const Point2 &p_point) {
	return { .x = p_point.x, .y = p_point.y };
}

Point2 RNInputRouter::offset_in(const Target &p_target, const Position &p_position) {
	Control *control = Object::cast_to<Control>(ObjectDB::get_instance(p_target.control));
	return control ? control->get_global_transform_with_canvas().affine_inverse().xform(p_position.viewport) : p_position.page;
}

Touch RNInputRouter::touch(const Target &p_target, const Position &p_position, int p_identifier, float p_force) {
	Touch result;
	result.pagePoint = point(p_position.page);
	result.offsetPoint = point(offset_in(p_target, p_position));
	result.screenPoint = point(p_position.screen);
	result.identifier = p_identifier;
	result.target = p_target.tag;
	result.force = p_force;
	result.timestamp = Float(Time::get_singleton()->get_ticks_msec());
	result.timeStamp = HighResTimeStamp::now();
	return result;
}

PointerEvent RNInputRouter::pointer(const Target &p_target, const Position &p_position, int p_pointer_id, const char *p_type, int p_button, int p_buttons, float p_pressure, bool p_primary, const InputEventWithModifiers *p_modifiers) {
	PointerEvent result{};
	result.pointerId = p_pointer_id;
	result.pressure = p_pressure;
	result.pointerType = p_type;
	result.clientPoint = point(p_position.page);
	result.screenPoint = point(p_position.screen);
	result.offsetPoint = point(offset_in(p_target, p_position));
	result.width = 1;
	result.height = 1;
	result.buttons = p_buttons;
	result.button = p_button;
	result.isPrimary = p_primary;
	result.ctrlKey = p_modifiers && p_modifiers->is_ctrl_pressed();
	result.shiftKey = p_modifiers && p_modifiers->is_shift_pressed();
	result.altKey = p_modifiers && p_modifiers->is_alt_pressed();
	result.metaKey = p_modifiers && p_modifiers->is_meta_pressed();
	result.timeStamp = HighResTimeStamp::now();
	return result;
}

TouchEvent RNInputRouter::touch_event(const Touch &p_changed, bool p_ended) const {
	TouchEvent event;
	event.changedTouches.insert(p_changed);
	const auto add = [&event, &p_changed](const Touch &p_current) {
		event.touches.insert(p_current);
		if (p_current.target == p_changed.target) {
			event.targetTouches.insert(p_current);
		}
	};
	for (const KeyValue<int, RNTouchTable::Contact> &entry : table->touches) {
		add(touch(entry.value.target, entry.value.position, entry.key, entry.value.pressure));
	}
	if (table->mouse.target.is_valid()) {
		add(touch(table->mouse.target, table->mouse.position, MOUSE_TOUCH_ID, 0.5f));
	}
	if (p_ended) {
		event.touches.erase(p_changed);
		event.targetTouches.erase(p_changed);
	} else {
		event.touches.insert(p_changed);
		event.targetTouches.insert(p_changed);
	}
	return event;
}

// Upstream's PointerEventsProcessor derives over, out, enter and leave from the
// pointer moves it receives, and reads a leave as the pointer leaving React's
// views. A move is worth sending only where the path listens to some of those
// events, or where the pointer just left such a path, so the leave can follow.
// Returns whether this motion leaves such a path.
bool RNInputRouter::_hover(const Target &p_target, const Position &p_position, const InputEventWithModifiers *p_modifiers) {
	const bool moved = p_target.tag != hover.tag || p_target.emitter != hover.emitter;
	const bool left = moved && hover.is_valid() && hover.listens_hover;
	if (left && !p_target.is_valid()) {
		hover.emitter->onPointerLeave(pointer(hover, p_position, MOUSE_POINTER_ID, "mouse", -1, mouse_buttons, 0, true, p_modifiers));
		count_pointer_event();
	}
	hover = p_target;
	return left && p_target.is_valid();
}

void RNInputRouter::_mouse_motion(const Ref<InputEventMouseMotion> &p_motion, const Target &p_target, const Position &p_position) {
	mouse_position = p_position;
	const bool left_hover = _hover(p_target, p_position, p_motion.ptr());
	const Target active = _mouse_active();
	const Target &target = active.is_valid() ? active : p_target;
	if (!target.is_valid()) {
		return;
	}
	if (target.listens_move || target.listens_hover || left_hover) {
		target.emitter->onPointerMove(pointer(target, p_position, MOUSE_POINTER_ID, "mouse", -1, mouse_buttons, mouse_buttons ? 0.5f : 0, true, p_motion.ptr()));
		count_pointer_event();
	}
	if (active.is_valid()) {
		table->mouse.position = p_position;
		if (!active.owns_activation) {
			active.emitter->onTouchMove(touch_event(touch(active, p_position, MOUSE_TOUCH_ID, 0.5f), false));
		}
	}
}

RNInputRouter::Target RNInputRouter::_mouse_active() const {
	return table->mouse.root == root ? table->mouse.target : Target();
}

void RNInputRouter::_set_mouse_active(const Target &p_target, const Position &p_position) {
	table->mouse = { p_target, p_position, 0.5f, p_target.is_valid() ? root : ObjectID() };
}

Control *RNInputRouter::_mouse_button(const Ref<InputEventMouseButton> &p_button, const Target &p_target, const Position &p_position) {
	const int button = mouse_button(p_button->get_button_index());
	const int mask = mouse_button_mask(p_button->get_button_index());
	if (button < 0) {
		return nullptr;
	}
	mouse_position = p_position;
	if (p_button->is_pressed()) {
		mouse_buttons |= mask;
	} else {
		mouse_buttons &= ~mask;
	}
	if (mouse_buttons == 0) {
		mouse_pressed = Target();
	}
	const bool primary_release = button == 0 && !p_button->is_pressed();
	const Target active = _mouse_active();
	const Target target = primary_release && active.is_valid() ? active : p_target;
	if (!target.is_valid()) {
		if (primary_release && active.is_valid()) {
			_set_mouse_active(Target(), p_position);
		}
		return nullptr;
	}

	if (p_button->is_pressed()) {
		mouse_pressed = target;
		const PointerEvent event = pointer(target, p_position, MOUSE_POINTER_ID, "mouse", button, mouse_buttons, 0.5f, true, p_button.ptr());
		target.emitter->onPointerDown(event);
		if (button == 1 || button == 2) {
			if (auto emitter = view_emitter(target)) {
				if (button == 1) {
					emitter->onMiddleClick(event);
				} else {
					emitter->onRightClick(event);
				}
			}
			return nullptr;
		}
		_set_mouse_active(target, p_position);
		if (target.owns_activation) {
			return nullptr;
		}
		target.emitter->onTouchStart(touch_event(touch(target, p_position, MOUSE_TOUCH_ID, 0.5f), false));
		return Object::cast_to<Control>(ObjectDB::get_instance(target.focus));
	}

	const PointerEvent event = pointer(target, p_position, MOUSE_POINTER_ID, "mouse", button, mouse_buttons, 0, true, p_button.ptr());
	if (button != 0) {
		target.emitter->onPointerUp(event);
		return nullptr;
	}
	if (active.is_valid()) {
		_set_mouse_active(Target(), p_position);
	}
	if (p_button->is_canceled()) {
		if (!target.owns_activation) {
			target.emitter->onTouchCancel(touch_event(touch(target, p_position, MOUSE_TOUCH_ID, 0), true));
		}
		target.emitter->onPointerCancel(event);
		return nullptr;
	}
	if (!target.owns_activation) {
		target.emitter->onTouchEnd(touch_event(touch(target, p_position, MOUSE_TOUCH_ID, 0), true));
	}
	target.emitter->onPointerUp(event);
	if (!target.owns_activation && p_target.tag == target.tag) {
		PointerEvent click = event;
		click.isPrimary = false;
		target.emitter->onClick(click);
	}
	return nullptr;
}

Control *RNInputRouter::_screen_touch(const Ref<InputEventScreenTouch> &p_touch, const Target &p_target, const Position &p_position) {
	const int index = p_touch->get_index();
	if (p_touch->is_pressed()) {
		if (!p_target.is_valid()) {
			return nullptr;
		}
		if (table->touches.is_empty()) {
			table->primary_touch = index;
		}
		table->touches[index] = { p_target, p_position, 0.5f, root };
		p_target.emitter->onPointerDown(pointer(p_target, p_position, index, "touch", 0, 1, 0.5f, index == table->primary_touch, nullptr));
		if (p_target.owns_activation) {
			return nullptr;
		}
		p_target.emitter->onTouchStart(touch_event(touch(p_target, p_position, index, 0.5f), false));
		return Object::cast_to<Control>(ObjectDB::get_instance(p_target.focus));
	}

	const RNTouchTable::Contact *contact = table->touches.getptr(index);
	if (!contact || contact->root != root) {
		return nullptr;
	}
	const Target target = contact->target;
	const bool primary = index == table->primary_touch;
	table->touches.erase(index);
	if (primary) {
		table->primary_touch = -1;
	}
	const PointerEvent event = pointer(target, p_position, index, "touch", 0, 0, 0, primary, nullptr);
	const Touch ended = touch(target, p_position, index, 0);
	if (p_touch->is_canceled()) {
		if (!target.owns_activation) {
			target.emitter->onTouchCancel(touch_event(ended, true));
		}
		target.emitter->onPointerCancel(event);
	} else {
		if (!target.owns_activation) {
			target.emitter->onTouchEnd(touch_event(ended, true));
		}
		target.emitter->onPointerUp(event);
		if (primary && !target.owns_activation && p_target.tag == target.tag) {
			PointerEvent click = event;
			click.isPrimary = false;
			target.emitter->onClick(click);
		}
	}
	return nullptr;
}

void RNInputRouter::_screen_drag(const Ref<InputEventScreenDrag> &p_drag, const Position &p_position) {
	RNTouchTable::Contact *contact = table->touches.getptr(p_drag->get_index());
	if (!contact || contact->root != root) {
		return;
	}
	contact->position = p_position;
	contact->pressure = p_drag->get_pressure() > 0 ? p_drag->get_pressure() : 0.5f;
	const Target &target = contact->target;
	const int index = p_drag->get_index();
	if (target.listens_move) {
		target.emitter->onPointerMove(pointer(target, p_position, index, "touch", -1, 1, contact->pressure, index == table->primary_touch, nullptr));
		count_pointer_event();
	}
	if (!target.owns_activation) {
		target.emitter->onTouchMove(touch_event(touch(target, p_position, index, contact->pressure), false));
	}
}

Control *RNInputRouter::route_pointer(const Ref<InputEvent> &p_event, const Target &p_target, const Position &p_position) {
	// Godot also sends each touch as a mouse, for its own controls, or a mouse as
	// a touch. React hears of the press once.
	if (p_event->get_device() == InputEvent::DEVICE_ID_EMULATION) {
		return nullptr;
	}
	if (Ref<InputEventMouseMotion> motion = p_event; motion.is_valid()) {
		_mouse_motion(motion, p_target, p_position);
	} else if (Ref<InputEventMouseButton> button = p_event; button.is_valid()) {
		return _mouse_button(button, p_target, p_position);
	} else if (Ref<InputEventScreenTouch> screen_touch = p_event; screen_touch.is_valid()) {
		return _screen_touch(screen_touch, p_target, p_position);
	} else if (Ref<InputEventScreenDrag> drag = p_event; drag.is_valid()) {
		_screen_drag(drag, p_position);
	}
	return nullptr;
}

void RNInputRouter::route_key(const Ref<InputEventKey> &p_key, const Target &p_target) {
	const Key key = p_key->get_keycode();
	if (!p_key->is_echo() && (key == KEY_ENTER || key == KEY_KP_ENTER || key == KEY_SPACE)) {
		route_accept(p_key->is_pressed(), p_target);
	}
	auto emitter = view_emitter(p_target);
	if (!emitter) {
		return;
	}
	const GodotKeyEvent event{
		.key = key_name(p_key),
		.code = code_name(p_key),
		.altKey = p_key->is_alt_pressed(),
		.ctrlKey = p_key->is_ctrl_pressed(),
		.metaKey = p_key->is_meta_pressed(),
		.shiftKey = p_key->is_shift_pressed(),
		.repeat = p_key->is_echo(),
	};
	if (p_key->is_pressed()) {
		emitter->onKeyDown(event);
		return;
	}
	emitter->onKeyUp(event);
}

void RNInputRouter::route_accept(bool p_pressed, const Target &p_target) {
	if (p_pressed) {
		accept_pressed = p_target.tag;
		return;
	}
	auto emitter = view_emitter(p_target);
	if (emitter && !p_target.owns_activation && accept_pressed == p_target.tag) {
		emitter->onKeyboardClick();
	}
	accept_pressed = 0;
}

void RNInputRouter::_cancel(const Target &p_target, const Position &p_position, int p_touch, int p_pointer, const char *p_type, bool p_primary) {
	if (!p_target.owns_activation) {
		p_target.emitter->onTouchCancel(touch_event(touch(p_target, p_position, p_touch, 0), true));
	}
	p_target.emitter->onPointerCancel(pointer(p_target, p_position, p_pointer, p_type, 0, 0, 0, p_primary, nullptr));
}

void RNInputRouter::_cancel_touches(const std::function<bool(const Target &)> &p_matches) {
	::Vector<int> ended;
	for (const KeyValue<int, RNTouchTable::Contact> &entry : table->touches) {
		if (entry.value.root == root && p_matches(entry.value.target)) {
			ended.push_back(entry.key);
		}
	}
	for (int index : ended) {
		const RNTouchTable::Contact contact = table->touches[index];
		const bool primary = index == table->primary_touch;
		table->touches.erase(index);
		if (primary) {
			table->primary_touch = -1;
		}
		_cancel(contact.target, contact.position, index, index, "touch", primary);
	}
}

void RNInputRouter::view_destroyed(Tag p_tag) {
	if (hover.tag == p_tag) {
		hover = Target();
	}
	if (mouse_pressed.tag == p_tag) {
		mouse_pressed = Target();
	}
	if (const Target active = _mouse_active(); active.tag == p_tag) {
		const Position position = table->mouse.position;
		_set_mouse_active(Target(), position);
		mouse_buttons = 0;
		_cancel(active, position, MOUSE_TOUCH_ID, MOUSE_POINTER_ID, "mouse", true);
	}
	_cancel_touches([p_tag](const Target &p_target) { return p_target.tag == p_tag; });
}

// Something outside React took the mouse mid-press, such as a popup menu the
// press opened, so the release will never come back here.
void RNInputRouter::cancel_mouse() {
	const Target active = _mouse_active();
	const Target pressed = mouse_pressed;
	mouse_pressed = Target();
	mouse_buttons = 0;
	if (active.is_valid()) {
		const Position position = table->mouse.position;
		_set_mouse_active(Target(), position);
		_cancel(active, position, MOUSE_TOUCH_ID, MOUSE_POINTER_ID, "mouse", true);
	} else if (pressed.is_valid()) {
		pressed.emitter->onPointerCancel(pointer(pressed, mouse_position, MOUSE_POINTER_ID, "mouse", 0, 0, 0, true, nullptr));
	}
}

void RNInputRouter::cancel_all() {
	_hover(Target(), mouse_position, nullptr);
	cancel_mouse();
	_cancel_touches([](const Target &) { return true; });
}
