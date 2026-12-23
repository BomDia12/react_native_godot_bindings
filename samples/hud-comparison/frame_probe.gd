extends Node

# Records frame times, draw calls, CPU, memory, input latency and startup for
# one run. It reaches React Native only by name, so it also runs where the
# library isn't installed.
const LATENCY_TIMEOUT_FRAMES := 60
const CLOCK_TICKS_PER_SECOND := 100.0

var arm: Node
var started := false
var last_post_draw := 0
var frames: PackedStringArray = ["frame,scenario_frame,usec,frame_usec,draw_calls"]
var seconds: Array = []
var latencies: Array = []
var pending_latency := {}
var timeouts := 0
var startup_ms := -1.0
var next_second := 0
var process_start_ticks := 0.0
var frame_index := 0

func _ready() -> void:
	process_start_ticks = float(_stat_fields("/proc/self/stat")[21])
	RenderingServer.frame_post_draw.connect(_post_draw)

func start(p_arm: Node) -> void:
	arm = p_arm
	started = true

func damage_injected(index: int, target_fraction: float) -> void:
	pending_latency[index] = {"usec": Time.get_ticks_usec(), "frame": frame_index, "target": target_fraction}

func _post_draw() -> void:
	var now := Time.get_ticks_usec()
	frame_index += 1
	if startup_ms < 0:
		var scene := get_tree().current_scene
		if scene != null and scene.has_method("is_ready") and scene.is_ready():
			startup_ms = (_uptime_seconds() - process_start_ticks / CLOCK_TICKS_PER_SECOND) * 1000.0
	if not started:
		last_post_draw = now
		return
	var draw_calls := RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME)
	frames.append("%d,%d,%d,%d,%d" % [frame_index, Scenario.frame, now, now - last_post_draw, draw_calls])
	last_post_draw = now
	_check_latencies(now)
	if now >= next_second:
		next_second = now + 1000000
		seconds.append(_second_reading(now))

func _check_latencies(now: int) -> void:
	for index in pending_latency.keys():
		var sample: Dictionary = pending_latency[index]
		if arm.kind == "A":
			pending_latency.erase(index)
		elif absf(arm.displayed_fraction(index) - sample.target) <= arm.fraction_tolerance(index):
			latencies.append({"enemy": index, "frame": Scenario.frame, "ms": (now - sample.usec) / 1000.0})
			pending_latency.erase(index)
		elif frame_index - sample.frame > LATENCY_TIMEOUT_FRAMES:
			timeouts += 1
			pending_latency.erase(index)

func _second_reading(now: int) -> Dictionary:
	var process := _stat_fields("/proc/self/stat")
	var main := _stat_fields("/proc/self/task/%d/stat" % OS.get_process_id())
	var reading := {
		"usec": now,
		"scenarioFrame": Scenario.frame,
		"processTicks": int(process[13]) + int(process[14]),
		"mainThreadTicks": int(main[13]) + int(main[14]),
	}
	reading.merge(_memory())
	if Engine.has_singleton("ReactNativeHost"):
		var stats: Dictionary = Engine.get_singleton("ReactNativeHost").get_service_stats()
		if stats.has("telemetry"):
			reading["telemetry"] = stats.telemetry
			reading["jsHeapAllocated"] = stats.js_heap.get("hermes_allocatedBytes", 0)
	return reading

func finish(result: Dictionary) -> void:
	var directory: String = Scenario.output_directory()
	DirAccess.make_dir_recursive_absolute(directory)
	var csv := FileAccess.open(directory.path_join("frames.csv"), FileAccess.WRITE)
	csv.store_string("\n".join(frames) + "\n")
	csv.close()
	result.merge({
		"arm": arm.kind,
		"seconds": seconds,
		"latencies": latencies,
		"latencyTimeouts": timeouts,
		"latencySamples": latencies.size() + timeouts,
		"startupMs": startup_ms,
		# The presented lane limits frames to max_fps, which sets its frame period.
		"refreshRate": Engine.max_fps if Engine.max_fps > 0 else DisplayServer.screen_get_refresh_rate(),
		"vsync": DisplayServer.window_get_vsync_mode(),
	})
	var json := FileAccess.open(directory.path_join("run.json"), FileAccess.WRITE)
	json.store_string(JSON.stringify(result, "  "))
	json.close()
	get_tree().quit(0)

# /proc files report a length of 0, so they are read line by line. The
# command name in field 2 can hold spaces, so fields count from its ")".
func _stat_fields(path: String) -> PackedStringArray:
	var file := FileAccess.open(path, FileAccess.READ)
	var line := file.get_line()
	var after_name := line.substr(line.rfind(")") + 2)
	var fields: PackedStringArray = [line.left(line.find(" ")), "comm"]
	fields.append_array(after_name.split(" "))
	return fields

func _memory() -> Dictionary:
	var file := FileAccess.open("/proc/self/status", FileAccess.READ)
	var memory := {}
	while not file.eof_reached():
		var line := file.get_line()
		for key in ["VmRSS", "VmHWM"]:
			if line.begins_with(key + ":"):
				memory[key] = int(line.split(":")[1].strip_edges().split(" ")[0]) * 1024
	return memory

func _uptime_seconds() -> float:
	return float(FileAccess.open("/proc/uptime", FileAccess.READ).get_line().split(" ")[0])
