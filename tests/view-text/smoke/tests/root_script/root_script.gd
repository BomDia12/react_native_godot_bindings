extends ReactNativeRootView

# A script on a root that overrides the root's virtual methods leaves React its
# keys and presses, and its _get_minimum_size replaces the size fit_content sets.

const TEST_ID := "root-script"
const WAIT_MSEC := 20000
const SCRIPTED_SIZE := Vector2(400, 300)

var failed := false
var inputs := 0
var gui_presses := 0
var unhandled_presses := 0

func _input(_event: InputEvent) -> void:
	inputs += 1

func _gui_input(event: InputEvent) -> void:
	if event is InputEventMouseButton:
		gui_presses += 1

func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventMouseButton:
		unhandled_presses += 1

func _get_minimum_size() -> Vector2:
	return SCRIPTED_SIZE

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
	if not await wait_until(func(): return get_native_node("keys") != null and get_native_node("press") != null, "the views to mount"):
		return
	if get_combined_minimum_size() != SCRIPTED_SIZE:
		fail("the root's minimum size is %s instead of the script's %s" % [get_combined_minimum_size(), SCRIPTED_SIZE])
		return
	if not await _check_keys():
		return
	if not await _check_presses():
		return
	print("RN_SMOKE_OK: %s" % TEST_ID)
	get_tree().quit(0)

func _check_keys() -> bool:
	var keys: Control = get_native_node("keys")
	keys.grab_focus()
	if not keys.has_focus():
		fail("the focusable view did not take focus")
		return false
	var seen := inputs
	for pressed in [true, false]:
		var event := InputEventKey.new()
		event.keycode = KEY_A
		event.physical_keycode = KEY_A
		event.pressed = pressed
		get_viewport().push_input(event)
	if not await wait_until(func(): return await js("__rootScript.keys.length") == 1, "the key to reach the focused view"):
		return false
	if inputs != seen + 2:
		fail("the script's _input saw %d of the key's 2 events" % (inputs - seen))
		return false
	return true

# The second press checks that the first didn't stop React reading presses.
func _check_presses() -> bool:
	var press: Control = get_native_node("press")
	var center := press.get_global_rect().get_center()
	for click in 2:
		for pressed in [true, false]:
			var event := InputEventMouseButton.new()
			event.button_index = MOUSE_BUTTON_LEFT
			event.pressed = pressed
			event.position = center
			event.global_position = center
			get_viewport().push_input(event)
		if not await wait_until(func(): return await js("__rootScript.presses") == click + 1, "press %d to reach React" % (click + 1)):
			return false
	if gui_presses != 0 or unhandled_presses != 0:
		fail("presses React claimed reached the script's _gui_input %d times and its _unhandled_input %d times" % [gui_presses, unhandled_presses])
		return false
	return true
