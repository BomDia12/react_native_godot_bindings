extends "res://smoke/support/smoke_case.gd"

const COLORS := [Color(1, 0, 0), Color(0, 1, 0), Color(0, 0, 1), Color(1, 1, 0)]

func smoke_id() -> String:
	return "image-decoding"

func find_test_id(node: Node, test_id: String) -> Control:
	if node is Control and node.get_meta("react_native_test_id", "") == test_id:
		return node
	for child in node.get_children(true):
		var found := find_test_id(child, test_id)
		if found:
			return found
	return null

# Files under user:// aren't imported, so they decode, which happens on
# Godot's worker pool: at most two at once with the default limit, while frames
# go on.
func validate_smoke():
	var sources: Array[String] = []
	for index in COLORS.size():
		var image := Image.create_empty(256, 256, false, Image.FORMAT_RGBA8)
		image.fill(COLORS[index])
		var path := "user://decode_%d.png" % index
		image.save_png(path)
		sources.append(path)
	await js("globalThis.__godotDecodeSources=%s;undefined" % JSON.stringify(sources))
	var most_decoding := 0
	for i in 300:
		await next_frame()
		most_decoding = maxi(most_decoding, int(Performance.get_custom_monitor("react_native/images_decoding")))
		if sources.all(func(path): var image := find_test_id(self, path); return image != null and image.texture != null):
			break
	for path in sources:
		var image := find_test_id(self, path)
		if image == null or image.texture == null:
			return "the image %s did not load" % path
		DirAccess.remove_absolute(path)
	# Godot's worker pool runs as many low-priority tasks at once as the machine
	# allows, which may be fewer than the limit of 2.
	if most_decoding < 1 or most_decoding > 2:
		return "%d images decoded at once, not 1 or 2" % most_decoding
	return ""
