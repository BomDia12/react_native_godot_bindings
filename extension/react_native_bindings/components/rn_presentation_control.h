#pragma once

#include "../godot_compat.h"

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/panel.hpp>
#include <godot_cpp/classes/window.hpp>

#include <functional>
#include <memory>

class RNModalControl;
// What a modal shows, over everything else in its window. It can lie in another
// viewport than the modal, so it also reads the window's input for it.
class RNModalOverlay : public Panel {
	GDCLASS(RNModalOverlay, Panel);

protected:
	static void _bind_methods() {}
	void _notification(int p_what);

public:
	RNModalControl *modal = nullptr;
	void _input(const Ref<InputEvent> &p_event) override;
};
struct RNModalDomain {
	Vector<ObjectID> stack;
	ObjectID saved_focus;
	ObjectID container;
};
struct RNPresentationCallbacks {
	std::function<void()> show;
	std::function<void()> dismiss;
	std::function<void()> request_close;
	std::function<void()> geometry_changed;
	std::function<void(const Size2 &)> resized;
};
class RNModalControl : public Control {
	GDCLASS(RNModalControl, Control);
	RNModalOverlay *overlay = nullptr;
	ObjectID overlay_id;
	RNPresentationCallbacks callbacks;
	std::shared_ptr<RNModalDomain> domain;
	ObjectID last_focus;
	// The viewport that shows the overlay.
	ObjectID viewport_id;
	bool presented = false;
	bool requested_visible = false;
	Color requested_backdrop;
	// Every presented modal, the last one shown at the end.
	static Vector<ObjectID> open_modals;
	static bool in_open_modal(Control *p_control);
	void _apply_request();
	void _remove_presentation();
	void _overlay_resized();

protected:
	static void _bind_methods() {}
	void _notification(int p_what);

public:
	RNModalControl();
	~RNModalControl();
	RNModalOverlay *get_overlay() const { return overlay; }
	bool is_top() const;
	void set_callbacks(RNPresentationCallbacks p_callbacks) { callbacks = std::move(p_callbacks); }
	void present(bool p_visible, const Color &p_backdrop);
	// Presents over the root's or window's viewport once the modal is in the tree.
	void request_presentation(bool p_visible, const Color &p_backdrop);
	Size2 get_presentation_size() const;
	void request_close();
	// Closes the modal if the event is a back press for it.
	void take_back_press(const Ref<InputEvent> &p_event);
	// The one that a back press closes when focus names none, of every root or of
	// those in one viewport. A modal in a hidden root doesn't count.
	static RNModalControl *last_shown(const Viewport *p_viewport = nullptr);
	void dismiss() { _remove_presentation(); }
};
class RNWindowContent : public Control {
	GDCLASS(RNWindowContent, Control);

protected:
	static void _bind_methods() {}

public:
	RNWindowContent();
	void _input(const Ref<InputEvent> &p_event) override;
};
class RNWindowControl : public Control {
	GDCLASS(RNWindowControl, Control);
	Window *window = nullptr;
	RNWindowContent *content = nullptr;
	RNPresentationCallbacks callbacks;
	Size2 declared_size;
	bool publishing = false;
	void _close_requested();
	void _resized();

protected:
	static void _bind_methods() {}
	void _notification(int p_what);

public:
	RNWindowControl();
	Control *get_content() const { return content; }
	Size2 resolve_size(const Size2 &p_declared) const;
	void set_callbacks(RNPresentationCallbacks p_callbacks) { callbacks = std::move(p_callbacks); }
	void present(const String &p_title, const Size2 &p_size, const Size2 &p_declared_size, bool p_visible);
};
