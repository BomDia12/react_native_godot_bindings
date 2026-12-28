extends "res://smoke/support/smoke_case.gd"

# Fingers that hold sticks and press buttons at the same time.

func smoke_id() -> String:
	return "touch-buttons"

func ready_to_validate():
	return get_native_node("jump") != null

func center(native_id: String) -> Vector2:
	return (get_native_node(native_id) as Control).get_global_rect().get_center()

func touch(index: int, at: Vector2, pressed: bool) -> void:
	var event := InputEventScreenTouch.new()
	event.index = index
	event.position = at
	event.pressed = pressed
	get_viewport().push_input(event)

func drag(index: int, at: Vector2) -> void:
	var event := InputEventScreenDrag.new()
	event.index = index
	event.position = at
	get_viewport().push_input(event)

func settle() -> void:
	for i in 12:
		await get_tree().process_frame

# Waits for the expected events, and then for any that shouldn't come.
func expect(label: String, expected: Array) -> String:
	await wait_until(func(): return await js("__touchButtons.events.length") >= expected.size(), label)
	await settle()
	var seen: Array = await js("__touchButtons.events.splice(0)")
	return "" if seen == expected else "%s: %s instead of %s" % [label, seen, expected]

func validate_smoke():
	for check: Callable in [check_sticks, check_buttons_together, check_lifts, check_moved_root, check_unmount, check_other_input]:
		var failure: String = await check.call()
		if not failure.is_empty():
			return failure
	return ""

# Each finger's own view follows it, also when both move within one frame. A
# PanResponder stays held too, though it averages both fingers' movement.
func check_sticks() -> String:
	for stick: String in ["stick", "pan"]:
		var at := center(stick)
		touch(0, at, true)
		var failure := await expect("holding the %s" % stick, [stick + " start"])
		if not failure.is_empty():
			return failure
		touch(1, center("fire"), true)
		failure = await expect("a second finger on a button", ["fire in"])
		if not failure.is_empty():
			return failure
		if get_native_node("fire_down") == null:
			return "a held button did not render as pressed"
		drag(0, at + Vector2(30, 10))
		if stick == "stick":
			drag(1, center("fire") + Vector2(-6, 0))
		await settle()
		var moved = await js("__touchButtons.%s" % stick)
		if moved == null or (stick == "stick" and moved != [30, 10]):
			return "the %s moved by %s" % [stick, moved]
		touch(1, center("fire"), false)
		failure = await expect("lifting the second finger", ["fire press", "fire out"])
		if not failure.is_empty():
			return failure
		if get_native_node("fire_up") == null:
			return "a lifted button still rendered as pressed"
		touch(0, at, false)
		failure = await expect("lifting the %s" % stick, [stick + " end"])
		if not failure.is_empty():
			return failure
	return ""

func check_buttons_together() -> String:
	touch(0, center("fire"), true)
	touch(1, center("jump"), true)
	touch(2, center("jump"), true)
	touch(2, center("jump"), false)
	touch(0, center("fire"), false)
	touch(1, center("jump"), false)
	return await expect("two buttons and a third finger", ["fire in", "jump in", "fire press", "fire out", "jump press", "jump out"])

# A button stays pressed until its finger lifts, and only a lift over it presses.
func check_lifts() -> String:
	var over := center("fire")
	touch(0, over, true)
	drag(0, over + Vector2(0, 200))
	var failure := await expect("a finger that slid away", ["fire in"])
	if not failure.is_empty():
		return failure
	touch(0, over + Vector2(0, 200), false)
	failure = await expect("a finger that lifted away", ["fire out"])
	if not failure.is_empty():
		return failure
	touch(0, over + Vector2(0, 45), true)
	touch(0, over + Vector2(0, 45), false)
	return await expect("a tap in the hit slop", ["fire in", "fire press", "fire out"])

# Where the root is changes nothing, nor whether a Modal takes the button out of it.
func check_moved_root() -> String:
	position = Vector2(200, 150)
	await js("__touchButtons.set({dialog: true})")
	var failure := await wait_until(func(): return get_native_node("confirm") and (get_native_node("confirm") as Control).is_visible_in_tree(), "the dialog to open")
	if failure.is_empty():
		failure = await check_taps("confirm")
	await js("__touchButtons.set({})")
	await settle()
	if failure.is_empty():
		failure = await check_taps("fire")
	position = Vector2.ZERO
	await settle()
	return failure

func check_taps(button: String) -> String:
	var over := center(button)
	touch(0, over, true)
	touch(0, over, false)
	var failure := await expect("a tap on %s in a moved root" % button, [button + " in", button + " press", button + " out"])
	if not failure.is_empty():
		return failure
	touch(0, over, true)
	touch(0, over + Vector2(60, 0), false)
	return await expect("a finger that lifted beside %s in a moved root" % button, [button + " in", button + " out"])

func check_unmount() -> String:
	touch(0, center("jump"), true)
	await settle()
	await js("__touchButtons.set({disabled: true})")
	var failure := await expect("disabling a held button", ["jump in", "jump out"])
	if not failure.is_empty():
		return failure
	touch(0, center("jump"), false)
	touch(0, center("jump"), true)
	touch(0, center("jump"), false)
	failure = await expect("a disabled button", [])
	if not failure.is_empty():
		return failure
	await js("__touchButtons.set({})")
	await settle()
	touch(0, center("jump"), true)
	await settle()
	await js("__touchButtons.set(null)")
	failure = await expect("unmounting a held button", ["jump in", "jump out"])
	touch(0, center("fire") + Vector2(120, 0), false)
	return failure

func check_other_input() -> String:
	for pressed in [true, false]:
		var event := InputEventMouseButton.new()
		event.button_index = MOUSE_BUTTON_LEFT
		event.pressed = pressed
		event.position = center("fire")
		event.global_position = event.position
		get_viewport().push_input(event)
	var failure := await expect("a mouse click", ["fire in", "fire press", "fire out"])
	if not failure.is_empty():
		return failure
	(get_native_node("fire") as Control).grab_focus()
	for pressed in [true, false]:
		var event := InputEventKey.new()
		event.keycode = KEY_ENTER
		event.pressed = pressed
		get_viewport().push_input(event)
	return await expect("Enter on the focused button", ["fire in", "fire press", "fire out"])
