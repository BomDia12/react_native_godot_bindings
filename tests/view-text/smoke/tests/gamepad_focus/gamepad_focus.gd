extends Node

# A gamepad drives React views through Godot's ui_* actions: D-pad focus
# follows nextFocus* props, A presses the focused view, and B reaches
# BackHandler only while JavaScript listens for it, and reaches the game when
# no listener handles it. An open Modal keeps focus and closes by B or by
# Android's back before BackHandler hears of either.

const WAIT_MSEC := 20000

var failed := false
var unhandled_cancels := 0

@onready var root: ReactNativeRootView = $Root

func fail(message: String) -> void:
	if not failed:
		failed = true
		printerr("RN_SMOKE_FAILED: gamepad-focus: %s" % message)
		get_tree().quit(1)

func js(code: String) -> Variant:
	return await ReactNativeHost.evaluate(code)

func wait_until(condition: Callable, label: String) -> bool:
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	while Time.get_ticks_msec() < deadline:
		if await condition.call():
			return true
		await get_tree().process_frame
	fail("timed out waiting for %s" % label)
	return false

func push(button: JoyButton, pressed: bool) -> void:
	var event := InputEventJoypadButton.new()
	event.button_index = button
	event.pressed = pressed
	get_viewport().push_input(event)

func press(button: JoyButton) -> void:
	push(button, true)
	push(button, false)

func push_enter(pressed: bool) -> void:
	push_key(KEY_ENTER, pressed)

func push_key(keycode: Key, pressed: bool) -> void:
	var event := InputEventKey.new()
	event.keycode = keycode
	event.pressed = pressed
	get_viewport().push_input(event)

func focused(native_id: String) -> bool:
	var control = root.get_native_node(native_id)
	return control != null and get_viewport().gui_get_focus_owner() == control

func back_presses() -> int:
	return int(await js("__godotGamepad.backPresses"))

func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("ui_cancel"):
		unhandled_cancels += 1

func bind(action: StringName, button: JoyButton) -> void:
	var event := InputEventJoypadButton.new()
	event.button_index = button
	InputMap.action_add_event(action, event)

# Godot binds no gamepad button to accept or cancel; games add them as Godot
# UIs need them too.
func _ready() -> void:
	bind(&"ui_accept", JOY_BUTTON_A)
	bind(&"ui_cancel", JOY_BUTTON_B)
	_run.call_deferred()

func open_dialog() -> bool:
	await js("__godotGamepadOpenDialog()")
	return await wait_until(func(): return focused("confirm"), "hasTVPreferredFocus to focus the dialog's button")

# Waits for React to unmount the content too: a view asks for its preferred focus
# once, so a dialog opened again before that would not focus its button.
func dialog_closed(requests: int) -> bool:
	return await wait_until(func():
		return await js("__godotGamepad.closeRequests") == requests and focused("last") and root.get_native_node("confirm") == null,
		"close request %d to close the dialog and return focus" % requests)

func check_dialog() -> bool:
	if not await open_dialog():
		return false
	press(JOY_BUTTON_DPAD_DOWN)
	press(JOY_BUTTON_DPAD_DOWN)
	if not focused("cancel"):
		fail("the D-pad moved focus out of the dialog")
		return false
	press(JOY_BUTTON_B)
	if not await dialog_closed(1) or not await open_dialog():
		return false
	if not await wait_until(func(): return not get_tree().quit_on_go_back, "an open dialog to keep Android's back from quitting"):
		return false
	get_tree().root.propagate_notification(NOTIFICATION_WM_GO_BACK_REQUEST)
	if not await dialog_closed(2):
		return false
	if not await open_dialog():
		return false
	# As when an input inside submits and blurs.
	get_viewport().gui_release_focus()
	press(JOY_BUTTON_B)
	if not await dialog_closed(3) or not await check_dialog_in_window():
		return false
	if await back_presses() != 2 or unhandled_cancels != 1:
		fail("a press that closed the dialog also reached BackHandler or the game")
		return false
	return true

# Focus stays on a view behind the window, which must not take the press.
func check_dialog_in_window() -> bool:
	await js("__godotGamepadShowDialogWindow('open')")
	if not await wait_until(func():
		var confirm: Control = root.get_native_node("windowConfirm")
		return confirm != null and confirm.has_focus(), "the dialog in a window to take the window's focus"):
		return false
	if not focused("last"):
		fail("the window took the focus of the view behind it")
		return false
	press(JOY_BUTTON_B)
	if not await wait_until(func(): return await js("__godotGamepad.closeRequests") == 4, "B to close the dialog in a window"):
		return false
	var button: Control = root.get_native_node("windowButton")
	button.grab_focus()
	for pressed in [true, false]:
		var click := InputEventMouseButton.new()
		click.button_index = MOUSE_BUTTON_LEFT
		click.pressed = pressed
		click.position = (root.get_native_node("windowSpace") as Control).get_global_rect().get_center()
		button.get_window().push_input(click)
	if button.has_focus() or not focused("last"):
		fail("a click on empty space in the window did not release the window's focus alone")
		return false
	await js("__godotGamepadShowDialogWindow(null)")
	return await wait_until(func(): return root.get_native_node("windowConfirm") == null, "the window to go")

func open_other_dialog(other: ReactNativeRootView) -> bool:
	await js("__godotGamepadOpenOtherDialog()")
	if not await wait_until(func(): return other.get_native_node("otherDialog") != null, "the other root's dialog to open"):
		return false
	# The dialog shows at the end of the frame that mounts its content.
	await get_tree().process_frame
	return true

func closes_dialog(case: String, expected: Array, dialog_root: ReactNativeRootView, content: String) -> bool:
	press(JOY_BUTTON_B)
	return await wait_until(func():
		return await js("[__godotGamepad.closeRequests, __godotGamepad.otherCloseRequests]") == expected and dialog_root.get_native_node(content) == null,
		"B with %s to bring the close requests to %s and close the dialog" % [case, expected])

func add_other_root() -> ReactNativeRootView:
	var other := ReactNativeRootView.new()
	other.application_key = "GodotOtherRootApp"
	other.position = Vector2(200, 0)
	other.size = Vector2(200, 200)
	add_child(other)
	await wait_until(func():
		var toggle: Control = other.get_native_node("switch")
		return toggle != null and toggle.has_focus() and toggle.get_node_or_null(toggle.focus_neighbor_top) == other.get_native_node("above"), "a Switch to take its preferred focus and its nextFocusUp")
	return other

# The other root comes later in the tree, so it sees a press first.
func check_other_root() -> bool:
	var other := await add_other_root()
	# The other root's dialog has no view with preferred focus, so it takes the
	# focus itself.
	if not await open_dialog() or not await open_other_dialog(other):
		return false
	if not await closes_dialog("focus in the older dialog", [5, 1], other, "otherDialog") or not await wait_until(func(): return focused("confirm"), "the focus to return to the older dialog"):
		return false
	if not await closes_dialog("one dialog left", [6, 1], root, "confirm"):
		return false
	if not await open_other_dialog(other) or not await open_dialog():
		return false
	get_viewport().gui_release_focus()
	if not await closes_dialog("no focus", [7, 1], root, "confirm") or not await closes_dialog("the other root's dialog left", [7, 2], other, "otherDialog"):
		return false
	other.hide()
	if not await open_dialog() or not await open_other_dialog(other):
		return false
	if not await closes_dialog("a newer dialog in a hidden root", [8, 2], root, "confirm"):
		return false
	other.queue_free()
	other = await add_other_root()
	if not await open_dialog() or not await open_other_dialog(other):
		return false
	other.queue_free()
	return await wait_until(func(): return focused("confirm"), "the focus to return from a dialog whose root went") and await closes_dialog("the other root gone", [9, 2], root, "confirm")

# The Input Map says which keys press a view, as it does for Godot's buttons.
func check_remapped_accept() -> bool:
	var presses: int = await js("__godotGamepad.presses.length")
	var original := InputMap.action_get_events("ui_accept")
	var interact := InputEventKey.new()
	interact.keycode = KEY_E
	InputMap.action_add_event("ui_accept", interact)
	for event in original:
		if event is InputEventKey:
			InputMap.action_erase_event("ui_accept", event)
	for keycode: Key in [KEY_SPACE, KEY_ENTER, KEY_E]:
		push_key(keycode, true)
		push_key(keycode, false)
	await get_tree().create_timer(0.2).timeout
	InputMap.action_erase_event("ui_accept", interact)
	for event in original:
		if event is InputEventKey:
			InputMap.action_add_event("ui_accept", event)
	presses = await js("__godotGamepad.presses.length") - presses
	if presses != 1:
		fail("Space, Enter and E pressed the button %d times with only E in ui_accept" % presses)
	return not failed

func _run() -> void:
	if not await wait_until(func(): return focused("first"), "hasTVPreferredFocus to focus the first button"):
		return
	var first: Control = root.get_native_node("first")
	if not await wait_until(func(): return not first.focus_neighbor_bottom.is_empty(), "nextFocusDown to resolve"):
		return
	if first.get_node_or_null(first.focus_next) != root.get_native_node("last"):
		fail("nextFocusForward did not become the first button's focus_next: %s" % first.focus_next)
		return
	press(JOY_BUTTON_DPAD_DOWN)
	if not focused("last"):
		fail("D-pad down did not follow nextFocusDown to the last button")
		return
	press(JOY_BUTTON_A)
	if not await wait_until(func(): return (await js("__godotGamepad.presses")) == ["last"], "A to press the focused button"):
		return

	var last: Control = root.get_native_node("last")
	for push_accept in [func(pressed): push(JOY_BUTTON_A, pressed), push_enter]:
		push_accept.call(true)
		first.grab_focus()
		push_accept.call(false)
		last.grab_focus()
		push_accept.call(true)
		push_accept.call(false)
	if not await wait_until(func(): return (await js("__godotGamepad.presses.length")) >= 3, "A and Enter to press the last button"):
		return
	var presses = await js("__godotGamepad.presses")
	if presses != ["last", "last", "last"]:
		fail("a view that saw only the release of A or Enter was pressed: %s" % [presses])
		return
	if not await check_remapped_accept():
		return

	await js("__godotListenForBack(true)")
	press(JOY_BUTTON_B)
	if not await wait_until(func(): return await back_presses() == 1, "B to reach BackHandler"):
		return
	if unhandled_cancels != 0:
		fail("a handled back press also reached the game")
		return
	await js("__godotGamepad.handlesBack = false")
	press(JOY_BUTTON_B)
	if not await wait_until(func(): return await back_presses() == 2 and unhandled_cancels == 1, "an unhandled back press to reach the game"):
		return
	if not await check_dialog():
		return
	await js("__godotListenForBack(false)")
	press(JOY_BUTTON_B)
	await get_tree().process_frame
	if unhandled_cancels != 2 or await back_presses() != 2:
		fail("without listeners, B did not stay with the game (%d unhandled, %d back presses)" % [unhandled_cancels, await back_presses()])
		return
	if not await wait_until(func(): return get_tree().quit_on_go_back, "Android's back to quit again without a dialog or listeners"):
		return
	if not await open_dialog():
		return
	if not await wait_until(func(): return not get_tree().quit_on_go_back, "a dialog without BackHandler listeners to keep Android's back from quitting"):
		return
	root.hide()
	if not await wait_until(func(): return get_tree().quit_on_go_back, "Android's back to quit while the dialog's root is hidden"):
		return
	press(JOY_BUTTON_B)
	if unhandled_cancels != 3 or await js("__godotGamepad.closeRequests") != 4:
		fail("a dialog in a hidden root took B from the game")
		return
	root.show()
	if not await wait_until(func(): return not get_tree().quit_on_go_back, "the dialog to take Android's back again"):
		return
	get_tree().root.propagate_notification(NOTIFICATION_WM_GO_BACK_REQUEST)
	if not await dialog_closed(5):
		return
	await js("__godotGamepadClearNextFocus()")
	if not await wait_until(func(): return first.focus_neighbor_bottom.is_empty() and first.focus_next.is_empty(), "removed nextFocus props to clear the focus neighbors"):
		return

	var focus_owners: Array[Control] = []
	get_viewport().gui_focus_changed.connect(func(control): focus_owners.append(control))
	# The sentinel mounts in the same commit as the unfocusable view, so once
	# its preferred focus applies, the unfocusable view's would have too.
	await js("__godotGamepadShowLate('unfocusable')")
	if not await wait_until(func(): return focused("sentinel"), "the preferred view mounted beside the unfocusable one to take focus"):
		return
	if focus_owners.has(root.get_native_node("late")):
		fail("hasTVPreferredFocus focused a view that can't take focus")
		return
	await js("__godotGamepadShowLate('focusable')")
	if not await wait_until(func(): return focused("late"), "hasTVPreferredFocus to focus the view once it can take focus"):
		return
	if not await check_other_root():
		return
	print("RN_SMOKE_OK: gamepad-focus")
	get_tree().quit(0)
