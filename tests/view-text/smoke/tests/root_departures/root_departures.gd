extends Node

# Roots that leave while the host reloads, or while React is changing their views.

const WAIT_MSEC := 20000
const PANEL := "res://smoke/tests/godot_scene/Panel.tscn"
const EVICTOR := "res://smoke/tests/root_departures/Evictor.tscn"
const LEAVER := "res://smoke/tests/root_departures/Leaver.tscn"

var failed := false

func fail(message: String) -> void:
	if not failed:
		failed = true
		printerr("RN_SMOKE_FAILED: root-departures: %s" % message)
		get_tree().quit(1)

func js(code: String) -> Variant:
	return await ReactNativeHost.evaluate(code)

func wait_until(condition: Callable, label: String) -> bool:
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	while Time.get_ticks_msec() < deadline:
		if await condition.call():
			return true
		await get_tree().process_frame
	fail("timed out waiting for %s" % label)
	return false

func add_root(key: String) -> ReactNativeRootView:
	var root := ReactNativeRootView.new()
	root.application_key = key
	root.size = Vector2(300, 120)
	add_child(root)
	return root

func mounted(root: ReactNativeRootView) -> bool:
	return root.get_root_tag() != 0 and root.get_child(0, true).get_child_count() > 0

func surface_state(tag: int) -> String:
	return await js("(() => { try { nativeModuleProxy.GodotHostCxx.getRootState(%d); return 'running'; } catch (error) { return error.code; } })()" % tag)

func show_scene(root: ReactNativeRootView, source: String) -> bool:
	await js("__godotSetSceneSource('%s')" % source)
	return await wait_until(func():
		var scene := root.get_native_node("panel")
		return scene != null and scene.scene_file_path == source, "%s to load" % source.get_file())

func reload() -> bool:
	var generation := ReactNativeHost.get_generation()
	ReactNativeHost.reload()
	return await wait_until(func(): return ReactNativeHost.get_generation() != generation, "the reload")

func _ready() -> void:
	_run.call_deferred()

func _run() -> void:
	for check: Callable in [check_nested_reload, check_evicting_reload, check_departure_while_reloading, check_return_while_restarting, check_reload_while_reloading, check_departure_while_pointing, check_departure_while_mounting]:
		if not failed:
			await check.call()
	if not failed:
		print("RN_SMOKE_OK: root-departures")
		get_tree().quit(0)

# A reload frees the scenes inside roots, and with them nested roots.
func check_nested_reload() -> void:
	var outer := add_root("GodotSceneApp")
	for i in 3:
		if not await show_scene(outer, PANEL):
			return
		var nested: ReactNativeRootView = outer.get_native_node("panel").get_node("Nested")
		if not await wait_until(func(): return mounted(nested), "the nested root to mount"):
			return
		if not await reload():
			return
	if not await wait_until(func(): return mounted(outer), "the outer root to mount after the reloads"):
		return
	outer.free()

# A scene freed by the reload removes roots that registered before its own. Those
# that registered after it still give up the surfaces of the old runtime.
func check_evicting_reload() -> void:
	for i in 2:
		add_root("GodotEmbeddingApp").add_to_group("evicted")
	var outer := add_root("GodotSceneApp")
	var later: Array[ReactNativeRootView] = []
	for i in 2:
		later.append(add_root("GodotEmbeddingApp"))
	if not await show_scene(outer, EVICTOR) or not await wait_until(func(): return later.all(mounted), "the later roots to mount"):
		return
	var old_tags := later.map(func(root): return root.get_root_tag())
	if not await reload():
		return
	if not get_tree().get_nodes_in_group("evicted").is_empty():
		fail("the scene did not evict the roots")
		return
	if not await wait_until(func(): return later.all(mounted), "the later roots to mount again"):
		return
	for tag in old_tags:
		var answer: String = await surface_state(tag)
		if answer != "E_STALE_HANDLE":
			fail("surface %d of the old runtime answers %s" % [tag, answer])
			return
	for root: ReactNativeRootView in [outer] + later:
		root.free()

# A scene freed by the reload takes its own root away.
func check_departure_while_reloading() -> void:
	var root := add_root("GodotSceneApp")
	if not await wait_until(func(): return mounted(root), "the scene root to mount") or not await show_scene(root, LEAVER) or not await reload():
		return
	if root.is_inside_tree() or root.get_root_tag() != 0:
		fail("the root is still there after the reload")
		return
	root.free()

# A scene that leaves takes its own root away and puts it back at once, which
# leaves the root with one surface.
func check_return_while_restarting() -> void:
	for reloads_host in [true, false]:
		var root := add_root("GodotSceneApp")
		root.set_meta("returns", true)
		if not await wait_until(func(): return mounted(root), "the scene root to mount") or not await show_scene(root, LEAVER):
			return
		var first := root.get_root_tag()
		if reloads_host:
			ReactNativeHost.reload()
		else:
			root.reload()
		if not await wait_until(func(): return root.get_root_tag() > first and mounted(root), "the returned root to mount"):
			return
		for tag in range(first, root.get_root_tag(), 10):
			if not await wait_until(func(): return await surface_state(tag) == "E_STALE_HANDLE", "surface %d to stop" % tag):
				return
		root.free()

func check_reload_while_reloading() -> void:
	var root := add_root("GodotSceneApp")
	root.set_meta("reloads", true)
	if not await wait_until(func(): return mounted(root), "the scene root to mount") or not await show_scene(root, LEAVER):
		return
	var generation := ReactNativeHost.get_generation()
	if not await reload() or not await wait_until(func(): return mounted(root), "the root to mount after the reload"):
		return
	if ReactNativeHost.get_generation() != generation + 1:
		fail("one reload started %d runtimes" % (ReactNativeHost.get_generation() - generation))
		return
	root.free()

# Godot delivers the motion that nobody handles after the root has left.
func check_departure_while_pointing() -> void:
	var root := add_root("GodotEmbeddingApp")
	if not await wait_until(func(): return mounted(root), "the root under the pointer to mount"):
		return
	var motion := InputEventMouseMotion.new()
	motion.position = root.get_global_rect().end - Vector2.ONE
	get_viewport().push_input(motion)
	remove_child(root)
	await get_tree().process_frame
	root.free()

func check_departure_while_mounting() -> void:
	for i in 3:
		var root := add_root("GodotSceneApp")
		if not await wait_until(func(): return mounted(root), "the scene root to mount"):
			return
		if not await show_scene(root, LEAVER):
			return
		await js("__godotSetSceneSource('')")
		if not await wait_until(func(): return not root.is_inside_tree(), "the scene to take its root away"):
			return
		if root.get_root_tag() != 0:
			fail("the departed root kept its surface")
			return
		add_child(root)
		if not await wait_until(func(): return mounted(root), "the departed root to mount again"):
			return
		root.free()
