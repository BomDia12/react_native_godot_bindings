extends Node

# Stands in for samples/hud-comparison/frame_probe.gd, which reads /proc. The page times the frames.
var arm: Node
var mounted := false

func _ready() -> void:
	RenderingServer.frame_post_draw.connect(_post_draw)

func start(p_arm: Node) -> void:
	arm = p_arm

func damage_injected(_index: int, _target_fraction: float) -> void:
	pass

func _post_draw() -> void:
	var scene := get_tree().current_scene
	if mounted or scene == null or not scene.has_method("is_ready") or not scene.is_ready():
		return
	mounted = true
	JavaScriptBridge.eval("webMeasurement.mounted()")

func finish(result: Dictionary) -> void:
	var telemetry := {}
	if Engine.has_singleton("ReactNativeHost"):
		telemetry = Engine.get_singleton("ReactNativeHost").get_service_stats()
	var matched: Array = result.checkpoints.map(func(checkpoint): return checkpoint.matched)
	print("WEB_MEASURED: ", JSON.stringify({"stateHash": result.stateHash, "frames": result.frames, "matched": matched, "stats": telemetry}))
	JavaScriptBridge.eval("webMeasurement.finish()")
