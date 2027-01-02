#include "rn_view_control.h"

#include "../godot_compat.h"
#include "rn_paint_atlas.h"
#include "rn_text_control.h"

#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/texture_rect.hpp>

RNViewControl::RNViewControl() {
	style.instantiate();
	add_theme_stylebox_override(SNAME("panel"), style);
}

void RNViewControl::set_skin(const Ref<StyleBox> &p_skin, const StringName &p_theme_type) {
	if (p_skin == skin && p_theme_type == get_theme_type_variation()) {
		return;
	}
	skin = p_skin;
	set_theme_type_variation(p_theme_type);
	skinned = p_skin.is_valid() || p_theme_type != StringName();
	if (skinned && p_skin.is_null()) {
		remove_theme_stylebox_override(SNAME("panel"));
	} else {
		add_theme_stylebox_override(SNAME("panel"), skinned ? p_skin : Ref<StyleBox>(style));
	}
	if (skinned && outline.is_null()) {
		outline.instantiate();
	}
	queue_redraw();
}

void RNViewControl::set_drag(const Dictionary &p_data, const Ref<Texture2D> &p_preview, const Array &p_drop_types) {
	drag_data = p_data;
	drag_preview = p_preview;
	drop_types = p_drop_types;
}

void RNViewControl::set_drag_callbacks(std::function<void(const Variant &, const Point2 &)> p_dropped, std::function<void(bool)> p_ended) {
	dropped = std::move(p_dropped);
	drag_ended = std::move(p_ended);
}

Variant RNViewControl::_get_drag_data(const Point2 &p_point) {
	if (drag_data.is_empty()) {
		return Variant();
	}
	drag_source = true;
	if (drag_preview.is_valid()) {
		// A drag preview follows the pointer at its origin, so this centers the image.
		Control *preview = memnew(Control);
		TextureRect *image = memnew(TextureRect);
		image->set_texture(drag_preview);
		image->set_position(-drag_preview->get_size() / 2);
		// It follows the pointer, so anything but this would hide the drop target.
		image->set_mouse_filter(MOUSE_FILTER_IGNORE);
		preview->add_child(image);
		set_drag_preview(preview);
	}
	return drag_data;
}

bool RNViewControl::_can_drop_data(const Point2 &p_point, const Variant &p_data) const {
	if (drop_types.is_empty() || p_data.get_type() != Variant::DICTIONARY) {
		return false;
	}
	return drop_types.has(Dictionary(p_data).get("type", Variant()));
}

void RNViewControl::_drop_data(const Point2 &p_point, const Variant &p_data) {
	if (dropped) {
		dropped(p_data, p_point);
	}
}

void RNViewControl::set_paint(const RNStyleBox::Paint &p_paint, bool p_visible) {
	style->set_paint(p_visible ? p_paint : RNStyleBox::Paint());
	if (outline.is_valid()) {
		RNStyleBox::Paint outline_paint;
		if (p_visible) {
			outline_paint.border_box = p_paint.border_box;
			outline_paint.outline_color = p_paint.outline_color;
			outline_paint.outline_width = p_paint.outline_width;
			outline_paint.outline_offset = p_paint.outline_offset;
			outline_paint.outline_style = p_paint.outline_style;
		}
		outline->set_paint(outline_paint);
	}
	shadows.update(get_canvas_item(), p_visible ? p_paint : RNStyleBox::Paint());
	_update_transform_notification();
	_update_shadow_clip();
	queue_redraw();
}

void RNViewControl::set_child_clip(const std::optional<RNRoundedRect> &p_shape) {
	child_clip.set_shape(this, p_shape);
	_update_transform_notification();
}

// Shadows and rounded clips compose the clips above the view, which move with it.
void RNViewControl::_update_transform_notification() {
	set_notify_transform(!shadows.is_empty() || child_clip.is_rounded());
}

void RNViewControl::set_accessibility(const RNAccessibility &p_accessibility) {
	const bool regrouped = p_accessibility.grouped != accessibility.grouped;
	accessibility = p_accessibility;
	queue_accessibility_update();
	if (regrouped) {
		for (int i = 0; i < get_child_count(true); ++i) {
			get_child(i, true)->queue_accessibility_update();
		}
	}
}

void RNViewControl::set_accessibility_callbacks(std::function<void()> p_click, std::function<void(const String &)> p_action) {
	accessibility_click = std::move(p_click);
	accessibility_action = std::move(p_action);
}

// React Native activates with an explicit activate action when one is listed,
// and otherwise with the same click a keyboard press sends.
void RNViewControl::_accessibility_activate(const Variant &) {
	if (accessibility.activate && accessibility_action) {
		accessibility_action("activate");
	} else if (accessibility_click) {
		accessibility_click();
	}
}

void RNViewControl::_accessibility_named(const Variant &, const String &p_name) {
	if (accessibility_action) {
		accessibility_action(p_name);
	}
}

void RNViewControl::_accessibility_custom(const Variant &p_data) {
	const int index = p_data;
	if (accessibility_action && index >= 0 && index < accessibility.custom_names.size()) {
		accessibility_action(accessibility.custom_names[index]);
	}
}

// The text of the React Native views inside this one, in order, as iOS names
// an accessible group.
String RNViewControl::_descendant_text() const {
	PackedStringArray parts;
	Vector<const Node *> pending = { this };
	while (!pending.is_empty()) {
		const Node *node = pending[pending.size() - 1];
		pending.resize(pending.size() - 1);
		if (const RNTextControl *text = Object::cast_to<RNTextControl>(node)) {
			parts.push_back(text->get_text());
		}
		for (int i = node->get_child_count(true) - 1; i >= 0; --i) {
			pending.push_back(node->get_child(i, true));
		}
	}
	return String(" ").join(parts);
}

void RNViewControl::_update_shadow_clip() {
	if (!shadows.is_empty() && is_inside_tree()) {
		shadows.update_clip(rn_clip_stack(this));
	}
}

void RNViewControl::set_menu_callbacks(std::function<void(const String &)> p_action, std::function<void()> p_opening) {
	menu_action = std::move(p_action);
	menu_opening = std::move(p_opening);
}

void RNViewControl::set_menu_entries(const Array &p_entries) {
	if (p_entries == published_entries) {
		return;
	}
	published_entries = p_entries.duplicate(true);
	if (published_entries.is_empty() && !menu) {
		return;
	}
	if (!menu) {
		menu = memnew(PopupMenu);
		add_child(menu, false, INTERNAL_MODE_BACK);
		menu->connect("id_pressed", callable_mp(this, &RNViewControl::_menu_selected));
	}
	menu->hide();
	menu->clear();
	for (int i = 0; i < published_entries.size(); ++i) {
		const Dictionary entry = published_entries[i];
		if (bool(entry.get("separator", false))) {
			menu->add_separator(entry.get("label", String()), i);
		} else {
			menu->add_item(entry["label"], i);
			menu->set_item_disabled(i, entry.get("disabled", false));
		}
	}
}

void RNViewControl::_menu_selected(int p_id) {
	if (p_id < 0 || p_id >= published_entries.size() || !menu_action) {
		return;
	}
	const Dictionary entry = published_entries[p_id];
	if (bool(entry.get("disabled", false)) || bool(entry.get("separator", false))) {
		return;
	}
	menu_action(entry["id"]);
}

void RNViewControl::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_DRAG_END: {
			if (drag_source) {
				drag_source = false;
				if (drag_ended) {
					drag_ended(is_drag_successful());
				}
			}
		} break;
		case NOTIFICATION_DRAW: {
			if (skinned) {
				draw_style_box(outline, Rect2(Point2(), get_size()));
			}
		} break;
		case NOTIFICATION_ACCESSIBILITY_UPDATE: {
			const RID element = get_accessibility_element();
			ERR_FAIL_COND(!element.is_valid());
			rn_publish_accessibility(accessibility, element);
			AccessibilityServer *server = AccessibilityServer::get_singleton();
			if (accessibility.grouped && get_accessibility_name().is_empty()) {
				server->update_set_name(element, _descendant_text());
			}
			if (accessibility.clickable) {
				server->update_add_action(element, AccessibilityServer::ACTION_CLICK, callable_mp(this, &RNViewControl::_accessibility_activate));
			}
			for (const RNNamedAccessibilityAction &known : RN_NAMED_ACCESSIBILITY_ACTIONS) {
				// Activation goes through the click action above.
				if (known.action != AccessibilityServer::ACTION_CLICK && accessibility.*known.listed) {
					server->update_add_action(element, known.action, callable_mp(this, &RNViewControl::_accessibility_named).bind(String(known.name)));
				}
			}
			for (int i = 0; i < accessibility.custom_names.size(); ++i) {
				server->update_add_custom_action(element, i, accessibility.custom_labels[i]);
			}
			if (!accessibility.custom_names.is_empty()) {
				server->update_add_action(element, AccessibilityServer::ACTION_CUSTOM, callable_mp(this, &RNViewControl::_accessibility_custom));
			}
			rn_hide_inside_grouped_view(this);
		} break;
		case NOTIFICATION_ENTER_TREE:
		case NOTIFICATION_TRANSFORM_CHANGED:
		case RN_NOTIFICATION_CLIP_CHANGED:
		case RN_NOTIFICATION_ROTATION_CHANGED: {
			child_clip.update(this);
			_update_shadow_clip();
			if (p_what == RN_NOTIFICATION_ROTATION_CHANGED) {
				queue_redraw();
			}
		} break;
		case RN_NOTIFICATION_ATLAS_RENEWED: {
			queue_redraw();
		} break;
	}
	if (p_what == NOTIFICATION_FOCUS_ENTER || p_what == NOTIFICATION_FOCUS_EXIT) {
		report_focus(p_what == NOTIFICATION_FOCUS_ENTER);
	}
}

void RNViewControl::report_focus(bool p_focused) {
	if (focus_changed) {
		focus_changed(p_focused);
	}
}

bool RNViewControl::_has_point(const Point2 &p_point) const {
	return Rect2(Point2(), get_size()).grow_individual(hit_slop.x, hit_slop.y, hit_slop.z, hit_slop.w).has_point(p_point);
}

void RNViewControl::_gui_input(const Ref<InputEvent> &p_event) {
	if (!menu || published_entries.is_empty()) {
		return;
	}
	Point2 position = get_screen_transform().xform(get_size() / 2);
	bool open = false;
	if (Ref<InputEventMouseButton> button = p_event; button.is_valid()) {
		open = button->is_pressed() && button->get_button_index() == MOUSE_BUTTON_RIGHT;
		position = get_screen_transform().xform(button->get_position());
	} else if (Ref<InputEventKey> key = p_event; key.is_valid()) {
		open = key->is_pressed() && !key->is_echo() && (key->get_keycode() == KEY_MENU || (key->get_keycode() == KEY_F10 && key->is_shift_pressed()));
	}
	if (open) {
		if (menu_opening) {
			menu_opening();
		}
		menu->popup(Rect2i(Point2i(position), Size2i()));
	}
}
