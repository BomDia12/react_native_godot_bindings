extends "res://arm.gd"

# The HUD the way a Godot game writes it: Controls built in GDScript, with a
# theme that draws the React Native HUD's flat colors and spacing.
const ICON := preload("res://assets/icon.png")
const THEME := preload("res://godot_hud_theme.tres")

# An equipment slot that drags its item onto another slot.
class Slot extends Panel:
	var index := 0
	var world: Node2D
	var label := Label.new()

	func _ready() -> void:
		theme_type_variation = &"SlotPanel"
		label.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
		label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
		label.mouse_filter = Control.MOUSE_FILTER_IGNORE
		add_child(label)

	func _get_drag_data(_position: Vector2) -> Variant:
		return {"type": "item", "from": index} if world.slots[index] != null else null

	func _can_drop_data(_position: Vector2, data: Variant) -> bool:
		return data is Dictionary and data.get("type") == "item"

	func _drop_data(_position: Vector2, data: Variant) -> void:
		world.move_slot(data.from, index)

var hud: Control
var enemy_bars: Array[ProgressBar] = []
var enemy_labels: Array[Label] = []
var rows: Array[Button] = []
var quantities: Array[Label] = []
var list: ScrollContainer
var party_label: Label
var party_bar: ProgressBar
var slots: Array[Slot] = []

func _init() -> void:
	super._init()
	kind = "B"

func _ready() -> void:
	hud = Control.new()
	hud.theme = _rounded_theme() if Layout.rounded else THEME
	hud.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	hud.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(hud)
	for index in world.enemies.size():
		_add_enemy_panel(index)
	_add_inventory()
	_add_hud_column()
	world.inventory.changed.connect(func(_state: Dictionary): _update_inventory())
	world.slots_changed.connect(_update_slots)
	_update_inventory()
	_update_slots()

func _rounded_theme() -> Theme:
	var theme: Theme = THEME.duplicate(true)
	for look in [["panel", "Panel", Layout.RADIUS, 0], ["panel", "PanelContainer", Layout.RADIUS, Layout.BORDER_WIDTH], ["panel", "SlotPanel", Layout.RADIUS, Layout.BORDER_WIDTH], ["background", "ProgressBar", Layout.BAR_RADIUS, 0], ["fill", "ProgressBar", Layout.BAR_RADIUS, 0]]:
		var box: StyleBoxFlat = theme.get_stylebox(look[0], look[1])
		box.set_corner_radius_all(look[2])
		box.set_border_width_all(look[3])
		box.border_color = Layout.BORDER_COLOR
	return theme

func _add_enemy_panel(index: int) -> void:
	var enemy: Node2D = world.enemies[index]
	var panel := PanelContainer.new()
	panel.position = Layout.enemy_panel(index).position
	panel.size = Layout.enemy_panel(index).size
	hud.add_child(panel)
	var column := VBoxContainer.new()
	panel.add_child(column)
	var title := Label.new()
	title.text = enemy.display_name
	column.add_child(title)
	# Spreads the title, the bar and the label over the panel, as React's
	# space-between does.
	var bar := ProgressBar.new()
	bar.show_percentage = false
	bar.custom_minimum_size.y = 8
	bar.size_flags_vertical = Control.SIZE_EXPAND | Control.SIZE_SHRINK_CENTER
	column.add_child(bar)
	var label := Label.new()
	column.add_child(label)
	enemy_bars.append(bar)
	enemy_labels.append(label)
	enemy.changed.connect(func(_state: Dictionary): _update_enemy(index))
	_update_enemy(index)

func _update_enemy(index: int) -> void:
	var enemy: Node2D = world.enemies[index]
	enemy_bars[index].max_value = enemy.maximum_health
	enemy_bars[index].value = enemy.health
	enemy_labels[index].text = "%d/%d" % [enemy.health, enemy.maximum_health]
	var party: Dictionary = world.party()
	if party_label:
		party_label.text = "%d/%d" % [party.health, party.maximum]
		party_bar.max_value = party.maximum
		party_bar.value = party.health

func _add_inventory() -> void:
	list = ScrollContainer.new()
	list.position = Layout.INVENTORY.position
	list.size = Layout.INVENTORY.size
	list.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	hud.add_child(list)
	var column := VBoxContainer.new()
	column.add_theme_constant_override("separation", 0)
	column.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	list.add_child(column)
	for item in world.inventory.items:
		var row := Button.new()
		row.flat = true
		row.custom_minimum_size = Vector2(0, Layout.ROW_HEIGHT)
		row.pressed.connect(world.use_item.bind(item.id))
		var line := HBoxContainer.new()
		line.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
		line.offset_left = 4
		line.offset_right = -4
		line.mouse_filter = Control.MOUSE_FILTER_IGNORE
		row.add_child(line)
		var icon := TextureRect.new()
		icon.texture = ICON
		icon.custom_minimum_size = Vector2(24, 24)
		icon.stretch_mode = TextureRect.STRETCH_KEEP_CENTERED
		icon.mouse_filter = Control.MOUSE_FILTER_IGNORE
		line.add_child(icon)
		var title := Label.new()
		title.text = item.title
		title.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
		title.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		title.mouse_filter = Control.MOUSE_FILTER_IGNORE
		line.add_child(title)
		var quantity := Label.new()
		quantity.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
		quantity.mouse_filter = Control.MOUSE_FILTER_IGNORE
		line.add_child(quantity)
		column.add_child(row)
		rows.append(row)
		quantities.append(quantity)

func _update_inventory() -> void:
	for index in quantities.size():
		quantities[index].text = "x%d" % world.inventory.items[index].quantity

func _add_hud_column() -> void:
	var column := Panel.new()
	column.position = Layout.HUD.position
	column.size = Layout.HUD.size
	hud.add_child(column)
	party_label = Label.new()
	party_label.position = Vector2(16, 16)
	column.add_child(party_label)
	party_bar = ProgressBar.new()
	party_bar.show_percentage = false
	party_bar.position = Vector2(16, 44)
	party_bar.size = Vector2(Layout.HUD.size.x - 32, 12)
	column.add_child(party_bar)
	var minimap := TextureRect.new()
	minimap.texture = world.minimap.get_texture()
	minimap.position = Vector2(16, 72)
	minimap.size = Vector2(Layout.MINIMAP_SIZE)
	column.add_child(minimap)
	for index in 3:
		var slot := Slot.new()
		slot.index = index
		slot.world = world
		slot.position = Vector2(16 + Layout.SLOT_STEP * index, Layout.SLOTS_TOP)
		slot.size = Vector2(Layout.SLOT_SIZE, Layout.SLOT_SIZE)
		column.add_child(slot)
		slots.append(slot)
	var objective := RichTextLabel.new()
	objective.bbcode_enabled = true
	objective.fit_content = true
	objective.scroll_active = false
	objective.text = Layout.OBJECTIVE
	objective.position = Vector2(16, Layout.SLOTS_TOP + Layout.SLOT_SIZE + 24)
	objective.size = Vector2(Layout.HUD.size.x - 32, 24)
	column.add_child(objective)
	_update_enemy(0)

func _update_slots() -> void:
	for index in slots.size():
		slots[index].label.text = "" if world.slots[index] == null else world.slots[index]

func is_ready() -> bool:
	return super.is_ready() and is_node_ready() and not slots.is_empty()

func display(_first_row: int) -> Dictionary:
	var shown := {}
	for index in enemy_labels.size():
		shown["enemy-%d" % index] = enemy_labels[index].text
	shown["party"] = party_label.text
	var row := Layout.first_visible_row(list.scroll_vertical)
	shown["first-row"] = world.inventory.items[row].id
	var quantity_texts := {}
	for checked in world.checked_rows(row):
		quantity_texts[world.inventory.items[checked].id] = quantities[checked].text
	shown["quantities"] = quantity_texts
	shown["slots"] = slots.map(func(slot): return slot.label.text)
	return shown

func displayed_fraction(index: int) -> float:
	return enemy_bars[index].value / enemy_bars[index].max_value

func fraction_tolerance(_index: int) -> float:
	return 0.000001
