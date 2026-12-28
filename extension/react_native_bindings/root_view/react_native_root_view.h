#pragma once

#include "../godot_compat.h"
#include "../host/rn_held_messages.h"
#include "../input/rn_input_router.h"
#include "../interop/rn_component_contract.h"
#include "../interop/rn_scene_binding.h"
#include "../mounting/rn_mounting_manager.h"

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/node.hpp>

#include <memory>

// How far inside each edge of a root, in points, the display's safe area starts.
struct RNSafeAreaInsets {
	double top = 0;
	double left = 0;
	double bottom = 0;
	double right = 0;

	bool operator==(const RNSafeAreaInsets &) const = default;
};

// What JavaScript sees of a root through useGodotRootState().
struct RNRootState {
	bool visible = false;
	bool processing = false;
	bool focused = false;
	RNSafeAreaInsets safe_area_insets;

	bool operator==(const RNRootState &) const = default;
};

// Holds a root's views and reads the input of the root's viewport. Godot calls a
// script's virtual methods instead of an extension class's own, and a script on
// the root can't replace this internal child's. Only its views are under the
// pointer, so what lies behind the root gets the input between them.
class RNRootContainer : public Control {
	GDCLASS(RNRootContainer, Control);

protected:
	static void _bind_methods() {}

public:
	RNRootContainer();
	bool _has_point(const Point2 &p_point) const override { return false; }
	void _input(const Ref<InputEvent> &p_event) override;
	void _gui_input(const Ref<InputEvent> &p_event) override;
};

// Hosts one React Native surface. The surface restarts with a new id whenever
// the root re-enters the tree, reloads, or changes its application key or
// initial properties.
class ReactNativeRootView : public Control {
	GDCLASS(ReactNativeRootView, Control);

public:
	// Which axes React sizes to the content, as RCTRootViewSizeFlexibility does.
	enum FitContent {
		FIT_CONTENT_NONE,
		FIT_CONTENT_WIDTH,
		FIT_CONTENT_HEIGHT,
		FIT_CONTENT_BOTH,
	};

private:
	String application_key = "GodotApp";
	Dictionary initial_properties;
	FitContent fit_content = FIT_CONTENT_NONE;
	Size2 content_size;
	bool editor_preview = true;
	bool took_back_press = false;
	RNRootState reported_state;
	Ref<RNComponentContract> contract_resource;
	std::shared_ptr<const RNCompiledContract> contract;
	Dictionary contract_values;
	String contract_error;
	// The argument names of each event signal the contract added.
	HashMap<StringName, Vector<StringName>> contract_signals;
	bool contract_flush_pending = false;
	facebook::react::SurfaceId surface_id = 0;
	RNHeldMessages held_messages;
	RNRootContainer *container = nullptr;
	std::shared_ptr<RNComponentViewRegistry> views;
	RNInputRouter input_router;
	uint64_t input_serial = 1;
	uint64_t claimed_input_serial = 0;
	// Whether the claimed event has a React target, which keeps it from the game.
	bool claimed_target_valid = false;
	Callable alert_handler;
	std::shared_ptr<const RNSceneAttachment> scene_attachment;
	uint64_t next_binding_identity = 1;
	bool scene_target_available = false;
	bool layout_pending = false;
	bool theme_pending = false;
	Transform2D laid_out_transform;
	// Whether the canvas showed the root rotated then.
	bool rotated = false;

	void _connect_input(RNComponentView *p_view);
	void _connect_control(Control *p_control);
	void _route_unclaimed_motion(const Ref<InputEvent> &p_event, uint64_t p_serial, uint64_t p_viewport_id);
	void _accept_claimed_press(const Ref<InputEvent> &p_event);
	void _route(const Ref<InputEvent> &p_event, RNComponentView *p_view, Viewport *p_viewport);
	RNComponentView *_view_inside_clips(RNComponentView *p_view, const Point2 &p_canvas_point) const;
	void _cancel_mouse_taken_by_popup(uint64_t p_viewport_id);
	void _release_focus(Window *p_window);
	Control *_focusable_at(Control *p_pressed, const Point2 &p_viewport_position) const;
	void _disconnect_scene_target();
	void _scene_target_changed(bool p_available);
	void _surface_changed();
	void _surface_moved();
	void _queue_layout();
	void _update_layout();
	void _content_size_changed(const Size2 &p_size);
	void _state_changed();
	RNSafeAreaInsets _safe_area_insets() const;
	void _viewport_resized();
	void _connect_window(bool p_connect);
	bool _is_running() const;
	void _draw_placeholder();
	void _load_contract();
	void _apply_contract();
	void _fit_contract_values();
	bool _contract_free_on_script(const RNCompiledContract &p_contract, RNError &r_error) const;
	void _contract_values_changed();
	void _flush_contract();

protected:
	static void _bind_methods();
	void _notification(int p_what);
	bool _set(const StringName &p_name, const Variant &p_value);
	bool _get(const StringName &p_name, Variant &r_value) const;
	void _get_property_list(List<PropertyInfo> *p_list) const;

public:
	ReactNativeRootView();
	~ReactNativeRootView() override;

	void set_application_key(const String &p_key);
	String get_application_key() const { return application_key; }
	void set_initial_properties(const Dictionary &p_properties);
	Dictionary get_initial_properties() const { return initial_properties; }
	void set_fit_content(FitContent p_fit);
	FitContent get_fit_content() const { return fit_content; }
	bool fits_width() const { return fit_content == FIT_CONTENT_WIDTH || fit_content == FIT_CONTENT_BOTH; }
	bool fits_height() const { return fit_content == FIT_CONTENT_HEIGHT || fit_content == FIT_CONTENT_BOTH; }
	void set_editor_preview(bool p_preview);
	bool is_editor_preview() const { return editor_preview; }
	Size2 _get_minimum_size() const override;
	RNRootState get_state() const;
	Node *get_native_node(const String &p_native_id) const;
	PackedStringArray _get_configuration_warnings() const override;
	void set_contract_values(const Dictionary &p_values);
	Dictionary get_contract_values() const { return contract_values; }
	// A contract component starts with its contract values as props.
	Dictionary get_surface_properties() const { return contract ? contract_values : initial_properties; }
	void post_message(const String &p_name, const Variant &p_payload);
	// The host calls this once the first effects of the root's components have run.
	void release_messages();
	void theme_metrics_changed(std::shared_ptr<const RNThemeMetrics> p_theme);
	int get_root_tag() const { return surface_id; }
	void flush_pending_updates();
	void reload();
	void set_alert_handler(const Callable &p_handler) { alert_handler = p_handler; }
	Callable get_alert_handler() const { return alert_handler; }
	bool complete_alert(const String &p_request, const Dictionary &p_result);
	Dictionary attach_scene_binding(Object *p_target, const Ref<RNSceneBinding> &p_binding);
	void detach_scene_binding();
	std::shared_ptr<const RNSceneAttachment> get_scene_attachment() const { return scene_target_available ? scene_attachment : nullptr; }

	std::shared_ptr<RNComponentViewRegistry> _attach_surface(facebook::react::SurfaceId p_surface, std::shared_ptr<const RNComponentViewFactories> p_factories, std::shared_ptr<const RNThemeMetrics> p_theme);
	void _detach_surface();
	void _begin_input(const Ref<InputEvent> &p_event, uint64_t p_viewport_id);
	// Whether React took this press for a view, which keeps it from the game.
	bool claims_press(const Ref<InputEvent> &p_event) const;
	// A press of ui_cancel, but not the one React Native returned to the game.
	bool is_back_press(const Ref<InputEvent> &p_event) const;
	// Keeps the press, and its release, from the game.
	void take_back_press(Viewport *p_viewport);
	void _on_host_gui_input(const Ref<InputEvent> &p_event, uint64_t p_control_id);
	RNComponentView *_box_only_target(RNComponentView *p_view) const;
};

VARIANT_ENUM_CAST(ReactNativeRootView::FitContent);
