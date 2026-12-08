extends "res://smoke/support/smoke_case.gd"

class UnknownComponentReports extends Logger:
	var mutex := Mutex.new()
	var count := 0

	func _log_error(_function: String, _file: String, _line: int, code: String, rationale: String, _editor_notify: bool, _error_type: int, _script_backtraces: Array[ScriptBacktrace]) -> void:
		if (code + rationale).contains("E_UNKNOWN_COMPONENT"):
			mutex.lock()
			count += 1
			mutex.unlock()

	func reported() -> int:
		mutex.lock()
		var result := count
		mutex.unlock()
		return result

var unknown_reports := UnknownComponentReports.new()

func _init() -> void:
	OS.add_logger(unknown_reports)

func _exit_tree() -> void:
	OS.remove_logger(unknown_reports)

func smoke_id() -> String:
	return "component-registry"

func find_meter(node: Node) -> ProgressBar:
	if node is ProgressBar:
		return node
	for child in node.get_children():
		var result := find_meter(child)
		if result != null:
			return result
	return null

func ready_to_validate():
	var state = await js("__godotComponentRegistryState")
	return state is Dictionary and state.get("measure") is Dictionary and state.get("eventValue") != -1

func validate_smoke():
	var state = await js("__godotComponentRegistryState")
	if not state.get("registered", false) or not state.get("unknownRejected", false):
		return "component registry lookup failed"
	var meter := find_meter(mount_container())
	if meter == null:
		return "RNExampleMeter did not create a ProgressBar"
	if meter.size != Vector2(80, 20):
		return "explicit meter size was %s" % [meter.size]
	if not is_equal_approx(meter.value, 0.5):
		return "advance command did not change the native value: %s with state %s" % [meter.value, state]
	if not is_equal_approx(state.get("eventValue", -1.0), 0.5):
		return "native value_changed event did not reach React"
	var measure = state.get("measure")
	if measure.get("width") != 80.0 or measure.get("height") != 20.0:
		return "public measure did not report the meter geometry"
	return await validate_fallback()

func validate_fallback() -> String:
	var fallback: Control = get_native_node("missing-0")
	if fallback == null or not mount_container().is_ancestor_of(fallback) or fallback.size != Vector2(10, 10):
		return "an unknown component did not mount a 10x10 fallback view: %s" % fallback
	await js("__godotAddMissingFixture()")
	var failure := await wait_until(func(): return get_native_node("missing-1") != null, "a second unknown component to mount")
	if not failure.is_empty():
		return failure
	if unknown_reports.reported() != 1:
		return "the unknown component was reported %d times, not once" % unknown_reports.reported()
	return ""
