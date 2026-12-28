extends RefCounted

# Geometry every arm shares, so the same input lands on the same element.
const WINDOW := Vector2i(1280, 720)
const ENEMY_PANEL := Rect2(16, 16, 280, 64)
const ENEMY_PANEL_STEP := 296.0
const INVENTORY := Rect2(16, 112, 600, 256)
const ROW_HEIGHT := 32.0
# The inventory's rows: 100, or as many as a run's --rows argument asks for.
static var row_count := _row_count()
# Whether a run's --rounded argument asks for rounded panels, slots and bars with borders.
static var rounded := OS.get_cmdline_user_args().has("--rounded")
const RADIUS := 8
const BAR_RADIUS := 4
const BORDER_WIDTH := 2
const BORDER_COLOR := Color("#5a5a5a")
const HUD := Rect2(960, 16, 304, 688)
const SLOT_SIZE := 88.0
const SLOT_STEP := 100.0
const SLOTS_TOP := 360.0
const MINIMAP_SIZE := Vector2i(272, 153)
const OBJECTIVE := "[b]Defeat the three sentries[/b]"

static func _row_count() -> int:
	for argument in OS.get_cmdline_user_args():
		if argument.begins_with("--rows="):
			return int(argument.trim_prefix("--rows="))
	return 100

static func enemy_panel(index: int) -> Rect2:
	return Rect2(ENEMY_PANEL.position + Vector2(ENEMY_PANEL_STEP * index, 0), ENEMY_PANEL.size)

# Godot's ScrollContainer, under both HUDs, scrolls a page/8 per wheel step.
static func wheel_step() -> float:
	return INVENTORY.size.y / 8.0

static func max_scroll() -> float:
	return ROW_HEIGHT * row_count - INVENTORY.size.y

static func first_visible_row(scroll: float) -> int:
	return int(floor(scroll / ROW_HEIGHT))

static func row_center(scroll: float) -> Vector2:
	var row := first_visible_row(scroll)
	return INVENTORY.position + Vector2(INVENTORY.size.x / 2, row * ROW_HEIGHT - scroll + ROW_HEIGHT / 2)

static func slot_center(index: int) -> Vector2:
	return HUD.position + Vector2(16 + SLOT_STEP * index + SLOT_SIZE / 2, SLOTS_TOP + SLOT_SIZE / 2)
