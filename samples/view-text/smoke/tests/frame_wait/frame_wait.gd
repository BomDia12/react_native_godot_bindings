extends ReactNativeRootView

const TIMEOUT_MSEC := 50000
const ROUNDS := 5
# The frame wait's limit follows the third-longest recent answer, so a stage
# whose changes are slower than the ones before it shows from its fourth.
const WAITED_ROUNDS := 8
const LEARNING_ROUNDS := 3
# The limit leaves out only the two longest recent answers, so a round slower
# than those before it by more than the margin draws late.
const LEARNED_MISSES := 2
const MAX_FRAME_WAIT := "react_native/rendering/max_frame_wait"
const ACTION := &"frame_wait_action"

# A node whose values change while the game processes its frame. It processes
# with the highest priority a game node can have, so the host has to drain after
# the game's last node to show its change in the same frame.
class Probe extends Node:
	signal changed(state: Dictionary)
	var processed := 0
	var physics := 0
	var presses := 0
	var change_on_process := false

	func _init() -> void:
		process_priority = 2147483647

	func _process(_delta: float) -> void:
		if change_on_process:
			change_on_process = false
			process_change()

	func snapshot() -> Dictionary:
		return {"processed": processed, "physics": physics, "presses": presses}

	func press() -> void:
		presses += 1
		changed.emit(snapshot())

	func process_change() -> void:
		processed += 1
		changed.emit(snapshot())

	func physics_change() -> void:
		physics += 1
		changed.emit(snapshot())

# Frames are counted as they draw, and sanitizer runs are slow, so only a
# display run at normal speed counts frames.
var drawn := DisplayServer.get_name() != "headless"
var timed := drawn and OS.get_environment("RN_SMOKE_TIMEOUT_SCALE") in ["", "1"]
var probe := Probe.new()
var started_msec := Time.get_ticks_msec()
var failed := false
var stage := "mount"
var rounds := 0
var pause_frames := 0
# The text the frame that made a change must draw, and the draws since then.
var expected_text := ""
var draws_since_change := 0
var late_draws: Array[int] = []
var physics_change_requested := false
var scene_viewport := SubViewport.new()
# What the host should count as each recent frame's render time, newest last.
var render_usec: Array[int] = []
# The budgets the frames about to draw should get, newest last.
var expected_budgets: Array[int] = []
var budgets_checked := 0
# What the host measured between its drain and the render, which the frame
# about to draw reserves too.
var after_drain_usec := 0
var vsync_mode := DisplayServer.VSYNC_ENABLED
var actions_sent := 0

func fail(message: String) -> void:
	if failed:
		return
	failed = true
	Engine.max_fps = 0
	printerr("RN_SMOKE_FAILED: frame-wait: %s" % message)
	get_tree().quit(1)

func probe_binding() -> RNSceneBinding:
	var state := {"type": "record", "fields": {"processed": {"type": "integer"}, "physics": {"type": "integer"}, "presses": {"type": "integer"}}}
	var binding := RNSceneBinding.new()
	binding.capability = "FrameWaitProbe"
	binding.snapshot_method = &"snapshot"
	binding.snapshot_schema = state
	binding.signals = {"changed": {"event": "changed", "arguments": ["state"], "payload": {"type": "record", "fields": {"state": state}}}}
	binding.commands = {"press": {"method": "press", "mode": "sync", "arguments": [], "result": {"type": "void"}}}
	return binding

func _init() -> void:
	ProjectSettings.set_setting(MAX_FRAME_WAIT, 0.9)
	InputMap.add_action(ACTION)

func _ready() -> void:
	add_child(probe)
	scene_viewport.size = Vector2i(64, 64)
	scene_viewport.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	scene_viewport.add_child(ColorRect.new())
	add_child(scene_viewport)
	ReactNativeHost.register_viewport("frame-wait", scene_viewport)
	var error := attach_scene_binding(probe, probe_binding())
	if not error.is_empty():
		fail("the probe binding failed: %s" % [error])
		return
	RenderingServer.frame_pre_draw.connect(_frame_drawing)
	RenderingServer.frame_post_draw.connect(_frame_drawn)

func find_label_text(node: Node, value: String) -> Control:
	if node.is_class("RNTextControl") and node.get_text() == value:
		return node
	for child in node.get_children():
		var found := find_label_text(child, value)
		if found != null:
			return found
	return null

func shows(text: String) -> bool:
	return find_label_text(get_child(0, true), text) != null

func expect(text: String) -> void:
	expected_text = text
	draws_since_change = 0

# A frame may wait up to 90% of its period, but not into the longest render time
# of its last 8 frames plus the longest time from the drain to the render, plus 1 ms.
func _frame_drawing() -> void:
	if stage != "budget":
		return
	var period := 1000000 / Engine.max_fps
	var reserved: int = render_usec.max() + after_drain_usec + 1000
	expected_budgets.append(0 if period <= reserved else mini(int(period * 0.9), period - reserved))

# A renderer on the main thread emits frame_post_draw right after the frame
# that made the change draws.
func _frame_drawn() -> void:
	var render_ms := RenderingServer.get_frame_setup_time_cpu() + RenderingServer.viewport_get_measured_render_time_cpu(get_tree().root.get_viewport_rid())
	render_ms += RenderingServer.viewport_get_measured_render_time_cpu(scene_viewport.get_viewport_rid())
	render_usec.append(int(render_ms * 1000))
	if render_usec.size() > 8:
		render_usec.pop_front()
	if expected_text.is_empty():
		return
	if shows(expected_text):
		late_draws.append(draws_since_change)
		expected_text = ""
		pause_frames = 2
		return
	draws_since_change += 1
	if draws_since_change > 3:
		fail("'%s' did not show within 3 frames in stage %s" % [expected_text, stage])

func press_at(position: Vector2, pressed: bool) -> void:
	var event := InputEventMouseButton.new()
	event.device = 1
	event.position = position
	event.global_position = position
	event.button_index = MOUSE_BUTTON_LEFT
	event.pressed = pressed
	get_viewport().push_input(event)

# Every round of a stage after its first p_learning drew its change p_late
# frames after the frame that made it, but p_misses, since a shared machine's
# timing varies.
func check_rounds(late: int, rounds := ROUNDS, learning := 0, misses := 1) -> bool:
	if late_draws.size() < rounds:
		return false
	var missed := late_draws.slice(learning).filter(func(draws): return draws != late).size()
	if timed and missed > misses:
		fail("stage %s drew its changes after %s frames instead of %d" % [stage, late_draws, late])
		return false
	late_draws.clear()
	return true

func _physics_process(_delta: float) -> void:
	if physics_change_requested:
		physics_change_requested = false
		probe.physics_change()
		expect("physics %d" % probe.physics)

func _process(_delta: float) -> void:
	if failed:
		return
	if Time.get_ticks_msec() - started_msec > TIMEOUT_MSEC:
		fail("timed out in stage %s" % stage)
		return
	# This node processes before the host drains, so the reading is the one the drain uses.
	if stage == "budget":
		after_drain_usec = int(ReactNativeHost.get_service_stats().frame_after_drain_usec)
	if not drawn and not expected_text.is_empty() and shows(expected_text):
		late_draws.append(0)
		expected_text = ""
	if not expected_text.is_empty() or physics_change_requested or pause_frames > 0:
		pause_frames -= 1
		return
	match stage:
		"mount":
			if not shows("process 0") or not shows("physics 0") or not shows("presses 0") or not shows("actions 0") or get_native_node("press") == null:
				return
			# Godot paces frames from the second frame after max_fps changes.
			if timed:
				Engine.max_fps = 20
			pause_frames = 2
			stage = "process"
		"process":
			if check_rounds(0, WAITED_ROUNDS, LEARNING_ROUNDS, LEARNED_MISSES):
				var stats: Dictionary = ReactNativeHost.get_service_stats()
				if drawn and int(stats.frame_render_usec) != render_usec.max():
					fail("the frame wait left %s us for rendering instead of the root and SubViewport's %d" % [stats.frame_render_usec, render_usec.max()])
					return
				if drawn and int(stats.frame_after_drain_usec) <= 0:
					fail("the frame wait measured no time between its drain and the render")
					return
				stage = "physics"
				return
			probe.change_on_process = true
			expect("process %d" % (probe.processed + 1))
		"physics":
			if check_rounds(0, WAITED_ROUNDS, LEARNING_ROUNDS, LEARNED_MISSES):
				stage = "press"
				return
			physics_change_requested = true
		"press":
			if check_rounds(0, WAITED_ROUNDS, LEARNING_ROUNDS, LEARNED_MISSES):
				if probe.presses != WAITED_ROUNDS:
					fail("the press handler called the game %d times" % probe.presses)
					return
				stage = "action"
				return
			var center := (get_native_node("press") as Control).get_global_rect().get_center()
			press_at(center, true)
			press_at(center, false)
			expect("presses %d" % (probe.presses + 1))
		"action":
			# Godot routes the buffered event right before the next frame, which
			# draws its change.
			if check_rounds(1, WAITED_ROUNDS, LEARNING_ROUNDS, LEARNED_MISSES):
				# Without V-Sync, a 2 ms period leaves less than the cap once the
				# render time is reserved, so the budget shows which render time the
				# frame wait used.
				vsync_mode = DisplayServer.window_get_vsync_mode()
				DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
				Engine.max_fps = 500
				pause_frames = 3
				stage = "budget" if drawn else "no wait"
				return
			var action := InputEventAction.new()
			action.action = ACTION
			action.pressed = actions_sent % 2 == 0
			actions_sent += 1
			Input.parse_input_event(action)
			expect("actions %d" % actions_sent)
		"budget":
			if expected_budgets.is_empty():
				return
			var budget := int(ReactNativeHost.get_service_stats().frame_wait_budget_usec)
			if budget != expected_budgets.back():
				fail("a frame could wait %d us instead of %d us" % [budget, expected_budgets.back()])
				return
			if budget < 1000:
				budgets_checked += 1
			if budgets_checked < ROUNDS:
				return
			DisplayServer.window_set_vsync_mode(vsync_mode)
			Engine.max_fps = 20 if timed else 0
			ProjectSettings.set_setting(MAX_FRAME_WAIT, 0.0)
			pause_frames = 2
			stage = "no wait"
		"no wait":
			if check_rounds(1):
				ProjectSettings.set_setting(MAX_FRAME_WAIT, 0.9)
				pause_frames = 2
				stage = "busy"
				return
			probe.process_change()
			expect("process %d" % probe.processed)
		"busy":
			stage = "busy running"
			check_busy_javascript()

# Frames keep coming while JavaScript stays busy, each waiting no longer than
# the limit learned from the earlier stages, instead of 90% of the 50 ms period.
# The earlier stages' changes take a few milliseconds, so the answer they leave
# is well under the 45 ms a frame could wait.
func check_busy_javascript() -> void:
	ReactNativeHost.get_service_stats()
	var start_frame := Engine.get_process_frames()
	var result = await ReactNativeHost.evaluate("(()=>{const end=Date.now()+250;while(Date.now()<end){}return 'done';})()")
	var frames := Engine.get_process_frames() - start_frame
	var stats: Dictionary = ReactNativeHost.get_service_stats()
	var longest_wait := int(stats.telemetry.frame_wait.max_usec)
	var answer := int(stats.frame_answer_usec)
	if result != "done":
		fail("the busy JavaScript did not finish")
		return
	if timed and frames < 3:
		fail("only %d frames drew while JavaScript was busy for 250 ms" % frames)
		return
	if timed and (answer <= 0 or answer >= 25000):
		fail("the frame wait learned an answer of %d us from the earlier stages" % answer)
		return
	# The limit is the answer plus 0.5 ms, and waking up on a loaded machine may
	# take a few more, while a frame waiting its budget would wait about 45 ms.
	if timed and longest_wait > answer + 10000:
		fail("a frame waited %d us for busy JavaScript, past the %d us answer" % [longest_wait, answer])
		return
	Engine.max_fps = 0
	print("RN_SMOKE_OK: frame-wait")
	get_tree().quit(0)
