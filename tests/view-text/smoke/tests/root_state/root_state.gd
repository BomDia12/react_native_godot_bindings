extends Node

# Pausing the tree suspends JavaScript timers while no root can process, and
# each root reports its visibility and processing to useGodotRootState().

const WAIT_MSEC := 20000
const TIMER_MSEC := 300

var failed := false

func fail(message: String) -> void:
	if not failed:
		failed = true
		printerr("RN_SMOKE_FAILED: root-state: %s" % message)
		get_tree().paused = false
		get_tree().quit(1)

func js(code: String) -> Variant:
	return await ReactNativeHost.evaluate(code)

func state(label: String) -> Dictionary:
	var states = await js("__godotRootStates")
	return states.get(label, {}) if states is Dictionary else {}

func fired() -> int:
	return int(await js("__godotTimers.fired"))

func wait_until(condition: Callable, label: String) -> bool:
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	while Time.get_ticks_msec() < deadline:
		if await condition.call():
			return true
		await get_tree().process_frame
	fail("timed out waiting for %s" % label)
	return false

func wait_msec(duration: int) -> void:
	var end := Time.get_ticks_msec() + duration
	while Time.get_ticks_msec() < end:
		await get_tree().process_frame

func leaving_root(label: String) -> ReactNativeRootView:
	var root := ReactNativeRootView.new()
	root.application_key = "GodotRootStateApp"
	root.initial_properties = {"label": label}
	add_child(root)
	return root

# Roots that leave before their first render, or right after it, log no error.
func remove_mounting_roots() -> void:
	for index in 10:
		leaving_root("unrendered").free()
		await get_tree().process_frame
	for index in 10:
		var label := "rendered-%d" % index
		var root := leaving_root(label)
		if not await wait_until(func(): return not (await state(label)).is_empty(), "a root to render"):
			return
		root.free()

func _ready() -> void:
	_run.call_deferred()

func _run() -> void:
	var pausable: ReactNativeRootView = $Pausable
	if not await wait_until(func(): return (await state("pausable")).get("processing") == true, "the initial root state"):
		return
	pausable.hide()
	if not await wait_until(func(): return (await state("pausable")).get("visible") == false, "the hidden state"):
		return
	pausable.show()
	var animated: Control = pausable.get_native_node("animated")
	if not await wait_until(func(): return animated.get_global_transform().origin.x > 0, "the native animation to start"):
		return

	await js("__godotStartTimer(%d)" % TIMER_MSEC)
	get_tree().paused = true
	if not await wait_until(func(): return (await state("pausable")).get("processing") == false, "the paused state"):
		return
	var paused_at := animated.get_global_transform().origin.x
	await wait_msec(TIMER_MSEC * 3)
	if await fired() != 0:
		fail("a timer fired while every root was paused")
		return
	if animated.get_global_transform().origin.x != paused_at:
		fail("a native animation went from %s to %s while every root was paused" % [paused_at, animated.get_global_transform().origin.x])
		return
	get_tree().paused = false
	await wait_msec(TIMER_MSEC / 3)
	var resumed_at := animated.get_global_transform().origin.x
	if resumed_at <= paused_at or resumed_at >= paused_at + TIMER_MSEC * 2:
		fail("a native animation paused at %s went on from %s" % [paused_at, resumed_at])
		return
	if not await wait_until(func(): return await fired() == 1, "the timer to resume"):
		return

	var always := ReactNativeRootView.new()
	always.process_mode = Node.PROCESS_MODE_ALWAYS
	always.application_key = "GodotRootStateApp"
	always.initial_properties = {
		"label": "always",
		"scores": {"first": 9007199254740991, "tint": Color.RED},
		"bytes": [1, PackedByteArray([1, 2])],
		"player": {"node": self},
		"big": 9007199254740993,
		"ranks": {1: "first"},
	}
	always.size = Vector2(200, 100)
	add_child(always)
	if not await wait_until(func(): return (await state("always")).get("processing") == true, "the always-processing root"):
		return
	var others: Array = (await state("always")).others
	if not others.has("scores") or others.any(func(name): return name in ["bytes", "player", "big", "ranks"]):
		fail("the initial properties JavaScript can't receive weren't left out: %s" % [others])
		return
	await js("__godotStartTimer(%d)" % TIMER_MSEC)
	get_tree().paused = true
	if not await wait_until(func(): return await fired() == 1, "a timer while a root still processes"):
		return
	if (await state("pausable")).get("processing") != false:
		fail("the pausable root still reports processing while paused")
		return
	get_tree().paused = false
	await remove_mounting_roots()
	if failed:
		return
	print("RN_SMOKE_OK: root-state")
	get_tree().quit(0)
