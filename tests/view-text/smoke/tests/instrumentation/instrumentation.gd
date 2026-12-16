extends "res://smoke/support/smoke_case.gd"

const MONITORS := [
	"react_native/commit_ms",
	"react_native/layout_ms",
	"react_native/mount_ms",
	"react_native/main_thread_ms",
	"react_native/transactions",
	"react_native/sync_call_wait_ms",
	"react_native/frame_wait_ms",
	"react_native/js_heap_allocated",
	"react_native/js_heap_size",
	"react_native/gc_collections",
	"react_native/images_decoding",
	"react_native/fonts",
]

func smoke_id() -> String:
	return "instrumentation"

func validate_smoke():
	var failure: String = await validate_telemetry()
	if failure.is_empty():
		failure = await validate_heap()
	if failure.is_empty():
		failure = await validate_profiler()
	if failure.is_empty():
		failure = await validate_memory_pressure()
	if failure.is_empty():
		failure = await validate_monitors_after_reload()
	DirAccess.remove_absolute("user://instrumentation.heapsnapshot")
	DirAccess.remove_absolute("user://instrumentation.cpuprofile")
	return failure

func validate_telemetry() -> String:
	if int(ReactNativeHost.get_service_stats().telemetry.mount.count) <= 0:
		return "no mount was recorded after the first commit"
	for name in MONITORS:
		if not Performance.has_custom_monitor(name):
			return "the monitor %s is not registered" % name
	# The app re-renders every 50 ms, so a frame that applies a transaction comes soon.
	for i in 120:
		await next_frame()
		if Performance.get_custom_monitor("react_native/transactions") > 0:
			return ""
	return "react_native/transactions stayed 0 while the app committed"

func validate_heap() -> String:
	ReactNativeHost.get_service_stats()
	for i in 30:
		await next_frame()
		var heap: Dictionary = ReactNativeHost.get_service_stats().js_heap
		if int(heap.get("hermes_allocatedBytes", 0)) > 0:
			break
	if int(ReactNativeHost.get_service_stats().js_heap.get("hermes_allocatedBytes", 0)) <= 0:
		return "the JavaScript heap was never read"
	var snapshot_error = await ReactNativeHost.write_heap_snapshot("user://instrumentation.heapsnapshot")
	if not String(snapshot_error).is_empty():
		return "the heap snapshot failed: %s" % snapshot_error
	# Heap snapshots hold the heap's strings, NULs included, so only their start is read.
	var snapshot := FileAccess.open("user://instrumentation.heapsnapshot", FileAccess.READ)
	if snapshot == null or not snapshot.get_buffer(16).get_string_from_ascii().begins_with("{\"snapshot\":"):
		return "the heap snapshot is not a Chrome heap snapshot"
	return ""

func validate_profiler() -> String:
	ReactNativeHost.start_js_profiler()
	await js("(()=>{const end=Date.now()+200;let n=0;while(Date.now()<end){n++;}return n;})()")
	var profile_error = await ReactNativeHost.stop_js_profiler("user://instrumentation.cpuprofile")
	if not String(profile_error).is_empty():
		return "the JavaScript profile failed: %s" % profile_error
	var profile = JSON.parse_string(FileAccess.get_file_as_string("user://instrumentation.cpuprofile"))
	if not profile is Dictionary or Array(profile.get("nodes", [])).is_empty() or Array(profile.get("samples", [])).is_empty():
		return "the JavaScript profile has no nodes or samples"
	return ""

func validate_memory_pressure() -> String:
	var collections := await gc_collections()
	ReactNativeHost.notify_memory_pressure()
	for i in 60:
		await next_frame()
		var warnings = await js("globalThis.__godotMemoryWarnings")
		if warnings != null and int(warnings) == 1 and await gc_collections() > collections:
			return ""
	return "memory pressure did not reach AppState or collect garbage"

func gc_collections() -> int:
	ReactNativeHost.get_service_stats()
	await next_frame()
	await next_frame()
	return int(ReactNativeHost.get_service_stats().js_heap.get("hermes_numCollections", 0))

func validate_monitors_after_reload() -> String:
	var old_generation := ReactNativeHost.get_generation()
	ReactNativeHost.reload()
	for i in TIMEOUT_FRAMES:
		await next_frame()
		if ReactNativeHost.get_generation() != old_generation and mount_container().get_child_count() > 0:
			break
	for name in MONITORS:
		if not Performance.has_custom_monitor(name):
			return "the monitor %s is gone after a reload" % name
	for i in 120:
		await next_frame()
		if Performance.get_custom_monitor("react_native/transactions") > 0:
			return ""
	return "the monitors stopped reading after a reload"
