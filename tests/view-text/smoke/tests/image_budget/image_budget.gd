extends "res://smoke/support/smoke_case.gd"

# Images over the memory budget wait for their turn instead of failing.

# Without a cache, only the displayed images fill the budget.
const SMALL_BUDGET := {"react_native/images/total_bytes": 2 * 512 * 512 * 4 + 64 * 1024, "react_native/images/cache_bytes": 0}
# Room for two images of 512 pixels a side, one of which may stay cached.
const CACHED_BUDGET := {"react_native/images/total_bytes": 2 * 512 * 512 * 4 + 64 * 1024, "react_native/images/cache_bytes": 512 * 512 * 4}
const MANY := 24
const IMPORTED := "res://assets/primary/badge.png"

func smoke_id() -> String:
	return "image-budget"

func texture_of(uri: String) -> Texture2D:
	var image := get_native_node(uri)
	return image.texture if image else null

func show_images(uris: Array) -> void:
	await js("__godotImageBudget.show(%s)" % JSON.stringify(uris))

func failed_images() -> Dictionary:
	return await js("__godotImageBudget.failed")

func wait_for_images(uris: Array, label: String) -> String:
	var failure := await wait_until(func(): return uris.all(func(uri): return texture_of(uri) != null) or not (await failed_images()).is_empty(), label)
	var failed := await failed_images()
	return failure if failed.is_empty() else "%s failed: %s" % [label, failed]

func save_image(name: String, size: Vector2i) -> String:
	var image := Image.create_empty(size.x, size.y, false, Image.FORMAT_RGB8)
	image.fill(Color(randf(), randf(), randf()))
	image.save_png("user://" + name)
	return "user://" + name

func validate_smoke():
	var network: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(OS.get_environment("GODOT_SMOKE_NETWORK_FIXTURE")))
	for check: Callable in [check_remount_while_cancelling.bind(network), check_many_downloads.bind(network.http), check_fetch_beside_images.bind(network), check_large_image, check_full_budget.bind(network), check_kept_cache]:
		var failure: String = await check.call()
		if not failure.is_empty():
			return failure
	return ""

# Each download reserves the largest encoded size, which only a few can do at once.
func check_many_downloads(http: String) -> String:
	var uris := range(MANY).map(func(i): return "%s/icon.png?image=%d" % [http, i])
	await show_images(uris)
	return await wait_for_images(uris, "%d images downloading at once" % MANY)

# An image shown again while its download is being cancelled doesn't share the
# outcome of the cancelled one.
func check_remount_while_cancelling(network: Dictionary) -> String:
	var uri: String = network.http + "/stalled"
	await show_images([uri])
	var failure := await wait_until(func(): return FileAccess.get_file_as_string(network.records).contains('"stalled": "started"'), "the stalled download")
	if not failure.is_empty():
		return failure
	# While this thread is busy both renders queue up, so it mounts them without a
	# frame in which the cancelled download could end.
	ReactNativeHost.evaluate("__godotImageBudget.show([]); setTimeout(() => __godotImageBudget.show(%s), 50); undefined;" % JSON.stringify([uri]))
	OS.delay_msec(200)
	for i in SETTLE_FRAMES:
		await next_frame()
	var failed := await failed_images()
	await show_images([])
	return "" if failed.is_empty() else "the image shown again failed with the request it replaced: %s" % failed

# Images that a slow server holds back leave the connections of fetch alone.
func check_fetch_beside_images(network: Dictionary) -> String:
	var started := func(): return FileAccess.get_file_as_string(network.records).count('"stalled": "started"')
	var before: int = started.call()
	await show_images(range(MANY).map(func(i): return "%s/stalled?beside=%d" % [network.http, i]))
	var failure := await wait_until(func(): return started.call() - before >= 2, "the stalled images")
	if not failure.is_empty():
		return failure
	for i in SETTLE_FRAMES:
		await next_frame()
	await js("__godotImageBudget.fetch('%s/icon.png'); undefined;" % network.http)
	failure = await wait_until(func(): return await settled("fetch") == "resolved", "a fetch beside stalled images")
	await show_images([])
	return failure

func settled(name: String) -> Variant:
	return await js("__godotImageBudget.settled['%s'] ?? null" % name)

func check_large_image() -> String:
	var uri := save_image("large.png", Vector2i(2560, 1440))
	await show_images([uri])
	var failure := await wait_for_images([uri], "a 2560x1440 image")
	DirAccess.remove_absolute(uri)
	return failure

# Two of the three images fill the budget, so the third shows once one leaves.
# An image that couldn't fit alone fails.
func check_full_budget(network: Dictionary) -> String:
	var uris := ["one.png", "two.png", "three.png"].map(func(name): return save_image(name, Vector2i(512, 512)))
	var too_large := save_image("too_large.png", Vector2i(1024, 1024))
	var failure := await reload_with(SMALL_BUDGET)
	if failure.is_empty():
		failure = await check_waiting_image(uris)
	if failure.is_empty():
		failure = await check_undisplayed(uris)
	if failure.is_empty():
		failure = await check_replaced_image(uris)
	if failure.is_empty():
		failure = await check_download_limit(network, uris[0])
	if failure.is_empty():
		await show_images([too_large])
		failure = await wait_until(func(): return (await failed_images()).has(too_large), "the image larger than the budget to fail")
	for uri in uris + [too_large]:
		DirAccess.remove_absolute(uri)
	return failure

func reload_with(budget: Dictionary) -> String:
	var defaults := {}
	for setting in budget:
		defaults[setting] = ProjectSettings.get_setting(setting)
		ProjectSettings.set_setting(setting, budget[setting])
	var generation := ReactNativeHost.get_generation()
	ReactNativeHost.reload()
	var failure := await wait_until(func(): return ReactNativeHost.get_generation() != generation and await js("typeof globalThis.__godotImageBudget?.show === 'function'"), "the app to mount again")
	for setting in defaults:
		ProjectSettings.set_setting(setting, defaults[setting])
	return failure

# While displayed images fill the budget, a prefetch and a size fail, because
# nothing says when they could be served.
func check_undisplayed(uris: Array) -> String:
	await show_images(uris.slice(0, 2))
	var failure := await wait_for_images(uris.slice(0, 2), "the images that fill the budget")
	if not failure.is_empty():
		return failure
	for call in ["prefetch", "getSize"]:
		await js("__godotImageBudget.%s('%s'); undefined;" % [call, uris[2]])
		failure = await wait_until(func(): return await settled(call) != null, "%s beside a full budget" % call)
		if not failure.is_empty():
			return failure
		if not String(await settled(call)).contains("react_native/images/total_bytes"):
			return "%s beside a full budget ended with %s" % [call, await settled(call)]
	return ""

# An image that has to wait even without the cache leaves the cache alone.
func check_kept_cache() -> String:
	var shown := save_image("shown.png", Vector2i(512, 512))
	var kept := save_image("kept.png", Vector2i(512, 512))
	var wide := save_image("wide.png", Vector2i(1024, 512))
	var failure := await reload_with(CACHED_BUDGET)
	if failure.is_empty():
		await show_images([shown, kept])
		failure = await wait_for_images([shown, kept], "the images before one is cached")
	if failure.is_empty():
		var texture := texture_of(kept).get_instance_id()
		await show_images([shown])
		await show_images([shown, wide])
		for i in SETTLE_FRAMES:
			await next_frame()
		if texture_of(wide) != null:
			failure = "the wide image did not wait"
		else:
			await show_images([shown, kept])
			failure = await wait_for_images([kept], "the cached image")
			if failure.is_empty() and texture_of(kept).get_instance_id() != texture:
				failure = "an image that could not load emptied the cache"
	for uri in [shown, kept, wide]:
		DirAccess.remove_absolute(uri)
	return failure

func check_waiting_image(uris: Array) -> String:
	await show_images(uris.slice(0, 2))
	var failure := await wait_for_images(uris.slice(0, 2), "the images that fit the budget")
	if not failure.is_empty():
		return failure
	await show_images(uris)
	for i in SETTLE_FRAMES:
		await next_frame()
	if texture_of(uris[2]) != null or not (await failed_images()).is_empty():
		return "the image over the budget did not wait: %s" % [await failed_images()]
	await show_images(uris.slice(1))
	return await wait_for_images([uris[2]], "the waiting image once another left")

# An image that changes its source doesn't wait for the one it still shows.
func check_replaced_image(uris: Array) -> String:
	await show_images([uris[0], uris[1]])
	var failure := await wait_for_images([uris[0], uris[1]], "the images before the change")
	if not failure.is_empty():
		return failure
	var shown := texture_of(uris[0])
	await js("__godotImageBudget.replace('%s', '%s')" % [uris[0], uris[2]])
	failure = await wait_until(func(): return texture_of(uris[0]) != shown, "the image that changed its source")
	if not failure.is_empty():
		return failure
	await js("__godotImageBudget.replace('%s', 'user://missing.png')" % uris[0])
	failure = await wait_until(func(): return not (await failed_images()).is_empty(), "the missing source to fail")
	if failure.is_empty() and texture_of(uris[0]) != null:
		failure = "a source that failed left the previous image on screen"
	await js("__godotImageBudget.replace(); __godotImageBudget.failed = {}; undefined;")
	return failure

# The budget holds one encoded image, so the other downloads wait. They don't
# hold back images from files.
func check_download_limit(network: Dictionary, file: String) -> String:
	var started := func(): return FileAccess.get_file_as_string(network.records).count('"stalled": "started"')
	var before: int = started.call()
	await show_images(range(3).map(func(i): return "%s/stalled?image=%d" % [network.http, i]) + [file, IMPORTED])
	var failure := await wait_for_images([file, IMPORTED], "images from files beside slow downloads")
	if not failure.is_empty():
		return failure
	failure = await wait_until(func(): return started.call() > before, "the first download")
	if not failure.is_empty():
		return failure
	for i in SETTLE_FRAMES:
		await next_frame()
	var downloads: int = started.call() - before
	await show_images([])
	return "" if downloads == 1 else "%d images downloaded at once" % downloads
