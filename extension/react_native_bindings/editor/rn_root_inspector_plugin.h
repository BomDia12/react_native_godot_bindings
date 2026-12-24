#pragma once

#ifdef TOOLS_ENABLED

#include "../godot_compat.h"

#include <godot_cpp/classes/confirmation_dialog.hpp>
#include <godot_cpp/classes/editor_inspector_plugin.hpp>
#include <godot_cpp/classes/editor_property.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/line_edit.hpp>
#include <godot_cpp/classes/option_button.hpp>
#include <godot_cpp/classes/v_box_container.hpp>

// Creates a component contract from a name, typed properties and events.
// Defaults and named record types are edited on the saved resource.
class RNContractDialog : public ConfirmationDialog {
	GDCLASS(RNContractDialog, ConfirmationDialog);

	LineEdit *component = nullptr;
	VBoxContainer *properties = nullptr;
	VBoxContainer *events = nullptr;
	Label *error = nullptr;

	void _add_property();
	void _add_event();
	void _create();

protected:
	static void _bind_methods();

public:
	RNContractDialog();
	void open();
};

// Picks the root's application key among the project's contract components
// and the keys the editor's runtime registers.
class RNComponentPicker : public EditorProperty {
	GDCLASS(RNComponentPicker, EditorProperty);

	OptionButton *options = nullptr;
	RNContractDialog *dialog = nullptr;
	PackedStringArray runtime_keys;

	void _list();
	void _selected(int p_index);
	void _keys_received(const Variant &p_keys);
	void _created(const String &p_component);

protected:
	static void _bind_methods() {}
	void _notification(int p_what);

public:
	RNComponentPicker();
	void _update_property() override;
};

class RNRootInspectorPlugin : public EditorInspectorPlugin {
	GDCLASS(RNRootInspectorPlugin, EditorInspectorPlugin);

protected:
	static void _bind_methods() {}

public:
	bool _can_handle(Object *p_object) const override;
	void _parse_begin(Object *p_object) override;
	bool _parse_property(Object *p_object, Variant::Type p_type, const String &p_path, PropertyHint p_hint, const String &p_hint_text, BitField<PropertyUsageFlags> p_usage, bool p_wide) override;
};

#endif // TOOLS_ENABLED
