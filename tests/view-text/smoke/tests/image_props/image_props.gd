extends "res://smoke/support/smoke_case.gd"

# The Image props that upstream handles in JavaScript.

func smoke_id() -> String:
	return "image-props"

func _init() -> void:
	var image := Image.create_empty(2, 2, false, Image.FORMAT_RGBA8)
	set_initial_properties({"uri": "data:image/png;base64," + Marshalls.raw_to_base64(image.save_png_to_buffer())})

func validate_smoke():
	for expected in [["alt", "A sword"], ["label", "Sharp sword"]]:
		var control: Control = get_native_node(expected[0])
		if control.accessibility_name != expected[1]:
			return "the image with %s is named '%s'" % [expected[0], control.accessibility_name]
	var results: Dictionary = await js("__godotImageProps")
	if not String(results.childrenError).contains("cannot contain children"):
		return "an Image with children rendered: %s" % results.childrenError
	if not results.warnings.has("source.uri should not be an empty string"):
		return "an empty source.uri warned %s" % [results.warnings]
	return ""
