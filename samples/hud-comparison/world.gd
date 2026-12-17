extends Node2D

# The game every arm plays: three enemies, an inventory, three equipment slots
# and a minimap camera. Enemies never die, so the HUD keeps its size.
const Enemy = preload("res://game/enemy.gd")
const Inventory = preload("res://game/inventory.gd")
const Layout = preload("res://layout.gd")
const POTION_ACTION := "comparison_potion"

signal slots_changed
# The HUD column's state changed: the party's health or the slots.
signal hud_changed(state: Dictionary)
# The inventory changed; only the React Native HUD forwards it.
signal inventory_changed(state: Dictionary)

var enemies: Array[Node2D] = []
var inventory: Node
var slots: Array = ["Sword", null, "Shield"]
var slots_revision := 0
var minimap: SubViewport

func _init() -> void:
	for index in range(3):
		var enemy := Enemy.new()
		enemy.name = "Enemy%d" % index
		enemy.enemy_id = "enemy-%d" % index
		enemy.display_name = "Sentry %d" % (index + 1)
		enemy.position = Vector2(160 + index * 240, 520)
		add_child(enemy)
		enemies.append(enemy)
		enemy.changed.connect(func(_state: Dictionary): hud_changed.emit(hud_snapshot()))
	inventory = Inventory.new()
	inventory.name = "Inventory"
	for index in range(inventory.items.size(), Layout.row_count):
		inventory.items.append({"id": "item-%d" % index, "title": "Item %d" % index, "quantity": 1, "equipped": false})
	add_child(inventory)
	if not InputMap.has_action(POTION_ACTION):
		InputMap.add_action(POTION_ACTION)
		var key := InputEventKey.new()
		key.physical_keycode = KEY_P
		key.keycode = KEY_P
		InputMap.action_add_event(POTION_ACTION, key)

func _ready() -> void:
	minimap = SubViewport.new()
	minimap.name = "Minimap"
	minimap.size = Layout.MINIMAP_SIZE
	minimap.world_2d = get_viewport().world_2d
	minimap.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	var camera := Camera2D.new()
	camera.anchor_mode = Camera2D.ANCHOR_MODE_FIXED_TOP_LEFT
	camera.zoom = Vector2(0.2, 0.2)
	minimap.add_child(camera)
	add_child(minimap)

func damage(index: int) -> void:
	var enemy: Node2D = enemies[index]
	if enemy.health <= 10:
		enemy.heal(enemy.maximum_health)
	else:
		enemy.apply_damage(10)

func pick_potion() -> void:
	inventory.set_quantity("potion", inventory.items[0].quantity + 1)

func inventory_snapshot() -> Dictionary:
	return inventory.snapshot()

func use_item(item_id: String) -> void:
	inventory.use_item(item_id)

func move_slot(from: int, to: int) -> Dictionary:
	var moved = slots[from]
	slots[from] = slots[to]
	slots[to] = moved
	slots_revision += 1
	slots_changed.emit()
	hud_changed.emit(hud_snapshot())
	return hud_snapshot()

func party() -> Dictionary:
	var health := 0
	var maximum := 0
	for enemy in enemies:
		health += enemy.health
		maximum += enemy.maximum_health
	return {"health": health, "maximum": maximum}

func hud_snapshot() -> Dictionary:
	return {"party": party(), "slots": slots.map(func(item): return "" if item == null else item), "revision": slots_revision}

func state() -> Dictionary:
	return {"enemies": enemies.map(func(enemy): return enemy.snapshot()), "inventory": inventory.snapshot(), "slots": slots}

func state_hash() -> String:
	return JSON.stringify(state()).sha256_text()

# The rows whose quantities parity compares: the visible ones and the potion's,
# the only quantity that keeps changing once the clicks have used up the rest.
func checked_rows(first_visible_row: int) -> Array:
	var visible_rows := int(Layout.INVENTORY.size.y / Layout.ROW_HEIGHT)
	return [0] + range(first_visible_row, mini(first_visible_row + visible_rows, Layout.row_count))

# What a HUD that is up to date shows, for the parity checkpoints.
func expected_display(first_visible_row: int) -> Dictionary:
	var display := {}
	for index in enemies.size():
		display["enemy-%d" % index] = "%d/%d" % [enemies[index].health, enemies[index].maximum_health]
	var totals := party()
	display["party"] = "%d/%d" % [totals.health, totals.maximum]
	display["first-row"] = inventory.items[first_visible_row].id
	var quantities := {}
	for row in checked_rows(first_visible_row):
		quantities[inventory.items[row].id] = "x%d" % inventory.items[row].quantity
	display["quantities"] = quantities
	display["slots"] = hud_snapshot().slots
	return display

func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventKey and event.pressed and not event.echo and event.keycode >= KEY_1 and event.keycode <= KEY_3:
		damage(event.keycode - KEY_1)
		get_viewport().set_input_as_handled()
	elif event.is_action_pressed(POTION_ACTION):
		pick_potion()
		get_viewport().set_input_as_handled()
