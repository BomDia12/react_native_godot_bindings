extends RefCounted

# Geometry every arm shares, so the same input lands on the same element.
const WINDOW := Vector2i(1280, 720)
const ENEMY_PANEL := Rect2(16, 16, 280, 64)
const ENEMY_PANEL_STEP := 296.0
const INVENTORY := Rect2(16, 112, 600, 256)
const ROW_HEIGHT := 32.0
const ROW_COUNT := 100
const HUD := Rect2(960, 16, 304, 688)
const SLOT_SIZE := 88.0
const SLOT_STEP := 100.0
const SLOTS_TOP := 360.0
const MINIMAP_SIZE := Vector2i(272, 153)
const OBJECTIVE := "[b]Defeat the three sentries[/b]"

static func enemy_panel(index: int) -> Rect2:
	return Rect2(ENEMY_PANEL.position + Vector2(ENEMY_PANEL_STEP * index, 0), ENEMY_PANEL.size)

# Godot's ScrollContainer, under both HUDs, scrolls a page/8 per wheel step.
static func wheel_step() -> float:
	return INVENTORY.size.y / 8.0

static func max_scroll() -> float:
	return ROW_HEIGHT * ROW_COUNT - INVENTORY.size.y

static func first_visible_row(scroll: float) -> int:
	return int(floor(scroll / ROW_HEIGHT))

# The rows whose quantities parity compares: the visible ones and the potion's,
# the only quantity that keeps changing once the clicks have used up the rest.
static func checked_rows(first_row: int) -> Array:
	return [0] + range(first_row, mini(first_row + int(INVENTORY.size.y / ROW_HEIGHT), ROW_COUNT))

static func row_center(scroll: float) -> Vector2:
	var row := first_visible_row(scroll)
	return INVENTORY.position + Vector2(INVENTORY.size.x / 2, row * ROW_HEIGHT - scroll + ROW_HEIGHT / 2)

static func slot_center(index: int) -> Vector2:
	return HUD.position + Vector2(16 + SLOT_STEP * index + SLOT_SIZE / 2, SLOTS_TOP + SLOT_SIZE / 2)
