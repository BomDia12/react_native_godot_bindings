extends "res://smoke/support/smoke_case.gd"

func smoke_id() -> String:
	return "glyph-offsets"

func ready_to_validate():
	return get_native_node("single") != null and get_native_node("spans") != null

func validate_smoke():
	var single: Control = get_native_node("single")
	var spans: Control = get_native_node("spans")
	var fixture: Dictionary = await js("__glyphOffsets")
	if not has_offset_glyphs(single, fixture.text, fixture.fontSize):
		return "no glyph of %s has an offset in the default font, so drawing it proves nothing" % fixture.text
	if single.size != spans.size:
		return "the text laid out at %s in one span and %s in several" % [single.size, spans.size]
	# Only a display run draws.
	if DisplayServer.get_name() == "headless":
		return ""
	await RenderingServer.frame_post_draw
	var frame := get_viewport().get_texture().get_image()
	var drawn_single := frame.get_region(Rect2i(single.get_global_rect()))
	var drawn_spans := frame.get_region(Rect2i(spans.get_global_rect()))
	if lit_pixels(drawn_single) == 0:
		return "the text in one span drew nothing"
	var differing := differing_pixels(drawn_single, drawn_spans)
	if differing > 0:
		return "%d pixels of the text in several spans differ from the text in one span" % differing
	return ""

func has_offset_glyphs(control: Control, text: String, font_size: int) -> bool:
	var line := TextLine.new()
	line.add_string(text, control.get_theme_default_font(), font_size)
	var glyphs := TextServerManager.get_primary_interface().shaped_text_get_glyphs(line.get_rid())
	return glyphs.any(func(glyph: Dictionary): return glyph.offset != Vector2.ZERO)

func lit_pixels(image: Image) -> int:
	var count := 0
	for y in image.get_height():
		for x in image.get_width():
			if image.get_pixel(x, y).v > 0.5:
				count += 1
	return count

func differing_pixels(a: Image, b: Image) -> int:
	var count := 0
	for y in a.get_height():
		for x in a.get_width():
			if not a.get_pixel(x, y).is_equal_approx(b.get_pixel(x, y)):
				count += 1
	return count
