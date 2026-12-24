func run(t) -> void:
	await t.show("Pressable feedback events")
	await check_events(t, "pressable_feedback_events", t.tap, ["pressOut", "press", "pressIn"])

	await t.show("Pressable feedback events")
	var release_outside := func(offset: float) -> Callable:
		return func(at: Vector2):
			t.mouse(at, true)
			await t.wait_for_text("pressIn")
			# A press shorter than 130 ms delays onPressOut until after onPress.
			await t.get_tree().create_timer(0.15).timeout
			await t.drag(at, at + Vector2(offset, 0))
			t.mouse(at + Vector2(offset, 0), false)
	var half_width: float = t.target("pressable_feedback_events_button").size.x / 2
	await check_events(t, "pressable_feedback_events", release_outside.call(half_width + 15), ["press", "pressOut", "pressIn"])

	await t.show("Pressable delay for events")
	await check_events(t, "pressable_delay_events", release_outside.call(half_width + 100), ["pressOut", "pressIn"])
	await t.show("Pressable feedback events")
	await t.show("Pressable delay for events")
	var hold := func(at: Vector2):
		t.mouse(at, true)
		await t.wait_for_text("longPress - 800ms delay")
		t.mouse(at, false)
	await check_events(t, "pressable_delay_events", hold, ["pressOut", "longPress - 800ms delay", "pressIn"])

	await t.show("Pressable Hit Slop")
	var button: Control = t.target("pressable_hit_slop_button")
	await t.tap(button.global_position - Vector2(80, -5))
	await t.tap(button.global_position - Vector2(50, -5))
	if await t.wait_for_text("onPress"):
		await t.frames(5)
		t.check(t.text("2x onPress") == null, "a press outside the hit slop counted")

# The example logs its newest event first.
func check_events(t, id: String, gesture: Callable, expected: Array) -> void:
	var logged := func(): return t.texts(t.root).filter(func(value): return value != "Press Me")
	await gesture.call(t.center(t.target(id + "_button")))
	await t.wait_until(func(): return logged.call().size() >= expected.size(), "%d events" % expected.size())
	await t.frames(5)
	t.check(logged.call() == expected, "the events were %s, expected %s" % [logged.call(), expected])
