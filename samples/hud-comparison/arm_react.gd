extends "res://arm.gd"

# The HUD the way a React Native game writes it: five roots fed by scene
# bindings to the world.
const Bindings = preload("res://game/bindings.gd")
const Schema = preload("res://game/schemas.gd")
const THEME := preload("res://hud_theme.tres")

var enemy_roots: Array[ReactNativeRootView] = []
var inventory_root: ReactNativeRootView
var hud_root: ReactNativeRootView
var found := {}

func _init() -> void:
	super._init()
	kind = "C"

func _ready() -> void:
	ReactNativeHost.register_viewport("minimap", world.minimap)
	for index in world.enemies.size():
		var root := _add_root("ComparisonEnemy", Layout.enemy_panel(index))
		_attach(root, world.enemies[index], Bindings.enemy())
		enemy_roots.append(root)
	inventory_root = _add_root("ComparisonInventory", Layout.INVENTORY)
	world.inventory.changed.connect(world.inventory_changed.emit)
	_attach(inventory_root, world, _inventory_binding())
	hud_root = _add_root("ComparisonHud", Layout.HUD)
	_attach(hud_root, world, _hud_binding())

# Release exports strip assert(), so the attach can't happen inside one.
func _attach(root: ReactNativeRootView, target: Object, binding: RNSceneBinding) -> void:
	var error := root.attach_scene_binding(target, binding)
	if not error.is_empty():
		push_error("The %s binding failed: %s" % [root.application_key, error])

func _add_root(application_key: String, rect: Rect2) -> ReactNativeRootView:
	var root := ReactNativeRootView.new()
	root.application_key = application_key
	root.theme = THEME
	root.position = rect.position
	root.size = rect.size
	add_child(root)
	return root

func _hud_binding() -> RNSceneBinding:
	var state := Schema.record({"party": Schema.record({"health": Schema.value("integer"), "maximum": Schema.value("integer")}),
		"slots": Schema.array(Schema.value("string")), "revision": Schema.value("integer")})
	var binding := RNSceneBinding.new()
	binding.capability = "ComparisonHud"
	binding.snapshot_method = &"hud_snapshot"
	binding.snapshot_schema = state
	binding.commands = {"move": Schema.command("move_slot", [Schema.argument("from", Schema.value("integer")), Schema.argument("to", Schema.value("integer"))], state)}
	binding.signals = {"hud_changed": {"event": "changed", "arguments": ["state"], "payload": Schema.record({"state": state})}}
	return binding

# Uses items through the world, as the other HUDs do, so a use returns nothing.
func _inventory_binding() -> RNSceneBinding:
	var item := Schema.record({"id": Schema.value("string"), "title": Schema.value("string"),
		"quantity": Schema.value("integer"), "equipped": Schema.value("boolean")})
	var state := Schema.record({"items": Schema.array(item), "revision": Schema.value("integer"), "title": Schema.value("string")})
	var binding := RNSceneBinding.new()
	binding.capability = "ComparisonInventory"
	binding.snapshot_method = &"inventory_snapshot"
	binding.snapshot_schema = state
	binding.commands = {"use": Schema.command("use_item", [Schema.argument("id", Schema.value("string"))], Schema.value("void"))}
	binding.signals = {"inventory_changed": {"event": "changed", "arguments": ["state"], "payload": Schema.record({"state": state})}}
	return binding

# The mounted control with this testID under p_root, cached once found.
func _control(p_root: Node, test_id: String) -> Control:
	var key := "%d/%s" % [p_root.get_instance_id(), test_id]
	var cached: Control = found.get(key)
	if is_instance_valid(cached) and cached.is_inside_tree():
		return cached
	var control := _find(p_root, test_id)
	found[key] = control
	return control

func _find(node: Node, test_id: String) -> Control:
	if node is Control and node.get_meta("react_native_test_id", "") == test_id:
		return node
	for child in node.get_children(true):
		var match := _find(child, test_id)
		if match:
			return match
	return null

func _text(p_root: Node, test_id: String) -> String:
	var control := _control(p_root, test_id)
	return control.get_text() if control else ""

func is_ready() -> bool:
	if not super.is_ready() or hud_root == null:
		return false
	for root in enemy_roots + [inventory_root, hud_root]:
		if root.get_child(0, true).get_child_count() == 0:
			return false
	for row in Layout.INVENTORY.size.y / Layout.ROW_HEIGHT:
		var icon := _control(inventory_root, "icon-%s" % world.inventory.items[row].id)
		if icon == null or icon.texture == null:
			return false
	return _control(hud_root, "slot-0") != null

func display(_first_row: int) -> Dictionary:
	var shown := {}
	for index in enemy_roots.size():
		shown["enemy-%d" % index] = _text(enemy_roots[index], "enemy-label")
	shown["party"] = _text(hud_root, "party-label")
	var list := _control(inventory_root, "inventory-list") as ScrollContainer
	var row := Layout.first_visible_row(list.scroll_vertical) if list else 0
	shown["first-row"] = world.inventory.items[row].id if list else ""
	var quantities := {}
	for checked in world.checked_rows(row):
		var item_id: String = world.inventory.items[checked].id
		quantities[item_id] = _text(inventory_root, "quantity-%s" % item_id)
	shown["quantities"] = quantities
	shown["slots"] = [0, 1, 2].map(func(index): return _text(hud_root, "slot-%d" % index))
	return shown

func displayed_fraction(index: int) -> float:
	var track := _control(enemy_roots[index], "health-track")
	var fill := _control(enemy_roots[index], "health-fill")
	return fill.size.x / track.size.x if track and fill and track.size.x > 0 else -1.0

func fraction_tolerance(index: int) -> float:
	var track := _control(enemy_roots[index], "health-track")
	return 0.5 / track.size.x if track and track.size.x > 0 else 0.0
