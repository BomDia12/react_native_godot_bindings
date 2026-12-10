extends ReactNativeRootView

const TEST_ID := "native-sizing"
const WAIT_MSEC := 20000
const SMALL := Vector2(2, 2)
# Their controls stretch their texture over React's layout, ignoring its size.
const WITHOUT_MINIMUM := ["image", "viewport"]

var failed := false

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
	ReactNativeHost.register_viewport("sizing", $Viewport)
	_run.call_deferred()

func _run() -> void:
	var expected_layouts: int = await js("__nativeSizing.kinds.length * 2 + __nativeSizing.withChildren.length")
	if not await wait_until(func(): return await js("Object.keys(__nativeSizing.layouts).length") == expected_layouts, "every component to lay out"):
		return
	var sizing: Dictionary = await js("__nativeSizing")
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	while not not_below_their_minimum(sizing.kinds).is_empty() and Time.get_ticks_msec() < deadline:
		await get_tree().process_frame
	if not not_below_their_minimum(sizing.kinds).is_empty():
		fail("these components' controls have no minimum above %s: %s" % [SMALL, not_below_their_minimum(sizing.kinds)])
		return
	sizing = await js("__nativeSizing")
	var misplaced: Array[String] = []
	for id in sizing.layouts:
		var layout: Dictionary = sizing.layouts[id]
		var control: Control = get_native_node(id)
		var expected := Rect2(layout.x, layout.y, layout.width, layout.height)
		if not control.get_global_rect().is_equal_approx(expected):
			misplaced.append("%s at %s instead of %s" % [id, control.get_global_rect(), expected])
	if not misplaced.is_empty():
		fail("these controls aren't at React's layout: %s" % ", ".join(misplaced))
		return
	print("RN_SMOKE_OK: %s" % TEST_ID)
	get_tree().quit(0)

# The kinds whose small control isn't below its own minimum size, which would
# make laying it out small prove nothing.
func not_below_their_minimum(kinds: Array) -> Array:
	return kinds.filter(func(kind: String):
		if kind in WITHOUT_MINIMUM:
			return false
		var minimum: Vector2 = get_native_node("%s_small" % kind).get_minimum_size()
		return minimum.x <= SMALL.x and minimum.y <= SMALL.y)
