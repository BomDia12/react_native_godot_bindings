extends "res://smoke/support/smoke_case.gd"

var timed := OS.get_environment("RN_SMOKE_TIMEOUT_SCALE") in ["", "1"]
var ticker := Ticker.new()

# A Godot node that changes every frame, which one root follows.
class Ticker extends Node:
	signal changed(state: Dictionary)
	var value := 0

	func snapshot() -> Dictionary:
		return {"value": value}

	func advance() -> void:
		value += 1
		changed.emit(snapshot())

func smoke_id() -> String:
	return "stress-updates"

func ticker_binding() -> RNSceneBinding:
	var state := {"type": "record", "fields": {"value": {"type": "integer"}}}
	var binding := RNSceneBinding.new()
	binding.capability = "StressTicker"
	binding.snapshot_method = &"snapshot"
	binding.snapshot_schema = state
	binding.signals = {"changed": {"event": "changed", "arguments": ["state"], "payload": {"type": "record", "fields": {"state": state}}}}
	return binding

func add_root(application_key: String, offset: Vector2) -> ReactNativeRootView:
	var root := ReactNativeRootView.new()
	root.application_key = application_key
	root.position = offset
	root.size = Vector2(200, 100)
	get_parent().add_child.call_deferred(root)
	return root

# Headless frames are otherwise unlimited, far faster than the JS thread's
# frame callbacks.
func _init() -> void:
	Engine.max_fps = 60

func _ready() -> void:
	add_child(ticker)
	add_root("GodotStressAnimatedTwoApp", Vector2(0, 200))
	add_root("GodotStressLayoutApp", Vector2(0, 300))
	var scene := add_root("GodotStressSceneApp", Vector2(0, 400))
	var error := scene.attach_scene_binding(ticker, ticker_binding())
	if not error.is_empty():
		fail_smoke("the ticker binding failed: %s" % [error])
		return
	super._ready()

func validate_smoke():
	var most_queued := 0
	for i in 600:
		ticker.advance()
		await next_frame()
		var stats := ReactNativeHost.get_service_stats()
		most_queued = maxi(most_queued, int(stats.main_queue_tasks))
		if int(stats.runtimes) != 1:
			return "%d runtimes were alive" % int(stats.runtimes)
	if timed and most_queued > 64:
		return "the main thread queue held %d tasks" % most_queued
	for i in 120:
		await next_frame()
		if int(await js("__godotStress.updates.scene")) == ticker.value:
			break
	var updates: Dictionary = await js("__godotStress.updates")
	if int(updates.get("scene", -1)) != ticker.value:
		return "the scene root shows %s, not the ticker's %d" % [updates.get("scene"), ticker.value]
	for name in ["animatedOne", "animatedTwo", "layout"]:
		if timed and int(updates.get(name, 0)) < 300:
			return "the %s root updated only %s times in 600 frames" % [name, updates.get(name)]
	await js("__godotStress.hideScene()")
	for i in 120:
		await next_frame()
		if int(ReactNativeHost.get_service_stats().scene_watches) == 0:
			return ""
	return "the scene root still watched its binding after its hook unmounted"
