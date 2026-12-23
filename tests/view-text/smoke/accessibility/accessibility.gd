extends ReactNativeRootView

# Selects text as a pointer does, for the check to read back.

func _ready() -> void:
	while get_native_node("paragraph") == null:
		await get_tree().process_frame
	# Past the first layout.
	await get_tree().create_timer(0.5).timeout
	var line := (get_native_node("paragraph") as Control).size.y / 2
	for press in 3:
		button("paragraph", Vector2(5, line + 5), true, press == 1)
		button("paragraph", Vector2(5, line + 5), false)
	button("mixed", Vector2(1, 5), true)
	move("mixed", Vector2(40, 5))
	button("mixed", Vector2(40, 5), false)

func send(native_id: String, event: InputEventMouse, position: Vector2) -> void:
	event.position = (get_native_node(native_id) as Control).global_position + position
	event.global_position = event.position
	get_viewport().push_input(event)

func button(native_id: String, position: Vector2, pressed: bool, double_click := false) -> void:
	var event := InputEventMouseButton.new()
	event.button_index = MOUSE_BUTTON_LEFT
	event.pressed = pressed
	event.double_click = double_click
	send(native_id, event, position)

func move(native_id: String, position: Vector2) -> void:
	var event := InputEventMouseMotion.new()
	event.button_mask = MOUSE_BUTTON_MASK_LEFT
	send(native_id, event, position)
