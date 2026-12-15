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
	return ""
