extends RefCounted

# Compares presses, focus and dialogs with Godot's own controls, and with what
# React Native does on Android.

const SmokeCase := preload("res://smoke/support/smoke_case.gd")

var root: SmokeCase

func _init(p_root: SmokeCase) -> void:
	root = p_root

func run() -> String:
	var failures := PackedStringArray()
	for check in [check_hiding, check_focus, check_right_to_left, check_dialogs]:
		var failure: String = await check.call()
		if not failure.is_empty():
			failures.append(failure)
	return "\n".join(failures)

func center(control: Control) -> Vector2:
	return control.get_screen_transform() * (control.size / 2)

func mouse(position: Vector2, pressed: bool) -> void:
	var event := InputEventMouseButton.new()
	event.button_index = MOUSE_BUTTON_LEFT
	event.button_mask = MOUSE_BUTTON_MASK_LEFT if pressed else 0
	event.pressed = pressed
	event.position = position
	event.global_position = position
	root.get_viewport().push_input(event)

func touch(position: Vector2, pressed: bool) -> void:
	var event := InputEventScreenTouch.new()
	event.pressed = pressed
	event.position = position
	root.get_viewport().push_input(event)

func hide_while_pressed(shown: CanvasItem, held: Vector2, next: Vector2, pointer: Callable) -> void:
	pointer.call(held, true)
	await root.next_frame()
	shown.hide()
	pointer.call(held, false)
	await root.next_frame()
	shown.show()
	await root.next_frame()
	pointer.call(next, true)
	await root.next_frame()
	pointer.call(next, false)
	await root.next_frame()

# Hiding the interface ends a press without a click, and the next click counts.
func check_hiding() -> String:
	var expected := []
	var panel := Control.new()
	root.get_parent().add_child(panel)
	for name in ["held", "next"]:
		var button := Button.new()
		button.size = Vector2(30, 30)
		button.position = root.get_viewport_rect().size - Vector2(30 if name == "held" else 60, 30)
		button.pressed.connect(func(): expected.append(name))
		panel.add_child(button)
	await root.next_frame()
	await hide_while_pressed(panel, center(panel.get_child(0)), center(panel.get_child(1)), mouse)
	panel.queue_free()
	var failures := PackedStringArray()
	for pointer: Callable in [mouse, touch]:
		await root.js("__reference.input.presses = []")
		await hide_while_pressed(root, center(root.get_native_node("held")), center(root.get_native_node("next")), pointer)
		var pressed: Array = await root.js("__reference.input.presses")
		if pressed != expected:
			failures.append("hidden during a %s press, Pressables count the presses %s, and Godot Buttons %s" % [pointer.get_method(), pressed, expected])
	return "\n".join(failures)

func focus_control(native_id: String) -> Control:
	var control: Control = root.get_native_node(native_id)
	if control.focus_mode != Control.FOCUS_NONE:
		return control
	for child in control.get_children(true):
		if child is Control and child.focus_mode != Control.FOCUS_NONE:
			return child
	return null

func check_focus() -> String:
	var expected := []
	await root.js("__reference.input.focus = []")
	for name: String in ["pressable", "switch", "slider", "input", "multiline"]:
		var control := focus_control("focus-" + name)
		control.focus_entered.connect(func(): expected.append("focus " + name))
		control.focus_exited.connect(func(): expected.append("blur " + name))
		control.grab_focus()
	root.get_viewport().gui_release_focus()
	await root.next_frame()
	var reported: Array = await root.js("__reference.input.focus")
	return "" if reported == expected else "React Native reported the focus %s, and Godot %s" % [reported, expected]

# As on Android, a right-to-left row opens at its right end, and what it shows
# stays in place while it grows at the other end.
func check_right_to_left() -> String:
	var offsets := func(): return ["ltr", "rtl", "ltrPlaced", "rtlPlaced"].map(func(row): return root.get_native_node(row).scroll_horizontal)
	var opened: Array = offsets.call()
	await root.js("__reference.input.setRowWidth(260)")
	await root.next_frame()
	await root.next_frame()
	var grown: Array = offsets.call()
	if [opened, grown] != [[0, 150, 140, 30], [0, 210, 140, 90]]:
		return "horizontal ScrollViews opened at %s and grew to %s" % [opened, grown]
	return ""

func check_dialogs() -> String:
	var failures := PackedStringArray()
	for effect: String in await root.js("__reference.input.effects"):
		await root.js("__reference.input.setEffect('%s')" % effect)
		var failure: String = await root.wait_until(func(): return await root.js("__reference.input.effect") == effect, "the effect")
		if failure.is_empty():
			failure = await check_dialog()
		if not failure.is_empty():
			failures.append("a Modal inside a view with the effect %s %s" % [effect, failure])
			await root.js("__reference.input.setAsks(false)")
	return "\n".join(failures)

# Android shows a Modal in a window of its own, whatever holds it.
func check_dialog() -> String:
	await root.next_frame()
	var opener: Control = root.get_native_node("opener")
	opener.grab_focus()
	await root.js("Object.assign(__reference.input, {answers: 0, closeRequests: 0}).setAsks(true)")
	var failure: String = await root.wait_until(func(): return root.get_native_node("answer") != null, "the dialog")
	if not failure.is_empty():
		return failure
	var dialog: Control = root.get_native_node("dialog")
	var window := root.get_viewport_rect().size
	# React lays the dialog out once it knows the window's size.
	failure = await root.wait_until(func(): return dialog.size == window and center(dialog) == window / 2, "the dialog to fill its window")
	if not failure.is_empty():
		return "is %s high and wide around %s, and the window %s" % [dialog.size, center(dialog), window]
	var original := root.get_window().size
	root.get_window().size += Vector2i(40, 30)
	failure = await root.wait_until(func(): return dialog.size == root.get_viewport_rect().size, "the dialog to follow its window")
	root.get_window().size = original
	if failure.is_empty():
		failure = await root.wait_until(func(): return dialog.size == window, "the dialog to follow its window back")
	if not failure.is_empty():
		return "is %s high and wide: %s" % [dialog.size, failure]
	var place := center(root.get_native_node("answer"))
	mouse(place, true)
	await root.next_frame()
	mouse(place, false)
	var cancel := InputEventAction.new()
	cancel.action = "ui_cancel"
	cancel.pressed = true
	root.get_viewport().push_input(cancel)
	await root.next_frame()
	var heard: Array = await root.js("[__reference.input.answers, __reference.input.closeRequests]")
	if heard != [1, 1]:
		return "got [presses, close requests] %s from a click and a back press" % [heard]
	await root.js("__reference.input.setAsks(false)")
	failure = await root.wait_until(func(): return root.get_native_node("answer") == null, "the dialog to close")
	if failure.is_empty() and not opener.has_focus():
		failure = "didn't give the focus back"
	return failure
