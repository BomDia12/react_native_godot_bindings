extends Node

# A startup segment from react_native/bundle/segments registers a component
# before roots start, ReactNativeHost.load_segment adds another at runtime,
# and both are evaluated again, in order, after a hard reload. A segment whose
# code throws, or that needs a module its bundle lacks, fails its load, reports
# its own error even after another one failed, and doesn't load again. A
# non-fatal error doesn't fail a load, and a segment that wraps the error
# handler still lets later errors reach the host.

const WAIT_MSEC := 20000
const BUNDLE := "res://dist/segments/index.bundle.js"

var failed := false

func fail(message: String) -> void:
	if not failed:
		failed = true
		printerr("RN_SMOKE_FAILED: segments: %s" % message)
		get_tree().quit(1)

func js(code: String) -> Variant:
	return await ReactNativeHost.evaluate(code)

func wait_until(condition: Callable, label: String) -> bool:
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	while Time.get_ticks_msec() < deadline:
		if await condition.call():
			return true
		await get_tree().process_frame
	fail("timed out waiting for %s" % label)
	return false

func add_root(key: String) -> ReactNativeRootView:
	var root := ReactNativeRootView.new()
	root.application_key = key
	root.size = Vector2(300, 100)
	add_child(root)
	return root

func segment_fails(path: String, message: String) -> bool:
	if await ReactNativeHost.load_segment(path):
		fail("%s reported success" % path)
		return false
	if not ReactNativeHost.get_last_error().contains(message):
		fail("%s reported '%s'" % [path, ReactNativeHost.get_last_error()])
		return false
	return true

func mounted(root: ReactNativeRootView) -> bool:
	return root.get_root_tag() != 0 and root.get_child(0, true).get_child_count() > 0

# The runtime reads its segments when it starts, which the first root does.
func _ready() -> void:
	ReactNativeFileSingleton.set_monitored_file(BUNDLE)
	ProjectSettings.set_setting("react_native/bundle/segments", PackedStringArray(["startup_segment"]))
	_run.call_deferred()

func _run() -> void:
	var startup := add_root("StartupSegmentApp")
	if not await wait_until(func(): return mounted(startup), "the startup segment's component"):
		return
	if not await ReactNativeHost.load_segment(BUNDLE.get_base_dir().path_join("runtime_segment.segment.js")):
		fail("load_segment did not report success")
		return
	var runtime := add_root("RuntimeSegmentApp")
	if not await wait_until(func(): return mounted(runtime), "the runtime segment's component"):
		return
	if await js("__segments") != ["startup", "runtime"]:
		fail("segments ran as %s" % [await js("__segments")])
		return
	if await ReactNativeHost.load_segment("res://dist/segments/missing.segment.js"):
		fail("a missing segment reported success")
		return
	var runtime_segment := FileAccess.get_file_as_bytes(BUNDLE.get_base_dir().path_join("runtime_segment.segment.js"))
	var mark := last_index_of(runtime_segment, "//# godotBase=".to_ascii_buffer())
	if mark < 0:
		fail("the segment build did not mark the segment's base")
		return
	var stale := FileAccess.open("user://stale.segment.js", FileAccess.WRITE)
	stale.store_buffer(runtime_segment.slice(0, mark) + "//# godotBase=0000000000000000\n".to_ascii_buffer())
	stale.close()
	if await ReactNativeHost.load_segment("user://stale.segment.js"):
		fail("a segment built for another bundle reported success")
		return
	await js("globalThis.__handlerBeforeSegments = ErrorUtils.getGlobalHandler()")
	if not await segment_fails(BUNDLE.get_base_dir().path_join("throwing_segment.segment.js"), "Godot segment smoke"):
		return
	var unknown_module := FileAccess.open("user://unknown_module.segment.js", FileAccess.WRITE)
	unknown_module.store_string("__r(1234567);\n")
	unknown_module.close()
	if not await segment_fails("user://unknown_module.segment.js", "Requiring unknown module"):
		return
	if await js("ErrorUtils.getGlobalHandler() === globalThis.__handlerBeforeSegments") != true:
		fail("a failed segment left its error handler installed")
		return
	var reporting := FileAccess.open("user://reporting.segment.js", FileAccess.WRITE)
	reporting.store_string("ErrorUtils.reportError(new Error('Godot segment non-fatal'));\nglobalThis.__reported = true;\n")
	reporting.close()
	if not await ReactNativeHost.load_segment("user://reporting.segment.js"):
		fail("a segment reporting a non-fatal error failed its load")
		return
	if await js("globalThis.__reported") != true:
		fail("the segment reporting a non-fatal error did not finish")
		return
	var wrapping := FileAccess.open("user://wrapping_handler.segment.js", FileAccess.WRITE)
	wrapping.store_string("const previous = ErrorUtils.getGlobalHandler();\nErrorUtils.setGlobalHandler((error, isFatal) => { globalThis.__wrapped = true; previous(error, isFatal); });\n")
	wrapping.close()
	if not await ReactNativeHost.load_segment("user://wrapping_handler.segment.js"):
		fail("a segment wrapping the error handler reported failure")
		return
	await js("ErrorUtils.reportFatalError(new Error('Godot segment wrapped handler'))")
	if not await wait_until(func(): return ReactNativeHost.get_last_error().contains("Godot segment wrapped handler"), "an error after a segment wrapped the handler"):
		return
	if await js("globalThis.__wrapped") != true:
		fail("the segment's error handler did not run")
		return

	var generation := ReactNativeHost.get_generation()
	ReactNativeHost.reload()
	if not await wait_until(func(): return ReactNativeHost.get_generation() != generation and mounted(startup) and mounted(runtime), "both segment roots after a reload"):
		return
	if not await wait_until(func(): return await js("__segments") == ["startup", "runtime"], "both segments to run again, in order"):
		return
	print("RN_SMOKE_OK: segments")
	get_tree().quit(0)

# Release segments are Hermes bytecode, with the build's mark after it.
func last_index_of(bytes: PackedByteArray, part: PackedByteArray) -> int:
	for start in range(bytes.size() - part.size(), -1, -1):
		if bytes.slice(start, start + part.size()) == part:
			return start
	return -1
