extends "res://smoke/support/smoke_case.gd"

# The font's only glyph is a green square as wide as the font size.
const WIDTH := 64.0

func smoke_id() -> String:
	return "color-glyphs"

func validate_smoke():
	for name in ["plain", "bold", "slanted", "boldSlanted", "shadowed"]:
		var width: float = get_native_node(name).size.x
		if not is_equal_approx(width, WIDTH):
			return "the %s glyphs are %s wide" % [name, width]
	var typed := editor("typed")
	for i in 2:
		for pressed in [true, false]:
			var key := InputEventKey.new()
			key.unicode = "💰".unicode_at(0)
			key.pressed = pressed
			get_viewport().push_input(key)
		await next_frame()
	if typed.text != "💰💰":
		return "typing gave %s" % typed.text
	for name in ["line", "lines", "typed"]:
		var width := editor(name).get_theme_font("font").get_string_size("💰💰", HORIZONTAL_ALIGNMENT_LEFT, -1, 32).x
		if not is_equal_approx(width, WIDTH):
			return "the glyphs of the %s field are %s wide" % [name, width]
	# Only a display run draws.
	if DisplayServer.get_name() == "headless":
		return ""
	await next_frame()
	await RenderingServer.frame_post_draw
	var frame := get_viewport().get_texture().get_image()
	for name in ["plain", "bold", "slanted", "boldSlanted", "shadowed", "line", "lines", "typed"]:
		var control: Control = get_native_node(name)
		for x in [16, 48]:
			var pixel := frame.get_pixelv(Vector2i(control.global_position) + Vector2i(x, int(control.size.y / 2)))
			if not pixel.is_equal_approx(Color.GREEN):
				return "the %s glyphs drew %s at %d" % [name, pixel, x]
	return ""

func editor(name: String) -> Control:
	return get_native_node(name).find_children("*", "LineEdit", true, false).front() if name != "lines" else get_native_node(name).find_children("*", "TextEdit", true, false).front()
