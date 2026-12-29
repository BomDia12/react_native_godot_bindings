#pragma once

#include "../rn_godot.h"
#include "rn_frame_clock.h"
#include "rn_held_messages.h"
#include "rn_host_teardown.h"
#include "rn_service_settings.h"

#include <ReactCommon/SchedulerPriority.h>
#include <react/renderer/core/ReactPrimitives.h>

#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

namespace facebook::react {
class RNSourceURL;
class RNWebSocketHub;
class RunLoopObserverManager;
} // namespace facebook::react

class ReactNativeRootView;
struct RNRootState;
class RNBlobService;
class RNDevServer;
class RNGodotApplication;
class RNGodotHostEvents;
class RNHTTPService;
class RNFrameCallbacks;
class RNImageService;
class RNJSThread;
class RNLogBoxSurface;
class RNMainThreadQueue;
class RNMountingManager;
class RNSceneBindings;
struct RNSceneAttachment;
class RNTextShaper;
class RNThemeMetricsStore;
struct RNRuntimeTelemetry;

// The Performance monitors React Native registers, in registration order.
enum class RNMonitor {
	COMMIT_MS,
	LAYOUT_MS,
	MOUNT_MS,
	MAIN_THREAD_MS,
	TRANSACTIONS,
	SYNC_CALL_WAIT_MS,
	FRAME_WAIT_MS,
	JS_HEAP_ALLOCATED,
	JS_HEAP_SIZE,
	GC_COLLECTIONS,
	IMAGES_DECODING,
	FONTS,
};

// What the Performance monitors show about the last frame and second.
struct RNFrameReading {
	double commit_ms = 0;
	double layout_ms = 0;
	double mount_ms = 0;
	double main_thread_ms = 0;
	int64_t transactions = 0;
	double sync_call_wait_ms = 0;
	double frame_wait_ms = 0;
};

// One React Native runtime with the Godot services it reaches. ReactNativeHost
// replaces the instance on a hard reload: the retired instance stops reaching
// Godot at once and destroys its runtime on a thread of its own.
class RNAsyncStorageState;
class RNGameServicesHandle;

class RNHostInstance {
public:
	struct Setup {
		RNServiceSettings settings;
		std::shared_ptr<RNThemeMetricsStore> theme;
		uint64_t generation = 0;
		std::function<ReactNativeRootView *(facebook::react::SurfaceId p_surface)> find_root;
		std::function<std::shared_ptr<const RNSceneAttachment>(const String &p_name)> find_module;
		std::function<void(const String &p_error)> on_error;
		std::function<void()> reload;
		std::shared_ptr<RNAsyncStorageState> async_storage;
	};

private:
	std::function<void(const String &)> on_error;
	std::atomic<bool> retired = false;
	std::shared_ptr<RNMainThreadQueue> main_thread;
	std::shared_ptr<RNJSThread> js_thread;
	std::shared_ptr<RNGameServicesHandle> game_services;
	std::shared_ptr<RNAsyncStorageState> async_storage;
	std::shared_ptr<const RNThemeMetricsStore> theme;
	std::shared_ptr<RNTextShaper> shaper;
	std::shared_ptr<RNDisplayReadings> display_readings;
	std::shared_ptr<RNGodotApplication> application;
	std::shared_ptr<RNBlobService> blobs;
	std::shared_ptr<RNHTTPService> http;
	std::shared_ptr<RNHTTPService> image_http;
	// Roots count the pointer events they send across runtimes.
	uint64_t pointer_events_at_start = 0;
	std::shared_ptr<RNImageService> images;
	std::shared_ptr<facebook::react::RNWebSocketHub> websockets;
	std::shared_ptr<RNSceneBindings> scenes;
	std::shared_ptr<RNGodotHostEvents> host_events;
	std::shared_ptr<RNMountingManager> mounting;
	std::shared_ptr<facebook::react::RunLoopObserverManager> run_loop_observers;
	std::unique_ptr<RNDevServer> dev_server;
	std::shared_ptr<facebook::react::RNSourceURL> source_url;
	std::shared_ptr<RNLogBoxSurface> log_box;
	std::unique_ptr<RNFrameCallbacks> frames;
	std::mutex animation_mutex;
	std::function<void()> animation_frame;
	bool suspended = false;
	// Segments evaluate in order after the bundle; ones requested earlier wait for it.
	struct Segment {
		String file;
		std::string source_url;
		std::function<void(bool)> done;
	};
	PackedStringArray startup_segments;
	String bundle_fingerprint;
	bool script_loaded = false;
	std::vector<Segment> waiting_segments;
	struct SurfaceWork {
		std::function<void()> task;
		facebook::react::SchedulerPriority priority;
	};
	std::vector<SurfaceWork> waiting_surface_work;
	std::function<ReactNativeRootView *(facebook::react::SurfaceId)> find_root;
	// Messages for the application.
	RNHeldMessages held_messages;
	RNHostRuntime runtime;
	std::unique_ptr<RNHostTeardown> teardown;
	std::shared_ptr<RNRuntimeTelemetry> telemetry;

	// Readings that only the JS thread can take. Asking returns the previous one.
	mutable std::mutex reading_mutex;
	mutable Dictionary js_heap;
	mutable int64_t timer_count = 0;
	mutable bool reading_pending = false;

	struct Totals {
		uint64_t commit_count = 0;
		uint64_t commit_usec = 0;
		uint64_t layout_usec = 0;
		uint64_t mount_usec = 0;
		uint64_t sync_call_count = 0;
		uint64_t sync_call_usec = 0;
	};
	Totals frame_totals;
	Totals second_totals;
	uint64_t second_started_usec = 0;
	uint64_t drain_usec = 0;
	uint64_t frame_wait_usec = 0;
	uint64_t frame_wait_budget_usec = 0;
	RNJavaScriptAnswers answers;
	RNFrameClock::Display display;
	RNFrameReading frame_reading;
	static std::atomic<int64_t> live_instances;

	void _request_reading() const;
	Totals _totals() const;
	void _update_frame_reading(uint64_t p_main_thread_usec);
	uint64_t _frame_period_usec() const;
	uint64_t _frame_wait_budget_usec(double p_max_frame_wait, uint64_t p_reserved_usec) const;
	bool _wait_for_javascript(std::chrono::steady_clock::time_point p_deadline, uint64_t &r_waited_usec);

	void _on_js_thread(std::function<void()> p_task, facebook::react::SchedulerPriority p_priority = facebook::react::SchedulerPriority::ImmediatePriority);
	void _on_js_thread_after_segments(std::function<void()> p_task, facebook::react::SchedulerPriority p_priority = facebook::react::SchedulerPriority::ImmediatePriority);
	void _after_effects(std::function<void()> p_task);
	void _report_error(const String &p_error);
	std::vector<Segment> _segment_files(const String &p_bundle) const;
	void _download_segments(const String &p_bundle, std::vector<Segment> p_downloaded, std::function<void(std::vector<Segment>)> p_done);
	void _bundle_loaded(const std::vector<Segment> &p_startup);
	void _evaluate_segment(const Segment &p_segment);
	void _run_animation_frame();

public:
	explicit RNHostInstance(const Setup &p_setup);
	~RNHostInstance();

	bool load_script(const String &p_bundle);
	void load_segment(const String &p_path, std::function<void(bool p_ok)> p_done);
	void start_surface(ReactNativeRootView *p_root, facebook::react::SurfaceId p_surface);
	void stop_surface(ReactNativeRootView *p_root, bool p_stop_react);
	void update_layout(ReactNativeRootView *p_root);
	void scene_binding_changed(facebook::react::SurfaceId p_surface);
	void module_changed(const String &p_name);
	void set_paused(bool p_paused);
	void set_suspended(bool p_suspended);
	void root_state_changed(facebook::react::SurfaceId p_surface, const RNRootState &p_state);
	void root_drag_changed(facebook::react::SurfaceId p_surface, const Variant &p_data);
	bool handles_back_press() const;
	void send_message(std::optional<int> p_root_tag, const String &p_name, const Variant &p_payload);
	void back_pressed();
	void set_fast_refresh(bool p_enabled);
	void evaluate(const String &p_code, std::function<void(const Variant &p_result)> p_done);
	Dictionary stats() const;
	double monitor(RNMonitor p_monitor) const;
	void collect_garbage();
	void write_heap_snapshot(const String &p_path, std::function<void(const String &p_error)> p_done);
	void start_js_profiler(double p_frequency_hz);
	void stop_js_profiler(const String &p_path, std::function<void(const String &p_error)> p_done);
	void notify_memory_pressure();
	void display_changed() { display_readings->invalidate(); }
	Rect2 get_safe_area() const;
	void settings_changed();
	void locale_changed();
	void open_debugger();
	void process_frame();
	void induce_events();
	// Whether a frame period paces the loop, without which no frame waits.
	bool is_paced() const { return _frame_period_usec() > 0; }
	void drain_after_process(uint64_t p_frame_start_usec, double p_max_frame_wait, uint64_t p_reserved_usec);

	void retire(std::vector<facebook::react::SurfaceId> p_surfaces);
	bool is_finished() const;
	bool finish(std::chrono::milliseconds p_timeout);
};
