extends Node

const WAIT_MSEC := 20000

signal never

@onready var root: ReactNativeRootView = $Root

func smoke_id() -> String:
	return ""

func run() -> void:
	pass

func _ready() -> void:
	_start.call_deferred()

func _start() -> void:
	await run()
	print("RN_SMOKE_OK: %s" % smoke_id())
	get_tree().quit(0)

# Awaiting this ends the test, so a case never continues past a failure.
func fail(message: String) -> void:
	printerr("RN_SMOKE_FAILED: %s: %s" % [smoke_id(), message])
	get_tree().quit(1)
	await never

func js(code: String) -> Variant:
	return await ReactNativeHost.evaluate(code)

# Polls a condition, which may await, until it holds.
func wait_until(condition: Callable, label: String) -> void:
	var scale := maxf(1.0, OS.get_environment("RN_SMOKE_TIMEOUT_SCALE").to_float())
	var deadline := Time.get_ticks_msec() + int(WAIT_MSEC * scale)
	while not await condition.call():
		if Time.get_ticks_msec() >= deadline:
			await fail("timed out waiting for %s" % label)
		await get_tree().process_frame

func pause(seconds: float) -> void:
	await get_tree().create_timer(seconds).timeout

func view(test_id: String, node: Node = root) -> Control:
	if node is Control and node.get_meta("react_native_test_id", "") == test_id:
		return node
	for child in node.get_children(true):
		var found := view(test_id, child)
		if found != null:
			return found
	return null

func text(test_id: String) -> String:
	var control := view(test_id)
	return "" if control == null else control.get_text()

func expect_text(test_id: String, expected: String) -> void:
	await wait_until(func(): return text(test_id) == expected, "%s to show \"%s\"" % [test_id, expected])

func center(test_id: String) -> Vector2:
	return view(test_id).get_global_rect().get_center()

func mouse_button(at: Vector2, button: MouseButton, pressed: bool) -> void:
	var event := InputEventMouseButton.new()
	event.button_index = button
	event.pressed = pressed
	event.position = at
	event.global_position = at
	if pressed and button == MOUSE_BUTTON_LEFT:
		event.button_mask = MOUSE_BUTTON_MASK_LEFT
	get_viewport().push_input(event)

func click(test_id: String) -> void:
	await wait_until(func(): return view(test_id) != null and view(test_id).size.y > 0, "%s to lay out" % test_id)
	mouse_button(center(test_id), MOUSE_BUTTON_LEFT, true)
	await pause(0.05)
	mouse_button(center(test_id), MOUSE_BUTTON_LEFT, false)

func drag(from: Vector2, offset: Vector2) -> void:
	const STEPS := 5
	mouse_button(from, MOUSE_BUTTON_LEFT, true)
	for step in range(1, STEPS + 1):
		await pause(0.02)
		var event := InputEventMouseMotion.new()
		event.position = from + offset * step / STEPS
		event.global_position = event.position
		event.relative = offset / STEPS
		event.button_mask = MOUSE_BUTTON_MASK_LEFT
		get_viewport().push_input(event)
	mouse_button(from + offset, MOUSE_BUTTON_LEFT, false)

func type(characters: String) -> void:
	for character in characters:
		for pressed in [true, false]:
			var event := InputEventKey.new()
			event.keycode = OS.find_keycode_from_string(character)
			event.unicode = character.unicode_at(0)
			event.pressed = pressed
			get_viewport().push_input(event)
		await get_tree().process_frame

func wheel_until(test_id: String, condition: Callable, label: String) -> void:
	await wait_until(func():
		if await condition.call():
			return true
		for pressed in [true, false]:
			mouse_button(center(test_id), MOUSE_BUTTON_WHEEL_DOWN, pressed)
		return false, label)
