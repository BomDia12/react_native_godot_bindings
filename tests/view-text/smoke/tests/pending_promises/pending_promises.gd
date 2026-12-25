extends "res://smoke/support/smoke_case.gd"

# Promises that settle after a reload ended their runtime are dropped, and those
# of the new runtime still settle.

const SlowLoader := preload("res://smoke/tests/pending_promises/slow_loader.gd")
const PRELOAD := """
	globalThis.settled = [];
	__godotAudio.GodotAudio.preload(['res://%s.slowaudio']).then(() => settled.push('preload'), error => settled.push(error.message));
	undefined;
"""

var loader := SlowLoader.new()

func smoke_id() -> String:
	return "pending-promises"

func validate_smoke():
	ResourceLoader.add_resource_format_loader(loader, true)
	for i in 2:
		await js(PRELOAD % ("old%d" % i))
		await js("__godotInput.GodotInput.captureNextEvent().catch(() => {}); undefined;")
		var generation := ReactNativeHost.get_generation()
		ReactNativeHost.reload()
		var failure := await wait_until(func(): return ReactNativeHost.get_generation() != generation and await js("globalThis.__godotAudio !== undefined"), "the app after a reload")
		if not failure.is_empty():
			return failure
	await js(PRELOAD % "new")
	var failure := await wait_until(func(): return await js("settled.length") > 0, "the new runtime's preload")
	ResourceLoader.remove_resource_format_loader(loader)
	if not failure.is_empty():
		return failure
	var settled: Array = await js("settled")
	return "" if settled == ["preload"] else "the new runtime's promises settled as %s" % [settled]
