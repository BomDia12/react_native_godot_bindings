extends ReactNativeRootView

const TEST_ID := "frame-drain"
const WAIT_MSEC := 20000
const ROUNDS := 8
# The frame wait learns how long a frame's own React work takes, so the first
# rounds may show a frame late.
const LEARNING_ROUNDS := 3
# A shared machine's timing varies.
const ALLOWED_MISSES := 2
const MAX_FRAME_WAIT := "react_native/rendering/max_frame_wait"

class Probe extends Node:
	signal changed(state: Dictionary)
	var width := 0
	var reported: Array[float] = []

	func snapshot() -> Dictionary:
		return {"width": width}

	func resize(p_width: int) -> void:
		width = p_width
		changed.emit(snapshot())

	func report(p_width: float) -> void:
		reported.append(p_width)

var failed := false
var probe := Probe.new()
var rounds_left := 0
var round_pending := false
var mounted: Array[bool] = []

func fail(message: String) -> void:
	if not failed:
		failed = true
		Engine.max_fps = 0
		printerr("RN_SMOKE_FAILED: %s: %s" % [TEST_ID, message])
		get_tree().quit(1)

func probe_binding() -> RNSceneBinding:
	var state := {"type": "record", "fields": {"width": {"type": "integer"}}}
	var binding := RNSceneBinding.new()
	binding.capability = "FrameDrainProbe"
	binding.snapshot_method = &"snapshot"
	binding.snapshot_schema = state
	binding.signals = {"changed": {"event": "changed", "arguments": ["state"], "payload": {"type": "record", "fields": {"state": state}}}}
	binding.commands = {"report": {"method": "report", "mode": "sync", "arguments": [{"name": "width", "value": {"type": "number"}}], "result": {"type": "void"}}}
	return binding

func _init() -> void:
	ProjectSettings.set_setting(MAX_FRAME_WAIT, 0.9)

func _ready() -> void:
	add_child(probe)
	var error := attach_scene_binding(probe, probe_binding())
	if not error.is_empty():
		fail("the probe binding failed: %s" % [error])
		return
	_run.call_deferred()

func _run() -> void:
	probe.resize(40)
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	while probe.reported.is_empty() and Time.get_ticks_msec() < deadline:
		await get_tree().process_frame
	if probe.reported != [40.0]:
		fail("the first view's synchronous measure reported %s instead of [40]" % [probe.reported])
		return
	# A frame waits for React work only when something paces the loop.
	Engine.max_fps = 20
	rounds_left = ROUNDS
	while rounds_left > 0 or round_pending:
		await get_tree().process_frame
	Engine.max_fps = 0
	if OS.get_environment("RN_SMOKE_TIMEOUT_SCALE") in ["", "1"] and mounted.slice(LEARNING_ROUNDS).count(false) > ALLOWED_MISSES:
		fail("views mounted by changes made while the game processed measured their new width in that frame only %s" % [mounted])
		return
	print("RN_SMOKE_OK: %s" % TEST_ID)
	get_tree().quit(0)

# A change made while the game processes mounts a new view before Godot
# flushes its message queue, which runs a deferred call made now. The view's
# synchronous measure, made as it mounts, already returns its new width.
func _process(_delta: float) -> void:
	if rounds_left == 0 or round_pending:
		return
	round_pending = true
	var width := 100 + 10 * rounds_left
	probe.resize(width)
	_check_round.call_deferred(width)

func _check_round(width: int) -> void:
	var view: Control = get_native_node("measured")
	var reported: bool = probe.reported.back() == float(width)
	mounted.append(reported and view != null and view.size.x == width)
	rounds_left -= 1
	await get_tree().process_frame
	await get_tree().process_frame
	if probe.reported.back() != float(width):
		fail("the view mounted for width %d measured %s" % [width, probe.reported.back()])
	round_pending = false
