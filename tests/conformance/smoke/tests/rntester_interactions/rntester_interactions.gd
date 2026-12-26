# Runs every script of res://cases, which is named after the example it drives
# and gets this node, with its input and lookup helpers, as `t`.
extends "res://smoke/rntester_test.gd"

@export_dir var cases := "res://cases"

var key := ""

func run() -> void:
	# Without a display no mouse enters the window, and Godot only focuses a
	# pressed control that the mouse is over.
	get_window().notification(Viewport.NOTIFICATION_VP_MOUSE_ENTER)
	for file in DirAccess.get_files_at(cases):
		if file.get_extension() == "gd":
			key = file.get_basename()
			await load(cases.path_join(file)).new().run(self)

func show(title: String) -> void:
	await show_example(key, title)

func controls(matches: Callable, node: Node = root) -> Array[Node]:
	var found: Array[Node] = []
	if node is Control and matches.call(node):
		found.append(node)
	for child in node.get_children(true):
		found.append_array(controls(matches, child))
	return found

func first(matches: Callable) -> Control:
	var found := controls(matches)
	return null if found.is_empty() else found[0]

func target(id: String) -> Control:
	return first(func(control: Control): return control.get_meta("react_native_test_id", "") == id)

func text(value: String) -> Control:
	return first(func(control: Control): return control.is_class("RNTextControl") and control.get_text() == value)

func texts(node: Node) -> Array:
	return controls(func(control: Control): return control.is_class("RNTextControl"), node).map(func(control): return control.get_text())

func wait_for_text(value: String) -> bool:
	return await wait_until(func(): return text(value) != null, "the text '%s'" % value)

func center(control: Control) -> Vector2:
	return control.get_global_rect().get_center()

func mouse(at: Vector2, pressed: bool) -> void:
	var event := InputEventMouseButton.new()
	event.button_index = MOUSE_BUTTON_LEFT
	event.button_mask = MOUSE_BUTTON_MASK_LEFT if pressed else 0
	event.pressed = pressed
	event.position = at
	event.global_position = at
	get_viewport().push_input(event)

func touch(at: Vector2, pressed: bool) -> void:
	var event := InputEventScreenTouch.new()
	event.pressed = pressed
	event.position = at
	get_viewport().push_input(event)

func tap(at: Vector2) -> void:
	mouse(at, true)
	await frames(2)
	mouse(at, false)

# Moves the pressed mouse, or the touch, in steps, leaving JavaScript time to
# answer each.
func drag(from: Vector2, to: Vector2, steps := 5, touching := false) -> void:
	var previous := from
	for i in steps:
		var event: InputEvent = InputEventScreenDrag.new() if touching else InputEventMouseMotion.new()
		event.position = from.lerp(to, float(i + 1) / steps)
		event.relative = event.position - previous
		if not touching:
			event.global_position = event.position
			event.button_mask = MOUSE_BUTTON_MASK_LEFT
		previous = event.position
		get_viewport().push_input(event)
		await js("0")
		await frames(2)

func type(value: String) -> void:
	for character in value:
		var event := InputEventKey.new()
		event.pressed = true
		event.unicode = character.unicode_at(0)
		get_viewport().push_input(event)
