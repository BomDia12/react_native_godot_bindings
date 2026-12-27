extends ReactNativeRootView

const TEST_ID := "input-overrides"
const WAIT_MSEC := 20000
const SNAP_INTERVAL := 100.0

var failed := false

class KeyCounter extends Node:
	var keys: Array[Key] = []

	func _input(event: InputEvent) -> void:
		if event is InputEventKey and event.pressed:
			keys.append(event.keycode)

func fail(message: String) -> void:
	if not failed:
		failed = true
		printerr("RN_SMOKE_FAILED: %s: %s" % [TEST_ID, message])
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

func _ready() -> void:
	_run.call_deferred()

func _run() -> void:
	if not await wait_until(func(): return get_native_node("snapping") != null and get_native_node("inside_input") != null, "the views to mount"):
		return
	if not await _check_snapping_release():
		return
	if not await _check_momentum_release():
		return
	if not await _check_hidden_release():
		return
	if not await _check_drag_during_momentum():
		return
	if not await _check_filtered_click():
		return
	if not await _check_filtered_keys():
		return
	if not await _check_nested_focus():
		return
	print("RN_SMOKE_OK: %s" % TEST_ID)
	get_tree().quit(0)

# Only an event through Input changes which buttons Input reports as pressed.
func button(position: Vector2, pressed: bool, through_input := false) -> void:
	var event := InputEventMouseButton.new()
	event.button_index = MOUSE_BUTTON_LEFT
	event.pressed = pressed
	event.position = position
	event.global_position = position
	if through_input:
		Input.parse_input_event(event)
		Input.flush_buffered_events()
	else:
		get_viewport().push_input(event)

func touch(position: Vector2, pressed: bool) -> void:
	var event := InputEventScreenTouch.new()
	event.pressed = pressed
	event.position = position
	get_viewport().push_input(event)

func drag(position: Vector2, relative: Vector2) -> void:
	var event := InputEventScreenDrag.new()
	event.position = position
	event.relative = relative
	get_viewport().push_input(event)

func phases(scroller: String) -> Array:
	return await js("__inputOverrides.phases.%s" % scroller)

func is_snapped(offset: float) -> bool:
	return is_equal_approx(fposmod(offset, SNAP_INTERVAL), 0.0)

# A release with no drag speed ends the drag, then snaps with the momentum
# events of a phone; motion before the deferred end of the drag runs must not
# repeat them.
func _check_snapping_release() -> bool:
	var scroll: ScrollContainer = get_native_node("snapping")
	var start := scroll.get_global_rect().get_center()
	touch(start, true)
	drag(start + Vector2(0, -30), Vector2(0, -30))
	drag(start + Vector2(0, -70), Vector2(0, -40))
	touch(start + Vector2(0, -70), false)
	drag(start + Vector2(0, -60), Vector2(0, 10))
	if not await wait_until(func(): return (await phases("snapping")).size() >= 4, "the snapping drag's phases"):
		return false
	if not await wait_until(func(): return scroll.scroll_vertical > 0 and is_snapped(scroll.scroll_vertical), "the release to snap"):
		return false
	for _frame in 10:
		await get_tree().process_frame
	var seen: Array = await phases("snapping")
	if seen != ["beginDrag", "endDrag", "momentumBegin", "momentumEnd"]:
		fail("a release without speed should end the drag and snap, but sent %s" % [seen])
		return false
	return true

# A release while the drag still has speed ends the drag and starts momentum,
# which ends on a snap point.
func _check_momentum_release() -> bool:
	var scroll: ScrollContainer = get_native_node("momentum")
	var start := scroll.get_global_rect().get_center()
	touch(start, true)
	drag(start + Vector2(0, -20), Vector2(0, -20))
	await get_tree().process_frame
	drag(start + Vector2(0, -40), Vector2(0, -20))
	await get_tree().process_frame
	touch(start + Vector2(0, -40), false)
	drag(start + Vector2(0, -30), Vector2(0, 10))
	if not await wait_until(func(): return (await phases("momentum")).size() >= 4, "the momentum drag's phases"):
		return false
	var seen: Array = await phases("momentum")
	if seen != ["beginDrag", "endDrag", "momentumBegin", "momentumEnd"]:
		fail("a release with speed should end the drag and then its momentum, but sent %s" % [seen])
		return false
	if not await wait_until(func(): return is_snapped(scroll.scroll_vertical), "the momentum to end on a snap point"):
		return false
	return true

# Drags with speed left at the release, so ScrollContainer keeps scrolling.
func fling(scroll: ScrollContainer) -> void:
	var start := scroll.get_global_rect().get_center()
	touch(start, true)
	for i in range(1, 3):
		drag(start + Vector2(0, -20 * i), Vector2(0, -20))
		await get_tree().process_frame
	touch(start + Vector2(0, -40), false)
	await get_tree().process_frame

func expect_phases(scroller: String, expected: Array, label: String) -> bool:
	if not await wait_until(func(): return (await phases(scroller)).size() >= expected.size(), "the phases of %s" % label):
		return false
	for _frame in 10:
		await get_tree().process_frame
	var seen: Array = await phases(scroller)
	if seen != expected:
		fail("%s sent %s" % [label, seen])
		return false
	return true

# A hidden ScrollView still gets the release of the touch it was pressed with.
func _check_hidden_release() -> bool:
	await js("__inputOverrides.clearPhases()")
	var scroll: ScrollContainer = get_native_node("snapping")
	var at := scroll.get_global_rect().get_center()
	touch(at, true)
	drag(at + Vector2(0, -40), Vector2(0, -40))
	scroll.hide()
	scroll.show()
	touch(at + Vector2(0, -40), false)
	return await expect_phases("snapping", ["beginDrag", "endDrag", "momentumBegin", "momentumEnd"], "a drag of a view hidden before the release")

func _check_drag_during_momentum() -> bool:
	await js("__inputOverrides.clearPhases()")
	var scroll: ScrollContainer = get_native_node("momentum")
	scroll.scroll_vertical = 0
	await fling(scroll)
	await fling(scroll)
	var one := ["beginDrag", "endDrag", "momentumBegin", "momentumEnd"]
	return await expect_phases("momentum", one + one, "a drag that starts during another's momentum")

func _check_filtered_click() -> bool:
	var pressable: Control = get_native_node("inside_press")
	if pressable.get_viewport() == get_viewport():
		fail("the filtered view does not render its children through an effect viewport")
		return false
	var center := get_viewport().get_screen_transform().affine_inverse() * pressable.get_screen_transform() * (pressable.size / 2)
	button(center, true)
	button(center, false)
	if not await wait_until(func(): return await js("__inputOverrides.presses === 1"), "the click inside the filtered view"):
		return false
	var outside: Control = get_native_node("outside")
	var input: LineEdit = get_native_node("inside_input").find_children("*", "LineEdit", true, false)[0]
	# Godot gives focus with a click only on the control it knows to be under the
	# mouse. A headless window learns that from events only inside its size, and
	# only when it embeds other windows.
	get_window().gui_embed_subwindows = true
	get_window().size = Vector2i(480, 480)
	await get_tree().process_frame
	const ALWAYS := 2
	for step: Array in [[outside, "filtered", 1], [input, "filtered", 1], [outside, "card", 1], [input, "card", 1], [outside, "card", ALWAYS]]:
		var focused: Control = step[0]
		focused.grab_focus()
		ProjectSettings.set_setting("gui/common/show_focus_state_on_pointer_event", step[2])
		var control: Control = get_native_node(step[1])
		var corner := get_viewport().get_screen_transform().affine_inverse() * control.get_screen_transform() * Vector2(control.size.x - 3, 3)
		var motion := InputEventMouseMotion.new()
		motion.position = corner
		motion.global_position = corner
		get_viewport().push_input(motion)
		button(corner, true, step[2] == ALWAYS)
		button(corner, false, step[2] == ALWAYS)
		await get_tree().process_frame
		var owners := get_tree().root.find_children("*", "Control", true, false).filter(func(node: Control): return node.has_focus())
		if not owners.is_empty():
			fail("a click on empty space of %s moved focus from %s to %s, with focus shown at %d" % [step[1], focused, owners, step[2]])
			return false
	ProjectSettings.set_setting("gui/common/show_focus_state_on_pointer_event", 1)
	return true

# A key typed into an input inside the effect viewport arrives there once, and
# keys keep reaching the viewport through unhandled input after focus moves out
# of the filtered view.
func _check_filtered_keys() -> bool:
	var input: LineEdit = get_native_node("inside_input").find_children("*", "LineEdit", true, false)[0]
	var counter := KeyCounter.new()
	input.get_viewport().add_child(counter)
	input.grab_focus()
	if not input.has_focus():
		fail("the input inside the filtered view did not take focus")
		return false
	type_key(KEY_A)
	if not await wait_until(func(): return await js("__inputOverrides.text") != "", "the key typed into the filtered view's input"):
		return false
	await get_tree().process_frame
	if await js("__inputOverrides.text") != "a" or counter.keys != [KEY_A]:
		fail("a key typed into the filtered view's input arrived as %s, and its viewport saw %s" % [await js("JSON.stringify(__inputOverrides.text)"), counter.keys])
		return false
	# The input leaves F5 unhandled, so nothing stops a second forward.
	type_key(KEY_F5)
	await get_tree().process_frame
	if counter.keys != [KEY_A, KEY_F5]:
		fail("while the filtered view's input had focus, its viewport saw keys %s instead of A and then F5" % [counter.keys])
		return false
	var outside: Control = get_native_node("outside")
	outside.grab_focus()
	if not outside.has_focus():
		fail("the view outside the filtered view did not take focus")
		return false
	type_key(KEY_B)
	await get_tree().process_frame
	if counter.keys != [KEY_A, KEY_F5, KEY_B]:
		fail("after focus left the filtered view, its viewport saw keys %s instead of A, F5 and then B" % [counter.keys])
		return false
	return true

func type_key(keycode: Key) -> void:
	for pressed in [true, false]:
		var event := InputEventKey.new()
		event.keycode = keycode
		event.physical_keycode = keycode
		if not keycode & KEY_SPECIAL:
			event.unicode = OS.get_keycode_string(keycode).to_lower().unicode_at(0)
		event.pressed = pressed
		get_viewport().push_input(event)

func press_action(action: StringName) -> void:
	var event := InputEventAction.new()
	event.action = action
	event.pressed = true
	get_viewport().push_input(event)

# Tab enters and leaves a filtered view inside another, whose children are two
# viewports away, and keeps the focus path a game gave a view in it.
func _check_nested_focus() -> bool:
	var first: Control = get_native_node("nested_first")
	first.focus_next = ^"authored"
	for step in [
		["before_nested", &"ui_focus_next", "nested_first"],
		["nested_last", &"ui_focus_next", "outside"],
		["nested_first", &"ui_focus_prev", "before_nested"],
	]:
		get_native_node(step[0]).grab_focus()
		press_action(step[1])
		if not get_native_node(step[2]).has_focus():
			var focused := get_tree().root.gui_get_focus_owner()
			fail("%s from %s did not focus %s but %s" % [step[1], step[0], step[2], focused])
			return false
	if first.focus_next != ^"authored":
		fail("leaving the filtered view changed a child's focus path to %s" % first.focus_next)
		return false
	return true
