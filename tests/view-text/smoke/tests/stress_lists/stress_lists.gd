extends "res://smoke/support/smoke_case.gd"

# Bounds that depend on time hold only at normal speed, not under sanitizers.
var timed := OS.get_environment("RN_SMOKE_TIMEOUT_SCALE") in ["", "1"]
var longest_mount_ms := 0.0
const MOUNT_BUDGET_MS := 500.0

func smoke_id() -> String:
	return "stress-lists"

func find_test_id(node: Node, test_id: String) -> Control:
	if node is Control and node.get_meta("react_native_test_id", "") == test_id:
		return node
	for child in node.get_children(true):
		var found := find_test_id(child, test_id)
		if found:
			return found
	return null

func count_views(node: Node) -> int:
	var count := 1 if node.has_meta("_react_native_tag") else 0
	for child in node.get_children(true):
		count += count_views(child)
	return count

func frame() -> void:
	await next_frame()
	longest_mount_ms = maxf(longest_mount_ms, Performance.get_custom_monitor("react_native/mount_ms"))

# Waits for the main thread to have nothing of React Native's left to do.
func settle(label: String) -> String:
	for i in TIMEOUT_FRAMES:
		await frame()
		if int(ReactNativeHost.get_service_stats().main_queue_tasks) == 0:
			if timed and i > 10:
				return "%s left work queued for %d frames" % [label, i]
			return ""
	return "%s never finished" % label

func validate_smoke():
	for step in 51:
		await js("__godotStress.lists.scrollTo(%d)" % [step * 2000])
		var failure := await settle("scrolling to %d" % [step * 2000])
		if not failure.is_empty():
			return failure
	for step in range(50, -1, -1):
		await js("__godotStress.lists.scrollTo(%d)" % [step * 2000])
		var failure := await settle("scrolling back to %d" % [step * 2000])
		if not failure.is_empty():
			return failure
	for cycle in 5:
		await js("__godotStress.lists.showScrollChildren(true)")
		for i in TIMEOUT_FRAMES:
			await frame()
			var scroll := find_test_id(self, "stress-scroll")
			if scroll and count_views(scroll) > 2000:
				break
		var failure := await settle("mounting 2,000 children")
		if not failure.is_empty():
			return failure
		await js("__godotStress.lists.showScrollChildren(false)")
		for i in TIMEOUT_FRAMES:
			await frame()
			if find_test_id(self, "stress-scroll") == null:
				break
		failure = await settle("unmounting 2,000 children")
		if not failure.is_empty():
			return failure
	# Mounting 2,000 views takes about 250 ms in a development build, which
	# doesn't optimize; a cost that grows faster than the views do exceeds this.
	if timed and longest_mount_ms > MOUNT_BUDGET_MS:
		return "a frame spent %.1f ms mounting" % longest_mount_ms
	return ""
