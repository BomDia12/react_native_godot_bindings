extends Node

# Checks that the probe measures main-thread work: each phase adds a known busy
# loop to every frame, which the measured frame time must show.
const PHASE_FRAMES := 300
const LOOPS_MS := [0.0, 2.0, 5.0, 10.0, 20.0]

var frame := 0
var phase_times: Array = []
var last_post_draw := 0

func _ready() -> void:
	RenderingServer.frame_post_draw.connect(_post_draw)
	for loop in LOOPS_MS:
		phase_times.append(PackedInt64Array())

func _process(_delta: float) -> void:
	var phase := mini(frame / PHASE_FRAMES, LOOPS_MS.size() - 1)
	var end := Time.get_ticks_usec() + int(LOOPS_MS[phase] * 1000)
	while Time.get_ticks_usec() < end:
		pass

func _post_draw() -> void:
	var now := Time.get_ticks_usec()
	if last_post_draw > 0 and frame < PHASE_FRAMES * LOOPS_MS.size():
		phase_times[frame / PHASE_FRAMES].append(now - last_post_draw)
	last_post_draw = now
	frame += 1
	if frame == PHASE_FRAMES * LOOPS_MS.size() + 1:
		var result := {"loopsMs": LOOPS_MS, "frameUsec": phase_times.map(func(times): return Array(times))}
		var directory: String = Scenario.output_directory()
		DirAccess.make_dir_recursive_absolute(directory)
		var file := FileAccess.open(directory.path_join("probe_check.json"), FileAccess.WRITE)
		file.store_string(JSON.stringify(result))
		file.close()
		get_tree().quit(0)
