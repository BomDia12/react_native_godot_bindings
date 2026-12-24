extends Node

const TEST_ID := "fabric-host-methods"
const MATRIX := "../../documentation/compatibility/fabric-methods.md"
const WAIT_MSEC := 20000
const DISCRETE_PRIORITY := 1

@onready var root: ReactNativeRootView = $Root

var failures: Array = []

func js(code: String) -> Variant:
	return await ReactNativeHost.evaluate(code)

func step(name: String, arguments := "") -> void:
	failures.append_array(await js("__fabricHostMethods.run('%s'%s)" % [name, arguments]))

func check(condition: bool, message: String) -> void:
	if not condition:
		failures.append(message)

func wait_until(condition: Callable, label: String) -> void:
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	while not await condition.call():
		if Time.get_ticks_msec() >= deadline:
			failures.append("timed out waiting for %s" % label)
			return
		await get_tree().process_frame

func node(id: String) -> Control:
	return root.get_native_node(id) as Control

func event_priorities(name: String) -> Array:
	return (await js("__fabricHostMethods.events()")).filter(func(event): return event[0] == name).map(func(event): return event[1])

func press(at: Vector2) -> void:
	for pressed in [true, false]:
		var event := InputEventMouseButton.new()
		event.button_index = MOUSE_BUTTON_LEFT
		event.pressed = pressed
		event.position = at
		event.global_position = at
		event.button_mask = MOUSE_BUTTON_MASK_LEFT if pressed else 0
		get_viewport().push_input(event)

func _ready() -> void:
	_run.call_deferred()

func _run() -> void:
	await wait_until(func(): return await js("typeof __fabricHostMethods === 'object'"), "the application to start")
	await run_steps()
	for failure in failures:
		printerr("RN_SMOKE_FAILED: %s: %s" % [TEST_ID, failure])
	if failures.is_empty():
		print("RN_SMOKE_OK: ", TEST_ID)
	get_tree().quit(0 if failures.is_empty() else 1)

func run_steps() -> void:
	await step("mount", ", %d" % root.get_root_tag())
	await wait_until(func(): return node("unmounted") != null, "the first commit to mount")
	if not failures.is_empty():
		return
	var mounted := node("mounted")
	check(mounted.get_child_count() == 1, "a layout-only view has a control")
	check(node("leaf").get_parent() == mounted and node("leaf").position == Vector2(10, 10), "the flattened view's child is not mounted in its parent")

	await step("unmount")
	await wait_until(func(): return node("unmounted") == null, "the removed view to unmount")
	await step("measure")
	await step("find")
	await step("ignored")
	await get_tree().process_frame
	check(node("mounted") == mounted and mounted.modulate.a == 1.0 and node("unmounted") == null, "a call without an effect changed a view")

	press(node("leaf").get_global_rect().get_center())
	await wait_until(func(): return not (await event_priorities("topTouchEnd")).is_empty(), "the touch to end")
	check(await event_priorities("topTouchEnd") == [DISCRETE_PRIORITY], "the end of a touch did not run at discrete priority")

	# React Native leaves the current priority unset until the first event ends.
	await step("priorities")
	await step("command")
	await wait_until(func(): return (node("scroll") as ScrollContainer).scroll_vertical == 50, "scrollTo to scroll")
	await step("nativeProps")
	await wait_until(func(): return is_equal_approx(mounted.modulate.a, 0.5), "setNativeProps to change the opacity")
	await wait_until(func(): return mounted.get_child_count() == 2, "setNativeProps to give the flattened view a control")

	await step("cloneProps")
	await wait_until(func(): return node("unmounted") != null and node("unmounted").size.x == 60, "a cloned node to mount again")
	check(node("mounted") == mounted and mounted.size == Vector2(120, 80), "a clone did not update its own control")
	await step("cloneChildren")
	await wait_until(func(): return node("content") == null, "the ScrollView's child to unmount")
	check(node("leaf").get_global_rect().position - mounted.get_global_rect().position == Vector2(20, 20), "the cloned children were not laid out again")

	await step("animate")
	await wait_until(func(): return not (await event_priorities("layoutAnimationEnd")).is_empty(), "the layout animation to end")
	check(mounted.size.x == 200, "the layout animation ended at width %f" % mounted.size.x)
	await check_every_method_called()

func check_every_method_called() -> void:
	var called: Array = await js("__fabricHostMethods.called()")
	var rows := RegEx.create_from_string("(?m)^\\| FABRIC-[A-Z-]+ \\| `(\\w+)` \\|")
	var matrix := FileAccess.get_file_as_string(ProjectSettings.globalize_path("res://").path_join(MATRIX))
	var methods := rows.search_all(matrix)
	check(not methods.is_empty(), "%s lists no methods" % MATRIX)
	for method in methods:
		check(called.has(method.get_string(1)), "%s is never called" % method.get_string(1))
