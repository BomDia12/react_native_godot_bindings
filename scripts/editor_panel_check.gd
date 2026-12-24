@tool
extends Node

# Checks in an editor with a display that the React Native panel uses the Metro
# that is already running only when it serves this project.
# scripts/run_extension_editor_check.py starts a server that answers as Metro
# for each, and gives their ports.

const WAIT_MSEC := 20000

func find_class(node: Node, name: String) -> Node:
	if node.get_class() == name:
		return node
	for child in node.get_children(true):
		var found := find_class(child, name)
		if found != null:
			return found
	return null

func check_status(panel: Node, port: int, expected: String) -> bool:
	ProjectSettings.set_setting("react_native/dev_server/port", port)
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	while Time.get_ticks_msec() < deadline:
		for label: Label in panel.find_children("*", "Label", true, false):
			if label.text == expected % port:
				return true
		await get_tree().process_frame
	var shown := panel.find_children("*", "Label", true, false).map(func(label): return label.text)
	printerr("RN_SMOKE_FAILED: editor-panel: the panel shows %s instead of '%s'" % [shown, expected % port])
	return false

func _ready() -> void:
	var ports := OS.get_environment("EDITOR_PANEL_METRO_PORTS").split_floats(",")
	var panel := find_class(EditorInterface.get_base_control(), "RNEditorPanel")
	ProjectSettings.set_setting("react_native/dev_server/host", "127.0.0.1")
	ProjectSettings.set_setting("react_native/dev_server/enabled", true)
	if await check_status(panel, int(ports[0]), "Metro for another project is running on 127.0.0.1:%d; stop it, or change react_native/dev_server/port") \
			and await check_status(panel, int(ports[1]), "Using the Metro already running on 127.0.0.1:%d"):
		print("RN_SMOKE_OK: editor-panel")
	get_tree().quit(0)
