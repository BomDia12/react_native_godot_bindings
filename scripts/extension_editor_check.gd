@tool
extends Node

# Checks the GDExtension's editor in an official Godot editor: JavaScript
# sources load as scripts that can't be attached, the dialogs that create
# scripts neither offer nor select the language, a debugger frame opens its
# source at its line, colored, and the root inspector's Project Settings button
# opens the Project Settings dialog.
# scripts/run_extension_editor_check.py copies it into a project and runs it
# through the editor_smoke addon.

const WAIT_FRAMES := 30 * 60
const RUN_ARGS := "editor/run/main_run_args"
const SOURCE := "res://gallery.entry.js"
const ROOT_SCENE := "res://smoke/tests/editor_tools/EditorRoot.tscn"
const THROWING_SCENE := "res://smoke/tests/editor_tools/ThrowingRoot.tscn"

func fail(message: String) -> void:
	printerr("RN_SMOKE_FAILED: extension-editor: %s" % message)
	get_tree().quit(1)

func wait_until(condition: Callable, what: String) -> bool:
	for i in WAIT_FRAMES:
		if condition.call():
			return true
		await get_tree().process_frame
	fail("timed out waiting for %s" % what)
	return false

func find_class(node: Node, name: String) -> Node:
	if node.get_class() == name:
		return node
	for child in node.get_children(true):
		var found := find_class(child, name)
		if found != null:
			return found
	return null

func find_button(node: Node, text: String) -> Button:
	if node is Button and node.text == text:
		return node
	for child in node.get_children(true):
		var found := find_button(child, text)
		if found != null:
			return found
	return null

func offers_javascript(dialog: Node) -> bool:
	for languages: OptionButton in dialog.find_children("*", "OptionButton", true, false):
		for i in languages.item_count:
			if languages.get_item_text(i) == "JavaScript" and (languages.selected == i or not languages.is_item_disabled(i)):
				return true
	return false

# Names the current script's highlighter as its Syntax Highlighter menu checks it.
func current_highlighter(script_editor: Node) -> String:
	for button in script_editor.find_children("*", "MenuButton", true, false):
		var popup: PopupMenu = button.get_popup()
		for i in popup.item_count:
			var highlighters := popup.get_item_submenu_node(i)
			if popup.get_item_text(i) == "Syntax Highlighter" and highlighters != null:
				highlighters.about_to_popup.emit()
				for j in highlighters.item_count:
					if highlighters.is_item_checked(j):
						return highlighters.get_item_text(j)
	return ""

func source_frame(tab: Node) -> TreeItem:
	var errors: Tree = find_class(tab, "Tree")
	for error in errors.get_root().get_children():
		for frame in error.get_children():
			if frame.get_text(0).contains("gallery.entry.js:"):
				return frame
	return null

func check_source_file() -> bool:
	var source: Script = load(SOURCE)
	if source == null or source.get_class() != "RNJavaScriptFile":
		fail("%s loaded as %s" % [SOURCE, source.get_class() if source else "nothing"])
		return false
	if source.can_instantiate() or not source.source_code.contains("AppRegistry"):
		fail("%s can be instantiated or lost its source" % SOURCE)
		return false
	var text := FileAccess.get_file_as_string(SOURCE)
	if ResourceSaver.save(source) != OK or FileAccess.get_file_as_string(SOURCE) != text or FileAccess.file_exists(SOURCE + ".uid"):
		fail("saving %s changed it or gave it a .uid file" % SOURCE)
		return false
	var dialogs := get_tree().root.find_children("*", "ScriptCreateDialog", true, false)
	if dialogs.is_empty():
		fail("the editor has no script dialogs")
		return false
	var settings := EditorInterface.get_editor_settings()
	var last_language = settings.get_project_metadata("script_setup", "last_selected_language", "")
	settings.set_project_metadata("script_setup", "last_selected_language", "JavaScript")
	var later := ScriptCreateDialog.new()
	EditorInterface.get_base_control().add_child(later)
	settings.set_project_metadata("script_setup", "last_selected_language", last_language)
	dialogs.push_back(later)
	var offering := dialogs.filter(offers_javascript)
	later.queue_free()
	if not offering.is_empty():
		fail("%d of %d script dialogs offer or select JavaScript" % [offering.size(), dialogs.size()])
		return false
	var node := Node.new()
	node.set_script(source)
	var attached: bool = node.get_script() != null and node.get_script_instance() != null
	node.free()
	if attached:
		fail("a node ran %s" % SOURCE)
		return false
	return true

func check_project_settings_button() -> bool:
	EditorInterface.open_scene_from_path(ROOT_SCENE)
	EditorInterface.edit_node(EditorInterface.get_edited_scene_root())
	var inspector := EditorInterface.get_inspector()
	if not await wait_until(func(): return find_button(inspector, "Project Settings…") != null, "the Project Settings button"):
		return false
	var dialog: Window = find_class(EditorInterface.get_base_control(), "ProjectSettingsEditor")
	if dialog == null or dialog.visible:
		fail("the Project Settings dialog is missing or already open")
		return false
	find_button(inspector, "Project Settings…").pressed.emit()
	if not dialog.visible:
		fail("the Project Settings button didn't open the Project Settings dialog")
		return false
	dialog.hide()
	EditorInterface.close_scene()
	return true

func check_open_source() -> bool:
	var run_args = ProjectSettings.get_setting(RUN_ARGS)
	ProjectSettings.set_setting(RUN_ARGS, "--headless --audio-driver Dummy")
	await ProjectSettings.settings_changed
	EditorInterface.play_custom_scene(THROWING_SCENE)
	var tab := find_class(EditorInterface.get_base_control(), "RNDebuggerTab")
	var reported := tab != null and await wait_until(func(): return source_frame(tab) != null, "the source-mapped error")
	EditorInterface.stop_playing_scene()
	ProjectSettings.set_setting(RUN_ARGS, run_args)
	if tab == null:
		fail("the React Native debugger tab is missing")
		return false
	if not reported:
		return false
	var frame := source_frame(tab)
	var location: Dictionary = frame.get_metadata(0)
	frame.select(0)
	frame.get_tree().item_activated.emit()
	var script_editor := EditorInterface.get_script_editor()
	var opened := script_editor.get_current_script()
	if opened == null or opened.resource_path != SOURCE:
		fail("activating %s opened %s" % [location, opened.resource_path if opened else "nothing"])
		return false
	var code: CodeEdit = script_editor.get_current_editor().get_base_editor()
	if code.get_caret_line() != int(location.line) - 1:
		fail("activating %s opened line %d" % [location, code.get_caret_line() + 1])
		return false
	var highlighter := current_highlighter(script_editor)
	if highlighter != "JavaScript":
		fail("%s opened with the %s highlighter" % [SOURCE, highlighter])
		return false
	# The first line starts with the import keyword.
	var keyword_color: Color = EditorInterface.get_editor_settings().get_setting("text_editor/theme/highlighting/keyword_color")
	var first_line := code.syntax_highlighter.get_line_syntax_highlighting(0)
	if not first_line.has(0) or first_line[0].color != keyword_color:
		fail("the JavaScript highlighter doesn't color '%s' with the keyword color" % code.get_line(0))
		return false
	return true

func _ready() -> void:
	var filesystem := EditorInterface.get_resource_filesystem()
	# The editor starts its first file scan after it initializes plugins.
	for i in 10:
		await get_tree().process_frame
	if not await wait_until(func(): return not filesystem.is_scanning(), "the first scan"):
		return
	if not check_source_file():
		return
	if not await check_project_settings_button():
		return
	if not await check_open_source():
		return
	print("RN_SMOKE_OK: extension-editor")
	get_tree().quit(0)
