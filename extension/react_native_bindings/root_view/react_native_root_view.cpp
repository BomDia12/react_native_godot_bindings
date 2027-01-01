#include "react_native_root_view.h"

#include "../components/rn_clip.h"
#include "../components/rn_effect_host.h"
#include "../components/rn_style_box.h"
#include "../editor/rn_contract_codegen.h"
#include "../godot_compat.h"
#include "../host/react_native_host.h"
#include "../host/rn_service_settings.h"
#include "../input/rn_touch_table.h"
#include "../turbomodules/rn_godot_alerts.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/input_event_mouse.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/script.hpp>
#include <godot_cpp/classes/sub_viewport_container.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/classes/window.hpp>

using namespace facebook::react;

RNRootContainer::RNRootContainer() {
	set_name("ReactNativeMountContainer");
	set_anchors_and_offsets_preset(PRESET_FULL_RECT);
	set_mouse_filter(MOUSE_FILTER_PASS);
	set_process_input(true);
}

// As the root's first child, the container reads each input right before the
// root's own _input.
void RNRootContainer::_input(const Ref<InputEvent> &p_event) {
	Object::cast_to<ReactNativeRootView>(get_parent())->_begin_input(p_event, get_viewport()->get_instance_id());
}

// A root that ignores the mouse hears no gui_input, so its container accepts
// the presses of its views.
void RNRootContainer::_gui_input(const Ref<InputEvent> &p_event) {
	const ReactNativeRootView *root = Object::cast_to<ReactNativeRootView>(get_parent());
	if (root->get_mouse_filter_with_override() == MOUSE_FILTER_IGNORE && root->claims_press(p_event)) {
		accept_event();
	}
}

// Without the host, as when ClassDB builds a default instance, a root keeps
// its contacts to itself.
ReactNativeRootView::ReactNativeRootView() :
		input_router(ReactNativeHost::get_singleton() ? ReactNativeHost::get_singleton()->get_touch_table() : std::make_shared<RNTouchTable>(), ObjectID(get_instance_id())) {
	container = memnew(RNRootContainer);
	add_child(container, false, INTERNAL_MODE_FRONT);
	set_mouse_filter(MOUSE_FILTER_IGNORE);
	set_notify_transform(true);
	connect(SNAME("script_changed"), callable_mp(this, &ReactNativeRootView::_apply_contract));
	connect(SNAME("gui_input"), callable_mp(this, &ReactNativeRootView::_accept_claimed_press));
}

ReactNativeRootView::~ReactNativeRootView() {
	_disconnect_scene_target();
	_detach_surface();
}

void ReactNativeRootView::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_alert_handler", "handler"), &ReactNativeRootView::set_alert_handler);
	ClassDB::bind_method(D_METHOD("complete_alert", "request", "result"), &ReactNativeRootView::complete_alert);
	ClassDB::bind_method(D_METHOD("attach_scene_binding", "target", "binding"), &ReactNativeRootView::attach_scene_binding);
	ClassDB::bind_method(D_METHOD("detach_scene_binding"), &ReactNativeRootView::detach_scene_binding);
	ClassDB::bind_method(D_METHOD("get_root_tag"), &ReactNativeRootView::get_root_tag);
	ClassDB::bind_method(D_METHOD("set_application_key", "application_key"), &ReactNativeRootView::set_application_key);
	ClassDB::bind_method(D_METHOD("get_application_key"), &ReactNativeRootView::get_application_key);
	ClassDB::bind_method(D_METHOD("reload"), &ReactNativeRootView::reload);
	ClassDB::bind_method(D_METHOD("set_initial_properties", "properties"), &ReactNativeRootView::set_initial_properties);
	ClassDB::bind_method(D_METHOD("get_initial_properties"), &ReactNativeRootView::get_initial_properties);
	ClassDB::bind_method(D_METHOD("set_fit_content", "fit"), &ReactNativeRootView::set_fit_content);
	ClassDB::bind_method(D_METHOD("get_fit_content"), &ReactNativeRootView::get_fit_content);
	ClassDB::bind_method(D_METHOD("set_editor_preview", "preview"), &ReactNativeRootView::set_editor_preview);
	ClassDB::bind_method(D_METHOD("is_editor_preview"), &ReactNativeRootView::is_editor_preview);
	ClassDB::bind_method(D_METHOD("get_native_node", "native_id"), &ReactNativeRootView::get_native_node);
	ClassDB::bind_method(D_METHOD("post_message", "name", "payload"), &ReactNativeRootView::post_message, DEFVAL(Variant()));
	ClassDB::bind_method(D_METHOD("set_contract_values", "values"), &ReactNativeRootView::set_contract_values);
	ClassDB::bind_method(D_METHOD("get_contract_values"), &ReactNativeRootView::get_contract_values);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "application_key"), "set_application_key", "get_application_key");
	ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "initial_properties"), "set_initial_properties", "get_initial_properties");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "fit_content", PROPERTY_HINT_ENUM, "None,Width,Height,Both"), "set_fit_content", "get_fit_content");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "editor_preview"), "set_editor_preview", "is_editor_preview");
	ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "contract_values", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_STORAGE), "set_contract_values", "get_contract_values");
	ADD_SIGNAL(MethodInfo("contract_changed", PropertyInfo(Variant::DICTIONARY, "values")));
	ADD_SIGNAL(MethodInfo("message_received", PropertyInfo(Variant::STRING, "name"), PropertyInfo(Variant::NIL, "payload", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NIL_IS_VARIANT)));
	ADD_SIGNAL(MethodInfo("godot_drag_started", PropertyInfo(Variant::NIL, "data", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NIL_IS_VARIANT)));
	ADD_SIGNAL(MethodInfo("godot_drag_ended", PropertyInfo(Variant::BOOL, "successful")));
	ADD_SIGNAL(MethodInfo("scene_loaded", PropertyInfo(Variant::STRING, "native_id"), PropertyInfo(Variant::OBJECT, "instance", PROPERTY_HINT_RESOURCE_TYPE, "Node")));
	BIND_ENUM_CONSTANT(FIT_CONTENT_NONE);
	BIND_ENUM_CONSTANT(FIT_CONTENT_WIDTH);
	BIND_ENUM_CONSTANT(FIT_CONTENT_HEIGHT);
	BIND_ENUM_CONSTANT(FIT_CONTENT_BOTH);
}

void ReactNativeRootView::_notification(int p_what) {
	ReactNativeHost *host = ReactNativeHost::get_singleton();
	if (!host) {
		return;
	}
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			if (contract_resource.is_null()) {
				_load_contract();
			}
			ProjectSettings::get_singleton()->connect("settings_changed", callable_mp(this, &ReactNativeRootView::_surface_changed));
			_connect_window(true);
			reported_state = get_state();
			if (_is_running()) {
				host->register_root(this);
			}
		} break;
		case NOTIFICATION_EXIT_TREE: {
			ProjectSettings::get_singleton()->disconnect("settings_changed", callable_mp(this, &ReactNativeRootView::_surface_changed));
			_connect_window(false);
			host->unregister_root(this);
			held_messages.clear();
		} break;
		case NOTIFICATION_TRANSFORM_CHANGED: {
			_surface_moved();
		} break;
		case NOTIFICATION_RESIZED:
		case NOTIFICATION_LAYOUT_DIRECTION_CHANGED:
		case NOTIFICATION_TRANSLATION_CHANGED:
		case NOTIFICATION_THEME_CHANGED:
		case NOTIFICATION_WM_DPI_CHANGE: {
			_surface_changed();
		} break;
		case NOTIFICATION_DRAG_BEGIN: {
			const Variant drag_data = get_viewport()->gui_get_drag_data();
			// Godot takes over the press, so its release never reaches the pressed view.
			if (input_router.is_mouse_pressed()) {
				input_router.cancel_mouse();
			}
			emit_signal(SNAME("godot_drag_started"), drag_data);
			host->root_drag_changed(this, drag_data);
		} break;
		case NOTIFICATION_DRAG_END: {
			emit_signal(SNAME("godot_drag_ended"), is_drag_successful());
			host->root_drag_changed(this, Variant());
		} break;
		case NOTIFICATION_VISIBILITY_CHANGED: {
			// Godot sends a hidden control no more input, so its releases never come.
			if (!is_visible_in_tree()) {
				input_router.cancel_all();
			}
			_state_changed();
		} break;
		case NOTIFICATION_PAUSED:
		case NOTIFICATION_UNPAUSED:
		case NOTIFICATION_DISABLED:
		case NOTIFICATION_ENABLED: {
			_state_changed();
		} break;
		case NOTIFICATION_DRAW: {
			if (!_is_running()) {
				_draw_placeholder();
			}
		} break;
	}
}

// Window focus and viewport resizes don't reach controls as notifications.
void ReactNativeRootView::_connect_window(bool p_connect) {
	Window *own_window = get_window();
	const Callable state_changed = callable_mp(this, &ReactNativeRootView::_state_changed);
	const std::pair<Object *, std::pair<const char *, Callable>> signals[] = {
		{ own_window, { "focus_entered", state_changed } },
		{ own_window, { "focus_exited", state_changed } },
		{ get_viewport(), { "size_changed", callable_mp(this, &ReactNativeRootView::_viewport_resized) } },
	};
	for (const auto &[object, connection] : signals) {
		if (p_connect) {
			object->connect(connection.first, connection.second);
		} else {
			object->disconnect(connection.first, connection.second);
		}
	}
}

// A root the editor doesn't preview leaves the runtime alone and only shows
// which component it would host, as do roots in an editor that only
// generates contracts.
bool ReactNativeRootView::_is_running() const {
	return (editor_preview || !Engine::get_singleton()->is_editor_hint()) && !rn_is_tooling_run();
}

void ReactNativeRootView::_draw_placeholder() {
	const Rect2 rect(Point2(), get_size());
	draw_rect(rect, ::Color(1, 1, 1, 0.3), false, 1);
	const Ref<Font> font = get_theme_default_font();
	const int font_size = get_theme_default_font_size();
	const Size2 text_size = font->get_string_size(application_key, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size);
	draw_string(font, (rect.size - text_size) / 2 + Vector2(0, font->get_ascent(font_size)), application_key, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size, ::Color(1, 1, 1, 0.6));
}

void ReactNativeRootView::_state_changed() {
	const RNRootState state = get_state();
	if (state == reported_state || !is_inside_tree()) {
		return;
	}
	reported_state = state;
	if (ReactNativeHost::get_singleton()) {
		ReactNativeHost::get_singleton()->root_state_changed(this);
	}
}

RNRootState ReactNativeRootView::get_state() const {
	const Window *own_window = is_inside_tree() ? get_window() : nullptr;
	return { .visible = is_visible_in_tree(), .processing = is_inside_tree() && can_process(), .focused = own_window && own_window->has_focus(), .safe_area_insets = _safe_area_insets() };
}

RNSafeAreaInsets ReactNativeRootView::_safe_area_insets() const {
	const Rect2 safe_area = ReactNativeHost::get_singleton() ? ReactNativeHost::get_singleton()->get_safe_area() : Rect2();
	if (!safe_area.has_area() || !is_inside_tree()) {
		return {};
	}
	const Viewport *viewport = get_viewport();
	// A viewport that a 3D scene draws has no place on the screen.
	if (Object::cast_to<SubViewport>(viewport) && !Object::cast_to<SubViewportContainer>(viewport->get_parent())) {
		return {};
	}
	const Transform2D to_screen = viewport->get_screen_transform() * get_global_transform_with_canvas();
	if (to_screen.determinant() == 0) {
		return {};
	}
	const Rect2 safe = to_screen.affine_inverse().xform(safe_area);
	const Point2 end = get_size() - safe.get_end();
	return { std::max<double>(safe.position.y, 0), std::max<double>(safe.position.x, 0), std::max<double>(end.y, 0), std::max<double>(end.x, 0) };
}

// Notifications arrive while Godot propagates them through the tree, where
// measuring the theme cannot add its probe controls, so updates run deferred
// and at most once per frame.
void ReactNativeRootView::_surface_changed() {
	theme_pending = true;
	_queue_layout();
}

void ReactNativeRootView::_viewport_resized() {
	if (ReactNativeHost::get_singleton()) {
		ReactNativeHost::get_singleton()->display_changed();
	}
	_surface_changed();
}

// A root that only moved keeps its theme, so a root that follows something on
// screen every frame doesn't measure the theme every frame.
void ReactNativeRootView::_surface_moved() {
	if (surface_id != 0 && get_screen_transform() != laid_out_transform) {
		_queue_layout();
	}
}

void ReactNativeRootView::_queue_layout() {
	if (surface_id != 0 && !layout_pending) {
		layout_pending = true;
		callable_mp(this, &ReactNativeRootView::_update_layout).call_deferred();
	}
}

void ReactNativeRootView::_update_layout() {
	if (!layout_pending) {
		return;
	}
	layout_pending = false;
	if (surface_id != 0 && ReactNativeHost::get_singleton()) {
		ReactNativeHost::get_singleton()->update_root_layout(this, theme_pending);
		laid_out_transform = get_screen_transform();
		if (const bool now_rotated = rn_is_rotated(this); now_rotated != rotated) {
			rotated = now_rotated;
			propagate_notification(RN_NOTIFICATION_ROTATION_CHANGED);
		}
	}
	theme_pending = false;
}

// The host calls this before React's work in each frame, so what the game
// changed while its nodes processed shows in that frame. A move only arrives
// as a notification once the scene has processed, so the root compares its
// place itself.
void ReactNativeRootView::flush_pending_updates() {
	_surface_moved();
	_update_layout();
	// Turning a phone upside down moves the safe area without a notification.
	if (ReactNativeHost::get_singleton()->get_safe_area().has_area()) {
		_state_changed();
	}
	_flush_contract();
}

void ReactNativeRootView::_content_size_changed(const Size2 &p_size) {
	if (content_size != p_size) {
		content_size = p_size;
		update_minimum_size();
	}
}

Size2 ReactNativeRootView::_get_minimum_size() const {
	return Size2(fits_width() ? content_size.x : 0, fits_height() ? content_size.y : 0);
}

void ReactNativeRootView::set_fit_content(FitContent p_fit) {
	if (fit_content == p_fit) {
		return;
	}
	fit_content = p_fit;
	update_minimum_size();
	_surface_changed();
}

void ReactNativeRootView::set_initial_properties(const Dictionary &p_properties) {
	if (initial_properties == p_properties) {
		return;
	}
	initial_properties = p_properties.duplicate(true);
	reload();
}

void ReactNativeRootView::set_editor_preview(bool p_preview) {
	if (editor_preview == p_preview) {
		return;
	}
	editor_preview = p_preview;
	queue_redraw();
	ReactNativeHost *host = ReactNativeHost::get_singleton();
	if (!is_inside_tree() || !host) {
		return;
	}
	if (_is_running()) {
		host->register_root(this);
	} else {
		host->unregister_root(this);
	}
}

PackedStringArray ReactNativeRootView::_get_configuration_warnings() const {
	PackedStringArray warnings;
	if (!contract_error.is_empty()) {
		warnings.push_back(vformat("The contract of '%s' is invalid: %s", application_key, contract_error));
	}
#ifdef TOOLS_ENABLED
	if (contract_resource.is_valid() && !rn_generated_contracts_current()) {
		warnings.push_back("The generated contract TypeScript differs from the contracts; save the contract or build the bundle to regenerate it.");
	}
#endif
	return warnings;
}

void ReactNativeRootView::theme_metrics_changed(std::shared_ptr<const RNThemeMetrics> p_theme) {
	if (views) {
		views->set_theme(std::move(p_theme));
	}
}

Node *ReactNativeRootView::get_native_node(const String &p_native_id) const {
	RNComponentView *view = views ? views->find_by_native_id(p_native_id.utf8().get_data()) : nullptr;
	return view ? view->get_native_node() : nullptr;
}

void ReactNativeRootView::post_message(const String &p_name, const Variant &p_payload) {
	if (!is_inside_tree() || !_is_running() || !ReactNativeHost::get_singleton()) {
		WARN_PRINT(vformat("The message '%s' was dropped because the root is not running.", p_name));
	} else if (held_messages.is_holding()) {
		held_messages.add(p_name, p_payload);
	} else {
		ReactNativeHost::get_singleton()->send_message(surface_id, p_name, p_payload);
	}
}

void ReactNativeRootView::release_messages() {
	held_messages.release([this](const String &p_name, const Variant &p_payload) {
		ReactNativeHost::get_singleton()->send_message(surface_id, p_name, p_payload);
	});
}

void ReactNativeRootView::set_application_key(const String &p_key) {
	ERR_FAIL_COND_MSG(p_key.is_empty(), "ReactNativeRootView.application_key cannot be empty.");
	if (application_key == p_key) {
		return;
	}
	application_key = p_key;
	queue_redraw();
	_load_contract();
	reload();
}

namespace {

PropertyInfo contract_property_info(const RNContractProperty &p_property) {
	Variant::Type type = Variant::NIL;
	switch (p_property.schema.type) {
		case RNValueType::BOOL:
			type = Variant::BOOL;
			break;
		case RNValueType::FLOAT:
			type = Variant::FLOAT;
			break;
		case RNValueType::INTEGER:
		case RNValueType::INT64:
			type = Variant::INT;
			break;
		case RNValueType::STRING:
			type = Variant::STRING;
			break;
		case RNValueType::ARRAY:
			type = Variant::ARRAY;
			break;
		case RNValueType::RECORD:
			type = Variant::DICTIONARY;
			break;
		case RNValueType::BYTES:
			type = Variant::PACKED_BYTE_ARRAY;
			break;
		case RNValueType::COLOR:
			type = Variant::COLOR;
			break;
		case RNValueType::VECTOR2:
			type = Variant::VECTOR2;
			break;
		case RNValueType::VECTOR3:
			type = Variant::VECTOR3;
			break;
		case RNValueType::RECT2:
			type = Variant::RECT2;
			break;
		case RNValueType::TRANSFORM2D:
			type = Variant::TRANSFORM2D;
			break;
		default:
			break;
	}
	if (p_property.schema.nullable) {
		type = Variant::NIL;
	}
	return PropertyInfo(type, p_property.name, PROPERTY_HINT_NONE, "", PROPERTY_USAGE_EDITOR | (type == Variant::NIL ? PROPERTY_USAGE_NIL_IS_VARIANT : 0));
}

// The first viewport above an embedded window that embeds subwindows, as
// Window::get_embedder() finds it.
Viewport *embedder_of(const Window *p_window) {
	Node *parent = p_window->get_parent();
	Viewport *viewport = parent ? parent->get_viewport() : nullptr;
	while (viewport && !viewport->is_embedding_subwindows()) {
		parent = viewport->get_parent();
		viewport = parent ? parent->get_viewport() : nullptr;
	}
	return viewport;
}

} // namespace

// The contract named after the application key, from the project's contracts
// folder. Editing the resource applies it again.
void ReactNativeRootView::_load_contract() {
	const Callable reapply = callable_mp(this, &ReactNativeRootView::_apply_contract);
	if (contract_resource.is_valid() && contract_resource->is_connected(SNAME("changed"), reapply)) {
		contract_resource->disconnect(SNAME("changed"), reapply);
	}
	contract_resource = rn_load_contract(application_key);
	if (contract_resource.is_valid()) {
		contract_resource->connect(SNAME("changed"), reapply);
	}
	_apply_contract();
}

// Contract properties become inspector properties, events become signals, and
// the root becomes its own scene binding target, so React receives the values
// and emits the events through GodotScene.
void ReactNativeRootView::_apply_contract() {
	const bool had_contract = contract != nullptr;
	contract.reset();
	RNCompiledContract compiled;
	RNError error;
	contract_error = String();
	if (contract_resource.is_valid()) {
		if (contract_resource->compile(compiled, error) && _contract_free_on_script(compiled, error)) {
			contract = std::make_shared<const RNCompiledContract>(std::move(compiled));
		} else {
			contract_error = error.describe();
			ERR_PRINT(vformat("The contract of '%s' is invalid: %s", application_key, contract_error));
		}
	}
	update_configuration_warnings();
	HashMap<StringName, ::Vector<StringName>> signals;
	for (const RNContractEvent &event : contract ? contract->events : ::Vector<RNContractEvent>()) {
		::Vector<StringName> arguments;
		for (const RNArgumentSchema &argument : event.arguments) {
			arguments.push_back(argument.name);
		}
		signals[event.name] = arguments;
	}
	// A signal whose arguments changed is added again, which drops its connections.
	for (const KeyValue<StringName, ::Vector<StringName>> &signal : contract_signals) {
		const ::Vector<StringName> *arguments = signals.getptr(signal.key);
		if (!arguments || *arguments != signal.value) {
			call(SNAME("remove_user_signal"), signal.key);
		}
	}
	contract_signals = signals;
	if (!contract) {
		if (had_contract) {
			scene_attachment.reset();
			_scene_target_changed(false);
		}
		notify_property_list_changed();
		return;
	}
	_fit_contract_values();
	auto attachment = std::make_shared<RNSceneAttachment>();
	attachment->target = get_instance_id();
	attachment->snapshot_method = "get_contract_values";
	attachment->snapshot_schema = contract->snapshot;
	RNRecordFieldSchema values;
	values.name = "values";
	values.value = std::make_shared<RNValueSchema>(contract->snapshot);
	attachment->signals["contract_changed"] = { "changed", { "values" }, RNValueSchema::record({ values }) };
	for (const RNContractEvent &event : contract->events) {
		if (!has_signal(event.name)) {
			Array arguments;
			for (const RNArgumentSchema &argument : event.arguments) {
				Dictionary info;
				info["name"] = argument.name;
				info["type"] = Variant::NIL;
				arguments.push_back(info);
			}
			// Only signals added through the bound method can be removed again.
			call(SNAME("add_user_signal"), event.name, arguments);
		}
		RNSceneCommand command;
		command.method = event.name;
		command.kind = RNSceneCommand::SIGNAL;
		command.schema.name = event.name;
		command.schema.arguments = event.arguments;
		command.schema.mode = RNCallMode::ASYNC;
		attachment->commands[event.name] = command;
	}
	attachment->identity = next_binding_identity++;
	_disconnect_scene_target();
	scene_attachment = attachment;
	_scene_target_changed(true);
	notify_property_list_changed();
}

// A script property or signal with a contract name would take the contract's
// writes or emissions in its place.
bool ReactNativeRootView::_contract_free_on_script(const RNCompiledContract &p_contract, RNError &r_error) const {
	const Ref<Script> script = get_script();
	if (script.is_null()) {
		return true;
	}
	const List<PropertyInfo> script_properties = rn_script_property_list(script);
	for (const RNContractProperty &property : p_contract.properties) {
		for (const PropertyInfo &info : script_properties) {
			if (info.name == property.name) {
				r_error = RNError::make(RNErrorCode::VALIDATION, vformat("property '%s' conflicts with a property of the root's script", property.name), "contract.apply");
				return false;
			}
		}
	}
	for (const RNContractEvent &event : p_contract.events) {
		if (script->has_script_signal(event.name)) {
			r_error = RNError::make(RNErrorCode::VALIDATION, vformat("event '%s' conflicts with a signal of the root's script", event.name), "contract.apply");
			return false;
		}
	}
	return true;
}

// Keeps the values that still match the contract and fills the rest with defaults.
void ReactNativeRootView::_fit_contract_values() {
	Dictionary values;
	for (const RNContractProperty &property : contract->properties) {
		RNError error;
		Variant value;
		if (!contract_values.has(property.name) || !rn_convert_native_value(contract_values[property.name], property.schema, RNValueTarget::WITH_DEFAULTS, value, error)) {
			rn_convert_native_value(property.default_value, property.schema, RNValueTarget::WITH_DEFAULTS, value, error);
		}
		values[property.name] = value;
	}
	contract_values = values;
}

void ReactNativeRootView::set_contract_values(const Dictionary &p_values) {
	contract_values = p_values.duplicate(true);
	if (contract) {
		_fit_contract_values();
		_contract_values_changed();
	}
}

// Writes made during one frame reach React as one change at its end.
void ReactNativeRootView::_contract_values_changed() {
	if (!contract_flush_pending) {
		contract_flush_pending = true;
		callable_mp(this, &ReactNativeRootView::_flush_contract).call_deferred();
	}
}

void ReactNativeRootView::_flush_contract() {
	if (!contract_flush_pending) {
		return;
	}
	contract_flush_pending = false;
	emit_signal(SNAME("contract_changed"), contract_values);
}

bool ReactNativeRootView::_set(const StringName &p_name, const Variant &p_value) {
	const RNContractProperty *property = contract ? contract->find_property(p_name) : nullptr;
	if (!property) {
		return false;
	}
	RNError error;
	Variant value;
	if (!rn_convert_native_value(p_value, property->schema, RNValueTarget::WITH_DEFAULTS, value, error, String(p_name))) {
		ERR_PRINT(vformat("%s cannot be set to %s: %s", p_name, p_value, error.describe()));
		return true;
	}
	contract_values[p_name] = value;
	_contract_values_changed();
	return true;
}

bool ReactNativeRootView::_get(const StringName &p_name, Variant &r_value) const {
	if (!contract) {
		return false;
	}
	if (contract->find_property(p_name)) {
		r_value = contract_values[p_name];
		return true;
	}
	// Godot resolves $Root.event.connect() only for signals its class or script declares.
	if (contract->find_event(p_name)) {
		r_value = Signal(const_cast<ReactNativeRootView *>(this), p_name);
		return true;
	}
	return false;
}

void ReactNativeRootView::_get_property_list(List<PropertyInfo> *p_list) const {
	if (!contract) {
		return;
	}
	p_list->push_back(PropertyInfo(Variant::NIL, "Component", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_GROUP));
	for (const RNContractProperty &property : contract->properties) {
		p_list->push_back(contract_property_info(property));
	}
}

void ReactNativeRootView::reload() {
	if (is_inside_tree() && _is_running() && ReactNativeHost::get_singleton()) {
		// The root may restart only after the host's work in this frame.
		held_messages.hold();
		ReactNativeHost::get_singleton()->restart_root(this);
	}
}

std::shared_ptr<RNComponentViewRegistry> ReactNativeRootView::_attach_surface(SurfaceId p_surface, std::shared_ptr<const RNComponentViewFactories> p_factories, std::shared_ptr<const RNThemeMetrics> p_theme) {
	_detach_surface();
	surface_id = p_surface;
	if (is_inside_tree()) {
		laid_out_transform = get_screen_transform();
	}
	auto root_component = std::make_unique<RNRootComponentView>(p_surface, container);
	root_component->set_size_listener([this](const Size2 &p_size) { _content_size_changed(p_size); });
	views = std::make_shared<RNComponentViewRegistry>(std::move(p_factories), std::move(root_component));
	views->set_theme(std::move(p_theme));
	views->set_change_listener([this](RNComponentView *p_view) { _connect_input(p_view); });
	views->set_destroy_listener([this](Tag p_tag) { input_router.view_destroyed(p_tag); });
	return views;
}

void ReactNativeRootView::_detach_surface() {
	if (!views) {
		return;
	}
	input_router.cancel_all();
	surface_id = 0;
	held_messages.hold();
	// A scene that leaves with its view can take this root out of the tree, which
	// detaches it again.
	const std::shared_ptr<RNComponentViewRegistry> closing = std::move(views);
	closing->close();
}

void ReactNativeRootView::_connect_control(Control *p_control) {
	const Callable observer = callable_mp(this, &ReactNativeRootView::_on_host_gui_input).bind(uint64_t(p_control->get_instance_id()));
	if (!p_control->is_connected(SNAME("gui_input"), observer)) {
		p_control->connect(SNAME("gui_input"), observer);
	}
}

void ReactNativeRootView::_connect_input(RNComponentView *p_view) {
	_connect_control(p_view->get_control());
	for (Control *control : p_view->get_input_controls()) {
		_connect_control(control);
	}
}

// Godot delivers gui_input to the deepest control first and then bubbles it
// through PASS parents. The first React control that sees an input serial
// claims it; motion nobody claims still moves hover off React targets.
// Keys, back presses and gamepad presses go to the focused React view. Godot
// controls inside a GodotScene keep theirs.
void ReactNativeRootView::_begin_input(const Ref<InputEvent> &p_event, uint64_t p_viewport_id) {
	++input_serial;
	Viewport *viewport = Object::cast_to<Viewport>(ObjectDB::get_instance(ObjectID(p_viewport_id)));
	// The release of a back press the root took goes with it, wherever focus is now.
	if (took_back_press && p_event->is_action_released(SNAME("ui_cancel"))) {
		took_back_press = false;
		viewport->set_input_as_handled();
		return;
	}
	if (Ref<InputEventMouseMotion>(p_event).is_valid()) {
		callable_mp(this, &ReactNativeRootView::_route_unclaimed_motion).call_deferred(p_event, input_serial, p_viewport_id);
		return;
	}
	Control *focus_owner = views ? viewport->gui_get_focus_owner() : nullptr;
	RNComponentView *focused = focus_owner && container->is_ancestor_of(focus_owner) ? views->find_for_control(focus_owner) : nullptr;
	ReactNativeHost *host = ReactNativeHost::get_singleton();
	if (focused && host && host->handles_back_press() && is_back_press(p_event)) {
		take_back_press(viewport);
		host->back_pressed(false);
		return;
	}
	const RNInputRouter::Target target = focused ? RNInputRouter::target_for(views.get(), focused, Point2()) : RNInputRouter::Target();
	if (p_event->is_action(SNAME("ui_accept"), true) && !p_event->is_echo()) {
		input_router.route_accept(p_event->is_pressed(), target);
	}
	if (Ref<InputEventKey> key = p_event; key.is_valid()) {
		input_router.route_key(key, target);
	}
}

bool ReactNativeRootView::is_back_press(const Ref<InputEvent> &p_event) const {
	ReactNativeHost *host = ReactNativeHost::get_singleton();
	return p_event->is_action_pressed(SNAME("ui_cancel")) && host && !host->is_default_back_press(p_event);
}

void ReactNativeRootView::take_back_press(Viewport *p_viewport) {
	p_viewport->set_input_as_handled();
	took_back_press = true;
}

void ReactNativeRootView::_route_unclaimed_motion(const Ref<InputEvent> &p_event, uint64_t p_serial, uint64_t p_viewport_id) {
	Viewport *viewport = Object::cast_to<Viewport>(ObjectDB::get_instance(ObjectID(p_viewport_id)));
	if (viewport && claimed_input_serial != p_serial) {
		_route(p_event, nullptr, viewport);
	}
}

void ReactNativeRootView::_on_host_gui_input(const Ref<InputEvent> &p_event, uint64_t p_control_id) {
	Control *control = Object::cast_to<Control>(ObjectDB::get_instance(ObjectID(p_control_id)));
	if (!control || !views || claimed_input_serial == input_serial || Ref<InputEventKey>(p_event).is_valid()) {
		return;
	}
	RNComponentView *view = views->find_for_control(control);
	if (Ref<InputEventMouse> mouse = p_event; mouse.is_valid() && view) {
		view = _view_inside_clips(view, control->get_global_transform().xform(mouse->get_position()));
	}
	if (view) {
		view = _box_only_target(view);
	}
	if (view && views->is_root(view->get_tag())) {
		view = nullptr;
	}
	if (!view && Ref<InputEventMouseMotion>(p_event).is_null()) {
		return;
	}
	claimed_input_serial = input_serial;
	claimed_target_valid = view != nullptr;
	_route(p_event->xformed_by(control->get_global_transform_with_canvas()), view, control->get_viewport());
}

bool ReactNativeRootView::claims_press(const Ref<InputEvent> &p_event) const {
	const bool pointer = Ref<InputEventMouseButton>(p_event).is_valid() || Ref<InputEventScreenTouch>(p_event).is_valid() || Ref<InputEventScreenDrag>(p_event).is_valid();
	return pointer && claimed_input_serial == input_serial && claimed_target_valid;
}

// Godot emits this after the event has bubbled through every React and native
// control under the pointer, so a native control that handles the event, such
// as a scrolling ScrollContainer, accepts it first. A press React claims for a
// view stops here instead of reaching the game's _unhandled_input; motion goes
// on, so game cursors and hover keep working. A script on the root can replace
// _gui_input but not this handler of the root's own signal.
void ReactNativeRootView::_accept_claimed_press(const Ref<InputEvent> &p_event) {
	if (claims_press(p_event)) {
		accept_event();
	}
}

// A box-only view takes the presses of everything inside it, as its children
// can't be targets. Godot already skips box-none views when it picks a control.
RNComponentView *ReactNativeRootView::_box_only_target(RNComponentView *p_view) const {
	RNComponentView *target = p_view;
	for (Node *node = p_view->get_control(); node && node != container; node = node->get_parent()) {
		Control *control = Object::cast_to<Control>(node);
		RNComponentView *view = control && control->has_meta(RNComponentView::TAG_META) ? views->find_for_control(control) : nullptr;
		if (view && view->get_pointer_events() == PointerEventsMode::BoxOnly) {
			target = view;
		}
	}
	return target;
}

// Godot picks controls by rectangle; a point outside a rounded clip belongs to
// the view that owns the clip. A view's own clip cuts only its children's
// hit areas, as views are hit by their bounds.
RNComponentView *ReactNativeRootView::_view_inside_clips(RNComponentView *p_view, const Point2 &p_canvas_point) const {
	Node *node = p_view->get_control();
	while (node && node != container && !Object::cast_to<Viewport>(node)) {
		Control *control = Object::cast_to<Control>(node);
		if (control && control->has_meta(RNComponentView::TAG_META) && rn_clip_contains(rn_clip_stack(control->get_parent()), p_canvas_point)) {
			return control == p_view->get_control() ? p_view : views->find_for_control(control);
		}
		node = node->get_parent();
	}
	return p_view;
}

void ReactNativeRootView::_route(const Ref<InputEvent> &p_event, RNComponentView *p_view, Viewport *p_viewport) {
	Point2 viewport_position;
	if (Ref<InputEventMouse> mouse = p_event; mouse.is_valid()) {
		viewport_position = mouse->get_position();
	} else if (Ref<InputEventScreenTouch> touch = p_event; touch.is_valid()) {
		viewport_position = touch->get_position();
	} else if (Ref<InputEventScreenDrag> drag = p_event; drag.is_valid()) {
		viewport_position = drag->get_position();
	} else {
		return;
	}
	// The root may have left the tree since the input came.
	if (!views) {
		return;
	}
	const Transform2D root_transform = get_screen_transform();
	if (Math::is_zero_approx(root_transform.determinant())) {
		return;
	}
	RNInputRouter::Position position;
	position.viewport = viewport_position;
	position.screen = p_viewport->get_screen_transform().xform(viewport_position);
	position.page = root_transform.affine_inverse().xform(position.screen);
	const Point2 local = p_view ? p_view->get_control()->get_global_transform_with_canvas().affine_inverse().xform(viewport_position) : Point2();
	Control *pressed = input_router.route_pointer(p_event, RNInputRouter::target_for(views.get(), p_view, local), position);
	if (Ref<InputEventMouseButton> button = p_event; button.is_valid() && button->is_pressed()) {
		callable_mp(this, &ReactNativeRootView::_cancel_mouse_taken_by_popup).call_deferred(uint64_t(p_viewport->get_instance_id()));
	}
	if (!pressed) {
		return;
	}
	if (Control *focus = _focusable_at(pressed, viewport_position)) {
		focus->grab_focus();
	} else {
		_release_focus(p_viewport->get_window());
	}
}

// A window focuses one control, in its own viewport or in that of a view with an effect.
void ReactNativeRootView::_release_focus(Window *p_window) {
	::Vector<Viewport *> viewports = { p_window == get_window() ? get_viewport() : p_window };
	const TypedArray<Node> hosts = get_tree()->get_nodes_in_group(RNEffectHost::GROUP);
	for (int i = 0; i < hosts.size(); ++i) {
		RNEffectHost *host = Object::cast_to<RNEffectHost>(hosts[i]);
		if (host->get_window() == p_window) {
			viewports.push_back(host->get_effect_viewport());
		}
	}
	for (Viewport *viewport : viewports) {
		if (Control *owner = viewport->gui_get_focus_owner(); owner && container->is_ancestor_of(owner)) {
			owner->release_focus();
		}
	}
}

// A press can open a popup, such as a context menu, that then receives the
// release instead of the pressed view.
void ReactNativeRootView::_cancel_mouse_taken_by_popup(uint64_t p_viewport_id) {
	Viewport *viewport = Object::cast_to<Viewport>(ObjectDB::get_instance(ObjectID(p_viewport_id)));
	while (viewport && !viewport->is_embedding_subwindows()) {
		Window *embedded = Object::cast_to<Window>(viewport);
		viewport = embedded && embedded->is_embedded() ? embedder_of(embedded) : nullptr;
	}
	if (!viewport || !input_router.is_mouse_pressed()) {
		return;
	}
	const TypedArray<Window> windows = viewport->get_embedded_subwindows();
	for (int i = 0; i < windows.size(); ++i) {
		const Window *popup = Object::cast_to<Window>(windows[i]);
		if (popup && popup->is_visible() && popup->get_flag(Window::FLAG_POPUP) && popup->has_focus()) {
			input_router.cancel_mouse();
			return;
		}
	}
}

// Flattening can hoist a pressed view next to the focusable view that
// logically contains it, so earlier siblings under the pointer count as
// ancestors too.
Control *ReactNativeRootView::_focusable_at(Control *p_pressed, const Point2 &p_viewport_position) const {
	auto focusable = [&p_viewport_position](Control *p_control) {
		const Point2 local = p_control->get_global_transform_with_canvas().affine_inverse().xform(p_viewport_position);
		return p_control->is_visible_in_tree() && (p_control->get_focus_mode() == FOCUS_CLICK || p_control->get_focus_mode() == FOCUS_ALL) && Rect2(Point2(), p_control->get_size()).has_point(local);
	};
	for (Node *node = p_pressed; node && node != container; node = node->get_parent()) {
		Control *control = Object::cast_to<Control>(node);
		if (control && focusable(control)) {
			return control;
		}
		for (int i = node->get_index(true) - 1; i >= 0; --i) {
			Control *sibling = Object::cast_to<Control>(node->get_parent()->get_child(i, true));
			if (sibling && sibling->has_meta(RNComponentView::TAG_META) && focusable(sibling)) {
				return sibling;
			}
		}
	}
	return nullptr;
}

Dictionary ReactNativeRootView::attach_scene_binding(Object *p_target, const Ref<RNSceneBinding> &p_binding) {
	RNError error;
	if (contract) {
		return RNError::make(RNErrorCode::VALIDATION, vformat("component '%s' uses a contract", application_key), "scene.attach").to_dictionary();
	}
	auto attachment = std::make_shared<RNSceneAttachment>();
	if (p_binding.is_null() || !p_binding->compile(p_target, *attachment, error)) {
		if (!error.is_set()) {
			error = RNError::make(RNErrorCode::VALIDATION, "binding resource is required", "scene.attach");
		}
		return error.to_dictionary();
	}
	attachment->identity = next_binding_identity++;
	_disconnect_scene_target();
	scene_attachment = attachment;
	Node *node = Object::cast_to<Node>(p_target);
	scene_target_available = !node || node->is_inside_tree();
	if (node) {
		node->connect("tree_entered", callable_mp(this, &ReactNativeRootView::_scene_target_changed).bind(true));
		node->connect("tree_exiting", callable_mp(this, &ReactNativeRootView::_scene_target_changed).bind(false));
	}
	_scene_target_changed(scene_target_available);
	return Dictionary();
}

void ReactNativeRootView::detach_scene_binding() {
	_disconnect_scene_target();
	scene_attachment.reset();
	_scene_target_changed(false);
}

bool ReactNativeRootView::complete_alert(const String &p_request, const Dictionary &p_result) {
	RNError error;
	return GodotAlerts::get_singleton() && GodotAlerts::get_singleton()->complete_for(ObjectID(get_instance_id()), p_request, p_result, error);
}

void ReactNativeRootView::_disconnect_scene_target() {
	Node *node = scene_attachment ? Object::cast_to<Node>(ObjectDB::get_instance(scene_attachment->target)) : nullptr;
	if (!node) {
		return;
	}
	for (const auto &entry : { std::pair<const char *, bool>("tree_entered", true), { "tree_exiting", false } }) {
		const Callable callback = callable_mp(this, &ReactNativeRootView::_scene_target_changed).bind(entry.second);
		if (node->is_connected(entry.first, callback)) {
			node->disconnect(entry.first, callback);
		}
	}
}

void ReactNativeRootView::_scene_target_changed(bool p_available) {
	scene_target_available = p_available;
	if (surface_id != 0 && ReactNativeHost::get_singleton()) {
		ReactNativeHost::get_singleton()->scene_binding_changed(surface_id);
	}
}
