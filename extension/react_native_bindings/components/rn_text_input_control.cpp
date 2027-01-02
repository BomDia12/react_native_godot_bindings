#include "rn_text_input_control.h"

#include "../godot_compat.h"
#include "rn_accessibility.h"
#include "rn_exact_rect.h"
#include "rn_font.h"

#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/style_box_empty.hpp>
#include <godot_cpp/classes/text_edit.hpp>

namespace {
int utf16_offset(const String &p_text, int p_native) {
	int count = 0;
	for (int i = 0; i < MIN(p_native, p_text.length()); ++i) {
		count += p_text[i] > 0xffff ? 2 : 1;
	}
	return count;
}
int native_offset(const String &p_text, int p_utf16) {
	int units = 0;
	int index = 0;
	while (index < p_text.length() && units < p_utf16) {
		int next = units + (p_text[index] > 0xffff ? 2 : 1);
		if (next > p_utf16) {
			break;
		}
		units = next;
		++index;
	}
	return index;
}
Point2i line_column(const String &p_text, int p_index) {
	Point2i result;
	for (int i = 0; i < MIN(p_index, p_text.length()); ++i) {
		if (p_text[i] == '\n') {
			++result.y;
			result.x = 0;
		} else {
			++result.x;
		}
	}
	return result;
}
int flat_offset(TextEdit *p_editor, int p_line, int p_column) {
	int index = p_column;
	for (int i = 0; i < p_line; ++i) {
		index += p_editor->get_line(i).length() + 1;
	}
	return index;
}
String key_press_name(const Ref<InputEventKey> &p_key, bool p_types_tab) {
	switch (p_key->get_keycode()) {
		case KEY_BACKSPACE:
			return "Backspace";
		case KEY_ENTER:
		case KEY_KP_ENTER:
			return "Enter";
		case KEY_TAB:
			// Godot moves the focus with it, except where a TextEdit types it.
			return p_types_tab && p_key->is_action("ui_text_indent", true) ? "Tab" : String();
		default:
			// The keys that Godot's editors type a character for.
			return p_key->get_unicode() >= 32 && !p_key->is_ctrl_pressed() && !p_key->is_alt_pressed() && !p_key->is_meta_pressed() ? String::chr(p_key->get_unicode()) : String();
	}
}
} //namespace
RNTextInputControl::RNTextInputControl() {
	set_mouse_filter(MOUSE_FILTER_PASS);
	editor = _create_editor(false);
	add_child(editor);
}
Control *RNTextInputControl::_create_editor(bool p_multiline) {
	Control *result;
	if (p_multiline) {
		auto *edit = memnew(TextEdit);
		edit->set_line_wrapping_mode(TextEdit::LINE_WRAPPING_BOUNDARY);
		edit->connect("text_changed", callable_mp(this, &RNTextInputControl::_native_changed));
		edit->connect("caret_changed", callable_mp(this, &RNTextInputControl::_selection_changed));
		result = edit;
	} else {
		auto *line = memnew(LineEdit);
		line->connect("text_changed", callable_mp(this, &RNTextInputControl::_line_changed));
		line->connect("text_submitted", callable_mp(this, &RNTextInputControl::_submitted));
		result = line;
	}
	// Anchored, because Godot reports no resize to a control outside the tree,
	// where the wrapper takes its first layout.
	result->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
	rn_fill_exactly(result, this);
	result->connect("focus_entered", callable_mp(this, &RNTextInputControl::_focus_entered));
	result->connect("focus_exited", callable_mp(this, &RNTextInputControl::_focus_exited));
	// LineEdit has no signal for its caret, selection or composition, but redraws when they change.
	result->connect("draw", callable_mp(this, &RNTextInputControl::_editor_redrawn), CONNECT_DEFERRED);
	result->connect("gui_input", callable_mp(this, &RNTextInputControl::_editor_input));
	return result;
}
String RNTextInputControl::get_text() const {
	if (auto *line = Object::cast_to<LineEdit>(editor)) {
		return line->get_text();
	}
	return Object::cast_to<TextEdit>(editor)->get_text();
}
Point2i RNTextInputControl::get_selection() const {
	const String text = get_text();
	int start;
	int end;
	if (auto *line = Object::cast_to<LineEdit>(editor)) {
		start = line->has_selection() ? line->get_selection_from_column() : line->get_caret_column();
		end = line->has_selection() ? line->get_selection_to_column() : start;
	} else {
		auto *edit = Object::cast_to<TextEdit>(editor);
		start = flat_offset(edit, edit->has_selection() ? edit->get_selection_from_line() : edit->get_caret_line(), edit->has_selection() ? edit->get_selection_from_column() : edit->get_caret_column());
		end = edit->has_selection() ? flat_offset(edit, edit->get_selection_to_line(), edit->get_selection_to_column()) : start;
	}
	return Point2i(utf16_offset(text, start), utf16_offset(text, end));
}
bool RNTextInputControl::is_composing() const {
	if (auto *line = Object::cast_to<LineEdit>(editor)) {
		return line->has_ime_text();
	}
	return Object::cast_to<TextEdit>(editor)->has_ime_text();
}
void RNTextInputControl::_observe_text() {
	observed_text = get_text();
	if (text_callback) {
		text_callback();
	}
}
void RNTextInputControl::_set_text(const String &p_text) {
	if (p_text == get_text()) {
		return;
	}
	const String previous = get_text();
	const int after_caret = utf16_offset(previous, previous.length()) - get_selection().y;
	rn_keep_color_glyphs(config.font, p_text);
	if (auto *line = Object::cast_to<LineEdit>(editor)) {
		line->set_text(p_text);
	} else {
		Object::cast_to<TextEdit>(editor)->set_text(p_text);
	}
	_observe_text();
	if (editor->has_focus()) {
		// Godot moves the caret to the start. As on iOS, it keeps its distance
		// from the end, and JavaScript hears about the selection it leaves.
		const Point2i observed = observed_selection;
		const int caret = MAX(0, utf16_offset(observed_text, observed_text.length()) - after_caret);
		_set_selection(caret, caret);
		observed_selection = observed;
	}
}
void RNTextInputControl::_set_selection(int p_start, int p_end) {
	if (p_start < 0 || p_end < 0) {
		return;
	}
	const String text = get_text();
	int start = native_offset(text, MIN(p_start, p_end));
	int end = native_offset(text, MAX(p_start, p_end));
	if (auto *line = Object::cast_to<LineEdit>(editor)) {
		line->set_caret_column(end);
		if (start == end) {
			line->deselect();
		} else {
			line->select(start, end);
		}
	} else {
		auto *edit = Object::cast_to<TextEdit>(editor);
		Point2i from = line_column(text, start);
		Point2i to = line_column(text, end);
		edit->set_caret_line(to.y);
		edit->set_caret_column(to.x);
		if (start == end) {
			edit->deselect();
		} else {
			edit->select(from.y, from.x, to.y, to.x);
		}
	}
	observed_selection = get_selection();
}
void RNTextInputControl::reconcile(int p_ack, const Variant &p_text, int p_start, int p_end) {
	if (!is_composing() && get_text() != observed_text) {
		_native_changed();
	}
	if (p_ack != event_count) {
		return;
	}
	if (is_composing()) {
		deferred_replacement["ack"] = p_ack;
		deferred_replacement["text"] = p_text;
		deferred_replacement["start"] = p_start;
		deferred_replacement["end"] = p_end;
		return;
	}
	deferred_replacement.clear();
	changing = true;
	if (p_text.get_type() == Variant::STRING) {
		_set_text(p_text);
	}
	_set_selection(p_start, p_end);
	changing = false;
}
String RNTextInputControl::_submit_behavior() const {
	if (!config.submit_behavior.is_empty()) {
		return config.submit_behavior;
	}
	return config.multiline ? "newline" : "blurAndSubmit";
}
void RNTextInputControl::set_right_to_left(bool p_rtl) {
	right_to_left = p_rtl;
	editor->set_layout_direction(right_to_left ? LAYOUT_DIRECTION_RTL : LAYOUT_DIRECTION_LTR);
}

void RNTextInputControl::_configure_editor(Control *p_editor) {
	p_editor->set_layout_direction(right_to_left ? LAYOUT_DIRECTION_RTL : LAYOUT_DIRECTION_LTR);
	p_editor->set_mouse_filter(get_mouse_filter() == MOUSE_FILTER_IGNORE ? MOUSE_FILTER_IGNORE : MOUSE_FILTER_STOP);
	if (config.font.is_valid()) {
		rn_keep_color_glyphs(config.font, get_text() + config.placeholder);
		p_editor->add_theme_font_override("font", config.font);
	} else {
		p_editor->remove_theme_font_override("font");
	}
	p_editor->add_theme_font_size_override("font_size", config.font_size);
	// LineEdit and TextEdit name the color of text that can't be edited apart.
	const std::pair<const char *, std::optional<Color>> colors[] = { { "font_color", config.font_color }, { "font_uneditable_color", config.font_color }, { "font_readonly_color", config.font_color }, { "selection_color", config.selection_color }, { "caret_color", config.cursor_color }, { "font_placeholder_color", config.placeholder_color } };
	for (const auto &[name, color] : colors) {
		if (color) {
			p_editor->add_theme_color_override(name, *color);
		} else {
			p_editor->remove_theme_color_override(name);
		}
	}
	if (auto *line = Object::cast_to<LineEdit>(p_editor)) {
		line->set_editable(config.editable);
		line->set_placeholder(config.placeholder);
		line->set_secret(config.secure);
		line->set_virtual_keyboard_type(config.keyboard_type);
		line->set_virtual_keyboard_enabled(config.shows_keyboard);
		line->set_select_all_on_focus(config.selects_on_focus);
		line->set_context_menu_enabled(config.context_menu);
		line->set_horizontal_alignment(config.alignment);
		line->set_keep_editing_on_text_submit(_submit_behavior() == "submit");
	} else {
		auto *edit = Object::cast_to<TextEdit>(p_editor);
		edit->set_editable(config.editable);
		edit->set_placeholder(config.placeholder);
		edit->set_virtual_keyboard_enabled(config.shows_keyboard);
		edit->set_context_menu_enabled(config.context_menu);
	}
	_apply_box(p_editor);
}

// The editor lays its text out inside the margins of its own StyleBox, so the
// padding goes there.
void RNTextInputControl::_apply_box(Control *p_editor) {
	const real_t margins[4] = { insets.x, insets.y, insets.z, insets.w };
	for (const char *name : { "normal", "read_only" }) {
		const Ref<StyleBox> themed = get_theme_stylebox(name, p_editor->get_class());
		Ref<StyleBox> box = config.themed_box ? Ref<StyleBox>(themed->duplicate()) : Ref<StyleBox>(memnew(StyleBoxEmpty));
		for (int side = 0; side < 4; ++side) {
			box->set_content_margin(Side(side), margins[side]);
		}
		p_editor->add_theme_stylebox_override(name, box);
	}
	if (config.themed_box) {
		p_editor->remove_theme_stylebox_override("focus");
	} else {
		p_editor->add_theme_stylebox_override("focus", memnew(StyleBoxEmpty));
	}
}

void RNTextInputControl::set_insets(const Vector4 &p_insets) {
	if (insets != p_insets) {
		insets = p_insets;
		_apply_box(editor);
	}
}
void RNTextInputControl::_swap_editor() {
	const bool was_focused = editor->has_focus();
	const String text = get_text();
	const Point2i selection = get_selection();
	changing = true;
	if (auto *line = Object::cast_to<LineEdit>(editor)) {
		line->cancel_ime();
	} else {
		Object::cast_to<TextEdit>(editor)->cancel_ime();
	}
	memdelete(editor);
	editor = staged_editor;
	staged_editor = nullptr;
	editor->show();
	deferred_replacement.clear();
	_set_text(text);
	_set_selection(selection.x, selection.y);
	changing = false;
	if (auto *edit = Object::cast_to<TextEdit>(editor)) {
		edit->clear_undo_history();
	}
	if (was_focused) {
		focus();
	}
}
void RNTextInputControl::configure(const RNTextInputConfig &p_config) {
	changing = true;
	config = p_config;
	set_mouse_filter(config.targetable ? MOUSE_FILTER_PASS : MOUSE_FILTER_IGNORE);
	if (config.multiline != (Object::cast_to<TextEdit>(editor) != nullptr)) {
		staged_editor = _create_editor(config.multiline);
		add_child(staged_editor);
		changing = false;
		_swap_editor();
		changing = true;
	}
	_configure_editor(editor);
	changing = false;
	if (!published) {
		published = true;
		auto_focus_pending = config.auto_focus;
		if (is_inside_tree()) {
			_auto_focus();
		}
	}
}
// The first configuration usually happens before mounting adds the input to
// the tree, so autofocus waits for it.
void RNTextInputControl::_auto_focus() {
	if (auto_focus_pending && is_visible_in_tree()) {
		focus();
	}
	auto_focus_pending = false;
}
void RNTextInputControl::_emit(const StringName &p_event, Dictionary p_payload) {
	if (!changing && event_callback) {
		p_payload["text"] = get_text();
		p_payload["eventCount"] = event_count;
		event_callback(p_event, p_payload);
	}
}
void RNTextInputControl::_line_changed(const String &) {
	_native_changed();
}
// As on iOS, new text that doesn't fit in maxLength is cut from its end, and the
// text around it stays.
void RNTextInputControl::_refuse_excess() {
	const String text = get_text();
	const int excess = utf16_offset(text, text.length()) - config.max_length;
	if (config.max_length <= 0 || excess <= 0) {
		return;
	}
	const String &previous = observed_text;
	const int shortest = MIN(text.length(), previous.length());
	int before = 0;
	int after = 0;
	const auto grow_after = [&](int p_limit) {
		while (after < p_limit && text[text.length() - 1 - after] == previous[previous.length() - 1 - after]) {
			++after;
		}
	};
	// The caret says where new text ends between characters that repeat, unless it
	// has moved on since.
	grow_after(MIN(shortest, text.length() - native_offset(text, get_selection().y)));
	while (before < shortest - after && text[before] == previous[before]) {
		++before;
	}
	grow_after(shortest - before);
	const int end = text.length() - after;
	const int cut = MAX(before, native_offset(text, utf16_offset(text, end) - excess));
	changing = true;
	if (auto *line = Object::cast_to<LineEdit>(editor)) {
		line->delete_text(cut, end);
	} else {
		const Point2i from = line_column(text, cut);
		const Point2i to = line_column(text, end);
		Object::cast_to<TextEdit>(editor)->remove_text(from.y, from.x, to.y, to.x);
	}
	changing = false;
}
void RNTextInputControl::_native_changed() {
	if (is_composing() || get_text() == observed_text) {
		return;
	}
	if (!changing) {
		_refuse_excess();
		if (get_text() == observed_text) {
			_selection_changed();
			return;
		}
	}
	if (rn_keep_color_glyphs(config.font, get_text())) {
		editor->remove_theme_font_override("font");
		editor->add_theme_font_override("font", config.font);
	}
	_observe_text();
	++event_count;
	deferred_replacement.clear();
	if (changing) {
		pending_native_event = true;
	} else {
		pending_native_event = false;
		_emit("topChange");
	}
	_selection_changed();
}
void RNTextInputControl::_selection_changed() {
	if (changing || is_composing()) {
		return;
	}
	const Point2i range = get_selection();
	if (range == observed_selection) {
		return;
	}
	observed_selection = range;
	Dictionary selection;
	selection["start"] = range.x;
	selection["end"] = range.y;
	Dictionary event;
	event["selection"] = selection;
	_emit("topSelectionChange", event);
}
void RNTextInputControl::_editor_redrawn() {
	if (!is_composing() && !deferred_replacement.is_empty()) {
		const Dictionary pending = deferred_replacement.duplicate();
		deferred_replacement.clear();
		reconcile(pending["ack"], pending["text"], pending["start"], pending["end"]);
	}
	_selection_changed();
	if (const Size2 content = _get_content_size(); content != observed_content_size) {
		observed_content_size = content;
		Dictionary event;
		event["contentSize"] = content;
		_emit("topContentSizeChange", event);
	}
}
Size2 RNTextInputControl::_get_content_size() const {
	const Size2 around(insets.x + insets.z, insets.y + insets.w);
	if (auto *edit = Object::cast_to<TextEdit>(editor)) {
		return Size2(get_size().x, edit->get_total_visible_line_count() * edit->get_line_height() + around.y);
	}
	return editor->get_theme_font("font")->get_string_size(get_text(), HORIZONTAL_ALIGNMENT_LEFT, -1, config.font_size) + around;
}
void RNTextInputControl::_submitted(const String &) {
	_emit("topSubmitEditing");
	if (_submit_behavior() == "blurAndSubmit") {
		blur();
	}
}
void RNTextInputControl::_focus_entered() {
	// LineEdit does this by itself. The click that gives a TextEdit focus moves
	// its caret after this signal.
	if (auto *edit = Object::cast_to<TextEdit>(editor); edit && config.selects_on_focus) {
		callable_mp(edit, &TextEdit::select_all).call_deferred();
	}
	_emit("topFocus");
}
void RNTextInputControl::_focus_exited() {
	_emit("topEndEditing");
	_emit("topBlur");
}

void RNTextInputControl::_editor_input(const Ref<InputEvent> &p_event) {
	Ref<InputEventKey> key = p_event;
	if (key.is_null() || !key->is_pressed()) {
		return;
	}
	auto *edit = Object::cast_to<TextEdit>(editor);
	const String name = key_press_name(key, edit && edit->get_tab_input_mode());
	if (!name.is_empty()) {
		Dictionary event;
		event["key"] = name;
		_emit("topKeyPress", event);
	}
	if (edit && (key->get_keycode() == KEY_ENTER || key->get_keycode() == KEY_KP_ENTER) && _submit_behavior() != "newline" && !is_composing()) {
		_submitted(get_text());
		editor->accept_event();
	}
}
void RNTextInputControl::focus() {
	editor->grab_focus();
	if (auto *line = Object::cast_to<LineEdit>(editor)) {
		line->edit();
	}
}
void RNTextInputControl::blur() {
	editor->release_focus();
}
void RNTextInputControl::_notification(int p_what) {
	if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		rn_hide_inside_grouped_view(this);
	}
	// Before the editors enter the tree and lay themselves out against this control.
	if (p_what == NOTIFICATION_ENTER_TREE || p_what == NOTIFICATION_RESIZED) {
		rn_fill_exactly(editor, this);
		if (staged_editor) {
			rn_fill_exactly(staged_editor, this);
		}
	}
	if (p_what == NOTIFICATION_THEME_CHANGED) {
		_apply_box(editor);
	}
	if (p_what == NOTIFICATION_ENTER_TREE && auto_focus_pending) {
		callable_mp(this, &RNTextInputControl::_auto_focus).call_deferred();
	}
}
