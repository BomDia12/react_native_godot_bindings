extends ReactNativeRootView

const TIMEOUT_FRAMES := 600
const SETTLE_FRAMES := 30
const WAIT_UNTIL_MSEC := 10000

var frames := 0

func smoke_id() -> String:
	return ""

func ready_to_validate():
	return true

func validate_smoke():
	return "smoke test did not implement validate_smoke"

func fail_smoke(message: String) -> void:
	printerr("RN_SMOKE_FAILED: %s: %s" % [smoke_id(), message])
	get_tree().quit(1)

func mount_container() -> Control:
	return get_child(0, true)

func js(code: String) -> Variant:
	return await ReactNativeHost.evaluate(code)

func next_frame() -> void:
	frames += 1
	await get_tree().process_frame

# Polls a condition, which may await, until it holds. Returns why it timed out,
# or an empty string.
func wait_until(condition: Callable, label: String) -> String:
	var scale := maxf(1.0, OS.get_environment("RN_SMOKE_TIMEOUT_SCALE").to_float())
	var deadline := Time.get_ticks_msec() + int(WAIT_UNTIL_MSEC * scale)
	while not await condition.call():
		if Time.get_ticks_msec() >= deadline:
			return "timed out waiting for %s" % label
		await next_frame()
	return ""

func _ready() -> void:
	_run.call_deferred()

func _run() -> void:
	while mount_container().get_child_count() == 0:
		if frames >= TIMEOUT_FRAMES:
			fail_smoke("no React Native mount after %d frames" % TIMEOUT_FRAMES)
			return
		await next_frame()
	for i in SETTLE_FRAMES:
		await next_frame()
	while not await ready_to_validate():
		if frames >= TIMEOUT_FRAMES:
			fail_smoke("asynchronous fixture did not become ready")
			return
		await next_frame()
	var failure = await validate_smoke()
	if not String(failure).is_empty():
		fail_smoke(failure)
		return
	print("RN_SMOKE_OK: %s" % smoke_id())
	print("RN_SMOKE_QUIT: ", Time.get_unix_time_from_system())
	get_tree().quit(0)
