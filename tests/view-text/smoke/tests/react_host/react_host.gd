extends "res://smoke/support/smoke_case.gd"

class EvaluationErrors extends Logger:
	var messages: Array[String] = []

	func _log_error(_function: String, _file: String, _line: int, code: String, rationale: String, _editor_notify: bool, _error_type: int, _script_backtraces: Array[ScriptBacktrace]) -> void:
		messages.append(rationale if not rationale.is_empty() else code)

const INTERVAL_MSEC := 20
const BUSY_MSEC := 500

func smoke_id() -> String:
	return "react-host"

func state(key: String) -> Variant:
	return await js("__godotReactHost.%s" % key)

func validate_smoke():
	if await js("6 * 7") != 42:
		return "evaluate did not return the script's value"
	var errors := EvaluationErrors.new()
	OS.add_logger(errors)
	var result: Variant = await js("unknownName()")
	OS.remove_logger(errors)
	if result != null or errors.messages.size() != 1 or not errors.messages[0].contains("unknownName"):
		return "a script that throws returned %s and logged %s" % [result, errors.messages]
	var failure := await check_modules()
	if failure.is_empty():
		failure = await check_timers()
	if failure.is_empty():
		failure = await check_reload()
	if failure.is_empty():
		failure = await check_settings()
	return failure

func check_modules() -> String:
	await js("""(() => {
		const state = globalThis.__godotReactHost = {};
		const blob = new Blob(['héllo']);
		const reader = new FileReader();
		reader.onload = () => {
			state.text = reader.result;
			blob.close();
		};
		reader.onerror = () => {
			state.text = String(reader.error);
		};
		reader.readAsText(blob);
		try {
			nativeModuleProxy.Appearance.setColorScheme('purple');
		} catch (error) {
			state.rejected = error.code;
		}
		state.scriptURL = nativeModuleProxy.SourceCode.getConstants().scriptURL;
	})()""")
	var failure := await wait_until(func(): return await state("text") != null and ReactNativeHost.get_service_stats().blob_count == 0, "FileReader to read the Blob and release it")
	if not failure.is_empty():
		return "%s: %s, %d blobs" % [failure, await state("text"), ReactNativeHost.get_service_stats().blob_count]
	if await state("text") != "héllo":
		return "FileReader read %s" % await state("text")
	if await state("rejected") != "E_VALIDATION":
		return "Appearance accepted an unknown color scheme: %s" % await state("rejected")
	if await state("scriptURL") != ProjectSettings.get_setting("react_native/bundle/path"):
		return "SourceCode reported the script URL %s" % await state("scriptURL")
	return ""

func check_timers() -> String:
	await js("""(() => {
		const state = __godotReactHost;
		state.farFired = false;
		state.nearFired = false;
		setTimeout(() => { state.farFired = true; }, 3000000000);
		setTimeout(() => { state.nearFired = true; }, 300);
		state.ticks = [];
		state.interval = setInterval(() => state.ticks.push(Date.now()), %d);
	})()""" % INTERVAL_MSEC)
	var failure := await wait_until(func(): return await state("nearFired"), "a 300 ms timer to fire")
	if not failure.is_empty():
		return failure
	if await state("farFired"):
		return "a timer beyond INT32_MAX milliseconds fired"

	await js("(() => { const end = Date.now() + %d; while (Date.now() < end) {} __godotReactHost.busyEnd = Date.now(); })()" % BUSY_MSEC)
	failure = await wait_until(func(): return await js("__godotReactHost.ticks.some(tick => tick > __godotReactHost.busyEnd + 100)"), "the interval to tick after busy JavaScript")
	if not failure.is_empty():
		return failure
	# Ticks missed while JavaScript was busy would all run as soon as it is free.
	var ticks_at_once: int = await js("__godotReactHost.ticks.filter(tick => tick >= __godotReactHost.busyEnd && tick < __godotReactHost.busyEnd + %d).length" % (INTERVAL_MSEC - 5))
	await js("clearInterval(__godotReactHost.interval)")
	if ticks_at_once > 2:
		return "%d interval ticks piled up after %d ms of busy JavaScript" % [ticks_at_once, BUSY_MSEC]
	return ""

func check_reload() -> String:
	var generation := ReactNativeHost.get_generation()
	await js("nativeModuleProxy.DevSettings.reloadWithReason('smoke')")
	return await wait_until(func(): return ReactNativeHost.get_generation() != generation and await js("globalThis.__godotReactHost === undefined"), "DevSettings.reloadWithReason to start a new runtime")

# A runtime reads the project settings as it starts, and doesn't start with one out of its range.
func check_settings() -> String:
	for rejected in [
		["react_native/network/http/max_active_requests", 0],
		["react_native/text/font_scale", 0.0],
		["react_native/rendering/max_frame_wait", 0.95],
		["react_native/rendering/max_frame_wait", "0.5"],
		["react_native/dev_server/port", 0],
	]:
		var setting: String = rejected[0]
		var previous = ProjectSettings.get_setting(setting)
		ProjectSettings.set_setting(setting, rejected[1])
		ReactNativeFileSingleton.force_refresh()
		var failure := await wait_until(func(): return ReactNativeHost.get_last_error().contains(setting.trim_suffix("/port")), "%s = %s to be refused" % [setting, rejected[1]])
		ProjectSettings.set_setting(setting, previous)
		if not failure.is_empty():
			return failure
		ReactNativeFileSingleton.force_refresh()
		failure = await wait_until(func(): return await js("typeof nativeModuleProxy") == "object", "a runtime to start once %s is valid again" % setting)
		if not failure.is_empty():
			return failure
	return ""
