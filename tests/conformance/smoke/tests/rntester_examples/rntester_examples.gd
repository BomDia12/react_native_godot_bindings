extends Node

const TEST_ID := "rntester-examples"
const WAIT_MSEC := 20000
const SETTLE_FRAMES := 3

@onready var root: ReactNativeRootView = $Root

var failures: Array[String] = []

func js(code: String) -> Variant:
	return await ReactNativeHost.evaluate(code)

func wait_until(condition: Callable, label: String) -> bool:
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	while not await condition.call():
		if Time.get_ticks_msec() >= deadline:
			failures.append("timed out waiting for %s" % label)
			return false
		await get_tree().process_frame
	return true

func _ready() -> void:
	_run.call_deferred()

func _run() -> void:
	if await wait_until(func(): return await js("typeof __rnTester === 'object'"), "the application to start"):
		var fixture: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(OS.get_environment("GODOT_SMOKE_NETWORK_FIXTURE")))
		await js("globalThis.__remoteImages = '%s/remote.png'" % fixture.http)
		for screen: Array in await js("__rnTester.screens()"):
			await run_screen(screen)
		await js("__rnTester.show(null)")
		await wait_until(func(): return root.get_child(0, true).get_child_count() == 0, "the last example to unmount")
	for failure in failures:
		printerr("RN_SMOKE_FAILED: %s: %s" % [TEST_ID, failure])
	if failures.is_empty():
		print("RN_SMOKE_OK: ", TEST_ID)
	get_tree().quit(0 if failures.is_empty() else 1)

func run_screen(screen: Array) -> void:
	var arguments := "%s, %d" % [JSON.stringify(screen[0]), screen[1]]
	print("Example %s: %s" % [arguments, await js("__rnTester.title(%s)" % arguments)])
	await js("__rnTester.show([%s])" % arguments)
	await wait_until(func(): return await js("__rnTester.mounted?.join() === [%s].join()" % arguments), "%s to mount" % arguments)
	for i in SETTLE_FRAMES:
		await get_tree().process_frame
	var error = await js("__rnTester.error")
	if error != null:
		failures.append("%s: %s" % [arguments, error])
