extends "res://smoke/support/smoke_case.gd"

# What only a phone does. The test prints the actions it needs, which
# scripts/run_android_check.py performs through adb.

const TEXT := "hello"

var steady_frames := 0

func smoke_id() -> String:
	return "android-phone"

func perform(action: String) -> void:
	print("RN_ANDROID_ACTION: %s" % action)

func phone(key: String) -> Variant:
	var state = await js("__godotPhone")
	return state.get(key) if state is Dictionary else null

func to_window(control: Control) -> Transform2D:
	return get_viewport().get_screen_transform() * control.get_global_transform_with_canvas()

func tap(native_id: String) -> void:
	var control: Control = get_native_node(native_id)
	var center := Vector2i(to_window(control) * (control.size / 2))
	perform("tap %d %d" % [center.x, center.y])

func validate_smoke() -> String:
	for step: Callable in [check_touch, check_keyboard, check_back, check_safe_area, check_rotation, check_suspension, check_vibration]:
		var failure: String = await step.call()
		if not failure.is_empty():
			return failure
	return ""

func check_touch() -> String:
	tap("press")
	return await wait_until(func(): return await phone("presses") == 1.0, "a press from a touch")

func check_keyboard() -> String:
	tap("input")
	var failure := await wait_until(func(): return await phone("keyboardHeight") > 0.0, "the virtual keyboard's height")
	if not failure.is_empty():
		return failure
	var input: Control = get_native_node("input")
	failure = await wait_until(func(): return (to_window(input) * input.size).y <= get_window().size.y - DisplayServer.virtual_keyboard_get_height() + 1, "the input to move above the keyboard")
	if not failure.is_empty():
		return failure
	perform("text %s" % TEXT)
	return await wait_until(func(): return await phone("text") == TEXT, "text typed through the input method")

# The first back press only closes the keyboard, as in every Android application.
func check_back() -> String:
	perform("back")
	var failure := await wait_until(func(): return await phone("keyboardHeight") == 0.0, "the virtual keyboard to close")
	if not failure.is_empty():
		return failure
	perform("back")
	return await wait_until(func(): return await phone("backPresses") == 1.0, "BackHandler's hardwareBackPress")

func safe_insets() -> Dictionary:
	var safe := to_window(self).affine_inverse() * Rect2(DisplayServer.get_display_safe_area())
	return {"top": maxf(safe.position.y, 0), "left": maxf(safe.position.x, 0), "bottom": maxf(size.y - safe.end.y, 0), "right": maxf(size.x - safe.end.x, 0)}

func same_insets(insets: Variant) -> bool:
	var expected := safe_insets()
	return insets is Dictionary and expected.keys().all(func(edge): return is_equal_approx(insets[edge], expected[edge]))

func check_safe_area() -> String:
	var failure := await wait_until(func(): return same_insets(await phone("safeAreaInsets")), "the safe area insets")
	print("RN_ANDROID_SAFE_AREA: %s" % JSON.stringify(safe_insets()))
	return failure

func check_rotation() -> String:
	var before: Dictionary = await phone("window")
	perform("rotate")
	var failure := await wait_until(func():
		var window: Dictionary = await phone("window")
		return (window.width > window.height) != (before.width > before.height), "the rotated window's Dimensions")
	if not failure.is_empty():
		return failure
	return await wait_until(func(): return same_insets(await phone("safeAreaInsets")), "the rotated safe area insets")

func window_sides() -> Vector2i:
	var window := get_window().size
	return Vector2i(mini(window.x, window.y), maxi(window.x, window.y))

# A resumed game has a tiny window for a moment, and the home screen may have turned the phone.
func check_suspension() -> String:
	var sides := window_sides()
	perform("suspend")
	var failure := await wait_until(func(): return await phone("appStates") == ["background", "active"], "AppState to report background and active")
	if not failure.is_empty():
		return failure
	return await wait_until(func():
		steady_frames = steady_frames + 1 if window_sides() == sides else 0
		return steady_frames == SETTLE_FRAMES, "the resumed window to regain its size")

func check_vibration() -> String:
	tap("vibrate")
	return await wait_until(func(): return await phone("vibrations") == 1.0, "a vibration")
