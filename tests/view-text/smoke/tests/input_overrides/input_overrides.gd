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
	# ScrollContainer drags only with a touchscreen, which emulating touch from the mouse provides.
	Input.emulate_touch_from_mouse = true
	if not await _check_snapping_release():
		return
	if not await _check_momentum_release():
		return
	if not await _check_lost_release():
		return
	if not await _check_drag_during_momentum():
		return
	Input.emulate_touch_from_mouse = false
	if not await _check_filtered_click():
		return
	if not await _check_filtered_keys():
		return
	if not await _check_nested_focus():
		return
	print("RN_SMOKE_OK: %s" % TEST_ID)
	get_tree().quit(0)

func button(position: Vector2, pressed: bool) -> void:
	var event := InputEventMouseButton.new()
	event.button_index = MOUSE_BUTTON_LEFT
	event.pressed = pressed
	event.position = position
	event.global_position = position
	get_viewport().push_input(event)

func motion(position: Vector2, relative: Vector2) -> void:
	var event := InputEventMouseMotion.new()
	event.button_mask = MOUSE_BUTTON_MASK_LEFT if Input.emulate_touch_from_mouse else 0
	event.position = position
	event.global_position = position
	event.relative = relative
	get_viewport().push_input(event)

func phases(scroller: String) -> Array:
	return await js("__inputOverrides.phases.%s" % scroller)

func is_snapped(offset: float) -> bool:
	return is_equal_approx(fposmod(offset, SNAP_INTERVAL), 0.0)

# A release with no drag speed ends the drag and snaps; motion before the
# deferred end of the drag runs must not turn it into momentum.
func _check_snapping_release() -> bool:
	var scroll: ScrollContainer = get_native_node("snapping")
	var start := scroll.get_global_rect().get_center()
	button(start, true)
	motion(start + Vector2(0, -30), Vector2(0, -30))
	motion(start + Vector2(0, -70), Vector2(0, -40))
	button(start + Vector2(0, -70), false)
	motion(start + Vector2(0, -60), Vector2(0, 10))
	if not await wait_until(func(): return (await phases("snapping")).size() >= 2, "the snapping drag's phases"):
		return false
	if not await wait_until(func(): return scroll.scroll_vertical > 0 and is_snapped(scroll.scroll_vertical), "the release to snap"):
		return false
	for _frame in 10:
		await get_tree().process_frame
	var seen: Array = await phases("snapping")
	if seen != ["beginDrag", "endDrag"]:
		fail("a release without speed should end the drag and snap, but sent %s" % [seen])
		return false
	return true

# A release while the drag still has speed ends the drag and starts momentum,
# which ends on a snap point.
func _check_momentum_release() -> bool:
	var scroll: ScrollContainer = get_native_node("momentum")
	var start := scroll.get_global_rect().get_center()
	button(start, true)
	motion(start + Vector2(0, -20), Vector2(0, -20))
	await get_tree().process_frame
	motion(start + Vector2(0, -40), Vector2(0, -20))
	await get_tree().process_frame
	button(start + Vector2(0, -40), false)
	motion(start + Vector2(0, -30), Vector2(0, 10))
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
	button(start, true)
	for i in range(1, 3):
		motion(start + Vector2(0, -20 * i), Vector2(0, -20))
		await get_tree().process_frame
	button(start + Vector2(0, -40), false)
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

# Hiding a control makes Godot send its release elsewhere, so the drag goes on
# until the next press ends it.
func _check_lost_release() -> bool:
	await js("__inputOverrides.clearPhases()")
	var scroll: ScrollContainer = get_native_node("snapping")
	var at := scroll.get_global_rect().get_center()
	button(at, true)
	motion(at + Vector2(0, -40), Vector2(0, -40))
	scroll.hide()
	scroll.show()
	button(at + Vector2(0, -40), false)
	if not await expect_phases("snapping", ["beginDrag"], "a drag whose release went elsewhere"):
		return false
	button(at, true)
	button(at, false)
	return await expect_phases("snapping", ["beginDrag", "endDrag"], "the press after a lost release")

func _check_drag_during_momentum() -> bool:
	await js("__inputOverrides.clearPhases()")
	var scroll: ScrollContainer = get_native_node("momentum")
	scroll.scroll_vertical = 0
	await fling(scroll)
	await fling(scroll)
	var drag := ["beginDrag", "endDrag", "momentumBegin", "momentumEnd"]
	return await expect_phases("momentum", drag + drag, "a drag that starts during another's momentum")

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
