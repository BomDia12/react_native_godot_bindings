extends Node

const WAIT_MSEC := 20000
const TEST_ID := "upstream-components"

var failed := false

@onready var root: ReactNativeRootView = $Root

func fail(message: String) -> bool:
	if not failed:
		failed = true
		printerr("RN_SMOKE_FAILED: %s: %s" % [TEST_ID, message])
		get_tree().quit(1)
	return false

func js(code: String) -> Variant:
	return await ReactNativeHost.evaluate(code)

func wait_until(condition: Callable, label: String) -> bool:
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	while Time.get_ticks_msec() < deadline:
		if await condition.call():
			return true
		await get_tree().process_frame
	return fail("timed out waiting for %s" % label)

func pause(seconds: float) -> void:
	await get_tree().create_timer(seconds).timeout

func node(native_id: String) -> Control:
	return root.get_native_node(native_id) as Control

func center(native_id: String) -> Vector2:
	return node(native_id).get_global_rect().get_center()

# Inside the headless window, which is smaller than the inputs and cuts clipped controls off.
func corner(native_id: String) -> Vector2:
	return node(native_id).global_position + Vector2(5, 5)

func mouse(at: Vector2, pressed: bool) -> void:
	var event := InputEventMouseButton.new()
	event.button_index = MOUSE_BUTTON_LEFT
	event.pressed = pressed
	event.position = at
	event.global_position = at
	if pressed:
		event.button_mask = MOUSE_BUTTON_MASK_LEFT
	get_viewport().push_input(event)

func drag(at: Vector2) -> void:
	var event := InputEventMouseMotion.new()
	event.position = at
	event.global_position = at
	event.button_mask = MOUSE_BUTTON_MASK_LEFT
	get_viewport().push_input(event)

func wheel_down(at: Vector2) -> void:
	for pressed in [true, false]:
		var event := InputEventMouseButton.new()
		event.button_index = MOUSE_BUTTON_WHEEL_DOWN
		event.pressed = pressed
		event.factor = 1.0
		event.position = at
		event.global_position = at
		get_viewport().push_input(event)

func events() -> Array:
	return await js("__godotUpstream.events")

func clear_events() -> void:
	await js("__godotUpstream.events.length = 0")

func has_event(name: String) -> bool:
	return (await events()).has(name)

func background_of(native_id: String) -> Color:
	var style := node(native_id).get_theme_stylebox("panel") as RNStyleBox
	return Color.TRANSPARENT if style == null else style.get_bg_color()

func show_case(name: String, native_id: String) -> bool:
	await js("__godotUpstream.showCase('%s')" % name)
	if not await wait_until(func(): return node(native_id) != null, "the %s case to mount" % name):
		return false
	await pause(0.2)
	return true

func _ready() -> void:
	_run.call_deferred()

func _run() -> void:
	if not await wait_until(func(): return node("opacity") != null, "the touchables to mount"):
		return
	await pause(0.2)
	for check in [check_opacity, check_disabled, check_highlight, check_without_feedback, check_virtualized_list, check_section_list, check_background, check_keyboard, check_text_input, check_text_input_editors, check_switch, check_scrolling, check_modal_focus]:
		if not await check.call():
			return
	print("RN_SMOKE_OK: %s" % TEST_ID)
	get_tree().quit(0)

func check_opacity() -> bool:
	var opacity := node("opacity")
	await clear_events()
	mouse(center("opacity"), true)
	if not await wait_until(func(): return is_equal_approx(opacity.modulate.a, 0.4), "TouchableOpacity to reach activeOpacity"):
		return false
	mouse(center("opacity"), false)
	await get_tree().process_frame
	await get_tree().process_frame
	if opacity.modulate.a > 0.5:
		return fail("TouchableOpacity faded back before delayPressOut: %f" % opacity.modulate.a)
	if not await wait_until(func(): return is_equal_approx(opacity.modulate.a, 1.0) and await has_event("opacity:pressOut"), "TouchableOpacity to fade back after delayPressOut"):
		return false
	var short_press: Array = await events()
	if short_press != ["opacity:pressIn", "opacity:press", "opacity:pressOut"]:
		return fail("a short TouchableOpacity press fired %s" % [short_press])

	await clear_events()
	mouse(center("opacity"), true)
	if not await wait_until(func(): return await has_event("opacity:longPress"), "onLongPress"):
		return false
	mouse(center("opacity"), false)
	if not await wait_until(func(): return await has_event("opacity:pressOut"), "the long press to end"):
		return false
	var long_press: Array = await events()
	if long_press != ["opacity:pressIn", "opacity:longPress", "opacity:pressOut"]:
		return fail("a long TouchableOpacity press fired %s" % [long_press])
	return true

func check_disabled() -> bool:
	await clear_events()
	mouse(center("opacity_disabled"), true)
	await pause(0.1)
	mouse(center("opacity_disabled"), false)
	mouse(center("opacity_disabled"), true)
	await pause(0.7)
	mouse(center("opacity_disabled"), false)
	await pause(0.5)
	var fired: Array = await events()
	if not fired.is_empty():
		return fail("a disabled TouchableOpacity fired %s" % [fired])
	if not is_equal_approx(node("opacity_disabled").modulate.a, 1.0):
		return fail("a disabled TouchableOpacity faded to %f" % node("opacity_disabled").modulate.a)
	return true

func check_highlight() -> bool:
	await clear_events()
	var child := node("highlight_child")
	mouse(center("highlight"), true)
	if not await wait_until(func(): return await has_event("highlight:show"), "onShowUnderlay"):
		return false
	if not await wait_until(func(): return background_of("highlight").is_equal_approx(Color.RED), "the underlay colour"):
		return false
	if not is_equal_approx(child.modulate.a, 0.5):
		return fail("the TouchableHighlight child's opacity is %f while pressed" % child.modulate.a)
	mouse(center("highlight"), false)
	if not await wait_until(func(): return await has_event("highlight:hide"), "onHideUnderlay"):
		return false
	if not await has_event("highlight:press"):
		return fail("TouchableHighlight fired %s" % [await events()])
	if not await wait_until(func(): return is_equal_approx(child.modulate.a, 1.0) and not background_of("highlight").is_equal_approx(Color.RED), "the underlay to hide"):
		return false
	return true

func press_without_feedback(at: Vector2, release_at: Vector2) -> Array:
	await clear_events()
	mouse(at, true)
	await pause(0.1)
	drag(release_at)
	await pause(0.1)
	mouse(release_at, false)
	await pause(0.2)
	return await events()

func check_without_feedback() -> bool:
	# TouchableWithoutFeedback renders no view: its nativeID and responder
	# handlers are cloned onto the child.
	var child := node("without_feedback")
	if child == null:
		return fail("the TouchableWithoutFeedback child did not receive its nativeID")
	var rect := child.get_global_rect()
	var inside := rect.get_center()
	var fired: Array = await press_without_feedback(inside, inside)
	if fired != ["without:pressIn", "without:press"]:
		return fail("a press on the TouchableWithoutFeedback child fired %s" % [fired])
	var in_slop := Vector2(rect.position.x - 10, inside.y)
	fired = await press_without_feedback(in_slop, in_slop)
	if fired != ["without:pressIn", "without:press"]:
		return fail("a press inside hitSlop fired %s" % [fired])
	var past_slop := Vector2(rect.position.x - 30, inside.y)
	fired = await press_without_feedback(past_slop, past_slop)
	if not fired.is_empty():
		return fail("a press outside hitSlop fired %s" % [fired])
	fired = await press_without_feedback(inside, Vector2(rect.end.x + 60, inside.y))
	if fired != ["without:pressIn", "without:press"]:
		return fail("a release inside pressRetentionOffset fired %s" % [fired])
	fired = await press_without_feedback(inside, Vector2(rect.end.x + 120, inside.y))
	if fired != ["without:pressIn"]:
		return fail("a release outside pressRetentionOffset fired %s" % [fired])
	return true

func check_virtualized_list() -> bool:
	if not await show_case("lists", "virtualized"):
		return false
	# The window grows past the first initialNumToRender cells, which upstream
	# keeps mounted for scrolling back to the top.
	if not await wait_until(func(): return await js("__godotUpstream.mounted.has(15)"), "the VirtualizedList window to fill"):
		return false
	var at := center("virtualized")
	var moved := "Math.max(...__godotUpstream.mounted) >= 200 && !__godotUpstream.mounted.has(15)"
	# The list grows only as it renders, and the wheel can't scroll past what
	# has rendered. At normal speed 400 turns must move the window; under
	# sanitizers, whose JavaScript thread renders slowly, the wheel turns until
	# it moves, within the scaled timeout.
	var scale := maxf(1.0, OS.get_environment("RN_SMOKE_TIMEOUT_SCALE").to_float())
	var deadline := Time.get_ticks_msec() + int(WAIT_MSEC * scale)
	var turns := 0
	while (turns < 400) if scale == 1.0 else (Time.get_ticks_msec() < deadline):
		turns += 1
		wheel_down(at)
		await get_tree().process_frame
		if await js(moved):
			break
	if not await js(moved):
		var bar := (node("virtualized") as ScrollContainer).get_v_scroll_bar()
		return fail("wheel scrolling did not move the VirtualizedList window after %d turns, scrolled to %d of %d: %s" % [turns, bar.value, bar.max_value - bar.page, await js("[...__godotUpstream.mounted]")])
	var most := int(await js("__godotUpstream.maxMounted"))
	if most >= 100:
		return fail("VirtualizedList mounted %d of 1000 cells at once" % most)
	return true

func check_section_list() -> bool:
	if not await wait_until(func(): return node("header_section_5") != null, "the last section to render"):
		return false
	var order := []
	for section in 6:
		order.append("header_section_%d" % section)
		for item in 3:
			order.append("item_%d" % (section * 10 + item))
	var previous := -INF
	for native_id in order:
		var y := node(native_id).get_global_rect().position.y
		if y <= previous:
			return fail("%s renders above the entry before it" % native_id)
		previous = y
	var list_top := node("sections").get_global_rect().position.y
	await js("__godotUpstream.scrollSections(3)")
	if not await wait_until(func(): return is_equal_approx(node("header_section_3").get_global_rect().position.y, list_top), "scrollToLocation to reach section 3"):
		return false
	return true

func check_background() -> bool:
	if not await show_case("background", "background_image"):
		return false
	var image := node("background_image")
	var child := node("background_child")
	if not image is TextureRect:
		return fail("ImageBackground's nativeID is on %s, not its Image" % image)
	if child.get_parent() != image.get_parent() or child.get_index() < image.get_index():
		return fail("ImageBackground's children do not render above its Image")
	if not is_equal_approx(image.modulate.a, 0.5):
		return fail("imageStyle opacity reached the Image as %f" % image.modulate.a)
	return true

func keyboard_layout() -> Array:
	return [node("kav_padding_child").size.y, node("kav_height").size.y, node("kav_position_child").get_global_rect().position.y]

func check_keyboard() -> bool:
	if not await show_case("keyboard", "kav_position_child"):
		return false
	var before := keyboard_layout()
	if before != [400.0, 400.0, 0.0]:
		return fail("KeyboardAvoidingView started at %s" % [before])
	# The keyboard covers the views' bottom 150 points.
	await js("__godotUpstream.showKeyboard(250)")
	if not await wait_until(func(): return keyboard_layout() == [250.0, 250.0, -150.0], "KeyboardAvoidingView to avoid the keyboard"):
		return false
	await js("__godotUpstream.hideKeyboard()")
	if not await wait_until(func(): return keyboard_layout() == before, "KeyboardAvoidingView to restore its layout"):
		return false
	return true

func press_action(action: StringName) -> void:
	for pressed in [true, false]:
		var event := InputEventAction.new()
		event.action = action
		event.pressed = pressed
		get_viewport().push_input(event)

func click(at: Vector2) -> void:
	mouse(at, true)
	mouse(at, false)

func type(text: String) -> void:
	for character in text:
		for pressed in [true, false]:
			var event := InputEventKey.new()
			event.unicode = character.unicode_at(0)
			event.pressed = pressed
			get_viewport().push_input(event)

func editor(native_id: String) -> Control:
	return node(native_id).get_child(0)

func editor_selection() -> Array:
	var line: LineEdit = editor("input")
	return [line.get_selection_from_column(), line.get_selection_to_column()] if line.has_selection() else []

func check_text_input() -> bool:
	if not await show_case("inputs", "input"):
		return false
	var line: LineEdit = editor("input")
	if node("input").is_processing():
		return fail("an idle TextInput runs every frame")
	# JavaScript counts the emoji as two UTF-16 units and Godot as one character.
	await js("__godotUpstream.selectInput(1, 3)")
	if not await wait_until(func(): return editor_selection() == [1, 2], "JavaScript's selection to reach the editor"):
		return false
	line.select(2, 3)
	if not await wait_until(func(): return await js("__godotUpstream.selection.start === 3 && __godotUpstream.selection.end === 4"), "the editor's selection to reach JavaScript"):
		return false
	line.grab_focus()
	line.edit()
	line.select_all()
	await clear_events()
	type("native")
	if not await wait_until(func(): return await has_event("native"), "the typed text"):
		return false
	await js("__godotUpstream.replaceInput(__godotUpstream.eventCount - 1, 'stale', 0, 0)")
	await pause(0.1)
	if line.text != "native":
		return fail("a replacement that hadn't seen the last edit set the input to %s" % line.text)
	await clear_events()
	await js("__godotUpstream.replaceInput(__godotUpstream.eventCount, 'accepted', 2, 4)")
	if not await wait_until(func(): return line.text == "accepted", "the replacement that acknowledged every edit"):
		return false
	await pause(0.1)
	var fired: Array = await events()
	if not fired.is_empty() or editor_selection() != [2, 4]:
		return fail("a replacement from JavaScript fired %s and left the selection at %s" % [fired, editor_selection()])
	return true

func update(change: String) -> void:
	await js("__godotUpstream.update(%s)" % change)

func check_text_input_editors() -> bool:
	for multiline in [false, true]:
		var kind := "TextEdit" if multiline else "LineEdit"
		editor("other_input").grab_focus()
		await update("{inputProps: {multiline: %s}}" % multiline)
		if not await wait_until(func(): return editor("input").is_class(kind), "a %s" % kind):
			return false
		if editor("input").text != "accepted" or not editor("other_input").has_focus():
			return fail("the %s took the focus or lost the text: %s" % [kind, editor("input").text])
		if multiline and editor("input").has_undo():
			return fail("the new editor can undo the text it was given")

		await update("{inputProps: {multiline: %s, pointerEvents: 'none'}}" % multiline)
		if not await wait_until(func(): return editor("input").mouse_filter == Control.MOUSE_FILTER_IGNORE, "pointerEvents none on the %s" % kind):
			return false
		click(corner("input"))
		if editor("input").has_focus() or not editor("input").editable:
			return fail("a click focused the %s with pointerEvents none, or it stopped being editable" % kind)

		await update("{inputProps: {multiline: %s, style: {width: 4, height: 4}}}" % multiline)
		if not await wait_until(func(): return node("input").size.x == 4 and editor("input").size == node("input").size, "a %s smaller than its minimum" % kind):
			return false
		await update("{inputProps: {multiline: %s}}" % multiline)
		if not await wait_until(func(): return editor("input").size == Vector2(200, 60), "the %s to grow back" % kind):
			return false
		click(corner("input"))
		if not editor("input").has_focus():
			return fail("a click did not focus the %s" % kind)
		if not await check_max_length(multiline) or not await check_key_press(multiline):
			return false
		await update("{inputProps: {multiline: %s}}" % multiline)
		await js("__godotUpstream.replaceInput(__godotUpstream.eventCount, 'accepted', 0, 0)")
		if not await wait_until(func(): return editor("input").text == "accepted", "the text before the next editor"):
			return false
	return true

# Text that doesn't fit in maxLength is refused, and the text around it stays.
func check_max_length(multiline: bool) -> bool:
	await update("{inputProps: {multiline: %s, maxLength: 5}}" % multiline)
	for edit in [["abcde", 2, 2, "x", "abcde"], ["abcd", 2, 2, "xy", "abxcd"], ["abcde", 1, 3, "xyz", "axyde"], ["aaaa", 2, 2, "ab", "aaaaa"], ["abc", 3, 3, "xyz", "abcxy"], ["a😀b", 1, 1, "xy", "ax😀b"]]:
		await js("__godotUpstream.replaceInput(__godotUpstream.eventCount, '%s', %d, %d)" % edit.slice(0, 3))
		# Godot counts the emoji as one character.
		if not await wait_until(func(): return editor("input").text == edit[0], "the text %s" % edit[0]):
			return false
		await clear_events()
		type(edit[3])
		await pause(0.1)
		if editor("input").text != edit[4]:
			return fail("typing %s at %d to %d of %s with maxLength 5 gave %s" % [edit[3], edit[1], edit[2], edit[0], editor("input").text])
		var fired: Array = await events()
		if edit[0] == edit[4] and not fired.is_empty() or edit[0] != edit[4] and fired.back() != edit[4]:
			return fail("typing %s into %s with maxLength 5 reported %s" % [edit[3], edit[0], fired])
	return true

func press_key(keycode: Key, unicode := 0, ctrl := false) -> void:
	for pressed in [true, false]:
		var event := InputEventKey.new()
		event.keycode = keycode
		event.unicode = unicode
		event.ctrl_pressed = ctrl
		event.pressed = pressed
		get_viewport().push_input(event)

# keyPress reports what edits the text, as on iOS and Android.
func check_key_press(multiline: bool) -> bool:
	await update("{inputProps: {multiline: %s}}" % multiline)
	await js("__godotUpstream.keys.length = 0")
	for key in [KEY_LEFT, KEY_HOME, KEY_SHIFT, KEY_CTRL, KEY_F5]:
		press_key(key)
	press_key(KEY_A, "a".unicode_at(0), true)
	press_key(KEY_Q, "q".unicode_at(0))
	press_key(KEY_BACKSPACE)
	press_key(KEY_TAB)
	await pause(0.1)
	var keys: Array = await js("__godotUpstream.keys")
	# Tab moves the focus from a LineEdit, and a TextEdit types it.
	var expected := ["q", "Backspace", "Tab"] if multiline else ["q", "Backspace"]
	if keys != expected:
		return fail("the %s reported the keys %s" % [editor("input").get_class(), keys])
	return true

func check_switch() -> bool:
	await clear_events()
	var toggle: CheckButton = node("switch")
	toggle.grab_focus()
	press_action(&"ui_accept")
	if not await wait_until(func(): return await has_event("switch:true") and not toggle.button_pressed, "the controlled Switch to report the click and keep its value"):
		return false
	await update("{switchValue: true}")
	if not await wait_until(func(): return toggle.button_pressed, "the Switch's new value"):
		return false
	await pause(0.1)
	var fired: Array = await events()
	if fired != ["switch:true"]:
		return fail("setting the Switch from JavaScript fired %s" % [fired])
	return true

func check_scrolling() -> bool:
	if not await show_case("scrolling", "scroll"):
		return false
	var scroll: ScrollContainer = node("scroll")
	scroll.scroll_vertical = 850
	if scroll.scroll_vertical != 850:
		return fail("a ScrollView with 1000 points of content scrolled to %d instead of 850" % scroll.scroll_vertical)
	scroll.scroll_vertical = 250
	await pause(0.1)
	var top := node("row_2").get_global_rect().position.y
	await update("{order: ['new_0', 'new_1', 'row_0', 'row_1', 'row_2', 'row_3', 'row_4']}")
	if not await wait_until(func(): return node("new_0") != null, "the rows above the visible one"):
		return false
	await pause(0.1)
	if scroll.scroll_vertical != 450 or not is_equal_approx(node("row_2").get_global_rect().position.y, top):
		return fail("rows added above moved the visible one to %s, scrolled to %d" % [node("row_2").get_global_rect().position.y, scroll.scroll_vertical])
	await update("{order: ['row_0']}")
	if not await wait_until(func(): return scroll.scroll_vertical == 0, "content that fits to scroll back to the top"):
		return false
	return true

func focused() -> String:
	var owner := get_viewport().gui_get_focus_owner()
	for native_id in ["background_input", "lower_input", "upper_input"]:
		var input := node(native_id)
		if owner != null and input != null and input.is_ancestor_of(owner):
			return native_id
	return str(owner)

func check_modal_focus() -> bool:
	if not await show_case("modals", "background_input"):
		return false
	editor("background_input").grab_focus()
	for modal in ["lower", "upper"]:
		await update("{%s: true}" % modal)
		if not await wait_until(func(): return node(modal + "_input") != null and node(modal + "_input").is_visible_in_tree(), "the %s Modal" % modal):
			return false
		if focused() in ["background_input", "lower_input"]:
			return fail("%s kept the focus under the %s Modal" % [focused(), modal])
		editor(modal + "_input").grab_focus()
	# Tab cycles inside the Modal, also through a view that clips its children.
	press_action(&"ui_focus_next")
	if not node("upper_clipped").has_focus():
		return fail("Tab did not reach the clipped view inside the Modal")
	# The Modal's backdrop is the last stop.
	press_action(&"ui_focus_next")
	press_action(&"ui_focus_next")
	if focused() != "upper_input":
		return fail("Tab from the end of the Modal went to %s" % focused())
	# Tab also reaches what the open Modal adds.
	await update("{late: true}")
	if not await wait_until(func(): return node("upper_late") != null, "the view added to the Modal"):
		return false
	press_action(&"ui_focus_next")
	if not node("upper_late").has_focus():
		return fail("Tab did not reach the view added to the open Modal")
	# nextFocusForward names the last view.
	if not await wait_until(func(): return not node("upper_late").focus_next.is_empty(), "nextFocusForward to resolve"):
		return false
	press_action(&"ui_focus_next")
	if not node("upper_last").has_focus():
		return fail("Tab did not follow nextFocusForward inside the Modal")
	press_action(&"ui_focus_prev")
	if not node("upper_skipped").has_focus():
		return fail("Shift+Tab did not go back one view inside the Modal")
	editor("upper_input").grab_focus()
	await update("{upper: false}")
	if not await wait_until(func(): return focused() == "lower_input", "the upper Modal to give the focus back to the lower one"):
		return false
	await update("{lower: false}")
	if not await wait_until(func(): return focused() == "background_input", "the last Modal to give the focus back to the view under it"):
		return false
	return true
