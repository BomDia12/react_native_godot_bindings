extends "res://smoke/support/smoke_case.gd"

func smoke_id() -> String:
	return "pointer-listeners"

func pointer_events() -> int:
	return int(ReactNativeHost.get_service_stats().telemetry.pointer_events)

func find_test_id(node: Node, test_id: String) -> Control:
	if node is Control and node.get_meta("react_native_test_id", "") == test_id:
		return node
	for child in node.get_children(true):
		var found := find_test_id(child, test_id)
		if found:
			return found
	return null

func move_over(control: Control, count: int) -> void:
	var rect := control.get_global_rect()
	for i in count:
		var event := InputEventMouseMotion.new()
		event.device = 1
		event.position = rect.position + Vector2(2 + i % 16, 2 + (i * 7) % 16)
		event.global_position = event.position
		get_viewport().push_input(event)
		await next_frame()

# Pointer moves reach JavaScript only where a view on the path listens to them
# or to the over, out, enter and leave events upstream derives from them, so
# motion over a view nobody listens to sends none.
func validate_smoke():
	var quiet := find_test_id(self, "quiet")
	var moving := find_test_id(self, "moving")
	var entering := find_test_id(self, "entering")
	if not quiet or not moving or not entering:
		return "the pointer views did not mount"
	await move_over(quiet, 1)
	var before := pointer_events()
	await move_over(quiet, 100)
	if pointer_events() != before:
		return "100 motions over a view without listeners sent %d pointer events" % [pointer_events() - before]
	await move_over(moving, 100)
	if pointer_events() - before != 100:
		return "100 motions over a view with onPointerMove sent %d pointer events" % [pointer_events() - before]
	await move_over(entering, 3)
	await move_over(quiet, 3)
	for i in 30:
		await next_frame()
	var counts: Dictionary = await js("__godotPointerCounts")
	# Upstream merges the moves that wait for the same JavaScript tick.
	if int(counts.get("moves", 0)) < 1 or int(counts.get("moves", 0)) > 100:
		return "onPointerMove ran %s times for 100 moves" % [counts.get("moves")]
	if int(counts.get("enters", 0)) != 1 or int(counts.get("leaves", 0)) != 1:
		return "onPointerEnter and onPointerLeave ran %s and %s times" % [counts.get("enters"), counts.get("leaves")]
	return ""
