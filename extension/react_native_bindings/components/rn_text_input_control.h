#pragma once
#include "../rn_godot.h"

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/line_edit.hpp>

#include <functional>
#include <memory>
#include <optional>

struct RNTextInputConfig {
	Ref<Font> font;
	int font_size = 16;
	Color font_color = Color(1, 1, 1);
	std::optional<Color> selection_color;
	std::optional<Color> cursor_color;
	std::optional<Color> placeholder_color;
	bool editable = true;
	String placeholder;
	bool secure = false;
	LineEdit::VirtualKeyboardType keyboard_type = LineEdit::KEYBOARD_TYPE_DEFAULT;
	bool shows_keyboard = true;
	bool selects_on_focus = false;
	bool context_menu = true;
	String submit_behavior;
	bool multiline = false;
	int max_length = 0;
	bool auto_focus = false;
	bool targetable = true;
	HorizontalAlignment alignment = HORIZONTAL_ALIGNMENT_LEFT;
	// Whether the theme draws the box behind the text.
	bool themed_box = true;
};
class RNTextInputControl : public Control {
	GDCLASS(RNTextInputControl, Control);
	Control *editor = nullptr;
	Control *staged_editor = nullptr;
	RNTextInputConfig config;
	Vector4 insets;
	bool right_to_left = false;
	std::function<void(const StringName &, const Dictionary &)> event_callback;
	std::function<void()> text_callback;
	Dictionary deferred_replacement;
	bool changing = false;
	bool published = false;
	bool auto_focus_pending = false;
	bool pending_native_event = false;
	int event_count = 0;
	uint64_t text_revision = UINT64_MAX;
	uint64_t selection_revision = UINT64_MAX;
	String observed_text;
	Point2i observed_selection;
	Size2 observed_content_size;
	void _observe_text();
	Size2 _get_content_size() const;
	void _refuse_excess();
	void _native_changed();
	void _line_changed(const String &p_text);
	void _selection_changed();
	void _editor_redrawn();
	void _focus_entered();
	void _focus_exited();
	void _submitted(const String &p_text);
	void _editor_input(const Ref<InputEvent> &p_event);
	void _auto_focus();
	Control *_create_editor(bool p_multiline);
	void _configure_editor(Control *p_editor);
	void _apply_box(Control *p_editor);
	void _swap_editor();
	String _submit_behavior() const;
	void _emit(const StringName &p_event, Dictionary p_payload = Dictionary());
	void _set_text(const String &p_text);
	void _set_selection(int p_start, int p_end);

protected:
	static void _bind_methods() {}
	void _notification(int p_what);

public:
	RNTextInputControl();
	Control *get_editor() const { return editor; }
	String get_text() const;
	Point2i get_selection() const;
	bool is_composing() const;
	void set_event_callback(std::function<void(const StringName &, const Dictionary &)> p_event) { event_callback = std::move(p_event); }
	// Called for every new text, also those that JavaScript sets.
	void set_text_callback(std::function<void()> p_changed) { text_callback = std::move(p_changed); }
	void configure(const RNTextInputConfig &p_config);
	// The editor fills this control, so it mirrors in place.
	void set_right_to_left(bool p_rtl);
	// Left, top, right and bottom distances from the edges to the text.
	void set_insets(const Vector4 &p_insets);
	void reconcile(int p_ack, const Variant &p_text, int p_start, int p_end);
	void focus();
	void blur();
};
