@tool
extends Node

# Checks the GDExtension's editor in an official Godot editor: JavaScript
# sources load as scripts that can't be attached, the dialogs that create
# scripts neither offer nor select the language, a debugger frame opens its
# source at its line, colored, the TypeScript compiler's errors are listed as
# problems, and the root inspector's Project Settings button opens the Project
# Settings dialog.
# scripts/run_extension_editor_check.py copies it into a project and runs it
# through the editor_smoke addon.

const WAIT_FRAMES := 30 * 60
const RUN_ARGS := "editor/run/main_run_args"
const SOURCE := "res://gallery.entry.js"
const ROOT_SCENE := "res://smoke/tests/editor_tools/EditorRoot.tscn"
const THROWING_SCENE := "res://smoke/tests/editor_tools/ThrowingRoot.tscn"
# scripts/run_extension_editor_check.py writes the file with this error.
const PROBLEM := "res://typed.ts:2:7  error TS2322: Type 'string' is not assignable to type 'number'."
const TOKEN_COLORS: Array[String] = ["symbol", "keyword", "control_flow_keyword", "base_type", "string", "comment", "number", "function", "member_variable"]
# Lines of one source, each with the columns where a color starts.
const COLORED_LINES := [
	["if (x) return new Map(a.b, f(), 'q', 1.5e-3); // done", {
		0: "control_flow_keyword", 3: "symbol", 4: "text", 5: "symbol", 7: "control_flow_keyword", 14: "keyword", 18: "base_type",
		21: "symbol", 22: "text", 23: "symbol", 24: "member_variable", 25: "symbol", 27: "function", 28: "symbol", 32: "string",
		35: "symbol", 37: "number", 43: "symbol", 46: "comment",
	}],
	["props.default.delete()", {0: "text", 5: "symbol", 6: "member_variable", 13: "symbol", 14: "function", 20: "symbol"}],
	["{...rest}", {0: "symbol", 4: "text", 8: "symbol"}],
	["x /* starts", {0: "text", 2: "comment"}],
	["still 'inside'", {0: "comment"}],
	["ends */ y", {0: "comment", 8: "text"}],
	["const s = `one", {0: "keyword", 6: "text", 8: "symbol", 10: "string"}],
	["two // \\`", {0: "string"}],
	["three\\``;", {0: "string", 8: "symbol"}],
	["'unclosed", {0: "string"}],
	["if", {0: "control_flow_keyword"}],
]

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

func theme_color(code: CodeEdit, token: String) -> Color:
	if token == "text":
		return code.get_theme_color("font_color")
	return EditorInterface.get_editor_settings().get_setting("text_editor/theme/highlighting/%s_color" % token)

func colors_line(code: CodeEdit, line: int, expected: Dictionary) -> bool:
	var highlighting := code.syntax_highlighter.get_line_syntax_highlighting(line)
	return highlighting.keys() == expected.keys() and expected.keys().all(func(column): return highlighting[column].color == theme_color(code, expected[column]))

# The source check_open_source() opened has the highlighter, so its text changes.
func check_highlighter() -> bool:
	var colors := TOKEN_COLORS.map(func(token): return EditorInterface.get_editor_settings().get_setting("text_editor/theme/highlighting/%s_color" % token))
	if range(colors.size()).any(func(i): return colors.find(colors[i]) != i):
		fail("the editor theme gives two token kinds the same color")
		return false
	var code: CodeEdit = EditorInterface.get_script_editor().get_current_editor().get_base_editor()
	var source := code.text
	code.text = "\n".join(COLORED_LINES.map(func(line): return line[0]))
	for i in COLORED_LINES.size():
		if not colors_line(code, i, COLORED_LINES[i][1]):
			fail("the JavaScript highlighter colored '%s' as %s" % [code.get_line(i), code.syntax_highlighter.get_line_syntax_highlighting(i)])
			return false
	# As with Godot's highlighters, drawing the line above first updates its state.
	code.set_line(3, "x")
	code.syntax_highlighter.get_line_syntax_highlighting(3)
	if not colors_line(code, 4, {0: "text", 6: "string"}):
		fail("without the comment above it, '%s' is colored %s" % [code.get_line(4), code.syntax_highlighter.get_line_syntax_highlighting(4)])
		return false
	code.text = source
	return true

func check_typescript_problems() -> bool:
	var panel := find_class(EditorInterface.get_base_control(), "RNEditorPanel")
	if panel == null:
		fail("the React Native panel is missing")
		return false
	var problems: ItemList = find_class(panel, "ItemList")
	if not await wait_until(func(): return problems.item_count > 0, "the TypeScript problem"):
		return false
	if problems.item_count != 1 or problems.get_item_text(0) != PROBLEM:
		fail("the panel lists %s" % [range(problems.item_count).map(problems.get_item_text)])
		return false
	problems.item_activated.emit(0)
	var opened := EditorInterface.get_script_editor().get_current_script()
	if opened == null or opened.resource_path != "res://typed.ts":
		fail("activating a problem opened %s" % [opened.resource_path if opened else "nothing"])
		return false
	return true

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
	if not code.get_line(code.get_caret_line()).contains("throw new Error('Editor smoke error')"):
		fail("the frame opened '%s' instead of the throw" % code.get_line(code.get_caret_line()))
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
	if not check_highlighter():
		return
	if not await check_typescript_problems():
		return
	print("RN_SMOKE_OK: extension-editor")
	get_tree().quit(0)
