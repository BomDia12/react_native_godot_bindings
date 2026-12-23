extends Node

# Each root gets the display's safe area as insets in its own points. Only phones
# have one, so the test calls the desktop mobile, where it is the screen without
# its panels. Without a display there is none, and the insets stay zero.

const WAIT_MSEC := 20000
const SCALE := 2.0
const NO_INSETS := {"top": 0.0, "left": 0.0, "bottom": 0.0, "right": 0.0}

func fail(message: String) -> void:
	printerr("RN_SMOKE_FAILED: safe-area: %s" % message)
	get_tree().quit(1)

func insets(label: String) -> Variant:
	var states = await ReactNativeHost.evaluate("__godotRootStates")
	return states.get(label, {}).get("safeAreaInsets") if states is Dictionary else null

func expect_insets(label: String, expected: Dictionary) -> bool:
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	var current = await insets(label)
	while not (current is Dictionary and expected.keys().all(func(edge): return is_equal_approx(current[edge], expected[edge]))):
		if Time.get_ticks_msec() >= deadline:
			fail("the insets of %s are %s, not %s" % [label, current, expected])
			return false
		await get_tree().process_frame
		current = await insets(label)
	return true

func make_root(label: String, parent: Node, rect: Rect2) -> ReactNativeRootView:
	var root := ReactNativeRootView.new()
	root.application_key = "GodotRootStateApp"
	root.initial_properties = {"label": label}
	root.position = rect.position
	root.size = rect.size
	parent.add_child(root)
	return root

func _ready() -> void:
	_run.call_deferred()

func _run() -> void:
	# Godot keeps the first answer to has_feature(), so this comes before any root.
	ProjectSettings.set_setting("_custom_features", "mobile")
	var safe_area := Rect2(DisplayServer.get_display_safe_area())
	safe_area.position /= SCALE
	safe_area.size /= SCALE
	var covered := safe_area.grow_individual(30, 10, 50, 20)
	get_window().content_scale_factor = SCALE
	var covered_insets := {"top": 10.0, "left": 30.0, "bottom": 20.0, "right": 50.0} if safe_area.has_area() else NO_INSETS
	var phone := make_root("phone", self, covered)
	if not await expect_insets("phone", covered_insets):
		return
	phone.position = safe_area.position
	phone.size = safe_area.size
	if not await expect_insets("phone", NO_INSETS):
		return

	# A viewport that a 3D scene draws has no place on the screen.
	var viewport := SubViewport.new()
	add_child(viewport)
	make_root("world", viewport, covered)
	if not await expect_insets("world", NO_INSETS):
		return
	print("RN_SMOKE_OK: safe-area")
	get_tree().quit(0)
