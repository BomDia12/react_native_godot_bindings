# Base of the tests that mount React Native's rn-tester examples.
extends Node

const WAIT_MSEC := 10000
const SETTLE_FRAMES := 3

@export var test_id := ""

@onready var root: ReactNativeRootView = $Root

var failures: Array[String] = []
# Prefixes the failures of the example being tested.
var context := ""

func _ready() -> void:
	# A headless window starts 64 pixels wide.
	get_window().size = root.size
	_run.call_deferred()

func _run() -> void:
	if await wait_until(func(): return await js("typeof __rnTester === 'object'"), "the application to start"):
		if OS.has_environment("GODOT_SMOKE_NETWORK_FIXTURE"):
			var fixture: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(OS.get_environment("GODOT_SMOKE_NETWORK_FIXTURE")))
			await js("globalThis.__remoteImages = '%s/remote.png'" % fixture.http)
		await run()
		context = ""
		await js("__rnTester.show(null)")
		await wait_until(func(): return root.get_child(0, true).get_child_count() == 0, "the last example to unmount")
	for failure in failures:
		printerr("RN_SMOKE_FAILED: %s: %s" % [test_id, failure])
	if failures.is_empty():
		print("RN_SMOKE_OK: ", test_id)
	get_tree().quit(0 if failures.is_empty() else 1)

func run() -> void:
	pass

func js(code: String) -> Variant:
	return await ReactNativeHost.evaluate(code)

func frames(count: int) -> void:
	for i in count:
		await get_tree().process_frame

func check(condition: bool, message: String) -> void:
	if not condition:
		failures.append(context + message)

func wait_until(condition: Callable, label: String) -> bool:
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	while not await condition.call():
		if Time.get_ticks_msec() >= deadline:
			failures.append("%stimed out waiting for %s" % [context, label])
			return false
		await get_tree().process_frame
	return true

func show_example(key: String, title: String) -> void:
	var index: int = await js("__rnTester.indexOf(%s, %s)" % [JSON.stringify(key), JSON.stringify(title)])
	if index < 0:
		failures.append("%s has no example '%s'" % [key, title])
		return
	await show_screen([key, index])

func show_screen(screen: Array) -> void:
	var arguments := "%s, %d" % [JSON.stringify(screen[0]), screen[1]]
	var title: String = await js("__rnTester.title(%s)" % arguments)
	context = "%s, %s: " % [screen[0], title.strip_edges()]
	print("Example ", context.trim_suffix(": "))
	await js("__rnTester.show([%s])" % arguments)
	await wait_until(func(): return await js("__rnTester.mounted?.join() === [%s].join()" % arguments), "the example to mount")
	await frames(SETTLE_FRAMES)
	var error = await js("__rnTester.error")
	check(error == null, str(error))
