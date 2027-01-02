extends Node

const WAIT_MSEC := 20000
const TEST_ID := "game-styling"
const FRAME := "res://smoke/tests/game_styling/frame.tres"
const ROUNDED := "{overflow: 'hidden', borderRadius: 20}"

class Reports extends Logger:
	var mutex := Mutex.new()
	var message: String
	var count := 0

	func _init(p_message: String) -> void:
		message = p_message

	func _log_error(_function: String, _file: String, _line: int, code: String, rationale: String, _editor_notify: bool, _error_type: int, _script_backtraces: Array[ScriptBacktrace]) -> void:
		if (code + rationale).contains(message):
			mutex.lock()
			count += 1
			mutex.unlock()

	func reported() -> int:
		mutex.lock()
		var result := count
		mutex.unlock()
		return result

var failed := false

@onready var root: ReactNativeRootView = $Root

func fail(message: String) -> void:
	if not failed:
		failed = true
		printerr("RN_SMOKE_FAILED: %s: %s" % [TEST_ID, message])
		get_tree().quit(1)

func js(code: String) -> Variant:
	return await ReactNativeHost.evaluate(code)

func wait_until(condition: Callable, label: String) -> bool:
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	while Time.get_ticks_msec() < deadline:
		if await condition.call():
			return true
		await get_tree().process_frame
	fail("timed out waiting for %s" % label)
	return false

var skew_reports := Reports.new("E_UNSUPPORTED_TRANSFORM")
var stylebox_reports := Reports.new("the theme has no StyleBox")

func _init() -> void:
	OS.add_logger(skew_reports)
	OS.add_logger(stylebox_reports)

func _exit_tree() -> void:
	OS.remove_logger(skew_reports)
	OS.remove_logger(stylebox_reports)

func _ready() -> void:
	_run.call_deferred()

func panel_of(native_id: String) -> StyleBox:
	return (root.get_native_node(native_id) as Control).get_theme_stylebox("panel")

func _run() -> void:
	if not await wait_until(func(): return root.get_native_node("shaded") != null and (await js("__godotStyling.layouts.title != null && __godotStyling.layouts.plain != null")), "the views to mount"):
		return

	var themed: Control = root.get_native_node("themed")
	if themed.theme_type_variation != &"FramedPanel" or (panel_of("themed") as StyleBoxFlat) == null or not (panel_of("themed") as StyleBoxFlat).bg_color.is_equal_approx(Color(0.2, 0.4, 0.6)):
		fail("the theme type variation's panel does not paint the view")
		return
	if not await wait_until(func(): return panel_of("framed") == load("res://smoke/tests/game_styling/frame.tres"), "the StyleBox to load"):
		return
	if (root.get_native_node("outlined") as Control).get_theme_stylebox("panel") is StyleBoxFlat == false:
		fail("a skinned view with an outline lost its skin")
		return
	var painters: Array[Node] = root.get_native_node("themed_filtered").find_children("*", "RNViewControl", true, false)
	if painters.is_empty() or not ((painters[0] as Control).get_theme_stylebox("panel") as StyleBoxFlat).bg_color.is_equal_approx(Color(0.2, 0.4, 0.6)):
		fail("a theme type does not reach the painter inside an effect host")
		return
	if (root.get_native_node("tooltip") as Control).get_tooltip(Vector2.ZERO) != "Restores 50 HP":
		fail("the tooltip prop did not reach the control")
		return
	if not root.get_native_node("tooltip").is_ancestor_of(root.get_native_node("tooltip_child")):
		fail("hovering a child can't find its parent's tooltip, because it was hoisted out")
		return
	if not (root.get_native_node("title").call("get_text_color") as Color).is_equal_approx(Color(1, 0.5, 0)):
		fail("the Text theme type's color did not apply: %s" % root.get_native_node("title").call("get_text_color"))
		return

	# A theme type fills in what the style leaves at React's defaults, and React's defaults stay without one.
	for expected in [["title", 40, Color(1, 0.5, 0)], ["explicit", 20, Color(0, 0, 1)], ["plain", 14, root.get_theme_color("default_color", "RichTextLabel")]]:
		var text: Control = root.get_native_node(expected[0])
		if text.get_font_size() != expected[1] or not text.get_text_color().is_equal_approx(expected[2]):
			fail("the %s Text has size %d and color %s, not %d and %s" % [expected[0], text.get_font_size(), text.get_text_color(), expected[1], expected[2]])
			return
	var title_height: float = await js("__godotStyling.layouts.title.height")
	var plain_height: float = await js("__godotStyling.layouts.plain.height")
	var sized_height: float = await js("__godotStyling.layouts.sized.height")
	if title_height < plain_height * 2.0:
		fail("the Text theme type's font size did not apply: %s against %s" % [title_height, plain_height])
		return
	if sized_height >= title_height / 2.0:
		fail("an explicit fontSize lost to the Text theme type: %s against %s" % [sized_height, title_height])
		return

	if not await wait_until(func(): return shader_material("shaded") != null, "the material stage"):
		return
	var shaded := shader_material("shaded")
	var other := shader_material("shaded_other")
	if shaded == other or shaded == load("res://smoke/tests/game_styling/tint.tres"):
		fail("views share one material instance")
		return
	if not is_equal_approx(shaded.get_shader_parameter("strength"), 0.25) or not (shaded.get_shader_parameter("tint") as Color).is_equal_approx(Color(1, 0, 0, 1)):
		fail("the shader parameters did not apply: %s %s" % [shaded.get_shader_parameter("strength"), shaded.get_shader_parameter("tint")])
		return
	if not is_equal_approx(other.get_shader_parameter("strength"), 0.75):
		fail("the second view's shader parameters did not apply")
		return
	await js("__godotStyling.setStrength(0.5)")
	if not await wait_until(func(): return is_equal_approx(shader_material("shaded").get_shader_parameter("strength"), 0.5), "the new shader parameter"):
		return
	# A view that only draws would be hoisted out of its parent, and out of the shader.
	var child: Node = root.get_native_node("shaded_child")
	var stage: Node = shaded_stage("shaded")
	if child == null or not stage.is_ancestor_of(child):
		fail("the shaded view's child is not inside the shader stage")
		return
	for check in [check_removed_styles, check_theme_styleboxes, check_kept_props, check_transforms, check_input_styles, check_clips, check_rounded_press]:
		if not await check.call():
			return

	print("RN_SMOKE_OK: %s" % TEST_ID)
	get_tree().quit(0)

func shaded_stage(native_id: String) -> SubViewportContainer:
	var pending: Array[Node] = [root.get_native_node(native_id)]
	while not pending.is_empty():
		var node: Node = pending.pop_back()
		if node is SubViewportContainer and node.material is ShaderMaterial and node.material.shader.resource_path.ends_with("tint.gdshader"):
			return node
		pending.append_array(node.get_children(true))
	return null

func shader_material(native_id: String) -> ShaderMaterial:
	var stage := shaded_stage(native_id)
	return stage.material if stage else null

# Renders two nested views with these JavaScript props, and waits for them to reach Godot.
func nest(condition: Callable, label: String, outer: String, inner := "{}") -> bool:
	await js("__godotStyling.setNested(%s, %s)" % [outer, inner])
	return await wait_until(condition, label)

func reject(message: String) -> bool:
	fail(message)
	return false

func check_removed_styles() -> bool:
	var outer: Control = root.get_native_node("outer")
	var paint := panel_of("outer")
	if not paint is RNStyleBox:
		return reject("a view without a skin is painted by %s" % paint)
	if not await nest(func(): return panel_of("outer") == load(FRAME), "the skin to replace the paint", "{godotStyleBox: '%s'}" % FRAME):
		return false
	for path in ["res://smoke/tests/../tests/game_styling/frame.tres", "res://smoke\\\\tests/game_styling/frame.tres", FRAME.trim_prefix("res://")]:
		if not await nest(func(): return panel_of("outer") == paint, "the skin at %s to be refused" % path, "{godotStyleBox: '%s'}" % path):
			return false
		if not await nest(func(): return panel_of("outer") == load(FRAME), "a skin's path with a '.' segment", "{godotStyleBox: 'res://./%s'}" % FRAME.trim_prefix("res://")):
			return false
	if not await nest(func(): return panel_of("outer") == paint, "the paint to come back without the skin", "{}"):
		return false
	if not (paint as RNStyleBox).get_bg_color().is_equal_approx(Color.BLUE):
		return reject("the paint lost its color under the skin: %s" % paint.get_bg_color())
	if not await nest(func(): return shaded_stage("outer") != null, "the material's stage", "{godotMaterial: 'res://smoke/tests/game_styling/tint.tres'}"):
		return false
	if not await nest(func(): return shaded_stage("outer") == null, "the stage to go with its material", "{}"):
		return false
	return true

func check_theme_styleboxes() -> bool:
	var paint := panel_of("outer")
	var original := root.theme
	var changed: Theme = original.duplicate()
	changed.set_stylebox("panel", "FramedPanel", StyleBoxFlat.new())
	if not await nest(func(): return panel_of("outer") == original.get_stylebox("panel", "FramedPanel"), "a StyleBox of the theme", "{godotStyleBox: 'FramedPanel/panel'}"):
		return false
	root.theme = changed
	if not await wait_until(func(): return panel_of("outer") == changed.get_stylebox("panel", "FramedPanel"), "the StyleBox of the new theme"):
		return false
	if stylebox_reports.reported() != 0:
		return reject("a StyleBox of the theme was reported missing")
	root.theme = null
	if not await wait_until(func(): return panel_of("outer") == paint and stylebox_reports.reported() == 1, "a theme without the StyleBox to be reported"):
		return false
	root.theme = original
	if not await nest(func(): return panel_of("outer") == paint and stylebox_reports.reported() == 2, "an unknown StyleBox to be reported", "{godotStyleBox: 'FramedPanel/missing'}"):
		return false
	# A Switch applies its theme with every new value.
	var toggle := root.get_native_node("toggle") as BaseButton
	for value: bool in [true, false]:
		await js("__godotStyling.setToggle({godotStyleBox: 'FramedPanel/missing', value: %s})" % value)
		if not await wait_until(func(): return toggle.button_pressed == value, "the Switch's value"):
			return false
	if stylebox_reports.reported() != 3:
		return reject("a Switch reported its unknown StyleBox %d times" % (stylebox_reports.reported() - 2))
	return await nest(func(): return true, "no skin", "{}")

# A commit applies only the props it changed, so it leaves what a game set over the others.
func check_kept_props() -> bool:
	var props := "{accessibilityLabel: '%s', tooltip: 'Party health', style: {opacity: %s}}"
	var outer: Control = root.get_native_node("outer")
	if not await nest(func(): return outer.accessibility_name == "Health", "the label", props % ["Health", 1]):
		return false
	outer.accessibility_name = "game"
	outer.tooltip_text = "game"
	if not await nest(func(): return is_equal_approx(outer.modulate.a, 0.5), "the opacity", props % ["Health", 0.5]):
		return false
	if outer.accessibility_name != "game" or outer.tooltip_text != "game":
		return reject("an opacity change rewrote the label to %s and the tooltip to %s" % [outer.accessibility_name, outer.tooltip_text])
	return await nest(func(): return outer.accessibility_name == "Mana", "the new label", props % ["Mana", 0.5])

func check_transforms() -> bool:
	var outer: Control = root.get_native_node("outer")
	if not await nest(func(): return outer.offset_transform_enabled, "the transform", "{style: {transform: [{translateX: 10}, {translateY: 20}, {scaleX: 2}, {scaleY: 3}]}}"):
		return false
	# React Native transforms around the view's center.
	var center := outer.get_global_transform() * (outer.size / 2)
	if outer.position != Vector2(200, 100) or not outer.offset_transform_scale.is_equal_approx(Vector2(2, 3)) or not center.is_equal_approx(Vector2(230, 140)):
		return reject("a transformed view is at %s with scale %s and center %s" % [outer.position, outer.offset_transform_scale, center])
	for angle in [10, 20]:
		if not await nest(func(): return await js("__godotStyling.skewed === %d" % angle), "a skew", "{style: {transform: [{skewX: '%ddeg'}]}, ref: () => { __godotStyling.skewed = %d; }}" % [angle, angle]):
			return false
	if not await nest(func(): return not outer.offset_transform_enabled, "the transform to go", "{}"):
		return false
	if skew_reports.reported() != 1:
		return reject("two skews on one view reported %d warnings" % skew_reports.reported())
	return true

func check_input_styles() -> bool:
	var inner: Control = root.get_native_node("inner")
	if not await nest(func(): return inner.get_mouse_filter_with_override() == Control.MOUSE_FILTER_IGNORE, "pointerEvents none to reach the children", "{pointerEvents: 'none'}"):
		return false
	if not await nest(func(): return inner.get_mouse_filter_with_override() == Control.MOUSE_FILTER_PASS, "the children to take input again", "{}"):
		return false
	for shape in [["pointer", Control.CURSOR_POINTING_HAND], ["ns-resize", Control.CURSOR_VSIZE]]:
		if not await nest(func(): return inner.mouse_default_cursor_shape == shape[1], "a child to inherit the %s cursor" % shape[0], "{style: {cursor: '%s'}}" % shape[0]):
			return false
	return await nest(func(): return inner.mouse_default_cursor_shape == Control.CURSOR_IBEAM, "a child's own cursor", "{style: {cursor: 'pointer'}}", "{style: {cursor: 'text'}}")

func check_clips() -> bool:
	var outer: Control = root.get_native_node("outer")
	var inner: Control = root.get_native_node("inner")
	var game_node := ColorRect.new()
	game_node.material = ShaderMaterial.new()
	game_node.use_parent_material = true
	inner.add_child(game_node)
	if not await nest(func(): return outer.material != null and inner.use_parent_material, "a rounded clip", "{style: %s}" % ROUNDED):
		return false
	if not await nest(func(): return inner.material != null and not inner.use_parent_material, "a rounded clip inside another to have its own material", "{style: %s}" % ROUNDED, "{style: %s}" % ROUNDED):
		return false
	if not await nest(func(): return inner.material == null and inner.use_parent_material, "the inner view to use the outer clip again", "{style: %s}" % ROUNDED):
		return false
	if not await nest(func(): return outer.clip_contents and outer.material == null and not inner.use_parent_material, "a square clip", "{style: {overflow: 'hidden'}}"):
		return false
	if not game_node.use_parent_material or game_node.material == null:
		return reject("removing a rounded clip changed the material of a game node inside it")
	# The view's own clip would cut its border, so a host inside it clips the children.
	if not await nest(func(): return inner.get_parent() != outer, "a clip inside the border", "{style: {overflow: 'hidden', borderRadius: 20, borderWidth: 2}}"):
		return false
	if inner.get_parent().get_parent() != outer or inner.get_parent().material == null or outer.material != null or outer.clip_contents or not inner.use_parent_material:
		return reject("a rounded view with a border clips itself instead of its children")
	if not await nest(func(): return inner.get_parent() == outer, "the clip to go", "{}"):
		return false
	if outer.clip_contents or outer.material != null or inner.use_parent_material:
		return reject("a view kept its clip after overflow became visible")
	game_node.free()
	return true

func press(at: Vector2) -> void:
	for pressed in [true, false]:
		var event := InputEventMouseButton.new()
		event.button_index = MOUSE_BUTTON_LEFT
		event.pressed = pressed
		event.position = at
		event.global_position = at
		get_viewport().push_input(event)

func check_rounded_press() -> bool:
	var outer: Control = root.get_native_node("outer")
	if not await nest(func(): return outer.material != null, "a rounded clip", "{style: %s}" % ROUNDED):
		return false
	# The clip cuts the child out of the corner, and the view itself still takes the press.
	press(outer.get_global_transform() * Vector2(1, 1))
	press(outer.get_global_transform() * (outer.size / 2))
	if not await wait_until(func(): return (await js("__godotStyling.presses.length")) >= 2, "the presses"):
		return false
	var presses: Array = await js("__godotStyling.presses")
	if presses != ["outer", "inner"]:
		return reject("a press on the corner and one on the center reached %s" % [presses])
	return true
