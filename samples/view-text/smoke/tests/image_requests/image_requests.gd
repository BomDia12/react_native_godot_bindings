extends "res://smoke/support/smoke_case.gd"

func smoke_id() -> String:
	return "image-requests"

func find_test_id(node: Node, test_id: String) -> Control:
	if node is Control and node.get_meta("react_native_test_id", "") == test_id:
		return node
	for child in node.get_children(true):
		var found := find_test_id(child, test_id)
		if found:
			return found
	return null

func texture_of(test_id: String) -> Texture2D:
	var image := find_test_id(self, test_id)
	return image.texture if image else null

func wait_for(condition: Callable) -> bool:
	while not condition.call():
		if frames >= TIMEOUT_FRAMES:
			return false
		await next_frame()
	return true

func validate_smoke():
	var image := Image.create_empty(2, 2, false, Image.FORMAT_RGBA8)
	image.fill(Color(1, 0, 0))
	var uri := "data:image/png;base64," + Marshalls.raw_to_base64(image.save_png_to_buffer())
	await js("__godotImageRequests.show(%s)" % JSON.stringify(uri))
	if not await wait_for(func(): return texture_of("one") != null and texture_of("two") != null):
		return "the images did not load"
	var texture := texture_of("one")
	if texture_of("two") != texture:
		return "the scale 1 and scale 2 images decoded the source twice"
	if await js("__godotImageRequests.size") != [2, 2]:
		return "Image.getSize reported %s" % [await js("__godotImageRequests.size")]

	var first_view_id := find_test_id(self, "one").get_instance_id()
	await js("__godotImageRequests.hide(true)")
	if not await wait_for(func(): return find_test_id(self, "one") == null):
		return "the hidden image kept its view"
	await js("__godotImageRequests.hide(false)")
	if not await wait_for(func(): return texture_of("one") != null):
		return "the image shown again did not get its texture"
	if find_test_id(self, "one").get_instance_id() == first_view_id:
		return "showing the image again reused its first view"
	if texture_of("one") != texture:
		return "the image shown again decoded its source again"
	return ""
