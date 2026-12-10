extends Node

# Cycles everything that holds resources and checks that each cycle gives it
# all back: roots, a failing root, network, timers, animation, a window, a
# reload, a throwing segment and a scene change.
const CYCLES := 25
const SETTLE_FRAMES := 120
const MOUNT_FRAMES := 600
const ZERO_COUNTS := ["scene_bindings", "scene_watches", "scene_listens", "images_pending", "main_queue_tasks", "websocket_peers", "blob_count"]
# Stats come from the previous reading, which a new runtime hasn't taken yet,
# so counts only settle once they hold for this many frames.
const STEADY_FRAMES := 10
const THROWING_SEGMENT := "user://stress_throwing.segment.js"

var network: Dictionary
var counter := Counter.new()
var roots: Array[ReactNativeRootView] = []
var readings: Array[Dictionary] = []
# The timers the bundle keeps without any root, such as module-level intervals.
var idle_timers := -1

# A bound node whose signal connections must not pile up.
class Counter extends Node:
	signal changed(state: Dictionary)

	func snapshot() -> Dictionary:
		return {"value": 1}

func fail(message: String) -> void:
	printerr("RN_SMOKE_FAILED: stress-lifecycle: %s" % message)
	get_tree().quit(1)

func _ready() -> void:
	# Idle HTTP requests stay for reuse, as many as happened to overlap, so
	# without them every cycle ends with the same nodes.
	ProjectSettings.set_setting("react_native/network/http/max_idle_requests", 0)
	network = JSON.parse_string(FileAccess.get_file_as_string(OS.get_environment("GODOT_SMOKE_NETWORK_FIXTURE")))
	_run.call_deferred()

func counter_binding() -> RNSceneBinding:
	var state := {"type": "record", "fields": {"value": {"type": "integer"}}}
	var binding := RNSceneBinding.new()
	binding.capability = "StressCounter"
	binding.snapshot_method = &"snapshot"
	binding.snapshot_schema = state
	binding.signals = {"changed": {"event": "changed", "arguments": ["state"], "payload": {"type": "record", "fields": {"state": state}}}}
	return binding

# Signals emitted before the root's listen reaches the main thread are dropped,
# so the counter emits every frame until the listener reports one.
func listener_received_change() -> bool:
	for i in SETTLE_FRAMES:
		counter.changed.emit({"value": 2})
		await get_tree().process_frame
		if await ReactNativeHost.evaluate("__godotStress.lifecycle.changes > 0"):
			return true
	return false

func frames(count: int) -> void:
	for i in count:
		await get_tree().process_frame

func add_root(application_key: String, offset: Vector2, parent: Node = self) -> ReactNativeRootView:
	var root := ReactNativeRootView.new()
	root.application_key = application_key
	root.position = offset
	root.size = Vector2(200, 120)
	parent.add_child(root)
	return root

func mounted(root: ReactNativeRootView) -> bool:
	return is_instance_valid(root) and root.get_child(0, true).get_child_count() > 0

func wait_mounted(label: String) -> bool:
	for i in MOUNT_FRAMES:
		if roots.all(mounted):
			return true
		await get_tree().process_frame
	fail("%s did not mount" % label)
	return false

# The driver leaves the current scene, so scene changes don't free it.
func _run() -> void:
	var tree := get_tree()
	get_parent().remove_child(self)
	tree.root.add_child(self)
	tree.current_scene = null
	add_child(counter)
	var other := Node.new()
	add_root("GodotStressLifecycleApp", Vector2.ZERO, other)
	for child in other.get_children():
		child.owner = other
	var one_root := PackedScene.new()
	one_root.pack(other)
	other.free()
	var throwing := FileAccess.open(THROWING_SEGMENT, FileAccess.WRITE)
	throwing.store_string("throw new Error('Godot stress segment');\n")
	throwing.close()
	var empty := PackedScene.new()
	var blank := Node.new()
	empty.pack(blank)
	blank.free()
	await ReactNativeHost.evaluate("undefined")
	for i in STEADY_FRAMES:
		await get_tree().process_frame
		idle_timers = int(ReactNativeHost.get_service_stats().get("timers", 0))
	for cycle in CYCLES:
		await ReactNativeHost.evaluate("globalThis.__godotStress&&(__godotStress.lifecycle.fixture=%s,__godotStress.lifecycle.changes=0);undefined" % JSON.stringify(network))
		roots = [add_root("GodotStressLifecycleApp", Vector2.ZERO), add_root("GodotStressLifecycleApp", Vector2(220, 0)), add_root("GodotBrokenApp", Vector2(440, 0))]
		var error := roots[0].attach_scene_binding(counter, counter_binding())
		if not error.is_empty():
			fail("the counter binding failed: %s" % [error])
			return
		roots.pop_back()
		if not await wait_mounted("cycle %d" % cycle):
			return
		await frames(30)
		if not await listener_received_change():
			fail("the bound root's listener received no signal event in cycle %d" % cycle)
			return
		ReactNativeHost.reload()
		await frames(2)
		await ReactNativeHost.evaluate("globalThis.__godotStress&&(__godotStress.lifecycle.fixture=%s);undefined" % JSON.stringify(network))
		if not await wait_mounted("cycle %d after the reload" % cycle):
			return
		if await ReactNativeHost.load_segment(THROWING_SEGMENT):
			fail("a throwing segment reported success")
			return
		tree.change_scene_to_packed(one_root)
		await frames(30)
		tree.change_scene_to_packed(empty)
		await frames(2)
		for root in get_children():
			if root is ReactNativeRootView:
				root.queue_free()
		roots.clear()
		var reading := await settled_reading()
		if reading.is_empty():
			return
		readings.append(reading)
	compare(readings[4], readings[CYCLES - 1])
	print("RN_SMOKE_OK: stress-lifecycle")
	get_tree().quit(0)

# Waits for the retired runtimes to finish, then reads every count.
func settled_reading() -> Dictionary:
	var stats: Dictionary
	var steady := 0
	for i in SETTLE_FRAMES:
		await get_tree().process_frame
		stats = ReactNativeHost.get_service_stats()
		# Blobs are released once JavaScript collects their objects, which
		# only dev builds force when a surface stops.
		if int(stats.get("blob_count", 0)) > 0:
			ReactNativeHost.collect_garbage()
		var settled := int(stats.get("runtimes", 0)) == 1 and int(stats.http.active) == 0 and int(stats.get("timers", 0)) == idle_timers and ZERO_COUNTS.all(func(key): return int(stats.get(key, 0)) == 0)
		steady = steady + 1 if settled else 0
		if steady == STEADY_FRAMES:
			break
	if int(stats.get("runtimes", 0)) != 1:
		fail("%d runtimes were still alive" % int(stats.get("runtimes", 0)))
		return {}
	for key in ZERO_COUNTS + ["http"]:
		var value = stats.http.active if key == "http" else stats.get(key, 0)
		if int(value) != 0:
			fail("%s stayed at %s after a cycle" % [key, value])
			return {}
	if int(stats.get("timers", 0)) != idle_timers:
		fail("timers stayed at %s after a cycle, not the bundle's %d" % [stats.get("timers"), idle_timers])
		return {}
	ReactNativeHost.collect_garbage()
	await get_tree().process_frame
	ReactNativeHost.get_service_stats()
	await get_tree().process_frame
	await get_tree().process_frame
	stats = ReactNativeHost.get_service_stats()
	return {
		"objects": Performance.get_monitor(Performance.OBJECT_COUNT),
		"nodes": Performance.get_monitor(Performance.OBJECT_NODE_COUNT),
		"resources": Performance.get_monitor(Performance.OBJECT_RESOURCE_COUNT),
		"texture_memory": RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TEXTURE_MEM_USED),
		"signal_connections": counter.get_signal_connection_list("changed").size(),
		"scene_emitters": int(stats.get("scene_emitters", 0)),
		"heap": int(stats.js_heap.get("hermes_allocatedBytes", 0)),
	}

func compare(early: Dictionary, late: Dictionary) -> void:
	for key in ["objects", "nodes", "resources", "texture_memory", "signal_connections", "scene_emitters"]:
		if late[key] != early[key]:
			fail("%s went from %s after cycle 5 to %s after cycle %d" % [key, early[key], late[key], CYCLES])
	if late.heap > early.heap * 1.1:
		fail("the JavaScript heap grew from %d to %d bytes" % [early.heap, late.heap])
