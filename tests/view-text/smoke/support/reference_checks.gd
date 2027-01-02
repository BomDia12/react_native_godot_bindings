extends RefCounted

# Compares everyday React Native output with a reference that isn't ours: a
# Godot control or function, or what React Native does on Android and iOS.

const SmokeCase := preload("res://smoke/support/smoke_case.gd")
# How far a motion may run from its reference, for frames that come late.
const MOTION_SLACK := 0.15

var root: SmokeCase

func _init(p_root: SmokeCase) -> void:
	root = p_root

func run() -> String:
	if draws():
		root.get_window().size = Vector2i(1120, 640)
		for i in 5:
			await root.next_frame()
	var failures := PackedStringArray()
	for check in [check_texts, check_text_colors, check_images, check_modal, check_motion]:
		var failure: String = await check.call()
		if not failure.is_empty():
			failures.append(failure)
	return "\n".join(failures)

func draws() -> bool:
	return DisplayServer.get_name() != "headless"

func frame() -> Image:
	await RenderingServer.frame_post_draw
	return root.get_viewport().get_texture().get_image()

func label_for(settings: Dictionary) -> Label:
	var label := Label.new()
	# A Label gives the "\r" of a Windows line ending the width of a space.
	label.text = settings.text.replace("\r\n", "\n")
	label.add_theme_font_size_override("font_size", int(settings.get("size", 16)))
	label.add_theme_color_override("font_color", Color.WHITE)
	# React Native leaves no space between lines.
	label.add_theme_constant_override("line_spacing", 0)
	label.horizontal_alignment = {"center": HORIZONTAL_ALIGNMENT_CENTER, "right": HORIZONTAL_ALIGNMENT_RIGHT, "justify": HORIZONTAL_ALIGNMENT_FILL}.get(settings.get("align"), HORIZONTAL_ALIGNMENT_LEFT)
	if settings.has("width"):
		label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	if settings.has("lines"):
		label.max_lines_visible = int(settings.lines)
		label.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
	return label

# The characters a Label shows on each of its lines.
func label_lines(label: Label) -> Array:
	var lines := {}
	for i in label.text.length():
		var bounds := label.get_character_bounds(i)
		if bounds.size.x > 0:
			lines[bounds.position.y] = lines.get(bounds.position.y, "") + label.text[i]
	return lines.values()

func check_texts() -> String:
	var failures := PackedStringArray()
	var texts: Dictionary = await root.js("__reference.texts")
	var layer := CanvasLayer.new()
	root.get_tree().root.add_child(layer)
	var labels := {}
	for name: String in texts.cases:
		var text := root.get_native_node("text-" + name) as Control
		var label := label_for(texts.cases[name])
		layer.add_child(label)
		label.position = text.global_position
		labels[name] = label
	layer.hide()
	await root.next_frame()
	for name: String in labels:
		var text := root.get_native_node("text-" + name) as Control
		var label: Label = labels[name]
		var expected := label.get_minimum_size()
		if texts.cases[name].has("width"):
			label.size.x = texts.cases[name].width
			expected = Vector2(label.size.x, label.get_minimum_size().y)
		if text.size != expected.ceil():
			failures.append("the %s text is %s, and a Label %s" % [name, text.size, expected])
		var written := func(line: String): return not line.strip_edges().is_empty()
		var lines: Array = texts.lines[name].filter(written)
		var references := label_lines(label).filter(written)
		if not texts.cases[name].has("lines") and lines != references:
			failures.append("the %s text has the lines %s, and a Label %s" % [name, lines, references])
	failures.append_array(check_input(texts.input))
	if draws():
		failures.append_array(await differing_drawings(layer, labels))
	layer.queue_free()
	return "\n".join(failures)

func check_input(text: String) -> PackedStringArray:
	var input := root.get_native_node("text-input") as Control
	var editor := TextEdit.new()
	editor.text = text
	editor.add_theme_font_size_override("font_size", 16)
	editor.wrap_mode = TextEdit.LINE_WRAPPING_BOUNDARY
	editor.size.x = input.size.x
	root.add_child(editor)
	var height := editor.get_total_visible_line_count() * editor.get_line_height() + editor.get_theme_stylebox("normal").get_minimum_size().y
	editor.free()
	# React Native lays text out at whole pixels.
	return [] if absf(input.size.y - height) <= 1 else ["a multiline TextInput is %s tall, and its text in a TextEdit %s" % [input.size.y, height]]

# Draws the labels in place of the texts and compares both frames.
func differing_drawings(layer: CanvasLayer, labels: Dictionary) -> PackedStringArray:
	var failures := PackedStringArray()
	var texts := await frame()
	root.hide()
	layer.show()
	await root.next_frame()
	var references := await frame()
	root.show()
	layer.hide()
	for name: String in labels:
		var region := Rect2i((root.get_native_node("text-" + name) as Control).get_global_rect())
		if region.has_area() and texts.get_region(region).compute_image_metrics(references.get_region(region), false).max > 1:
			failures.append("the %s text draws differently from a Label" % name)
	return failures

func text_named(text: String) -> Control:
	return root.find_children("*", "RNTextControl", true, false).filter(func(control): return control.get_text() == text)[0]

func check_text_colors() -> String:
	var failures := PackedStringArray()
	var label := RichTextLabel.new()
	var button := Button.new()
	var line := LineEdit.new()
	var editor := TextEdit.new()
	for control: Control in [label, button, line, editor]:
		root.add_child(control)
	var tint := Color(await root.js("__reference.colors.tint"))
	for case in [
		["a Text without a color", root.get_native_node("color-default").get_text_color(), "a RichTextLabel", label.get_theme_color("default_color")],
		["a Text with only a size", root.get_native_node("color-sized").get_text_color(), "a RichTextLabel", label.get_theme_color("default_color")],
		["a black Text", root.get_native_node("color-black").get_text_color(), "black", Color.BLACK],
		["a Button", text_named("Play").get_text_color(), "a Godot Button", button.get_theme_color("font_color")],
		["a disabled Button", text_named("Locked").get_text_color(), "a disabled Godot Button", button.get_theme_color("font_disabled_color")],
		["a Button with a color", text_named("Danger").get_text_color(), "Android's", Color.WHITE],
		["a read-only TextInput", input_color("default-input-false", "font_uneditable_color"), "a LineEdit", line.get_theme_color("font_uneditable_color")],
		["a read-only multiline TextInput", input_color("default-input-true", "font_readonly_color"), "a TextEdit", editor.get_theme_color("font_readonly_color")],
		["a read-only TextInput with a color", input_color("color-input-false", "font_uneditable_color"), "its style", tint],
		["a read-only multiline TextInput with a color", input_color("color-input-true", "font_readonly_color"), "its style", tint],
	]:
		if not case[1].is_equal_approx(case[3]):
			failures.append("%s has the color %s, and %s %s" % case)
	for look in [["Play", "normal"], ["Locked", "disabled"]]:
		# The box behind the text is mounted as its sibling.
		if (text_named(look[0]).get_parent().get_child(0) as Control).get_theme_stylebox("panel") != button.get_theme_stylebox(look[1]):
			failures.append("the %s Button doesn't have the %s box of a Godot Button" % look)
	for control: Control in [label, button, line, editor]:
		control.free()
	return "\n".join(failures)

func input_color(name: String, item: String) -> Color:
	return (root.get_native_node(name).get_child(0) as Control).get_theme_color(item)

# What Android's SRC_IN draws: the tint, where the image covers it.
func tinted(path: String, tint: Color) -> Image:
	var image: Image = load(path).get_image()
	image.convert(Image.FORMAT_RGBA8)
	for y in image.get_height():
		for x in image.get_width():
			image.set_pixel(x, y, Color(tint, image.get_pixel(x, y).a * tint.a))
	return image

func check_images() -> String:
	if not draws():
		return ""
	var failures := PackedStringArray()
	var images: Dictionary = await root.js("__reference.colors.images")
	var tint := Color(await root.js("__reference.colors.tint"))
	var layer := CanvasLayer.new()
	root.get_tree().root.add_child(layer)
	layer.hide()
	for name: String in images:
		var path := "res://reference/picture.png" if images[name].large else "res://reference/icon.png"
		var reference := TextureRect.new()
		reference.texture = ImageTexture.create_from_image(tinted(path, Color(images[name].tintColor))) if images[name].has("tintColor") else load(path)
		reference.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
		reference.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_COVERED
		reference.position = (root.get_native_node("image-" + name) as Control).global_position
		reference.size = (root.get_native_node("image-" + name) as Control).size
		layer.add_child(reference)
	await root.next_frame()
	var ours := await frame()
	root.hide()
	layer.show()
	await root.next_frame()
	var references := await frame()
	root.show()
	layer.queue_free()
	for name: String in images:
		var region := Rect2i((root.get_native_node("image-" + name) as Control).get_global_rect())
		if ours.get_region(region).compute_image_metrics(references.get_region(region), false).max > 1:
			failures.append("the %s image draws differently from what Android draws" % name)
	# Points where the picture itself is black.
	var points := {"image-round": Vector2i(40, 48), "image-tiled": Vector2i(10, 16), "slider": Vector2i(13, 16)}
	for name: String in points:
		var color := ours.get_pixelv(Vector2i((root.get_native_node(name) as Control).global_position) + points[name])
		if not color.is_equal_approx(tint):
			failures.append("the %s is %s inside, not its tint" % [name, color])
	return "\n".join(failures)

func luminance(color: Color) -> float:
	var linear := color.srgb_to_linear()
	return 0.2126 * linear.r + 0.7152 * linear.g + 0.0722 * linear.b

func contrast(a: Color, b: Color) -> float:
	return (maxf(luminance(a), luminance(b)) + 0.05) / (minf(luminance(a), luminance(b)) + 0.05)

# An unstyled dialog is readable, as on a phone, where its text is black on white.
func check_modal() -> String:
	await root.js("__reference.colors.ask(true)")
	var failure: String = await root.wait_until(func(): return root.get_native_node("modal-text") != null, "the modal")
	if not failure.is_empty():
		return failure
	var text := root.get_native_node("modal-text") as Control
	var box := text.get_parent_control().get_theme_stylebox("panel") as StyleBoxFlat
	var background := box.bg_color if box != null else Color.TRANSPARENT
	if contrast(text.get_text_color(), background) < 4.5:
		failure = "an unstyled Modal shows text in %s on %s" % [text.get_text_color(), background]
	await root.js("__reference.colors.ask(false)")
	return failure

func check_motion() -> String:
	var failures := PackedStringArray()
	for motion in [["native", Tween.TRANS_QUAD], ["script", Tween.TRANS_QUAD], ["layout", Tween.TRANS_LINEAR]]:
		var failure: String = await follow_motion(motion[0], motion[1])
		if not failure.is_empty():
			failures.append("%s motion %s" % [motion[0], failure])
	return "\n".join(failures)

func offset(name: String) -> float:
	var box := root.get_native_node("motion-" + name) as Control
	return box.position.x + (box.get_offset_transform_position().x if box.is_offset_transform_enabled() else 0.0)

# A Tween with the same duration and easing says where the box should be.
func follow_motion(name: String, transition: Tween.TransitionType) -> String:
	var settings: Dictionary = await root.js("({duration: __reference.motion.duration / 1000, distance: __reference.motion.distance})")
	var distance := float(settings.distance)
	var duration := float(settings.duration)
	await root.js("__reference.motion.start.%s()" % name)
	var between := 0
	var start := Time.get_ticks_msec()
	while offset(name) == 0.0:
		if Time.get_ticks_msec() - start > SmokeCase.WAIT_UNTIL_MSEC:
			return "never started"
		await root.next_frame()
	start = Time.get_ticks_msec()
	while offset(name) < distance:
		var elapsed := (Time.get_ticks_msec() - start) / 1000.0
		if elapsed > duration + 1:
			return "stopped at %s of %s" % [offset(name), distance]
		between += 1
		var bounds := [-MOTION_SLACK, MOTION_SLACK].map(func(slack): return Tween.interpolate_value(0.0, distance, clampf(elapsed + slack, 0, duration), duration, transition, Tween.EASE_IN_OUT))
		if offset(name) < bounds[0] - 1 or offset(name) > bounds[1] + 1:
			return "was at %s after %s seconds, where a Tween is between %s and %s" % [offset(name), elapsed, bounds[0], bounds[1]]
		await root.next_frame()
	if between < 5:
		return "jumped to its end through %d positions" % between
	return await root.wait_until(func(): return await root.js("__reference.motion.finished.%s" % name) == true, "the %s motion's completion callback" % name)
