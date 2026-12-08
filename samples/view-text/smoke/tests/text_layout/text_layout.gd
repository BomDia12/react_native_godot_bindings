extends "res://smoke/support/smoke_case.gd"

const LONG := "a sentence that is far too long for its box"
const ELLIPSIS := "…"
const NAMES := ["natural", "naturalRtl", "right", "leftRtl", "start", "startRtl", "end", "endRtl", "capitalize", "uppercase", "head", "middle", "tail", "fitted", "floored"]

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
	return ""
