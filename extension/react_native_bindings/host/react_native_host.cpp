#include "react_native_host.h"

#include "../components/rn_presentation_control.h"
#include "../components/rn_resource_requests.h"
#include "../components/rn_theme_metrics.h"
#include "../godot_compat.h"
#include "../input/rn_touch_table.h"
#include "../root_view/react_native_root_view.h"
#include "../singletons/react_native_file_singleton.h"
#include "../turbomodules/rn_async_storage_module.h"
#include "rn_host_instance.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/performance.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/classes/window.hpp>

#include <algorithm>
#include <chrono>
#include <mutex>

using namespace facebook::react;

void RNHostLifecycle::_notification(int p_what) {
	ReactNativeHost *host = ReactNativeHost::get_singleton();
	if (!host) {
		return;
	}
	if (RNDisplayReadings::invalidated_by(p_what)) {
		host->display_changed();
	}
	if (p_what == NOTIFICATION_TRANSLATION_CHANGED) {
		host->locale_changed();
	}
	if (p_what == NOTIFICATION_APPLICATION_PAUSED || p_what == NOTIFICATION_APPLICATION_RESUMED) {
		host->set_application_paused(p_what == NOTIFICATION_APPLICATION_PAUSED);
	} else if (p_what == NOTIFICATION_OS_MEMORY_WARNING) {
		host->notify_memory_pressure();
	} else if (p_what == NOTIFICATION_PROCESS) {
		host->drain_after_process();
	} else if (p_what == NOTIFICATION_WM_GO_BACK_REQUEST) {
		host->go_back();
	}
}

void RNEvaluation::_bind_methods() {
	ADD_SIGNAL(MethodInfo("completed", PropertyInfo(Variant::NIL, "result", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NIL_IS_VARIANT)));
}

ReactNativeHost *ReactNativeHost::singleton = nullptr;

ReactNativeHost::ReactNativeHost() {
	singleton = this;
	theme = std::make_shared<RNThemeMetricsStore>();
	touch_table = std::make_shared<RNTouchTable>();
	if (ReactNativeFileSingleton *files = ReactNativeFileSingleton::get_singleton()) {
		files->connect("react_native_file_changed", callable_mp(this, &ReactNativeHost::_bundle_changed));
	}
	ProjectSettings::get_singleton()->connect("settings_changed", callable_mp(this, &ReactNativeHost::_settings_changed));
}

ReactNativeHost::~ReactNativeHost() {
	shutdown();
	ProjectSettings::get_singleton()->disconnect("settings_changed", callable_mp(this, &ReactNativeHost::_settings_changed));
	if (ReactNativeFileSingleton *files = ReactNativeFileSingleton::get_singleton()) {
		files->disconnect("react_native_file_changed", callable_mp(this, &ReactNativeHost::_bundle_changed));
	}
	singleton = nullptr;
}

void ReactNativeHost::_bind_methods() {
	ClassDB::bind_method(D_METHOD("evaluate", "code"), &ReactNativeHost::evaluate);
	ClassDB::bind_method(D_METHOD("load_segment", "path"), &ReactNativeHost::load_segment);
	ClassDB::bind_method(D_METHOD("get_generation"), &ReactNativeHost::get_generation);
	ClassDB::bind_method(D_METHOD("get_last_error"), &ReactNativeHost::get_last_error);
	ClassDB::bind_method(D_METHOD("get_service_stats"), &ReactNativeHost::get_service_stats);
	ClassDB::bind_method(D_METHOD("reload"), &ReactNativeHost::reload);
	ClassDB::bind_method(D_METHOD("open_debugger"), &ReactNativeHost::open_debugger);
	ClassDB::bind_method(D_METHOD("collect_garbage"), &ReactNativeHost::collect_garbage);
	ClassDB::bind_method(D_METHOD("write_heap_snapshot", "path"), &ReactNativeHost::write_heap_snapshot);
	ClassDB::bind_method(D_METHOD("start_js_profiler", "frequency_hz"), &ReactNativeHost::start_js_profiler, DEFVAL(1000.0));
	ClassDB::bind_method(D_METHOD("stop_js_profiler", "path"), &ReactNativeHost::stop_js_profiler);
	ClassDB::bind_method(D_METHOD("notify_memory_pressure"), &ReactNativeHost::notify_memory_pressure);
	ClassDB::bind_method(D_METHOD("post_message", "name", "payload"), &ReactNativeHost::post_message, DEFVAL(Variant()));
	ClassDB::bind_method(D_METHOD("register_module", "name", "target", "binding"), &ReactNativeHost::register_module);
	ClassDB::bind_method(D_METHOD("unregister_module", "name"), &ReactNativeHost::unregister_module);
	ClassDB::bind_method(D_METHOD("register_viewport", "name", "viewport"), &ReactNativeHost::register_viewport);
	ClassDB::bind_method(D_METHOD("unregister_viewport", "name"), &ReactNativeHost::unregister_viewport);
	ADD_SIGNAL(MethodInfo("viewport_changed", PropertyInfo(Variant::STRING, "name")));
	ADD_SIGNAL(MethodInfo("message_received", PropertyInfo(Variant::STRING, "name"), PropertyInfo(Variant::NIL, "payload", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NIL_IS_VARIANT)));
}

void ReactNativeHost::_record_error(uint64_t p_generation, const String &p_error) {
	std::lock_guard lock(error_mutex);
	if (p_generation == error_generation) {
		last_error = p_error;
	}
}

String ReactNativeHost::get_last_error() const {
	std::lock_guard lock(error_mutex);
	return last_error;
}

Dictionary ReactNativeHost::get_service_stats() const {
	Dictionary stats = instance ? instance->stats() : Dictionary();
	if (instance) {
		stats["theme_captures"] = int64_t(theme_captures);
		stats["frame_render_usec"] = int64_t(render_times.longest_usec());
		stats["frame_after_drain_usec"] = int64_t(after_drain_times.longest_usec());
	}
	return stats;
}

bool ReactNativeHost::_start() {
	if (instance) {
		return true;
	}
	SceneTree *tree = SceneTree::get_singleton();
	ERR_FAIL_COND_V_MSG(!tree || !tree->get_root(), false, "React Native needs a SceneTree.");
	RNError error;
	if (!RNServiceSettings::snapshot(settings, error)) {
		_record_error(generation, error.describe());
		ERR_PRINT(error.describe());
		return false;
	}
	ReactNativeFileSingleton *files = ReactNativeFileSingleton::get_singleton();
	const String bundle = files ? files->get_monitored_file() : String();
	if (!settings.dev_server.enabled && (!files || !files->has_file())) {
		_record_error(generation, vformat("React Native bundle '%s' is missing.", bundle));
		ERR_PRINT(get_last_error());
		return false;
	}
	if (!frame_connected) {
		tree->connect("process_frame", callable_mp(this, &ReactNativeHost::_process_frame));
		// Godot routes input and runs game code at several points of a frame, so
		// the host hands JavaScript its events at each of them.
		tree->connect("physics_frame", callable_mp(this, &ReactNativeHost::_physics_frame));
		tree->get_root()->connect("window_input", callable_mp(this, &ReactNativeHost::_window_input));
		RenderingServer::get_singleton()->connect("frame_pre_draw", callable_mp(this, &ReactNativeHost::_record_after_drain));
		renders_on_main_thread = RenderingServer::get_singleton()->is_on_render_thread();
		root_viewport = tree->get_root()->get_viewport_rid();
		if (renders_on_main_thread) {
			RenderingServer::get_singleton()->connect("frame_post_draw", callable_mp(this, &ReactNativeHost::_record_render_time));
		}
		frame_connected = true;
	}
	_register_monitors();
	if (!ObjectDB::get_instance(lifecycle_node)) {
		RNHostLifecycle *lifecycle = memnew(RNHostLifecycle);
		// Processed after every other node, also while the game is paused.
		lifecycle->set_process_mode(Node::PROCESS_MODE_ALWAYS);
		lifecycle->set_process_priority(INT32_MAX);
		lifecycle->set_process(true);
		lifecycle_node = lifecycle->get_instance_id();
		tree->get_root()->call_deferred("add_child", lifecycle, false, Node::INTERNAL_MODE_BACK);
	}
	// The root leaves the tree only when the game quits, once every node has
	// left it and before any is freed. Godot frees TextServer's fallback fonts
	// next, so the JS thread must not be laying out text anymore.
	if (!tree->get_root()->is_connected(SNAME("tree_exited"), callable_mp(this, &ReactNativeHost::shutdown))) {
		tree->get_root()->connect(SNAME("tree_exited"), callable_mp(this, &ReactNativeHost::shutdown));
	}
	if (!roots.is_empty()) {
		if (Control *theme_owner = Object::cast_to<Control>(ObjectDB::get_instance(roots[0]))) {
			theme->publish(_capture_theme(theme_owner, ++theme_revision));
		}
	}

	++generation;
	{
		std::lock_guard lock(error_mutex);
		error_generation = generation;
		last_error = String();
	}
	RNHostInstance::Setup setup;
	setup.settings = settings;
	setup.theme = theme;
	if (!async_storage) {
		async_storage = std::make_shared<RNAsyncStorageState>();
	}
	setup.async_storage = async_storage;
	setup.generation = generation;
	setup.find_root = [this](SurfaceId p_surface) { return find_root(p_surface); };
	setup.find_module = [this](const String &p_name) { return find_module(p_name); };
	setup.on_error = [this, current = generation](const String &p_error) { _record_error(current, p_error); };
	setup.reload = [this] { reload(); };
	instance = std::make_shared<RNHostInstance>(setup);
	if (!instance->load_script(bundle)) {
		_record_error(generation, vformat("React Native bundle '%s' could not be loaded.", bundle));
		ERR_PRINT(get_last_error());
	}
	for (const String &segment : loaded_segments) {
		instance->load_segment(segment, nullptr);
	}
	_update_suspension();
	return true;
}

// The retired instance stops reaching Godot here, and its runtime finishes its
// own teardown on another thread while the next instance already runs.
void ReactNativeHost::_retire() {
	if (!instance) {
		return;
	}
	std::vector<SurfaceId> stopped;
	stopping_roots = true;
	_for_each_root([&](ReactNativeRootView *p_root) {
		if (p_root->get_root_tag() != 0) {
			stopped.push_back(p_root->get_root_tag());
			_stop_surface(p_root, false);
		}
	});
	stopping_roots = false;
	// A pending segment load fails with its runtime, and the next one loads
	// only the segments that had loaded.
	for (const KeyValue<uint64_t, Ref<RNEvaluation>> &entry : evaluations) {
		callable_mp(this, &ReactNativeHost::_finish_evaluation).call_deferred(entry.key, segment_loads.has(entry.key) ? Variant(false) : Variant());
	}
	instance->retire(std::move(stopped));
	retiring.push_back(instance);
	instance.reset();
}

void ReactNativeHost::_finish_retired() {
	for (int i = retiring.size() - 1; i >= 0; --i) {
		if (retiring[i]->is_finished()) {
			retiring[i]->finish(std::chrono::milliseconds::zero());
			retiring.remove_at(i);
		}
	}
}

// Stopping a root can run game code that moves it in the tree. It may have started
// again by then, and a root moved while the runtime retires starts on the next one.
void ReactNativeHost::_start_surface(ReactNativeRootView *p_root) {
	if (stopping_roots || p_root->get_root_tag() != 0) {
		return;
	}
	const SurfaceId surface = next_surface_id;
	next_surface_id += 10;
	surfaces[surface] = p_root->get_instance_id();
	_publish_theme(p_root, surface);
	instance->start_surface(p_root, surface);
}

// A new revision means a different theme, so text measured with an earlier one
// is measured again and views apply it.
void ReactNativeHost::_publish_theme(ReactNativeRootView *p_root, SurfaceId p_surface) {
	theme->publish(p_surface, _capture_theme(p_root, ++theme_revision));
	const std::shared_ptr<const RNThemeMetrics> metrics = theme->get(p_surface);
	if (metrics->revision == theme_revision) {
		p_root->theme_metrics_changed(metrics);
	}
}

void ReactNativeHost::_stop_surface(ReactNativeRootView *p_root, bool p_stop_react) {
	const SurfaceId surface = p_root->get_root_tag();
	if (surface == 0) {
		return;
	}
	if (instance) {
		instance->stop_surface(p_root, p_stop_react);
	} else {
		p_root->_detach_surface();
	}
	surfaces.erase(surface);
	theme->forget(surface);
}

bool ReactNativeHost::_defer(std::function<void()> p_task) {
	if (!processing_frame) {
		return false;
	}
	deferred.push_back(std::move(p_task));
	return true;
}

void ReactNativeHost::register_root(ReactNativeRootView *p_root) {
	const ObjectID id(p_root->get_instance_id());
	if (_defer([this, id] {
			if (ReactNativeRootView *root = Object::cast_to<ReactNativeRootView>(ObjectDB::get_instance(id)); root && root->is_inside_tree()) {
				register_root(root);
			}
		})) {
		return;
	}
	if (!roots.has(id)) {
		roots.push_back(id);
	}
	if (_start()) {
		_start_surface(p_root);
	}
	_update_suspension();
}

void ReactNativeHost::unregister_root(ReactNativeRootView *p_root) {
	_stop_surface(p_root);
	roots.erase(ObjectID(p_root->get_instance_id()));
	_update_suspension();
}

void ReactNativeHost::restart_root(ReactNativeRootView *p_root) {
	const ObjectID id(p_root->get_instance_id());
	if (_defer([this, id] {
			if (ReactNativeRootView *root = Object::cast_to<ReactNativeRootView>(ObjectDB::get_instance(id)); root && root->is_inside_tree()) {
				restart_root(root);
			}
		})) {
		return;
	}
	_stop_surface(p_root);
	if (roots.has(id) && _start()) {
		_start_surface(p_root);
	}
}

RNThemeMetrics ReactNativeHost::_capture_theme(Control *p_owner, uint64_t p_revision) {
	++theme_captures;
	return RNThemeMetrics::capture(p_owner, p_revision);
}

void ReactNativeHost::update_root_layout(ReactNativeRootView *p_root, bool p_theme) {
	if (!instance || p_root->get_root_tag() == 0) {
		return;
	}
	if (p_theme) {
		if (!roots.is_empty() && roots[0] == ObjectID(p_root->get_instance_id())) {
			theme->publish(_capture_theme(p_root, ++theme_revision));
		}
		_publish_theme(p_root, p_root->get_root_tag());
	}
	instance->update_layout(p_root);
}

void ReactNativeHost::scene_binding_changed(SurfaceId p_surface) {
	if (instance) {
		instance->scene_binding_changed(p_surface);
	}
}

void ReactNativeHost::root_drag_changed(ReactNativeRootView *p_root, const Variant &p_data) {
	if (instance && p_root->get_root_tag() != 0) {
		instance->root_drag_changed(p_root->get_root_tag(), p_data);
	}
}

void ReactNativeHost::root_state_changed(ReactNativeRootView *p_root) {
	if (instance && p_root->get_root_tag() != 0) {
		instance->root_state_changed(p_root->get_root_tag(), p_root->get_state());
	}
	_update_suspension();
}

// JavaScript stops while no root can process, as paused nodes do; an empty
// scene keeps it running, so evaluate() and starting roots still work.
void ReactNativeHost::_update_suspension() {
	if (!instance) {
		return;
	}
	bool processing = roots.is_empty();
	for (const ObjectID &id : roots) {
		const ReactNativeRootView *root = Object::cast_to<ReactNativeRootView>(ObjectDB::get_instance(id));
		processing = processing || (root && root->is_inside_tree() && root->can_process());
	}
	instance->set_suspended(!processing);
}

// Modules belong to the host rather than a runtime, so they survive reloads.
Dictionary ReactNativeHost::register_module(const String &p_name, Object *p_target, const Ref<RNSceneBinding> &p_binding) {
	RNError error;
	auto attachment = std::make_shared<RNSceneAttachment>();
	if (p_name.is_empty()) {
		error = RNError::make(RNErrorCode::VALIDATION, "module name is required", "registerModule", "name");
	} else if (p_binding.is_null()) {
		error = RNError::make(RNErrorCode::VALIDATION, "binding resource is required", "registerModule", "binding");
	} else {
		p_binding->compile(p_target, *attachment, error);
	}
	if (error.is_set()) {
		return error.to_dictionary();
	}
	attachment->identity = next_module_identity++;
	_follow_module_node(p_name, false);
	modules[p_name] = attachment;
	_follow_module_node(p_name, true);
	if (instance) {
		instance->module_changed(p_name);
	}
	return Dictionary();
}

// A node outside the tree is no module target, so readiness follows the node.
void ReactNativeHost::_follow_module_node(const String &p_name, bool p_follow) {
	const std::shared_ptr<const RNSceneAttachment> *module = modules.getptr(p_name);
	Node *node = module ? Object::cast_to<Node>(ObjectDB::get_instance((*module)->target)) : nullptr;
	if (!node) {
		return;
	}
	const Callable moved = callable_mp(this, &ReactNativeHost::_module_node_moved).bind(p_name, (*module)->identity);
	for (const StringName &signal : { SNAME("tree_entered"), SNAME("tree_exited") }) {
		if (p_follow) {
			node->connect(signal, moved);
		} else if (node->is_connected(signal, moved)) {
			node->disconnect(signal, moved);
		}
	}
}

void ReactNativeHost::_module_node_moved(const String &p_name, uint64_t p_identity) {
	const std::shared_ptr<const RNSceneAttachment> *module = modules.getptr(p_name);
	if (module && (*module)->identity == p_identity && instance) {
		instance->module_changed(p_name);
	}
}

// Names belong to the host, as modules do, so they survive hard reloads, and
// views showing a name follow it to whichever viewport it means next.
void ReactNativeHost::register_viewport(const String &p_name, SubViewport *p_viewport) {
	ERR_FAIL_NULL(p_viewport);
	viewports[p_name] = p_viewport->get_instance_id();
	emit_signal(SNAME("viewport_changed"), p_name);
}

void ReactNativeHost::unregister_viewport(const String &p_name) {
	if (viewports.erase(p_name)) {
		emit_signal(SNAME("viewport_changed"), p_name);
	}
}

SubViewport *ReactNativeHost::find_viewport(const String &p_name) const {
	const ObjectID *found = viewports.getptr(p_name);
	return found ? Object::cast_to<SubViewport>(ObjectDB::get_instance(*found)) : nullptr;
}

void ReactNativeHost::unregister_module(const String &p_name) {
	_follow_module_node(p_name, false);
	if (modules.erase(p_name) && instance) {
		instance->module_changed(p_name);
	}
}

std::shared_ptr<const RNSceneAttachment> ReactNativeHost::find_module(const String &p_name) const {
	const std::shared_ptr<const RNSceneAttachment> *module = modules.getptr(p_name);
	return module ? *module : nullptr;
}

void ReactNativeHost::_settings_changed() {
	RNError error;
	if (!RNServiceSettings::read_max_frame_wait(settings.max_frame_wait, error)) {
		ERR_PRINT(error.describe());
	}
	if (instance) {
		instance->settings_changed();
	}
	const bool fast_refresh = rn_global_get("react_native/dev_server/fast_refresh");
	if (instance && fast_refresh != settings.dev_server.fast_refresh) {
		settings.dev_server.fast_refresh = fast_refresh;
		instance->set_fast_refresh(fast_refresh);
	}
}

void ReactNativeHost::post_message(const String &p_name, const Variant &p_payload) {
	send_message(std::nullopt, p_name, p_payload);
}

void ReactNativeHost::send_message(std::optional<int> p_root_tag, const String &p_name, const Variant &p_payload) {
	if (!instance) {
		WARN_PRINT(vformat("The message '%s' was dropped because React Native is not running.", p_name));
		return;
	}
	instance->send_message(p_root_tag, p_name, p_payload);
}

bool ReactNativeHost::handles_back_press() const {
	return instance && instance->handles_back_press();
}

void ReactNativeHost::go_back() {
	if (RNModalControl *modal = RNModalControl::last_shown()) {
		modal->request_close();
	} else if (handles_back_press()) {
		back_pressed(true);
	}
}

void ReactNativeHost::back_pressed(bool p_go_back_request) {
	if (instance) {
		back_press_quits = p_go_back_request && project_quits_on_go_back;
		instance->back_pressed();
	}
}

// No BackHandler listener handled the last back press, so Godot gets what it
// would have had without them: Android's back quits when the project says
// so, and ui_cancel reaches the game.
void ReactNativeHost::invoke_default_back_press() {
	if (back_press_quits) {
		SceneTree::get_singleton()->quit();
		return;
	}
	default_back_press.instantiate();
	default_back_press->set_action(SNAME("ui_cancel"));
	default_back_press->set_pressed(true);
	Input::get_singleton()->parse_input_event(default_back_press);
	Ref<InputEventAction> release = default_back_press->duplicate();
	release->set_pressed(false);
	Input::get_singleton()->parse_input_event(release);
}

// SceneTree quits on Android's back button by itself, before JavaScript can
// handle it, so it doesn't while a Modal is open or BackHandler has listeners.
void ReactNativeHost::_sync_back_press() {
	if ((RNModalControl::last_shown() || handles_back_press()) == takes_back_press) {
		return;
	}
	SceneTree *tree = SceneTree::get_singleton();
	if (!tree) {
		return;
	}
	takes_back_press = !takes_back_press;
	if (takes_back_press) {
		project_quits_on_go_back = tree->is_quit_on_go_back();
		tree->set_quit_on_go_back(false);
	} else {
		tree->set_quit_on_go_back(project_quits_on_go_back);
	}
}

ReactNativeRootView *ReactNativeHost::find_root(SurfaceId p_surface) const {
	const ObjectID *id = surfaces.getptr(p_surface);
	return id ? Object::cast_to<ReactNativeRootView>(ObjectDB::get_instance(*id)) : nullptr;
}

void ReactNativeHost::reload() {
	// Game code that runs while a reload stops the roots gets that reload.
	if (stopping_roots) {
		return;
	}
	if (_defer([this] { reload(); })) {
		return;
	}
	_retire();
	if (!_start()) {
		return;
	}
	_for_each_root([this](ReactNativeRootView *p_root) { _start_surface(p_root); });
}

void ReactNativeHost::open_debugger() {
	if (instance) {
		instance->open_debugger();
	}
}

void ReactNativeHost::_bundle_changed(const String &, const PackedByteArray &, bool) {
	if (instance || !roots.is_empty()) {
		reload();
	}
}

void ReactNativeHost::set_application_paused(bool p_paused) {
	if (instance) {
		instance->set_paused(p_paused);
	}
}

void ReactNativeHost::_start_frame() {
	frame_start.reached(Engine::get_singleton()->get_process_frames(), Time::get_singleton()->get_ticks_usec());
}

void ReactNativeHost::_window_input(const Ref<InputEvent> &) {
	_start_frame();
}

void ReactNativeHost::_physics_frame() {
	_start_frame();
	if (instance) {
		instance->induce_events();
	}
}

// Runs from the node that processes last, so what React mounts here is in place
// before Godot flushes its message queue and draws the frame. The frame wait
// leaves time for the render and for what Godot runs between the drain and the
// render: the redraws and resizes that mounting queued, and the game's timers,
// tweens and deferred calls.
void ReactNativeHost::drain_after_process() {
	_for_each_root([](ReactNativeRootView *p_root) { p_root->flush_pending_updates(); });
	if (instance) {
		instance->induce_events();
		instance->drain_after_process(frame_start.usec(), settings.max_frame_wait, render_times.longest_usec() + after_drain_times.longest_usec());
		_measure_render_times();
		drained_usec = Time::get_singleton()->get_ticks_usec();
	}
}

void ReactNativeHost::_record_after_drain() {
	if (drained_usec != 0) {
		after_drain_times.record(Time::get_singleton()->get_ticks_usec() - drained_usec);
		drained_usec = 0;
	}
}

// Visits the roots registered now, as visiting one can remove others: it can run
// the game's signal handlers or free a scene that holds nested roots.
void ReactNativeHost::_for_each_root(const std::function<void(ReactNativeRootView *)> &p_visit) {
	const ::Vector<ObjectID> current = roots;
	for (const ObjectID &id : current) {
		ReactNativeRootView *root = Object::cast_to<ReactNativeRootView>(ObjectDB::get_instance(id));
		if (root && roots.has(id)) {
			p_visit(root);
		}
	}
}

void ReactNativeHost::notify_roots(int p_what) {
	_for_each_root([p_what](ReactNativeRootView *p_root) { p_root->propagate_notification(p_what); });
}

// The frame wait leaves the frame its render time, which only follows the wait
// when the main thread renders and a period paces the loop. Measuring makes
// Godot query the GPU's clock in every frame, so it turns off with the pacing. It
// turns on again at each frame, so a game that turns it off can't leave the reading stale.
void ReactNativeHost::_measure_render_times() {
	const bool measured = std::exchange(measures_render, settings.max_frame_wait > 0 && renders_on_main_thread && instance && instance->is_paced());
	measuring_render = measures_render;
	if (!measures_render && !measured) {
		return;
	}
	RenderingServer *rendering = RenderingServer::get_singleton();
	rendering->viewport_set_measure_render_time(root_viewport, measures_render);
	for (const KeyValue<String, ObjectID> &entry : viewports) {
		if (const SubViewport *viewport = Object::cast_to<SubViewport>(ObjectDB::get_instance(entry.value))) {
			rendering->viewport_set_measure_render_time(viewport->get_viewport_rid(), measures_render);
		}
	}
}

// Godot reads a viewport's render time back a few frames after it renders.
void ReactNativeHost::_record_render_time() {
	if (!measuring_render) {
		return;
	}
	measuring_render = false;
	const RenderingServer *rendering = RenderingServer::get_singleton();
	double render_ms = rendering->get_frame_setup_time_cpu() + rendering->viewport_get_measured_render_time_cpu(root_viewport);
	for (const KeyValue<String, ObjectID> &entry : viewports) {
		if (const SubViewport *viewport = Object::cast_to<SubViewport>(ObjectDB::get_instance(entry.value))) {
			render_ms += rendering->viewport_get_measured_render_time_cpu(viewport->get_viewport_rid());
		}
	}
	render_times.record(uint64_t(render_ms * 1000));
}

void ReactNativeHost::_process_frame() {
	// A frame that drained but didn't draw leaves nothing to measure.
	drained_usec = 0;
	_start_frame();
	std::deque<std::function<void()>> pending;
	pending.swap(deferred);
	for (const std::function<void()> &task : pending) {
		task();
	}
	processing_frame = true;
	if (instance) {
		instance->process_frame();
	}
	_finish_retired();
	_sync_back_press();
	RNResourceRequests::poll();
	for (int i = scene_loads.size() - 1; i >= 0; --i) {
		if (ResourceLoader::get_singleton()->load_threaded_get_status(scene_loads[i]) != ResourceLoader::THREAD_LOAD_IN_PROGRESS) {
			ResourceLoader::get_singleton()->load_threaded_get(scene_loads[i]);
			scene_loads.remove_at(i);
		}
	}
	processing_frame = false;
}

// Segments loaded at runtime, for example from a DLC pack, load again after
// every hard reload, in the order they first loaded.
Signal ReactNativeHost::load_segment(const String &p_path) {
	Ref<RNEvaluation> evaluation;
	evaluation.instantiate();
	const uint64_t id = next_evaluation++;
	evaluations[id] = evaluation;
	segment_loads.insert(id);
	const Signal completed(evaluation.ptr(), "completed");
	if (!_start()) {
		callable_mp(this, &ReactNativeHost::_finish_evaluation).call_deferred(id, false);
		return completed;
	}
	instance->load_segment(p_path, [this, id, p_path](bool p_ok) {
		if (p_ok && !loaded_segments.has(p_path)) {
			loaded_segments.push_back(p_path);
		}
		_finish_evaluation(id, p_ok);
	});
	return completed;
}

Signal ReactNativeHost::evaluate(const String &p_code) {
	Ref<RNEvaluation> evaluation;
	evaluation.instantiate();
	const uint64_t id = next_evaluation++;
	evaluations[id] = evaluation;
	const Signal completed(evaluation.ptr(), "completed");
	if (!_start()) {
		callable_mp(this, &ReactNativeHost::_finish_evaluation).call_deferred(id, Variant());
		return completed;
	}
	instance->evaluate(p_code, [this, id](const Variant &p_result) { _finish_evaluation(id, p_result); });
	return completed;
}

void ReactNativeHost::_finish_evaluation(uint64_t p_id, const Variant &p_result) {
	const Ref<RNEvaluation> *pending = evaluations.getptr(p_id);
	if (!pending) {
		return;
	}
	const Ref<RNEvaluation> evaluation = *pending;
	evaluations.erase(p_id);
	segment_loads.erase(p_id);
	evaluation->emit_signal("completed", p_result);
}

namespace {

struct MonitorInfo {
	const char *id;
	RNMonitor monitor;
	Performance::MonitorType type;
};

// Ids of two parts group under "react_native" in the editor's Monitors tab.
const MonitorInfo MONITORS[] = {
	{ "react_native/commit_ms", RNMonitor::COMMIT_MS, Performance::MONITOR_TYPE_TIME },
	{ "react_native/layout_ms", RNMonitor::LAYOUT_MS, Performance::MONITOR_TYPE_TIME },
	{ "react_native/mount_ms", RNMonitor::MOUNT_MS, Performance::MONITOR_TYPE_TIME },
	{ "react_native/main_thread_ms", RNMonitor::MAIN_THREAD_MS, Performance::MONITOR_TYPE_TIME },
	{ "react_native/transactions", RNMonitor::TRANSACTIONS, Performance::MONITOR_TYPE_QUANTITY },
	{ "react_native/sync_call_wait_ms", RNMonitor::SYNC_CALL_WAIT_MS, Performance::MONITOR_TYPE_TIME },
	{ "react_native/frame_wait_ms", RNMonitor::FRAME_WAIT_MS, Performance::MONITOR_TYPE_TIME },
	{ "react_native/js_heap_allocated", RNMonitor::JS_HEAP_ALLOCATED, Performance::MONITOR_TYPE_MEMORY },
	{ "react_native/js_heap_size", RNMonitor::JS_HEAP_SIZE, Performance::MONITOR_TYPE_MEMORY },
	{ "react_native/gc_collections", RNMonitor::GC_COLLECTIONS, Performance::MONITOR_TYPE_QUANTITY },
	{ "react_native/images_decoding", RNMonitor::IMAGES_DECODING, Performance::MONITOR_TYPE_QUANTITY },
	{ "react_native/fonts", RNMonitor::FONTS, Performance::MONITOR_TYPE_QUANTITY },
};

} // namespace

// Monitors outlive reloads and read whichever runtime is current.
void ReactNativeHost::_register_monitors() {
	Performance *performance = Performance::get_singleton();
	if (!performance) {
		return;
	}
	for (const MonitorInfo &info : MONITORS) {
		if (!performance->has_custom_monitor(info.id)) {
			performance->add_custom_monitor(info.id, callable_mp(this, &ReactNativeHost::_monitor), { int(info.monitor) }, info.type);
		}
	}
}

double ReactNativeHost::_monitor(int p_monitor) const {
	return instance ? instance->monitor(RNMonitor(p_monitor)) : 0;
}

// A signal that completes once with the value p_start's callback receives.
Signal ReactNativeHost::_completion(std::function<void(std::function<void(const Variant &)>)> p_start) {
	Ref<RNEvaluation> evaluation;
	evaluation.instantiate();
	const uint64_t id = next_evaluation++;
	evaluations[id] = evaluation;
	const Signal completed(evaluation.ptr(), "completed");
	if (!instance) {
		callable_mp(this, &ReactNativeHost::_finish_evaluation).call_deferred(id, "React Native is not running.");
		return completed;
	}
	p_start([this, id](const Variant &p_result) { _finish_evaluation(id, p_result); });
	return completed;
}

void ReactNativeHost::collect_garbage() {
	if (instance) {
		instance->collect_garbage();
	}
}

Signal ReactNativeHost::write_heap_snapshot(const String &p_path) {
	return _completion([this, p_path](std::function<void(const Variant &)> p_done) { instance->write_heap_snapshot(p_path, [p_done](const String &p_error) { p_done(p_error); }); });
}

void ReactNativeHost::start_js_profiler(double p_frequency_hz) {
	if (instance) {
		instance->start_js_profiler(p_frequency_hz);
	}
}

Signal ReactNativeHost::stop_js_profiler(const String &p_path) {
	return _completion([this, p_path](std::function<void(const Variant &)> p_done) { instance->stop_js_profiler(p_path, [p_done](const String &p_error) { p_done(p_error); }); });
}

void ReactNativeHost::notify_memory_pressure() {
	if (instance) {
		instance->notify_memory_pressure();
	}
}

void ReactNativeHost::display_changed() {
	if (instance) {
		instance->display_changed();
	}
}

Rect2 ReactNativeHost::get_safe_area() const {
	return instance ? instance->get_safe_area() : Rect2();
}

void ReactNativeHost::locale_changed() {
	if (instance) {
		instance->locale_changed();
	}
}

void ReactNativeHost::shutdown() {
	_retire();
	if (Performance *performance = Performance::get_singleton()) {
		for (const MonitorInfo &info : MONITORS) {
			if (performance->has_custom_monitor(info.id)) {
				performance->remove_custom_monitor(info.id);
			}
		}
	}
	_sync_back_press();
	for (const String &path : scene_loads) {
		ResourceLoader::get_singleton()->load_threaded_get(path);
	}
	scene_loads.clear();
	RNResourceRequests::shutdown();
	const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
	for (const std::shared_ptr<RNHostInstance> &retired : retiring) {
		const auto left = std::max(deadline - std::chrono::steady_clock::now(), std::chrono::steady_clock::duration::zero());
		if (!retired->finish(std::chrono::duration_cast<std::chrono::milliseconds>(left))) {
			ERR_PRINT("A React Native runtime is still busy in native code after 10 s. The game quits without stopping it.");
			// The detached teardown thread still uses the instance.
			new std::shared_ptr<RNHostInstance>(retired);
		}
	}
	retiring.clear();
	async_storage.reset();
	if (frame_connected) {
		if (SceneTree *tree = SceneTree::get_singleton()) {
			tree->disconnect("process_frame", callable_mp(this, &ReactNativeHost::_process_frame));
			tree->disconnect("physics_frame", callable_mp(this, &ReactNativeHost::_physics_frame));
			tree->get_root()->disconnect("window_input", callable_mp(this, &ReactNativeHost::_window_input));
		}
		RenderingServer::get_singleton()->disconnect("frame_pre_draw", callable_mp(this, &ReactNativeHost::_record_after_drain));
		if (RenderingServer::get_singleton()->is_connected("frame_post_draw", callable_mp(this, &ReactNativeHost::_record_render_time))) {
			RenderingServer::get_singleton()->disconnect("frame_post_draw", callable_mp(this, &ReactNativeHost::_record_render_time));
		}
		frame_connected = false;
	}
	evaluations.clear();
	roots.clear();
}
