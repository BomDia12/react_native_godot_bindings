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
	var failures := PackedStringArray()
	for check in [check_texts, check_motion]:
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
	label.text = settings.text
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
