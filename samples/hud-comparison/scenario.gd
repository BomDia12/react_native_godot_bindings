extends Node

# Drives every arm with the same input, by frame index. Arm A has no HUD, so it
# receives the game calls that B and C's clicks and drops make.
const Layout = preload("res://layout.gd")
const WARMUP_FRAMES := 300
const WINDOW_FRAMES := 3600
const CHECKPOINTS := [900, 1500, 2100, 2700, 3300]
const CHECKPOINT_FRAMES := 30
const DRAG_FRAMES := 10
# Parity compares each checkpoint's frame at a quarter of the window's size.
const CAPTURE_SIZE := Vector2i(320, 180)

var frame := 0
var arm: Node
var options := {}
var scroll := 0.0
var drag_from := -1
var drag_started := -1
var checkpoint_waited := 0
var checkpoints: Array = []
var captured_checkpoint := -1
var finished := false

func _ready() -> void:
	for argument in OS.get_cmdline_user_args():
		var parts := argument.trim_prefix("--").split("=", true, 1)
		options[parts[0]] = parts[1] if parts.size() > 1 else true
	process_priority = -1000

func is_parity() -> bool:
	return options.has("parity")

func output_directory() -> String:
	return options.get("out", "user://hud-comparison")

func _process(_delta: float) -> void:
	if finished:
		return
	if arm == null:
		var scene := get_tree().current_scene
		if scene == null or not scene.has_method("is_ready") or not scene.is_ready():
			return
		arm = scene
		FrameProbe.start(arm)
	# A settled checkpoint draws one frame without input, which parity captures.
	if is_parity() and frame in CHECKPOINTS and captured_checkpoint != frame:
		if _checkpoint_settled():
			_capture_after_draw(frame)
		return
	_inject(frame)
	frame += 1
	if frame >= WARMUP_FRAMES + WINDOW_FRAMES:
		finished = true
		FrameProbe.finish({"stateHash": arm.world.state_hash(), "state": arm.world.state(), "checkpoints": checkpoints, "frames": frame})

# Input pauses until the HUD shows the world's state, at most CHECKPOINT_FRAMES.
func _checkpoint_settled() -> bool:
	var expected: Dictionary = arm.world.expected_display(Layout.first_visible_row(scroll))
	var shown: Dictionary = arm.display(Layout.first_visible_row(scroll)) if arm.kind != "A" else expected
	if shown == expected or checkpoint_waited >= CHECKPOINT_FRAMES:
		checkpoints.append({"frame": frame, "stateHash": arm.world.state_hash(), "expected": expected, "shown": shown, "matched": shown == expected, "waited": checkpoint_waited})
		checkpoint_waited = 0
		return true
	checkpoint_waited += 1
	return false

# Saves the frame as a PNG to look at and as raw RGB bytes that run.py compares.
func _capture_after_draw(checkpoint: int) -> void:
	captured_checkpoint = checkpoint
	await RenderingServer.frame_post_draw
	var image := get_viewport().get_texture().get_image()
	image.convert(Image.FORMAT_RGB8)
	image.resize(CAPTURE_SIZE.x, CAPTURE_SIZE.y, Image.INTERPOLATE_BILINEAR)
	var path := output_directory().path_join("checkpoint-%d" % checkpoint)
	DirAccess.make_dir_recursive_absolute(output_directory())
	image.save_png(path + ".png")
	FileAccess.open(path + ".rgb", FileAccess.WRITE).store_buffer(image.get_data())

func _inject(n: int) -> void:
	if n % 30 == 0:
		var index := (n / 30) % 3
		FrameProbe.damage_injected(index, _fraction_after_damage(index))
		_key(KEY_1 + index)
	if n % 120 == 15:
		_key(KEY_P)
	if n % 60 == 30:
		var direction := 1.0 if (n / 600) % 2 == 0 else -1.0
		for step in 3:
			scroll = clampf(scroll + direction * Layout.wheel_step(), 0, Layout.max_scroll())
			if arm.kind != "A":
				_wheel(direction)
	# A user's pointer reaches what it clicks a frame before the click, which
	# also hovers it, as Godot's buttons require.
	if n % 90 == 44 and arm.kind != "A":
		_motion(Layout.row_center(scroll), 0)
	if n % 300 == 299 and arm.kind != "A":
		_motion(Layout.slot_center(((n + 1) / 300) % 2), 0)
	if n % 90 == 45:
		var row := Layout.first_visible_row(scroll)
		if arm.kind == "A":
			arm.world.use_item(arm.world.inventory.items[row].id)
		else:
			_click(Layout.row_center(scroll))
	if n % 300 == 0 and n > 0:
		drag_from = (n / 300) % 2
		drag_started = n
		if arm.kind != "A":
			_mouse_button(Layout.slot_center(drag_from), true)
	if drag_started >= 0 and n > drag_started and n <= drag_started + DRAG_FRAMES:
		var weight := float(n - drag_started) / DRAG_FRAMES
		if arm.kind != "A":
			_motion(Layout.slot_center(drag_from).lerp(Layout.slot_center(drag_from + 1), weight), MOUSE_BUTTON_MASK_LEFT)
	if drag_started >= 0 and n == drag_started + DRAG_FRAMES + 1:
		if arm.kind == "A":
			# A HUD can't drag an empty slot.
			if arm.world.slots[drag_from] != null:
				arm.world.move_slot(drag_from, drag_from + 1)
		else:
			_mouse_button(Layout.slot_center(drag_from + 1), false)
		drag_started = -1

func _fraction_after_damage(index: int) -> float:
	var enemy: Node2D = arm.world.enemies[index]
	var health: int = enemy.maximum_health if enemy.health <= 10 else enemy.health - 10
	return float(health) / enemy.maximum_health

func _key(keycode: Key) -> void:
	for pressed in [true, false]:
		var event := InputEventKey.new()
		event.keycode = keycode
		event.physical_keycode = keycode
		event.pressed = pressed
		get_viewport().push_input(event)

func _wheel(direction: float) -> void:
	for pressed in [true, false]:
		var event := InputEventMouseButton.new()
		event.button_index = MOUSE_BUTTON_WHEEL_DOWN if direction > 0 else MOUSE_BUTTON_WHEEL_UP
		event.factor = 1.0
		event.pressed = pressed
		event.position = Layout.INVENTORY.get_center()
		event.global_position = event.position
		get_viewport().push_input(event)

func _click(position: Vector2) -> void:
	_mouse_button(position, true)
	_mouse_button(position, false)

func _mouse_button(position: Vector2, pressed: bool) -> void:
	var event := InputEventMouseButton.new()
	event.button_index = MOUSE_BUTTON_LEFT
	event.button_mask = MOUSE_BUTTON_MASK_LEFT if pressed else 0
	event.pressed = pressed
	event.position = position
	event.global_position = position
	get_viewport().push_input(event)

func _motion(position: Vector2, button_mask: int) -> void:
	var event := InputEventMouseMotion.new()
	event.button_mask = button_mask
	event.position = position
	event.global_position = position
	event.relative = Vector2(Layout.SLOT_STEP / DRAG_FRAMES, 0)
	get_viewport().push_input(event)
