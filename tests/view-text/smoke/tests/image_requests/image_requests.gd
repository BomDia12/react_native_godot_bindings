extends "res://smoke/support/smoke_case.gd"

func smoke_id() -> String:
	return "image-requests"

func texture_of(native_id: String) -> Texture2D:
	var image := get_native_node(native_id)
	return image.texture if image else null

func validate_smoke():
	var image := Image.create_empty(2, 2, false, Image.FORMAT_RGBA8)
	image.fill(Color(1, 0, 0))
	var uri := "data:image/png;base64," + Marshalls.raw_to_base64(image.save_png_to_buffer())
	await js("__godotImageRequests.show(%s)" % JSON.stringify(uri))
	var failure := await wait_until(func(): return texture_of("one") != null and texture_of("two") != null, "the images to load")
	if not failure.is_empty():
		return failure
	var texture := texture_of("one")
	if texture_of("two") != texture:
		return "the scale 1 and scale 2 images got different textures"
	failure = await wait_until(func(): return await js("__godotImageRequests.size") != null, "Image.getSize to report")
	if not failure.is_empty():
		return failure
	if await js("__godotImageRequests.size") != [2, 2]:
		return "Image.getSize reported %s" % [await js("__godotImageRequests.size")]

	var first_view_id := get_native_node("one").get_instance_id()
	await js("__godotImageRequests.hide(true)")
	failure = await wait_until(func(): return get_native_node("one") == null, "the hidden image to drop its view")
	if not failure.is_empty():
		return failure
	await js("__godotImageRequests.hide(false)")
	failure = await wait_until(func(): return texture_of("one") != null, "the image shown again to get its texture")
	if not failure.is_empty():
		return failure
	if get_native_node("one").get_instance_id() == first_view_id:
		return "showing the image again reused its first view"
	if texture_of("one") != texture:
		return "the image shown again got another texture than its first view had"
	return await check_headers()

func data_uri(format: String, bytes: PackedByteArray) -> String:
	return "data:image/%s;base64,%s" % [format, Marshalls.raw_to_base64(bytes)]

# Images report their size and decode from what their first bytes say, and
# files with a header cut short or an impossible size are rejected.
func check_headers() -> String:
	var image := Image.create_empty(3, 5, false, Image.FORMAT_RGB8)
	var encoded := {
		"png": ["png", image.save_png_to_buffer(), 20],
		"jpeg": ["jpeg", image.save_jpg_to_buffer(), 16],
		"lossless": ["webp", image.save_webp_to_buffer(false), 24],
		"lossy": ["webp", image.save_webp_to_buffer(true), 24],
	}
	var sources := {}
	for name in encoded:
		var format: String = encoded[name][0]
		sources[name] = data_uri(format, encoded[name][1])
		sources[name + " cut short"] = data_uri(format, encoded[name][1].slice(0, encoded[name][2]))
	var huge: PackedByteArray = encoded.png[1].duplicate()
	huge[16] = 0x7F
	sources["huge"] = data_uri("png", huge)
	var empty: PackedByteArray = encoded.png[1].duplicate()
	for i in range(16, 20):
		empty[i] = 0
	sources["empty"] = data_uri("png", empty)
	var file := "user://not%20imported.png"
	image.save_png(file)
	sources["file"] = "user://./not%20imported.png"
	# The same file by paths that aren't exact or leave its directory.
	var directory := OS.get_user_data_dir()
	var escaped := "not%20imported.png"
	for rejected in ["user://", "user://../%s/%s" % [directory.get_file().uri_encode(), escaped], "user://.\\" + escaped, "/%s" % escaped, directory.path_join(escaped), "file://" + directory.path_join(escaped)]:
		sources[rejected] = rejected
	await js("__godotImageRequests.measure(%s)" % JSON.stringify(sources))
	var failure := await wait_until(func(): return (await js("Object.keys(__godotImageRequests.measured).length")) == sources.size(), "every image size")
	DirAccess.remove_absolute(file)
	if not failure.is_empty():
		return failure
	var measured: Dictionary = await js("__godotImageRequests.measured")
	for name in sources:
		var expected: Variant = [3, 5] if name in encoded or name == "file" else "rejected"
		if str(measured[name]) != str(expected):
			return "Image.getSize of %s reported %s instead of %s" % [name, measured[name], expected]
	return ""
