extends "res://smoke/support/smoke_case.gd"

const LIST_TOP := 60
const LIST_HEIGHT := 60

func smoke_id() -> String:
	return "draw-batches"

func show_only(what: String, ready_check: Callable) -> String:
	await js("__drawBatches.show(%s)" % what)
	return await wait_until(ready_check, "%s to mount" % what)

func mounted(native_id: String) -> bool:
	return get_native_node(native_id) != null

func validate_smoke():
	for check in [check_text_clips, check_draw_calls, check_rows_out_of_view, check_drawing_outside_rows, check_children_in_other_coordinates]:
		var failure: String = await check.call()
		if not failure.is_empty():
			return failure
	return ""

# A clip starts a new draw call, so only text that can draw outside its box has one.
func check_text_clips() -> String:
	var failure := await show_only("{texts: true}", mounted.bind("overflowing"))
	if not failure.is_empty():
		return failure
	for clips in [["plain", false], ["cut", true], ["outlined", true], ["overflowing", false]]:
		if (get_native_node(clips[0]) as Control).clip_contents != clips[1]:
			return "the %s text has clip_contents %s" % [clips[0], not clips[1]]
	if not draws():
		return ""
	# Godot's own text drawing gives the pixels that the atlas has to match.
	var plain: Control = get_native_node("plain")
	var line := TextLine.new()
	line.add_string("Quiz jgpq 0123", plain.get_theme_default_font(), 20)
	var reference := Control.new()
	reference.position = plain.position + Vector2(0, 300)
	reference.draw.connect(func():
		reference.draw_rect(Rect2(Vector2.ZERO, line.get_size()), Color.BLACK)
		line.draw(reference.get_canvas_item(), Vector2.ZERO, Color.WHITE))
	(get_native_node("screen") as Control).add_child(reference)
	var frame := await drawn_frame()
	var expected := frame.get_region(Rect2i(reference.global_position, line.get_size()))
	var drawn := frame.get_region(Rect2i(plain.global_position, line.get_size()))
	reference.free()
	expected.convert(Image.FORMAT_L8)
	drawn.convert(Image.FORMAT_L8)
	if Array(expected.get_data()).max() < 255:
		return "Godot's reference text drew nothing"
	return "" if expected.get_data() == drawn.get_data() else "a text differs from the one that Godot draws"

# Backgrounds, icons, texts and bars alternate in each panel, and still draw together.
func check_draw_calls() -> String:
	if not draws():
		return ""
	var one := await rendered_with("{panels: 1}")
	var many := await rendered_with("{panels: 12}")
	if many.objects < one.objects * 6:
		return "12 panels drew %d objects and one panel %d" % [many.objects, one.objects]
	return "" if many.draws == one.draws else "12 panels took %d draw calls and one panel %d" % [many.draws, one.draws]

# The window shows more than the list above and below it, so rows past it would be drawn if they weren't culled.
func check_rows_out_of_view() -> String:
	var failure := await show_only("{rows: 100}", mounted.bind("row-99"))
	if not failure.is_empty():
		return failure
	if not (get_native_node("row-99") as Control).is_visible_in_tree():
		return "a row out of view isn't visible to Godot"
	if not draws():
		return ""
	var visible_rows := (await rendered_with("{rows: 2}")).objects as int
	if (await rendered_with("{rows: 3}")).objects != visible_rows:
		return "a row below the list was drawn"
	if (await rendered_with("{rows: 100}")).objects != visible_rows:
		return "rows out of view were drawn"
	await js("__drawBatches.scrollToEnd()")
	failure = await wait_until(func(): return is_red(await drawn_frame(), LIST_TOP + LIST_HEIGHT - 2), "the last row to show")
	if not failure.is_empty():
		return failure
	if (await rendered()).objects != visible_rows:
		return "rows out of view were drawn after a scroll"
	# Godot renders every row again when it shows the root.
	visible = false
	await drawn_frame()
	visible = true
	await drawn_frame()
	if (await rendered()).objects != visible_rows:
		return "rows out of view were drawn after the root showed again"
	return "" if is_red(await drawn_frame(), LIST_TOP + LIST_HEIGHT - 2) else "the last row didn't show again with the root"

func check_drawing_outside_rows() -> String:
	if not draws():
		return ""
	await js("__drawBatches.show({reaching: true})")
	for part in [[Vector2i(20, LIST_TOP + 48), Color.GREEN, "a child that overflows its row"], [Vector2i(80, LIST_TOP + 48), Color.BLUE, "a row moved by its transform"], [Vector2i(140, LIST_TOP + 48), Color.YELLOW, "a row's shadow"]]:
		var failure := await wait_until(func(): return (await drawn_frame()).get_pixelv(part[0]).is_equal_approx(part[1]), "%s to show in the list" % part[2])
		if not failure.is_empty():
			return failure
	return ""

# An outer list has to find the inner list's rows where that one scrolled them.
func check_children_in_other_coordinates() -> String:
	var failure := await show_only("{nested: true}", mounted.bind("inner"))
	if not failure.is_empty() or not draws():
		return failure
	await js("__drawBatches.scrollInnerToEnd()")
	await drawn_frame()
	await js("__drawBatches.scrollToEnd()")
	failure = await wait_until(func(): return is_red(await drawn_frame(), LIST_TOP + LIST_HEIGHT - 2), "a scrolled list to show in a list")
	if not failure.is_empty():
		return failure
	# The modal has to be open before it gets a child, as Godot renders all that enters the tree.
	await js("__drawBatches.show({modal: 'empty'})")
	for i in SETTLE_FRAMES:
		await next_frame()
	await js("__drawBatches.show({modal: 'filled'})")
	return await wait_until(func(): return (await drawn_frame()).get_pixel(20, 220).is_equal_approx(Color.CYAN), "a modal in a list to show")

func is_red(frame: Image, y: int) -> bool:
	return frame.get_pixel(150, y).is_equal_approx(Color.RED)

# Only a display run draws.
func draws() -> bool:
	return DisplayServer.get_name() != "headless"

func drawn_frame() -> Image:
	await next_frame()
	await RenderingServer.frame_post_draw
	return get_viewport().get_texture().get_image()

func rendered_with(what: String) -> Dictionary:
	await js("__drawBatches.show(%s)" % what)
	for i in SETTLE_FRAMES:
		await next_frame()
	return await rendered()

func rendered() -> Dictionary:
	await drawn_frame()
	var viewport := get_viewport().get_viewport_rid()
	var canvas := RenderingServer.VIEWPORT_RENDER_INFO_TYPE_CANVAS
	return {
		"objects": RenderingServer.viewport_get_render_info(viewport, canvas, RenderingServer.VIEWPORT_RENDER_INFO_OBJECTS_IN_FRAME),
		"draws": RenderingServer.viewport_get_render_info(viewport, canvas, RenderingServer.VIEWPORT_RENDER_INFO_DRAW_CALLS_IN_FRAME),
	}
