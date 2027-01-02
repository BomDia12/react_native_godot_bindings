extends "res://smoke/support/smoke_case.gd"

# A node JavaScript reads synchronously through its scene binding.
class Counter extends Node:
	func read() -> Dictionary:
		return {"value": 0.0, "position": Vector2()}

var counter := Counter.new()

func smoke_id() -> String:
	return "js-thread"

func counter_binding() -> RNSceneBinding:
	var binding := RNSceneBinding.new()
	binding.snapshot_method = &"read"
	binding.snapshot_schema = {"type": "record", "fields": {"value": {"type": "number"}, "position": {"type": "Vector2"}}}
	return binding

func _ready() -> void:
	add_child(counter)
	var error := attach_scene_binding(counter, counter_binding())
	if not error.is_empty():
		fail_smoke("scene binding did not attach: %s" % [error])
		return
	super._ready()

# Bounds that depend on time hold only at normal speed, not under sanitizers.
var timed := OS.get_environment("RN_SMOKE_TIMEOUT_SCALE") in ["", "1"]

func validate_smoke():
	var busy: Signal = ReactNativeHost.evaluate("(()=>{const end=Date.now()+250;while(Date.now()<end){}return 'done';})()")
	var start_frame := Engine.get_process_frames()
	var start_msec := Time.get_ticks_msec()
	await get_tree().create_timer(0.1).timeout
	var frames_during_busy := Engine.get_process_frames() - start_frame
	if timed and frames_during_busy < 3:
		return "Godot advanced only %d frames while JS was busy" % frames_during_busy
	if await busy != "done":
		return "the busy JS evaluation did not complete"
	if Time.get_ticks_msec() - start_msec < 250:
		return "the busy loop finished before its deadline"
	var value = await js("(()=>{const scene=nativeModuleProxy.GodotSceneCxx;const binding=scene.getBinding(%d).binding;return scene.read(%d,binding).payload.value;})()" % [get_root_tag(), get_root_tag()])
	if value != 0.0:
		return "a synchronous GodotScene call returned %s" % [value]
	var failure: String = await validate_sync_call_loop()
	if not failure.is_empty():
		return failure
	return await validate_reload()

var busy_process_msec := 0

func _process(_delta: float) -> void:
	var end := Time.get_ticks_msec() + busy_process_msec
	while Time.get_ticks_msec() < end:
		pass

# Twenty synchronous calls, each after 2 ms of JavaScript, while the game's own
# processing takes 4 ms a frame. Answering only once a frame would take about
# twenty frames; answering again once every node has processed takes fewer.
# A busy machine can slow one loop down, so one fast loop of three is enough.
# Sanitizer runs are slow, so only timed runs check it.
func validate_sync_call_loop() -> String:
	var frames := 0
	for i in 3:
		frames = await sync_call_loop_frames()
		if frames < 0:
			return "the synchronous call loop did not answer every call"
		if frames < 15 or not timed:
			return ""
	return "twenty synchronous calls took %d frames" % frames

# The frames that the loop took, or -1 if a call got no answer.
func sync_call_loop_frames() -> int:
	busy_process_msec = 4
	var start_frame := Engine.get_process_frames()
	var answered = await js("(()=>{const scene=nativeModuleProxy.GodotSceneCxx;const binding=scene.getBinding(%d).binding;let answered=0;for(let i=0;i<20;i++){const end=Date.now()+2;while(Date.now()<end){}scene.read(%d,binding);answered++;}return answered;})()" % [get_root_tag(), get_root_tag()])
	var frames := Engine.get_process_frames() - start_frame
	busy_process_msec = 0
	return frames if answered == 20 else -1

func validate_reload():
	var old_tag := get_root_tag()
	var busy_result := ["pending"]
	ReactNativeHost.evaluate("(()=>{const end=Date.now()+3000;while(Date.now()<end){}return 'done';})()").connect(func(result): busy_result[0] = result)
	await get_tree().create_timer(1.0).timeout
	var start_msec := Time.get_ticks_msec()
	ReactNativeHost.reload()
	var reload_msec := Time.get_ticks_msec() - start_msec
	if timed and reload_msec >= 250:
		return "reload() blocked the main thread for %d ms" % reload_msec
	var start_frame := Engine.get_process_frames()
	await get_tree().create_timer(0.1).timeout
	var frames_after_reload := Engine.get_process_frames() - start_frame
	if timed and frames_after_reload < 3:
		return "Godot advanced only %d frames after the reload" % frames_after_reload
	await get_tree().process_frame
	if busy_result[0] != null:
		return "the evaluation on the retired runtime completed with %s instead of null" % [busy_result[0]]
	for i in TIMEOUT_FRAMES:
		if get_root_tag() != 0 and get_root_tag() != old_tag and mount_container().get_child_count() > 0:
			break
		await get_tree().process_frame
	if get_root_tag() == 0 or get_root_tag() == old_tag:
		return "the root did not remount with a new root tag"
	if mount_container().get_child_count() == 0:
		return "the remounted root rendered nothing"
	if not ReactNativeHost.get_last_error().is_empty():
		return "the retired runtime reported an error: %s" % ReactNativeHost.get_last_error()
	return ""
