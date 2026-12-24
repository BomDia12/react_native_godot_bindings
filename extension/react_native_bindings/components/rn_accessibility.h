#pragma once

#include "core/math/vector3.h"
#include "core/string/ustring.h"
#include "core/templates/rid.h"
#include "core/templates/vector.h"
#include "scene/gui/control.h"
#include "servers/display/accessibility_server_enums.h"

#include <optional>

// What a React Native view adds to Godot's accessibility node: its role,
// states, value and actions. Name, description and live region use the
// Control's own accessibility properties.
struct RNAccessibility {
	std::optional<AccessibilityServerEnums::AccessibilityRole> role;
	String role_description;
	std::optional<bool> checked;
	std::optional<bool> selected;
	std::optional<bool> expanded;
	bool mixed = false;
	bool disabled = false;
	bool busy = false;
	bool hidden = false;
	bool modal = false;
	// Minimum, maximum and current value.
	std::optional<Vector3> range;
	String value_text;
	bool clickable = false;
	// An accessible view with no label is named by the text inside it.
	bool grouped = false;
	// accessibilityActions handled by the screen reader's own actions.
	bool activate = false;
	bool increment = false;
	bool decrement = false;
	bool expand = false;
	bool collapse = false;
	// The other accessibilityActions, published as custom actions by index.
	Vector<String> custom_names;
	Vector<String> custom_labels;
};

// React Native actions that the screen reader's own actions perform.
struct RNNamedAccessibilityAction {
	const char *name;
	AccessibilityServerEnums::AccessibilityAction action;
	bool RNAccessibility::*listed;
};

inline constexpr RNNamedAccessibilityAction RN_NAMED_ACCESSIBILITY_ACTIONS[] = {
	{ "activate", AccessibilityServerEnums::ACTION_CLICK, &RNAccessibility::activate },
	{ "increment", AccessibilityServerEnums::ACTION_INCREMENT, &RNAccessibility::increment },
	{ "decrement", AccessibilityServerEnums::ACTION_DECREMENT, &RNAccessibility::decrement },
	{ "expand", AccessibilityServerEnums::ACTION_EXPAND, &RNAccessibility::expand },
	{ "collapse", AccessibilityServerEnums::ACTION_COLLAPSE, &RNAccessibility::collapse },
};

// The Godot role for a React Native role name. Roles without a Godot
// equivalent map to a container described by the React Native name.
AccessibilityServerEnums::AccessibilityRole rn_accessibility_role(const String &p_name, String &r_description);
// Publishes the states and value; the caller adds the actions.
void rn_publish_accessibility(const RNAccessibility &p_accessibility, const RID &p_element);
// A grouped view speaks for its children, which stay in the tree but hidden.
// Godot rebuilds an element in every accessibility update that touches it, so
// each React Native control hides its own, after its base class publishes it.
void rn_hide_inside_grouped_view(const Control *p_control);

// Window::accessibility_announcement() isn't in the extension API, so this
// control, covering the root window from its back, publishes announcements as
// Window does: as an assertive live region over the window.
class RNAnnouncer : public Control {
	GDCLASS(RNAnnouncer, Control);

	String announcement;

protected:
	static void _bind_methods() {}
	void _notification(int p_what);

public:
	RNAnnouncer();
	static void announce(const String &p_text);
};
