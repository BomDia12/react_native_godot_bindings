extends "res://smoke/support/smoke_case.gd"

# A case whose root runs from the Metro server the metro fixture starts.

const WAIT_SECONDS := 30

var metro: Dictionary

# The root starts the runtime when it enters the tree, so the developer server
# settings have to be in place before that.
func _init() -> void:
	# Frame-based timeouts then cover the Metro download and the Fast Refresh round trip.
	Engine.max_fps = 60
	metro = JSON.parse_string(FileAccess.get_file_as_string(OS.get_environment("GODOT_SMOKE_NETWORK_FIXTURE")))
	ProjectSettings.set_setting("react_native/dev_server/enabled", true)
	ProjectSettings.set_setting("react_native/dev_server/host", metro.host)
	ProjectSettings.set_setting("react_native/dev_server/port", int(metro.port))
	ProjectSettings.set_setting("react_native/dev_server/entry", metro.entry)

func wait_for(condition: Callable) -> bool:
	for i in WAIT_SECONDS * 60:
		if await condition.call():
			return true
		await get_tree().process_frame
	return await condition.call()
