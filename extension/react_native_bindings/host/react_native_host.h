#pragma once

#include "../interop/rn_scene_binding.h"
#include "../rn_godot.h"
#include "rn_frame_clock.h"
#include "rn_service_settings.h"

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/input_event_action.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/sub_viewport.hpp>
#include <react/renderer/core/ReactPrimitives.h>

#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>

class ReactNativeRootView;
class RNHostInstance;
class RNAsyncStorageState;
class RNThemeMetricsStore;
struct RNThemeMetrics;

// Forwards application pause and resume, which only nodes receive.
class RNHostLifecycle : public Node {
	GDCLASS(RNHostLifecycle, Node);

protected:
	static void _bind_methods() {}
	void _notification(int p_what);
};

// Completes once with the value a ReactNativeHost.evaluate() call produced,
// or whether a load_segment() call succeeded.
class RNEvaluation : public RefCounted {
	GDCLASS(RNEvaluation, RefCounted);

protected:
	static void _bind_methods();
};

// Runs React Native for every ReactNativeRootView: one RNHostInstance with its
// upstream ReactHost, JS thread and Godot services, and the per-frame work that
// applies JS results on the main thread. A hard reload replaces the instance and
// tears the old one down in the background.
struct RNTouchTable;

class ReactNativeHost : public Object {
	GDCLASS(ReactNativeHost, Object);

	static ReactNativeHost *singleton;

	std::shared_ptr<RNThemeMetricsStore> theme;
	std::shared_ptr<RNAsyncStorageState> async_storage;
	// Outlives reloads; a stopping surface cancels its root's contacts.
	std::shared_ptr<RNTouchTable> touch_table;
	RNServiceSettings settings;
	std::shared_ptr<RNHostInstance> instance;
	Vector<std::shared_ptr<RNHostInstance>> retiring;

	Vector<ObjectID> roots;
	HashMap<facebook::react::SurfaceId, ObjectID> surfaces;
	facebook::react::SurfaceId next_surface_id = 1;
	uint64_t generation = 0;
	uint64_t theme_revision = 0;
	uint64_t theme_captures = 0;
	ObjectID lifecycle_node;
	bool frame_connected = false;
	bool processing_frame = false;
	bool stopping_roots = false;
	RNFrameStart frame_start;
	RNRecentTimes<8> render_times;
	RNRecentTimes<8> after_drain_times;
	uint64_t drained_usec = 0;
	bool measuring_render = false;
	// Whether the viewports were last set to measure their render times.
	bool measures_render = false;
	// Whether the main thread renders, and so can time the render, which is fixed at startup.
	bool renders_on_main_thread = false;
	RID root_viewport;
	std::deque<std::function<void()>> deferred;
	HashMap<uint64_t, Ref<RNEvaluation>> evaluations;
	HashSet<uint64_t> segment_loads;
	Vector<String> loaded_segments;
	uint64_t next_evaluation = 1;
	HashMap<String, std::shared_ptr<const RNSceneAttachment>> modules;
	HashMap<String, ObjectID> viewports;
	uint64_t next_module_identity = 1;
	bool takes_back_press = false;
	bool project_quits_on_go_back = true;
	bool back_press_quits = false;
	Ref<InputEventAction> default_back_press;
	Vector<String> scene_loads;

	mutable std::mutex error_mutex;
	String last_error;
	uint64_t error_generation = 0;

	bool _start();
	void _retire();
	void _sync_back_press();
	void _finish_retired();
	void _start_surface(ReactNativeRootView *p_root);
	void _publish_theme(ReactNativeRootView *p_root, facebook::react::SurfaceId p_surface);
	void _stop_surface(ReactNativeRootView *p_root, bool p_stop_react = true);
	void _process_frame();
	void _for_each_root(const std::function<void(ReactNativeRootView *)> &p_visit);
	void _measure_render_times();
	void _record_render_time();
	void _record_after_drain();
	void _physics_frame();
	void _start_frame();
	void _window_input(const Ref<InputEvent> &p_event);
	void _theme_changed();
	void _bundle_changed(const String &p_path, const PackedByteArray &p_content, bool p_exists);
	void _record_error(uint64_t p_generation, const String &p_error);
	void _finish_evaluation(uint64_t p_id, const Variant &p_result);
	void _module_node_moved(const String &p_name, uint64_t p_identity);
	void _follow_module_node(const String &p_name, bool p_follow);
	bool _defer(std::function<void()> p_task);
	void _update_suspension();
	void _settings_changed();
	void _register_monitors();
	RNThemeMetrics _capture_theme(Control *p_owner, uint64_t p_revision);
	double _monitor(int p_monitor) const;
	Signal _completion(std::function<void(std::function<void(const Variant &)>)> p_start);

protected:
	static void _bind_methods();

public:
	void drain_after_process();
	ReactNativeHost();
	~ReactNativeHost() override;
	static ReactNativeHost *get_singleton() { return singleton; }
	const std::shared_ptr<RNTouchTable> &get_touch_table() const { return touch_table; }

	Signal evaluate(const String &p_code);
	Signal load_segment(const String &p_path);
	uint64_t get_generation() const { return generation; }
	// Sends a notification to every node under the roots.
	void notify_roots(int p_what);
	String get_last_error() const;
	Dictionary get_service_stats() const;
	void reload();
	void open_debugger();
	void set_application_paused(bool p_paused);
	void collect_garbage();
	Signal write_heap_snapshot(const String &p_path);
	void start_js_profiler(double p_frequency_hz);
	Signal stop_js_profiler(const String &p_path);
	void notify_memory_pressure();
	void display_changed();
	Rect2 get_safe_area() const;
	void locale_changed();

	void register_root(ReactNativeRootView *p_root);
	void unregister_root(ReactNativeRootView *p_root);
	void restart_root(ReactNativeRootView *p_root);
	// p_theme is false when the root only moved, which leaves its theme as it was.
	void update_root_layout(ReactNativeRootView *p_root, bool p_theme = true);
	void scene_binding_changed(facebook::react::SurfaceId p_surface);
	void root_state_changed(ReactNativeRootView *p_root);
	void root_drag_changed(ReactNativeRootView *p_root, const Variant &p_data);
	void post_message(const String &p_name, const Variant &p_payload);
	Dictionary register_module(const String &p_name, Object *p_target, const Ref<RNSceneBinding> &p_binding);
	void unregister_module(const String &p_name);
	std::shared_ptr<const RNSceneAttachment> find_module(const String &p_name) const;
	void register_viewport(const String &p_name, SubViewport *p_viewport);
	void unregister_viewport(const String &p_name);
	SubViewport *find_viewport(const String &p_name) const;
	void send_message(std::optional<int> p_root_tag, const String &p_name, const Variant &p_payload);
	bool handles_back_press() const;
	void go_back();
	void back_pressed(bool p_go_back_request);
	void invoke_default_back_press();
	bool is_default_back_press(const Ref<InputEvent> &p_event) const { return p_event.ptr() == default_back_press.ptr(); }
	// Collects a threaded scene load once it finishes, after its view gave up on it.
	void collect_scene_load(const String &p_path) { scene_loads.push_back(p_path); }
	ReactNativeRootView *find_root(facebook::react::SurfaceId p_surface) const;
	void shutdown();
};
