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
	for check in [check_text_clips, check_pixels, check_shapes, check_fading, check_draw_calls, check_rows_out_of_view, check_text_out_of_view, check_drawing_outside_rows, check_children_in_other_coordinates, check_full_textures]:
		var failure: String = await check.call()
		if not failure.is_empty():
			return failure
	return ""

# A clip starts a new draw call and cuts the outline of a box, so only text that
# can draw outside its box has one.
func check_text_clips() -> String:
	var failure := await show_only("{texts: true}", mounted.bind("overflowing"))
	if not failure.is_empty():
		return failure
	for clips in [["plain", false], ["cut", true], ["outlined", false], ["outlinedCut", true], ["overflowing", false]]:
		if (get_native_node(clips[0]) as Control).clip_contents != clips[1]:
			return "the %s text has clip_contents %s" % [clips[0], not clips[1]]
	return ""

# Godot's own drawing gives the pixels that the shared textures have to match.
func check_pixels() -> String:
	if not draws():
		return ""
	var font: Font = get_native_node("plain").get_theme_default_font()
	for scale: float in [1.0, 1.5]:
		get_window().content_scale_factor = scale
		await settle()
		var failure := await compare_with_godot(font)
		if not failure.is_empty():
			return "%s at scale %s" % [failure, scale]
	get_window().content_scale_factor = 1.0
	await settle()
	var screen: Control = get_native_node("screen")
	for change in [
		[font, {"antialiasing": TextServer.FONT_ANTIALIASING_NONE}],
		[font, {"generate_mipmaps": true}, {"scale": Vector2(0.5, 0.5), "texture_filter": CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS}],
		[screen, {"oversampling_with_scale": CanvasItem.OVERSAMPLING_WITH_SCALE_ENABLED}, {"scale": Vector2(1.5, 1.5)}],
	]:
		# Godot reads the scale when oversampling_with_scale changes, so that comes last.
		var before_look := set_all(screen, change[2] if change.size() > 2 else {})
		var before_change := set_all(change[0], change[1])
		screen.propagate_call("queue_redraw")
		await settle()
		var failure := await compare_with_godot(font)
		set_all(change[0], before_change)
		set_all(screen, before_look)
		if not failure.is_empty():
			return "%s with %s" % [failure, change[1]]
	screen.propagate_call("queue_redraw")
	return ""

# Returns the values that the properties had.
func set_all(object: Object, values: Dictionary) -> Dictionary:
	var before := {}
	for property: String in values:
		before[property] = object.get(property)
		object.set(property, values[property])
	return before

func compare_with_godot(font: Font) -> String:
	return await compare_with({
		"plain": text_reference(font, "Quiz jgpq 0123", 20),
		"right": text_reference(font, "Avery Wolf", 20, true),
		"uneven": text_reference(font, "Quiz jgpq", 15),
		"image": image_reference(),
	})

func compare_with(references: Dictionary) -> String:
	for id: String in references:
		var native: Control = get_native_node(id)
		references[id].position = native.position + Vector2(320, 0)
		references[id].size = native.size
		native.get_parent().add_child(references[id])
	var frame := await drawn_frame()
	var failure := ""
	for id: String in references:
		var expected := pixels_of(frame, references[id])
		if expected.is_invisible() or expected.get_used_rect().size == Vector2i.ZERO:
			failure = "Godot drew nothing for the reference of %s" % id
		elif expected.get_data() != pixels_of(frame, get_native_node(id)).get_data():
			failure = "%s differs from what Godot draws" % id
		references[id].free()
	return failure

func text_reference(font: Font, text: String, font_size: int, right := false) -> Control:
	var line := TextLine.new()
	line.add_string(text, font, font_size)
	var reference := Control.new()
	reference.draw.connect(func():
		reference.draw_rect(Rect2(Vector2.ZERO, reference.size), Color.BLACK)
		line.draw(reference.get_canvas_item(), Vector2(reference.size.x - line.get_line_width() if right else 0.0, 0), Color.WHITE))
	return reference

func image_reference() -> Control:
	var reference := TextureRect.new()
	reference.texture = load("res://assets/draw_batches_icon.png")
	reference.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	reference.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_COVERED
	return reference

func pixels_of(frame: Image, control: Control) -> Image:
	return frame.get_region(Rect2i(control.get_viewport().get_final_transform() * control.get_global_rect()))

# At a corner, the shared textures and meshes draw what the edges beside it do.
func check_shapes() -> String:
	if not draws():
		return ""
	await js("__drawBatches.show({shapes: true})")
	await settle()
	var frame := await drawn_frame()
	for shape in [["bordered", Color.RED, Color.GREEN], ["translucent", Color(0.5, 0, 0), Color.BLACK]]:
		var pixels := pixels_of(frame, get_native_node(shape[0]))
		for x in 40:
			var expected: Color = shape[1] if x < 3 or x > 36 else shape[2]
			if not is_near(pixels.get_pixel(x, 20), expected):
				return "%s has %s in column %d of its middle, not %s" % [shape[0], pixels.get_pixel(x, 20), x, expected]
			for y in 40:
				for mirrored in [pixels.get_pixel(39 - x, y), pixels.get_pixel(x, 39 - y), pixels.get_pixel(y, x)]:
					if not is_near(mirrored, pixels.get_pixel(x, y)):
						return "the corners of %s differ at %s" % [shape[0], Vector2i(x, y)]
				if pixels.get_pixel(x, y).r > shape[1].r + 0.02:
					return "%s covers %s twice" % [shape[0], Vector2i(x, y)]
		if not is_near(pixels.get_pixel(0, 0), Color.BLACK):
			return "%s has no rounded corner" % shape[0]
	# Corners that reach past each other cover no pixel twice.
	for id: String in ["leaf", "leafBorder"]:
		var pixels := pixels_of(frame, get_native_node(id))
		if not is_near(pixels.get_pixel(12, 28), Color(0.5, 0, 0)):
			return "%s has %s beside its middle" % [id, pixels.get_pixel(12, 28)]
		for y in 40:
			for x in 40:
				if pixels.get_pixel(x, y).r > 0.52:
					return "%s covers %s twice" % [id, Vector2i(x, y)]
	var solid := pixels_of(frame, get_native_node("solid"))
	var gradient := pixels_of(frame, get_native_node("gradient"))
	for y in 40:
		for x in 40:
			if absf(solid.get_pixel(x, y).r - gradient.get_pixel(x, y).r) > 0.1:
				return "a gradient's edge has %s at %s, and a color's %s" % [gradient.get_pixel(x, y), Vector2i(x, y), solid.get_pixel(x, y)]
	return ""

func check_fading() -> String:
	if not draws():
		return ""
	await js("__drawBatches.show({faded: true})")
	await settle()
	var frame := await drawn_frame()
	# The shadow of one stem fades to both sides of it, without steps.
	var glow := pixels_of(frame, get_native_node("glow"))
	var levels: Array[float] = []
	for x in range(30, 45):
		levels.append(glow.get_pixel(x, 30).r)
	for i in levels.size() - 1:
		if levels[i + 1] > levels[i] + 0.02 and i > 4:
			return "a blurred shadow gets brighter away from the glyph: %s" % [levels]
	if levels.filter(func(level): return level > 0.03 and level < 0.7).size() < 5:
		return "a blurred shadow doesn't fade: %s" % [levels]
	# Children fade one by one, unless the view isolates them.
	for view in [["faded", Color(0.25, 0, 0.5)], ["group", Color(0, 0, 0.5)]]:
		var pixels := pixels_of(frame, get_native_node(view[0]))
		if not is_near(pixels.get_pixel(30, 20), Color(0.5, 0, 0)) or not is_near(pixels.get_pixel(10, 20), view[1]):
			return "a %s view shows %s beside its child and %s on it" % [view[0], pixels.get_pixel(30, 20), pixels.get_pixel(10, 20)]
	return ""

func is_near(a: Color, b: Color) -> bool:
	return absf(a.r - b.r) < 0.02 and absf(a.g - b.g) < 0.02 and absf(a.b - b.b) < 0.02

# Backgrounds, borders, icons, texts and bars alternate in each panel, and still draw together.
func check_draw_calls() -> String:
	if not draws():
		return ""
	for look in ["panel", "rounded", "outlined", "squareBorder"]:
		var one := await rendered_with("{panels: 1, look: '%s'}" % look)
		var many := await rendered_with("{panels: 12, look: '%s'}" % look)
		if many.objects < one.objects * 6:
			return "12 %s panels drew %d objects and one panel %d" % [look, many.objects, one.objects]
		if many.draws != one.draws:
			return "12 %s panels took %d draw calls and one panel %d" % [look, many.draws, one.draws]
	return ""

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
	if not shows_text(await drawn_frame(), get_native_node("row-99")):
		return "the last row showed without its text"
	# Godot renders every row again when it shows the root.
	visible = false
	await drawn_frame()
	visible = true
	await drawn_frame()
	if (await rendered()).objects != visible_rows:
		return "rows out of view were drawn after the root showed again"
	if not is_red(await drawn_frame(), LIST_TOP + LIST_HEIGHT - 2):
		return "the last row didn't show again with the root"
	await drag_down(LIST_TOP + 5, 160)
	return await wait_until(func():
		var frame := await drawn_frame()
		return [LIST_TOP + 2, LIST_TOP + LIST_HEIGHT - 2].all(func(y): return frame.get_pixel(150, y).is_equal_approx(Color("#333333"))), "the rows that a touch scrolled in to show")

# Drawing these large glyphs takes more shared textures, so texture memory tells whether they were drawn.
func check_text_out_of_view() -> String:
	if not draws():
		return ""
	await rendered_with("{rows: 2}")
	var before := texture_memory()
	await rendered_with("{section: true}")
	if texture_memory() != before:
		return "text out of view was drawn when it mounted"
	for y in [100000, 0]:
		await js("__drawBatches.scrollTo(%d)" % y)
		await settle()
	if texture_memory() != before:
		return "text out of view was drawn when its section showed again"
	for y in range(1000, 40000, 5000):
		await js("__drawBatches.scrollTo(%d)" % y)
		await settle()
	return "" if texture_memory() > before else "text that a scroll brought in took no texture memory"

func texture_memory() -> int:
	return RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TEXTURE_MEM_USED)

func drag_down(from: int, distance: int) -> void:
	const STEPS := 8
	touch(from, true)
	for i in STEPS:
		await next_frame()
		var drag := InputEventScreenDrag.new()
		drag.position = Vector2(100, from + distance * (i + 1) / STEPS)
		drag.relative = Vector2(0, distance / STEPS)
		get_viewport().push_input(drag)
	touch(from + distance, false)

func touch(y: int, pressed: bool) -> void:
	var event := InputEventScreenTouch.new()
	event.position = Vector2(100, y)
	event.pressed = pressed
	get_viewport().push_input(event)

func check_drawing_outside_rows() -> String:
	if not draws():
		return ""
	await js("__drawBatches.show({reaching: true})")
	for part in [[Vector2i(20, LIST_TOP + 48), Color.GREEN, "a child that overflows its row"], [Vector2i(180, LIST_TOP + 48), Color.MAGENTA, "a child moved out of its row by its transform"], [Vector2i(80, LIST_TOP + 48), Color.BLUE, "a row moved by its transform"], [Vector2i(140, LIST_TOP + 48), Color.YELLOW, "a row's shadow"], [Vector2i(115, LIST_TOP + 48), Color.CYAN, "a skewed StyleBox"]]:
		var failure := await wait_until(func(): return (await drawn_frame()).get_pixelv(part[0]).is_equal_approx(part[1]), "%s to show in the list" % part[2])
		if not failure.is_empty():
			return failure
	return ""

# An outer list has to find the inner list's rows where that one scrolled them.
func check_children_in_other_coordinates() -> String:
	var failure := await show_only("{nested: true}", mounted.bind("inner"))
	if not failure.is_empty() or not draws():
		return failure
	for when in ["after the mount", "after the root showed again"]:
		await settle()
		await js("__drawBatches.scrollToEnd()")
		await settle()
		var frame := await drawn_frame()
		for y in [LIST_TOP + 8, LIST_TOP + LIST_HEIGHT - 2]:
			if not frame.get_pixel(150, y).is_equal_approx(Color("#333333")):
				return "a list in a list has no row at %d %s" % [y, when]
		await js("__drawBatches.scrollTo(0)")
		await settle()
		visible = false
		await drawn_frame()
		visible = true
	await js("__drawBatches.scrollInnerToEnd()")
	await drawn_frame()
	await js("__drawBatches.scrollToEnd()")
	failure = await wait_until(func(): return is_red(await drawn_frame(), LIST_TOP + LIST_HEIGHT - 2), "a scrolled list to show in a list")
	if not failure.is_empty():
		return failure
	# The modal has to be open before it gets a child, as Godot renders all that enters the tree.
	await js("__drawBatches.show({modal: 'empty'})")
	await settle()
	await js("__drawBatches.show({modal: 'filled'})")
	return await wait_until(func(): return (await drawn_frame()).get_pixel(20, 220).is_equal_approx(Color.CYAN), "a modal in a list to show")

# Glyphs that are new when the textures are full draw together again once those are renewed.
func check_full_textures() -> String:
	if not draws():
		return ""
	var expected := (await rendered_with("{panels: 1, texts: true}")).draws as int
	await rendered_with("{glyphs: true, texts: true}")
	var failure := await check_renewals_slow_down()
	if not failure.is_empty():
		return failure
	var sizes := [17, 18]
	failure = await wait_until(func():
		sizes.reverse()
		return (await rendered_with("{panels: 12, texts: true, fontSize: %d}" % sizes[0])).draws == expected, "new glyphs to draw together after the textures were full")
	if not failure.is_empty():
		return failure
	await rendered_with("{texts: true}")
	failure = await compare_with({"image": image_reference()})
	return "" if failure.is_empty() else "%s after the textures were renewed" % failure

# Renewed textures have every text draw again, also the first, which fits them.
# The last doesn't, so drawing it asks for new ones.
func check_renewals_slow_down() -> String:
	var renewals: Array[int] = []
	var count_renewal := func(): renewals.append(Time.get_ticks_msec())
	var first: Control = get_native_node("glyphs-72")
	first.draw.connect(count_renewal)
	var failure := await wait_until(func():
		(get_native_node("glyphs-95") as Control).queue_redraw()
		return renewals.size() == 2, "the textures to be renewed twice")
	first.draw.disconnect(count_renewal)
	if not failure.is_empty():
		return failure
	var wait := renewals[1] - renewals[0]
	return "" if wait > 1500 else "textures that are too small were renewed after %d ms again" % wait

func is_red(frame: Image, y: int) -> bool:
	return frame.get_pixel(150, y).is_equal_approx(Color.RED)

# Rows have no white besides their text.
func shows_text(frame: Image, row: Control) -> bool:
	var pixels := pixels_of(frame, row)
	for y in pixels.get_height():
		for x in pixels.get_width():
			if pixels.get_pixel(x, y).is_equal_approx(Color.WHITE):
				return true
	return false

# Only a display run draws.
func draws() -> bool:
	return DisplayServer.get_name() != "headless"

func drawn_frame() -> Image:
	await next_frame()
	await RenderingServer.frame_post_draw
	return get_viewport().get_texture().get_image()

func rendered_with(what: String) -> Dictionary:
	await js("__drawBatches.show(%s)" % what)
	await settle()
	return await rendered()

func settle() -> void:
	for i in SETTLE_FRAMES:
		await next_frame()

func rendered() -> Dictionary:
	await drawn_frame()
	var viewport := get_viewport().get_viewport_rid()
	var canvas := RenderingServer.VIEWPORT_RENDER_INFO_TYPE_CANVAS
	return {
		"objects": RenderingServer.viewport_get_render_info(viewport, canvas, RenderingServer.VIEWPORT_RENDER_INFO_OBJECTS_IN_FRAME),
		"draws": RenderingServer.viewport_get_render_info(viewport, canvas, RenderingServer.VIEWPORT_RENDER_INFO_DRAW_CALLS_IN_FRAME),
	}
