extends Node

const TEST_ID := "layout-table"
const TOLERANCE := 0.01
const WAIT_MSEC := 20000

@onready var root: ReactNativeRootView = $Root

func _ready() -> void:
	_run.call_deferred()

func _run() -> void:
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	while await ReactNativeHost.evaluate("globalThis.__layoutTable?.measured == null"):
		if Time.get_ticks_msec() >= deadline:
			printerr("RN_SMOKE_FAILED: %s: the table did not lay out" % TEST_ID)
			get_tree().quit(1)
			return
		await get_tree().process_frame
	await get_tree().process_frame
	var results: Dictionary = await ReactNativeHost.evaluate("__layoutTable")
	var failures: Array[String] = []
	for id: String in results.frames:
		var expected := frame(results.frames[id])
		var measured := frame(results.measured[id])
		if not matches(measured, expected):
			failures.append("%s: measure() returned %s, expected %s" % [id, measured, expected])
		var control := root.get_native_node(id) as Control
		if results.withoutControl.has(id):
			if control != null and control.is_visible_in_tree():
				failures.append("%s: has a visible control" % id)
		elif control == null:
			failures.append("%s: has no control" % id)
		elif not matches(control.get_rect(), expected):
			failures.append("%s: the control is at %s, expected %s" % [id, control.get_rect(), expected])
	for failure in failures:
		printerr("RN_SMOKE_FAILED: %s: %s" % [TEST_ID, failure])
	if failures.is_empty():
		print("RN_SMOKE_OK: ", TEST_ID)
	get_tree().quit(0 if failures.is_empty() else 1)

func frame(values: Array) -> Rect2:
	return Rect2(values[0], values[1], values[2], values[3])

func matches(actual: Rect2, expected: Rect2) -> bool:
	return actual.position.distance_to(expected.position) < TOLERANCE and actual.size.distance_to(expected.size) < TOLERANCE
