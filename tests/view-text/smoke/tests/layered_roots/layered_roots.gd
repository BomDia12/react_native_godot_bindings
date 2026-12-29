extends Node

# Three roots fill the viewport over Godot controls: an empty one, a HUD and a
# menu. Input reaches the first thing under the pointer that is drawn as a view.

const WAIT_MSEC := 20000
const TEST_ID := "layered-roots"
const EMPTY := Vector2(350, 350)
# A filtered view draws in a viewport of its own, whose coordinates its controls have.
const FILTERED := Vector2(330, 50)

var failed := false
var button_presses := 0
var button_hovers := 0
var dropped: Variant = null

# A window only tracks the control under the mouse once the OS reports the mouse
# inside it, which never happens headless. A SubViewport tracks it from events.
@onready var host: SubViewport = $Host
@onready var hud: ReactNativeRootView = $Host/Hud
@onready var menu: ReactNativeRootView = $Host/Menu
@onready var button: Button = $Host/Button
@onready var slot: Control = $Host/Slot

func fail(message: String) -> bool:
	if not failed:
		failed = true
		printerr("RN_SMOKE_FAILED: %s: %s" % [TEST_ID, message])
		get_tree().quit(1)
	return false

func js(code: String) -> Variant:
	return await ReactNativeHost.evaluate(code)

func wait_until(condition: Callable, label: String) -> bool:
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	while Time.get_ticks_msec() < deadline:
		if await condition.call():
			return true
		await get_tree().process_frame
	return fail("timed out waiting for %s" % label)

func center(root: ReactNativeRootView, native_id: String) -> Vector2:
	return (root.get_native_node(native_id) as Control).get_global_rect().get_center()

func mouse(at: Vector2, pressed: bool, index := MOUSE_BUTTON_LEFT, device := 0) -> void:
	var event := InputEventMouseButton.new()
	event.button_index = index
	event.pressed = pressed
	event.position = at
	event.global_position = at
	event.device = device
	if pressed and index == MOUSE_BUTTON_LEFT:
		event.button_mask = MOUSE_BUTTON_MASK_LEFT
	host.push_input(event)

func motion(at: Vector2, relative := Vector2.ZERO, held := false) -> void:
	var event := InputEventMouseMotion.new()
	event.position = at
	event.global_position = at
	event.relative = relative
	if held:
		event.button_mask = MOUSE_BUTTON_MASK_LEFT
	host.push_input(event)

func click(at: Vector2) -> void:
	mouse(at, true)
	mouse(at, false)

# As a phone sends it: the touch, and the mouse press Godot makes of it.
func tap(at: Vector2) -> void:
	for pressed in [true, false]:
		mouse(at, pressed, MOUSE_BUTTON_LEFT, InputEvent.DEVICE_ID_EMULATION)
		var event := InputEventScreenTouch.new()
		event.position = at
		event.pressed = pressed
		host.push_input(event)

func pad(index: JoyButton) -> void:
	for pressed in [true, false]:
		var event := InputEventJoypadButton.new()
		event.button_index = index
		event.pressed = pressed
		host.push_input(event)
		await get_tree().process_frame

func settle() -> void:
	await get_tree().create_timer(0.2).timeout

# What answered since the last call: React's events in order, then the button.
func answers() -> Array:
	await settle()
	var seen: Array = await js("__layeredRoots.events.splice(0)")
	for i in button_presses:
		seen.append("button")
	button_presses = 0
	return seen

func expect(label: String, expected: Array) -> bool:
	var seen := await answers()
	return seen == expected or fail("%s: %s answered instead of %s" % [label, seen, expected])

func _ready() -> void:
	_run.call_deferred()

func _run() -> void:
	button.pressed.connect(func(): button_presses += 1)
	button.mouse_entered.connect(func(): button_hovers += 1)
	slot.dropped.connect(func(data): dropped = data)
	if not await wait_until(func(): return hud.get_native_node("hud_filtered") != null and menu.get_native_node("menu_item") != null, "the views to mount"):
		return
	host.notify_mouse_entered()
	await settle()
	for check in [_check_presses, _check_wheel, _check_hover, _check_drag, _check_gamepad, _check_dialog, _check_filters]:
		if not await check.call():
			return
	print("RN_SMOKE_OK: %s" % TEST_ID)
	get_tree().quit(0)

func _check_presses() -> bool:
	for press: Callable in [click, tap]:
		var kind := press.get_method()
		press.call(button.get_global_rect().get_center())
		if not await expect("a %s on a Godot button behind the roots" % kind, ["button"]):
			return false
		press.call(center(menu, "menu_button") - Vector2(30, 0))
		if not await expect("a %s on the menu behind the HUD" % kind, ["menu"]):
			return false
		press.call(center(hud, "hud_button"))
		if not await expect("a %s on the HUD's button over the menu's" % kind, ["hud"]):
			return false
		press.call(FILTERED)
		if not await expect("a %s on a button inside a filter" % kind, ["filtered"]):
			return false
	return true

func _check_wheel() -> bool:
	var list := center(menu, "menu_list")
	mouse(list, true, MOUSE_BUTTON_WHEEL_DOWN)
	mouse(list, false, MOUSE_BUTTON_WHEEL_DOWN)
	return await wait_until(func(): return float(await js("__layeredRoots.scrollY")) > 0, "the menu's list to scroll")

func _check_hover() -> bool:
	button_hovers = 0
	await js("__layeredRoots.hovers = []")
	for at: Vector2 in [button.get_global_rect().get_center(), center(menu, "menu_button") - Vector2(30, 0), EMPTY]:
		motion(at)
		await settle()
	var hovers: Array = await js("__layeredRoots.hovers")
	if button_hovers != 1 or hovers != ["in", "out"]:
		return fail("the mouse entered the button %d times and the menu's %s" % [button_hovers, hovers])
	return true

func _check_drag() -> bool:
	var from := center(menu, "menu_item")
	var to := slot.get_global_rect().get_center()
	mouse(from, true)
	await get_tree().process_frame
	for i in range(1, 5):
		motion(from.lerp(to, i / 4.0), (to - from) / 4, true)
		await get_tree().process_frame
	mouse(to, false)
	if not await wait_until(func(): return dropped != null, "the drop on a control behind the roots"):
		return false
	return dropped.id == 3 or fail("the control received %s" % [dropped])

func _check_gamepad() -> bool:
	var accept := InputEventJoypadButton.new()
	accept.button_index = JOY_BUTTON_A
	InputMap.action_add_event("ui_accept", accept)
	(menu.get_native_node("menu_button") as Control).grab_focus()
	await pad(JOY_BUTTON_A)
	return await expect("a gamepad press on the menu's focused button", ["menu"])

# A dialog takes the whole window, whichever root opens it.
func _check_dialog() -> bool:
	await js("__layeredRoots.setDialog(true)")
	await settle()
	click(button.get_global_rect().get_center())
	tap(center(menu, "menu_button") - Vector2(30, 0))
	if not await expect("presses under an open dialog", []):
		return false
	await js("__layeredRoots.setDialog(false)")
	await settle()
	click(button.get_global_rect().get_center())
	return await expect("a click after the dialog closed", ["button"])

# A root that the game sets to take the mouse does so all over.
func _check_filters() -> bool:
	for filter in [Control.MOUSE_FILTER_STOP, Control.MOUSE_FILTER_PASS]:
		var seen := []
		var listener := func(event): seen.append(event)
		hud.mouse_filter = filter
		hud.gui_input.connect(listener)
		click(button.get_global_rect().get_center())
		if not await expect("a click on a root with mouse filter %d" % filter, []):
			return false
		if seen.size() != 2:
			return fail("a root with mouse filter %d heard %d of the click's 2 events" % [filter, seen.size()])
		hud.gui_input.disconnect(listener)
	return true
