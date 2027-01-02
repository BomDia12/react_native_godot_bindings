extends Node

const WAIT_MSEC := 20000
const TEST_ID := "touch-lists"
const PAGE := 300

var failed := false

@onready var root: ReactNativeRootView = $Root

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
	fail("timed out waiting for %s: %s" % [label, await events()])
	return false

func events() -> Array:
	return await js("__touchLists.events")

# Through Input, as a phone's touches arrive, so that Godot also sends its mouse
# emulation of each one.
func send(event: InputEvent) -> void:
	Input.parse_input_event(event)
	Input.flush_buffered_events()

func touch(at: Vector2, pressed: bool) -> void:
	var event := InputEventScreenTouch.new()
	event.position = at
	event.pressed = pressed
	send(event)

func drag(at: Vector2, relative: Vector2) -> void:
	var event := InputEventScreenDrag.new()
	event.position = at
	event.relative = relative
	event.velocity = relative * 60
	send(event)

func wheel(at: Vector2, button: MouseButton) -> void:
	for pressed in [true, false]:
		var event := InputEventMouseButton.new()
		event.button_index = button
		event.position = at
		event.global_position = at
		event.pressed = pressed
		send(event)

func _ready() -> void:
	_run.call_deferred()

# A finger never holds still, and a tap is one press however it moves.
func check_tap(movement: float) -> bool:
	await js("__touchLists.events.length = 0")
	var at := (root.get_native_node("row1") as Control).get_global_rect().get_center()
	touch(at, true)
	await get_tree().create_timer(0.1).timeout
	drag(at - Vector2(0, movement), Vector2(0, -movement))
	await get_tree().process_frame
	touch(at - Vector2(0, movement), false)
	if not await wait_until(func(): return (await events()).has("press"), "a tap that moves %s pixels to press" % movement):
		return false
	var once := await events()
	once.sort()
	if once != ["click", "pointerDown", "press", "touchEnd", "touchStart"]:
		fail("a tap that moves %s pixels sent %s" % [movement, once])
		return false
	return true

func fling(list: ScrollContainer, distance: Vector2) -> void:
	var from := list.get_global_rect().get_center()
	touch(from, true)
	await get_tree().process_frame
	for step in range(1, 6):
		drag(from - distance * step / 5, -distance / 5)
		await get_tree().process_frame
	touch(from - distance, false)

func check_rest(pages: ScrollContainer, page: int, after: String) -> bool:
	return await wait_until(func(): return pages.scroll_horizontal == page * PAGE and (await events()).has("momentumEnd %d" % (page * PAGE)), "%s to rest on page %d instead of at %d" % [after, page, pages.scroll_horizontal])

# A drag scrolls only the list that scrolls its way.
func check_nested() -> bool:
	var outer: ScrollContainer = root.get_native_node("outer")
	var inner: ScrollContainer = root.get_native_node("inner")
	await js("__touchLists.events.length = 0")
	await fling(inner, Vector2(60, 0))
	await get_tree().create_timer(0.3).timeout
	if inner.scroll_horizontal == 0 or outer.scroll_vertical != 0 or await events() != ["inner"]:
		fail("a drag along the inner list scrolled it to %d and the outer to %d: %s" % [inner.scroll_horizontal, outer.scroll_vertical, await events()])
		return false
	var rest := inner.scroll_horizontal
	await fling(inner, Vector2(0, 40))
	await get_tree().create_timer(0.3).timeout
	if inner.scroll_horizontal != rest or outer.scroll_vertical == 0 or await events() != ["inner", "outer"]:
		fail("a drag along the outer list scrolled it to %d and the inner from %d to %d: %s" % [outer.scroll_vertical, rest, inner.scroll_horizontal, await events()])
		return false
	return true

# A tap toggles a Switch, and a drag that starts on it scrolls its list instead.
func check_switch() -> bool:
	var settings: ScrollContainer = root.get_native_node("settings")
	var at := (root.get_native_node("setting") as Control).get_global_rect().get_center()
	await js("__touchLists.events.length = 0")
	touch(at, true)
	await get_tree().process_frame
	touch(at, false)
	if not await wait_until(func(): return await events() == ["switch"] and settings.scroll_vertical == 0, "a tap to toggle the Switch"):
		return false
	touch(at, true)
	for step in range(1, 6):
		await get_tree().process_frame
		drag(at - Vector2(0, step * 8), Vector2(0, -8))
	touch(at - Vector2(0, 40), false)
	await get_tree().create_timer(0.2).timeout
	if settings.scroll_vertical == 0 or await events() != ["switch"]:
		fail("a drag on a Switch scrolled its list to %d: %s" % [settings.scroll_vertical, await events()])
		return false
	return true

# A filter renders the card through a viewport of its own.
func check_filtered() -> bool:
	var cards: ScrollContainer = root.get_native_node("cards")
	await js("__touchLists.events.length = 0")
	await fling(cards, Vector2(0, 40))
	return await wait_until(func(): return cards.scroll_vertical > 0 and await events() == ["card"], "a drag on a filtered card to touch it and scroll its list")

func _run() -> void:
	if not await wait_until(func(): return root.get_native_node("pages") != null, "the lists to mount"):
		return
	await get_tree().create_timer(0.2).timeout
	for movement: float in [0.0, 1.0, 6.0]:
		if not await check_tap(movement):
			return
	var list: ScrollContainer = root.get_native_node("list")
	if list.scroll_vertical != 0:
		fail("a tap scrolled the list to %d" % list.scroll_vertical)
		return

	var pages: ScrollContainer = root.get_native_node("pages")
	for step in [[150.0, 1, "a fling"], [100.0, 2, "a second fling"], [-100.0, 1, "a fling back"]]:
		await js("__touchLists.events.length = 0")
		await fling(pages, Vector2(step[0], 0))
		if not await check_rest(pages, step[1], step[2]):
			return
		# Momentum of its own would carry the list on.
		await get_tree().create_timer(0.3).timeout
		if pages.scroll_horizontal != step[1] * PAGE or (await events()).filter(func(event: String): return event.begins_with("momentumEnd")).size() != 1:
			fail("%s left page %d for %d: %s" % [step[2], step[1], pages.scroll_horizontal, await events()])
			return

	wheel(pages.get_global_rect().get_center(), MOUSE_BUTTON_WHEEL_DOWN)
	if not await wait_until(func(): return pages.scroll_horizontal == 2 * PAGE, "a wheel step to reach the next page"):
		return
	await get_tree().create_timer(0.3).timeout
	wheel(pages.get_global_rect().get_center(), MOUSE_BUTTON_WHEEL_UP)
	if not await wait_until(func(): return pages.scroll_horizontal == PAGE, "a wheel step to go back a page"):
		return
	wheel(pages.get_global_rect().get_center(), MOUSE_BUTTON_WHEEL_DOWN)
	if not await wait_until(func(): return pages.scroll_horizontal > PAGE, "a wheel step to start"):
		return
	wheel(pages.get_global_rect().get_center(), MOUSE_BUTTON_WHEEL_UP)
	await get_tree().create_timer(0.5).timeout
	if pages.scroll_horizontal != PAGE:
		fail("a wheel step back on the way to a page rested at %d" % pages.scroll_horizontal)
		return
	if not await check_filtered() or not await check_switch():
		return
	if not await check_nested():
		return
	print("RN_SMOKE_OK: %s" % TEST_ID)
	get_tree().quit(0)
