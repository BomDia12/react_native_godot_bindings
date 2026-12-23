extends "res://smoke/support/smoke_case.gd"

var server := TCPServer.new()

func smoke_id() -> String:
	return "metro-silent"

# The root starts the runtime when it enters the tree, so the developer server
# settings have to be in place before that.
func _init() -> void:
	# Frame-based timeouts then outlast the wait for Metro.
	Engine.max_fps = 60
	server.listen(0, "127.0.0.1")
	ProjectSettings.set_setting("react_native/dev_server/enabled", true)
	ProjectSettings.set_setting("react_native/dev_server/host", "127.0.0.1")
	ProjectSettings.set_setting("react_native/dev_server/port", server.get_local_port())

func validate_smoke():
	return "" if server.is_connection_available() else "the runtime didn't ask Metro for its bundle"
