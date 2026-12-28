extends Node

const WAIT_MSEC := 20000
const TEST_ID := "text-input"

var failed := false

@onready var root: ReactNativeRootView = $Root

func fail(message: String) -> void:
	if not failed:
		failed = true
		printerr("RN_SMOKE_FAILED: %s: %s" % [TEST_ID, message])
		get_tree().quit(1)

func js(code: String) -> Variant:
	return await ReactNativeHost.evaluate(code)

func wait_until(condition: Callable, label: Callable) -> bool:
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	while Time.get_ticks_msec() < deadline:
		if await condition.call():
			return true
		await get_tree().process_frame
	fail("timed out waiting for %s" % label.call())
	return false

func editor(native_id: String) -> Control:
	var input: Control = root.get_native_node(native_id)
	return input.get_child(0) if input else null

# The height at which a TextEdit shows every line without scrolling.
func fit_height(edit: TextEdit) -> float:
	return edit.get_total_visible_line_count() * edit.get_line_height() + edit.get_theme_stylebox("normal").get_minimum_size().y

func fits(native_id: String, lines: int) -> bool:
	var edit: TextEdit = editor(native_id)
	return await wait_until(
		func(): return edit.get_total_visible_line_count() == lines and is_equal_approx(edit.size.y, fit_height(edit)) and not edit.get_v_scroll_bar().visible,
		func(): return "%s to be %d lines high: %.1f for %d lines, which take %.1f" % [native_id, lines, edit.size.y, edit.get_total_visible_line_count(), fit_height(edit)])

func type(edit: TextEdit, text: String) -> void:
	edit.grab_focus()
	edit.insert_text_at_caret(text)

func _ready() -> void:
	_run.call_deferred()

func _run() -> void:
	if not await wait_until(func(): return editor("phoneNotes") != null and editor("notes") != null, func(): return "the inputs"):
		return
	if not await check_heights() or not await check_phone_props():
		return
	print("RN_SMOKE_OK: %s" % TEST_ID)
	get_tree().quit(0)

func check_heights() -> bool:
	var notes: TextEdit = editor("notes")
	if not await fits("notes", 1):
		return false
	type(notes, "first\nsecond\n")
	if not await fits("notes", 3):
		return false
	type(notes, "a line long enough to wrap in its two hundred pixels")
	var wrapped := notes.get_total_visible_line_count()
	if wrapped < 4:
		fail("the long line did not wrap: %d lines" % wrapped)
		return false
	if not await fits("notes", wrapped):
		return false
	var heights: Array = []
	if not await wait_until(func():
		heights = await js("__textInput.contentHeights")
		return not heights.is_empty() and is_equal_approx(heights.back(), fit_height(notes)),
		func(): return "onContentSizeChange to report %.1f, not %s" % [fit_height(notes), heights]):
		return false
	notes.select_all()
	notes.delete_selection()
	if not await fits("notes", 1):
		return false

	if not await fits("controlled", 1):
		return false
	type(editor("controlled"), "one\ntwo")
	if not await fits("controlled", 2):
		return false
	await js("__textInput.setValue('one\\ntwo\\nthree')")
	if not await fits("controlled", 3):
		return false
	await js("__textInput.setValue('')")
	if not await fits("controlled", 1):
		return false

	var hint: TextEdit = editor("hint")
	var hint_height := 3 * hint.get_line_height() + hint.get_theme_stylebox("normal").get_minimum_size().y
	if not is_equal_approx(hint.size.y, hint_height):
		fail("an empty input is not as high as its placeholder: %.1f, not %.1f" % [hint.size.y, hint_height])
		return false

	if not await fits("styled", (editor("styled") as TextEdit).get_total_visible_line_count()):
		return false

	var fitted: LineEdit = editor("fitted")
	fitted.grab_focus()
	fitted.insert_text_at_caret("wide text")
	fitted.text_changed.emit(fitted.text)
	var font := fitted.get_theme_font("font")
	var width := ceilf(font.get_string_size(fitted.text, HORIZONTAL_ALIGNMENT_LEFT, -1, fitted.get_theme_font_size("font_size")).x) + fitted.get_theme_stylebox("normal").get_minimum_size().x
	return await wait_until(func(): return is_equal_approx(fitted.size.x, width), func(): return "a line without a width to fit its text: %.1f, not %.1f" % [fitted.size.x, width])

func set_phone(props: String) -> void:
	await js("__textInput.setPhone(%s)" % props)

func check_phone_props() -> bool:
	var line: LineEdit = editor("phone")
	var notes: TextEdit = editor("phoneNotes")
	var types := {
		"{keyboardType: 'number-pad'}": LineEdit.KEYBOARD_TYPE_NUMBER,
		"{keyboardType: 'decimal-pad'}": LineEdit.KEYBOARD_TYPE_NUMBER_DECIMAL,
		"{keyboardType: 'phone-pad'}": LineEdit.KEYBOARD_TYPE_PHONE,
		"{keyboardType: 'email-address'}": LineEdit.KEYBOARD_TYPE_EMAIL_ADDRESS,
		"{inputMode: 'url'}": LineEdit.KEYBOARD_TYPE_URL,
		"{secureTextEntry: true}": LineEdit.KEYBOARD_TYPE_PASSWORD,
		"{secureTextEntry: true, keyboardType: 'number-pad'}": LineEdit.KEYBOARD_TYPE_NUMBER,
		"{}": LineEdit.KEYBOARD_TYPE_DEFAULT,
	}
	for props: String in types:
		await set_phone(props)
		if not await wait_until(func(): return line.virtual_keyboard_type == types[props], func(): return "%s to choose keyboard %d, not %d" % [props, types[props], line.virtual_keyboard_type]):
			return false

	for edit: Control in [line, notes]:
		edit.release_focus()
		await set_phone("{showSoftInputOnFocus: false, caretHidden: true, contextMenuHidden: true}")
		if not await wait_until(func(): return not edit.virtual_keyboard_enabled and not edit.context_menu_enabled and edit.get_theme_color("caret_color").a == 0, func(): return "the props to reach %s" % edit.get_class()):
			return false
		await set_phone("{selectTextOnFocus: true}")
		if not await wait_until(func(): return edit.virtual_keyboard_enabled and edit.context_menu_enabled and edit.get_theme_color("caret_color").a > 0, func(): return "the props to leave %s" % edit.get_class()):
			return false
		edit.grab_focus()
		if not await wait_until(func(): return edit.get_selected_text() == "1234", func(): return "focus to select the text of %s" % edit.get_class()):
			return false
	return true
