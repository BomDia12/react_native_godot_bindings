extends "res://arm.gd"

# The HUD the way a godot-react-ui game writes it: one ReactUiRoot, drawn by
# React components that read the world from JavaScript.
const THEME := preload("res://hud_theme.tres")
const HUD_SCRIPT := "res://react_ui/hud.ts"

var hud: Control
var tags := {}
var track_widths := {}

func _init() -> void:
	super._init()
	kind = "D"

func _ready() -> void:
	hud = Control.new()
	hud.name = "Hud"
	hud.theme = THEME
	hud.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	hud.mouse_filter = Control.MOUSE_FILTER_IGNORE
	hud.set_script(load(HUD_SCRIPT))
	add_child(hud)

# Untyped: ReactUiRoot's queries are called dynamically.
func _root():
	return hud.get_node_or_null("Root") if hud else null

# The root's tag for the element with this testID, cached once mounted.
func _tag(test_id: String) -> int:
	if tags.has(test_id):
		return tags[test_id]
	var root = _root()
	var tag: int = root.find_by_test_id(test_id) if root else -1
	if tag >= 0:
		tags[test_id] = tag
	return tag

func _rect(test_id: String) -> Variant:
	var tag := _tag(test_id)
	return JSON.parse_string(_root().get_node_rect(tag)) if tag >= 0 else null

func _track_width(index: int) -> float:
	if not track_widths.has(index):
		var track: Variant = _rect("health-track-%d" % index)
		if track == null or track.width <= 0:
			return 0.0
		track_widths[index] = track.width
	return track_widths[index]

func is_ready() -> bool:
	if not super.is_ready() or _root() == null:
		return false
	var test_ids := ["party-label", "inventory-list", "minimap"]
	for index in world.enemies.size():
		test_ids += ["health-track-%d" % index, "health-fill-%d" % index, "enemy-label-%d" % index]
	for index in 3:
		test_ids.append("slot-%d" % index)
	for item in world.inventory.items:
		test_ids.append("icon-%s" % item.id)
	return test_ids.all(func(test_id): return _tag(test_id) >= 0)

func display(_first_row: int) -> Dictionary:
	var snapshot: Dictionary = JSON.parse_string(_root().get_snapshot())
	var texts := {}
	for node in snapshot.nodes:
		texts[int(node.id)] = node.text
	var text := func(test_id: String) -> String: return texts.get(_tag(test_id), "")
	var shown := {}
	for index in world.enemies.size():
		shown["enemy-%d" % index] = text.call("enemy-label-%d" % index)
	shown["party"] = text.call("party-label")
	var scroll: Variant = JSON.parse_string(_root().get_scroll_state(_tag("inventory-list")))
	var row := Layout.first_visible_row(scroll.scrollTop) if scroll else 0
	shown["first-row"] = world.inventory.items[row].id if scroll else ""
	var quantities := {}
	for checked in Layout.checked_rows(row):
		var item_id: String = world.inventory.items[checked].id
		quantities[item_id] = text.call("quantity-%s" % item_id)
	shown["quantities"] = quantities
	shown["slots"] = [0, 1, 2].map(func(index): return text.call("slot-%d" % index))
	return shown

func displayed_fraction(index: int) -> float:
	var fill: Variant = _rect("health-fill-%d" % index)
	var track := _track_width(index)
	return fill.width / track if fill and track > 0 else -1.0

func fraction_tolerance(index: int) -> float:
	var track := _track_width(index)
	return 0.5 / track if track > 0 else 0.0
