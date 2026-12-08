extends "res://smoke/communication_case.gd"

# Contract properties set from GDScript reach React as props, and contract
# events from React reach GDScript as typed signals.

const FRAME_ROUNDS := 8
# The frame wait learns how long a frame's own React work takes, so the first
# rounds may show a frame late.
const LEARNING_ROUNDS := 3
# A shared machine's timing varies.
const ALLOWED_MISSES := 2

var marks: Array = []
var heals: Array = []
var frame_bar: ReactNativeRootView
var frame_rounds_left := 0
var frame_round_pending := false
var frame_writes_shown: Array[bool] = []
var frame_resizes_shown: Array[bool] = []

func smoke_id() -> String:
	return "game-contract-props"

func props(component: String) -> Dictionary:
	var contracts = await js("__godotContracts")
	return contracts.get(component, {}) if contracts is Dictionary else {}

func find_text(node: Node, value: String) -> bool:
	if node is RNTextControl and node.get_text() == value:
		return true
	for child in node.get_children(true):
		if find_text(child, value):
			return true
	return false

# A write or a resize made while the game processes shows in the frame that
# made it: React mounts it before Godot flushes its message queue, which runs a
# deferred call made now, and draws.
func _process(_delta: float) -> void:
	if frame_rounds_left == 0 or frame_round_pending:
		return
	frame_round_pending = true
	var health := 100 + frame_rounds_left
	frame_bar.set("health", health)
	frame_bar.size.x = 300 - 4 * frame_rounds_left
	_check_frame_write.call_deferred(health, frame_bar.size.x)

func _check_frame_write(health: int, width: float) -> void:
	frame_writes_shown.append(find_text(frame_bar, "Goblin %d/5" % health))
	# The bar flattens into its text, which spans the root less the bar's padding.
	var text: Control = frame_bar.get_child(0, true).get_child(0)
	frame_resizes_shown.append(text.position.x * 2 + text.size.x == width)
	frame_rounds_left -= 1
	await get_tree().process_frame
	await get_tree().process_frame
	frame_round_pending = false

func check_changes_show_in_their_frame(bar: ReactNativeRootView) -> bool:
	# A frame waits for React work only when something paces the loop.
	var max_fps := Engine.max_fps
	Engine.max_fps = 20
	frame_bar = bar
	frame_rounds_left = FRAME_ROUNDS
	while frame_rounds_left > 0 or frame_round_pending:
		await get_tree().process_frame
	Engine.max_fps = max_fps
	if not OS.get_environment("RN_SMOKE_TIMEOUT_SCALE") in ["", "1"]:
		return true
	if frame_writes_shown.slice(LEARNING_ROUNDS).count(false) > ALLOWED_MISSES:
		fail("contract writes made while the game processed showed in their frame only %s" % [frame_writes_shown])
		return false
	if frame_resizes_shown.slice(LEARNING_ROUNDS).count(false) > ALLOWED_MISSES:
		fail("root resizes made while the game processed showed in their frame only %s" % [frame_resizes_shown])
		return false
	return true

func run() -> void:
	var bar := ReactNativeRootView.new()
	bar.application_key = "EnemyHealthBar"
	bar.set("display_name", "Goblin")
	bar.set("health", 3)
	bar.size = Vector2(300, 60)
	add_child(bar)
	if not await wait_until(func(): return (await props("EnemyHealthBar")).get("displayName") == "Goblin", "the initial contract props"):
		return
	if (await props("EnemyHealthBar")).get("health") != 3:
		fail("the surface did not start with the contract values")
		return
	bar.set("health", 2)
	bar.set("max_health", 5)
	bar.set("tint", Color(1, 0, 0))
	if not await wait_until(func(): return (await props("EnemyHealthBar")).get("maxHealth") == 5, "contract changes"):
		return
	var current := await props("EnemyHealthBar")
	if current.get("health") != 2 or current.get("tint") != Color(1, 0, 0):
		fail("one frame of writes did not arrive together: %s" % current)
		return
	if not await check_changes_show_in_their_frame(bar):
		return
	if not (bar.attach_scene_binding(self, RNSceneBinding.new()).get("code") == "E_VALIDATION"):
		fail("a contract root accepted another scene binding")
		return

	var roster := add_root("EnemyRoster")
	roster.connect("mark", func(enemy_id): marks.append(enemy_id))
	roster.connect("heal", func(enemy_id, amount): heals.append([enemy_id, amount]))
	roster.set("enemies", [{"id": "e1", "name": "Goblin", "health": 3, "max_health": 5}, {"id": "e2", "name": "Orc", "health": 7, "max_health": 9}])
	if not await wait_until(func(): return (await props("EnemyRoster")).get("enemies", []).size() == 2, "the roster"):
		return
	if (await props("EnemyRoster")).enemies[1].get("maxHealth") != 9:
		fail("record fields did not arrive in camelCase")
		return
	await js("__godotRosterEvents.onMark('e2')")
	await js("__godotRosterEvents.onHeal('e1', 4)")
	if not await wait_until(func(): return marks == ["e2"] and heals.size() == 1, "the event signals"):
		return
	if heals[0][0] != "e1" or typeof(heals[0][1]) != TYPE_INT or heals[0][1] != 4:
		fail("the heal signal arguments were %s" % [heals[0]])
		return

	var shadowing := GDScript.new()
	shadowing.source_code = "extends ReactNativeRootView\nsignal mark(amount: int)\n"
	shadowing.reload()
	roster.set_script(shadowing)
	if roster.get("enemies") != null:
		fail("a script signal that shadows a contract event kept the contract")
		return
	var shadowing_property := GDScript.new()
	shadowing_property.source_code = "extends ReactNativeRootView\nvar marked := 0\n"
	shadowing_property.reload()
	roster.set_script(shadowing_property)
	if roster.get("enemies") != null:
		fail("a script property that shadows a contract property kept the contract")
		return
	roster.set_script(null)
	if roster.get("enemies") == null:
		fail("removing the shadowing script did not restore the contract")
		return
	roster.set("marked", "e1")
	await wait_until(func(): return (await props("EnemyRoster")).get("marked") == "e1", "the restored contract")
