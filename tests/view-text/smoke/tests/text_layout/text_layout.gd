extends "res://smoke/support/smoke_case.gd"

const LONG := "a sentence that is far too long for its box"
const ELLIPSIS := "…"
const NAMES := ["natural", "naturalRtl", "right", "leftRtl", "start", "startRtl", "end", "endRtl", "capitalize", "uppercase", "head", "middle", "tail", "fitted", "floored", "inline", "wrappedView", "tailViews", "twoLines", "headViews", "middleViews", "clipViews", "wrapped", "padded", "broken", "centered", "mixedHeights", "spans"]

var lines: Dictionary

func smoke_id() -> String:
	return "text-layout"

func ready_to_validate():
	var recorded = await js("__godotTextLayout")
	return recorded is Dictionary and NAMES.all(func(name): return recorded.has(name))

func line(name: String) -> Dictionary:
	return lines[name][0] if lines[name].size() == 1 else {}

func line_end(name: String) -> float:
	return line(name).get("x", -1.0) + line(name).get("width", 0.0)

func truncated(name: String) -> bool:
	return line(name).get("width", INF) <= 120.0 and line(name).get("text", "").length() < (LONG + ELLIPSIS).length()

func validate_smoke():
	lines = await js("__godotTextLayout")
	for name in ["natural", "start", "endRtl"]:
		if not is_zero_approx(line(name).get("x", -1.0)):
			return "the %s line started at %s, not at the left edge" % [name, line(name)]
	for name in ["naturalRtl", "right", "leftRtl", "startRtl", "end"]:
		if not is_equal_approx(line_end(name), 300.0):
			return "the %s line ended at %s, not at the right edge" % [name, line_end(name)]
	if line("capitalize").get("text") != "Hello Big World":
		return "capitalize shaped %s" % line("capitalize")
	if line("uppercase").get("text", "").length() != "straße".length() or line("uppercase").get("text") == "straße":
		return "uppercase changed the character count or did nothing: %s" % line("uppercase")

	var head: String = line("head").get("text", "")
	var middle: String = line("middle").get("text", "")
	if not head.begins_with(ELLIPSIS) or not LONG.ends_with(head.trim_prefix(ELLIPSIS)) or not truncated("head"):
		return "a head ellipsis shaped %s" % line("head")
	var halves := middle.split(ELLIPSIS)
	if halves.size() != 2 or halves[0].is_empty() or halves[1].is_empty() or not LONG.begins_with(halves[0]) or not LONG.ends_with(halves[1]) or not truncated("middle"):
		return "a middle ellipsis shaped %s" % line("middle")
	if line("tail").get("width", INF) > 120.0 or not LONG.begins_with(line("tail").get("text", "-")):
		return "a tail ellipsis did not keep the start within the width: %s" % line("tail")

	var fitted: int = get_native_node("fitted").get_font_size()
	if fitted <= 0 or fitted >= 16 or line("fitted").get("text") != LONG or line("fitted").get("width", INF) > 120.0:
		return "adjustsFontSizeToFit did not fit the whole text at a smaller size: %d %s" % [fitted, line("fitted")]
	var floored: int = get_native_node("floored").get_font_size()
	if floored != 14 or line("floored").get("text") == LONG:
		return "minimumFontScale 0.9 did not stop at 14 and truncate: %d %s" % [floored, line("floored")]
	for validate in [check_lines, check_presses, validate_inline_views]:
		var failure: String = await validate.call()
		if not failure.is_empty():
			return failure
	return ""

func check_lines() -> String:
	for case in [["wrapped", 120.0], ["padded", 80.0]]:
		var texts: Array = lines[case[0]].map(func(entry): return entry.text)
		if texts.size() < 2 or " ".join(texts) != LONG or lines[case[0]].any(func(entry): return entry.width > case[1]):
			return "%s text did not wrap its words to %s: %s" % [case[0], case[1], lines[case[0]]]
	var padded_height: float = lines.padded.reduce(func(sum, entry): return sum + entry.height, 40.0)
	if not is_equal_approx(get_native_node("padded").size.y, padded_height):
		return "padded text is %s tall, not %s" % [get_native_node("padded").size.y, padded_height]
	# A trailing newline starts an empty last line, as tall as the others.
	var broken: Array = lines.broken
	if broken.map(func(entry): return entry.text.strip_edges()) != ["one", "two", ""] or not is_equal_approx(broken[2].height, broken[0].height):
		return "mandatory breaks shaped %s" % [broken]
	if not is_equal_approx(line("centered").get("x", 0.0) + line("centered").get("width", 0.0) / 2, 100.0):
		return "a line in a box wider than it isn't centered: %s" % line("centered")
	# The tallest span sets the line, and the extra height goes above and below the glyphs alike.
	var natural := line("natural")
	var mixed := line("mixedHeights")
	if not is_equal_approx(mixed.get("height", 0.0), 44.0) or not is_equal_approx(mixed.ascender, natural.ascender + (44.0 - natural.height) / 2):
		return "a line with spans 30 and 44 tall shaped %s, and one with neither %s" % [mixed, natural]
	return ""

func rect_of(name: String) -> Rect2:
	var control := get_native_node(name) as Control
	return Rect2(control.position, control.size)

func shown(names: Array) -> Array:
	return names.filter(func(name): return get_native_node(name).visible)

func baseline(measured: Dictionary) -> float:
	return measured.y + measured.ascender

func click(position: Vector2) -> void:
	for pressed in [true, false]:
		var event := InputEventMouseButton.new()
		event.button_index = MOUSE_BUTTON_LEFT
		event.pressed = pressed
		event.position = position
		event.global_position = position
		get_viewport().push_input(event)
		await next_frame()

func validate_inline_views() -> String:
	var inline: Dictionary = lines.inline[0]
	var chip := rect_of("chip")
	var nested := rect_of("nested")
	# React Native rounds the 20×30 view up to the next pixel.
	if not is_equal_approx(chip.end.y, baseline(inline)) or chip.size != Vector2(21, 31) or inline.height < 30:
		return "a view of %s does not sit on the baseline of %s" % [chip, inline]
	if chip.position.x < 20 or nested.position.x < chip.end.x + 10 or absf(nested.end.x - inline.width) > 1:
		return "views at %s and %s do not follow the words around them in %s" % [chip, nested, inline]
	if lines.wrappedView.size() != 3 or not is_zero_approx(rect_of("wrappedView").position.x) or not is_equal_approx(rect_of("wrappedView").end.y, baseline(lines.wrappedView[2])):
		return "a view that does not fit its line went to %s in %s" % [rect_of("wrappedView"), lines.wrappedView]
	if not is_equal_approx(rect_of("aligned").end.x, 300):
		return "a view in right-aligned text went to %s" % rect_of("aligned")
	if not is_equal_approx(rect_of("justified").end.x, 120):
		return "a view that ends a justified line went to %s" % rect_of("justified")
	if rect_of("rtlFirst").position.x <= rect_of("rtlLast").end.x:
		return "right-to-left text put its first view at %s and its last at %s" % [rect_of("rtlFirst"), rect_of("rtlLast")]

	var kept := shown(["tailKept", "tailHidden", "twoLinesHidden", "headHidden", "headKept", "middleFirst", "middleHidden", "middleLast", "clipKept"])
	if kept != ["tailKept", "headKept", "middleFirst", "middleLast", "clipKept"]:
		return "truncated text shows the views %s" % [kept]
	if not line("tailViews").text.ends_with(ELLIPSIS) or line("tailViews").width > 120 or lines.twoLines.size() != 2 or not lines.twoLines[1].text.ends_with(ELLIPSIS):
		return "tail ellipses with views shaped %s and %s" % [lines.tailViews, lines.twoLines]
	if not line("headViews").text.begins_with(ELLIPSIS) or rect_of("headKept").end.x > 120 or not line("middleViews").text.contains(ELLIPSIS) or rect_of("middleLast").end.x > 120:
		return "head and middle ellipses with views shaped %s and %s" % [lines.headViews, lines.middleViews]
	if line("clipViews").text.contains(ELLIPSIS):
		return "clipped text with a view shaped %s" % lines.clipViews

	if get_native_node("nul").get_text() != "before\ufffdafter":
		return "text with a NUL character reads '%s'" % get_native_node("nul").get_text()
	if get_native_node("inline").get_text() != "before  link ":
		return "the text around views reads '%s'" % get_native_node("inline").get_text()
	var origin: Vector2 = get_native_node("inline").get_global_rect().position
	await click(origin + Vector2(chip.end.x + 12, baseline(inline) - 4))
	var failure := await wait_until(func(): return await js("__godotTextLayout.linkPresses") == 1, "a press on the span after a view")
	if not failure.is_empty():
		return failure
	await click(origin + chip.get_center())
	failure = await wait_until(func(): return rect_of("chip").size.x == 61, "a pressed view to grow")
	if not failure.is_empty():
		return failure
	if not is_equal_approx(rect_of("nested").position.x, nested.position.x + 40) or not is_equal_approx(get_native_node("inline").size.x, ceilf(inline.width) + 40):
		return "the text around a view that grew by 40 went from %s to %s" % [nested, rect_of("nested")]
	return check_copy()

func check_copy() -> String:
	if not DisplayServer.has_feature(DisplayServer.FEATURE_CLIPBOARD):
		return ""
	get_native_node("copied").grab_focus()
	for action in ["ui_text_select_all", "ui_copy"]:
		var event := InputEventAction.new()
		event.action = action
		event.pressed = true
		get_viewport().push_input(event)
	if DisplayServer.clipboard_get() != "copied  text":
		return "text with views copied as '%s'" % DisplayServer.clipboard_get()
	return ""

func check_presses() -> String:
	for lead in ["first ", "a much longer first part, "]:
		await js("__godotSetTextLead('%s'); __godotTextPresses.length = 0" % lead)
		var failure := await wait_until(func(): return (await js("__godotTextLayout.spans[0].text")) == lead + "second", "the text to change")
		if not failure.is_empty():
			return failure
		for i in 3:
			await next_frame()
		var spans := get_native_node("spans").get_global_rect() as Rect2
		await click(spans.position + Vector2(1, 5))
		await click(spans.position + Vector2(spans.size.x - 2, 5))
		failure = await wait_until(func(): return (await js("__godotTextPresses.length")) >= 2, "the presses on the text")
		var presses = await js("__godotTextPresses")
		if presses != ["outer", "inner"]:
			return "presses on the ends of '%ssecond' reached %s" % [lead, presses]
	return ""
