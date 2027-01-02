extends "res://smoke/communication_case.gd"

# Contract properties set from GDScript reach React as props, and contract
# events from React reach GDScript as typed signals.

const FRAME_ROUNDS := 8
# The frame wait learns how long a frame's own React work takes, so the first
# rounds may show a frame late.
const LEARNING_ROUNDS := 3
# A shared machine's timing varies.
const ALLOWED_MISSES := 2
const TRIES := 3

var marks: Array = []
var heals: Array = []
var clears := 0
var frame_bar: ReactNativeRootView
var frame_rounds_left := 0
var frame_round_pending := false
var frame_writes_shown: Array[bool] = []
var frame_resizes_shown: Array[bool] = []

func smoke_id() -> String:
	return "game-contract-props"

func props(component: String) -> Dictionary:
	var contracts = await js("globalThis.__godotContracts")
	return contracts.get(component, {}) if contracts is Dictionary else {}

func find_text(node: Node, value: String) -> bool:
	if node.is_class("RNTextControl") and node.get_text() == value:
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
	var failure := ""
	for i in TRIES:
		failure = await late_changes()
		if failure.is_empty():
			break
	Engine.max_fps = max_fps
	if not failure.is_empty() and OS.get_environment("RN_SMOKE_TIMEOUT_SCALE") in ["", "1"]:
		fail(failure)
		return false
	return true

func late_changes() -> String:
	frame_writes_shown.clear()
	frame_resizes_shown.clear()
	frame_rounds_left = FRAME_ROUNDS
	while frame_rounds_left > 0 or frame_round_pending:
		await get_tree().process_frame
	if frame_writes_shown.slice(LEARNING_ROUNDS).count(false) > ALLOWED_MISSES:
		return "contract writes made while the game processed showed in their frame only %s" % [frame_writes_shown]
	if frame_resizes_shown.slice(LEARNING_ROUNDS).count(false) > ALLOWED_MISSES:
		return "root resizes made while the game processed showed in their frame only %s" % [frame_resizes_shown]
	return ""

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
	if current.get("fillColor") != 0xffff0000:
		fail("the contract's Color is no style color: %s" % current.get("fillColor"))
		return
	if not await check_changes_show_in_their_frame(bar):
		return
	if not (bar.attach_scene_binding(self, RNSceneBinding.new()).get("code") == "E_VALIDATION"):
		fail("a contract root accepted another scene binding")
		return

	var roster := add_root("EnemyRoster")
	roster.mark.connect(func(enemy_id): marks.append(enemy_id))
	roster.clear.connect(func(): clears += 1)
	roster.connect("heal", func(enemy_id, amount): heals.append([enemy_id, amount]))
	roster.set("enemies", [{"id": "e1", "name": "Goblin", "health": 3, "max_health": 5}, {"id": "e2", "name": "Orc", "health": 7, "max_health": 9}])
	if not await wait_until(func(): return (await props("EnemyRoster")).get("enemies", []).size() == 2, "the roster"):
		return
	if (await props("EnemyRoster")).enemies[1].get("maxHealth") != 9:
		fail("record fields did not arrive in camelCase")
		return
	await js("globalThis.firstRoster = __godotContracts.EnemyRoster.enemies; undefined;")
	roster.set("marked", "e2")
	if not await wait_until(func(): return (await props("EnemyRoster")).get("marked") == "e2", "the marked enemy"):
		return
	if not await js("__godotContracts.EnemyRoster.enemies === firstRoster"):
		fail("changing one property gave React another array for an unchanged one")
		return
	roster.set("enemies", [{"id": "e1", "name": "Goblin", "health": 3, "max_health": 5}, {"id": "e2", "name": "Orc", "health": 6, "max_health": 9}])
	if not await wait_until(func(): return (await props("EnemyRoster")).enemies[1].get("health") == 6, "the changed enemy"):
		return
	if not await js("__godotContracts.EnemyRoster.enemies !== firstRoster && __godotContracts.EnemyRoster.enemies[0] === firstRoster[0]"):
		fail("changing one record replaced the records beside it, or kept the changed array")
		return
	await js("__godotRosterEvents.onMark('e2')")
	await js("__godotRosterEvents.onHeal('e1', 4)")
	if not await wait_until(func(): return marks == ["e2"] and heals.size() == 1, "the event signals"):
		return
	if heals[0][0] != "e1" or typeof(heals[0][1]) != TYPE_INT or heals[0][1] != 4:
		fail("the heal signal arguments were %s" % [heals[0]])
		return
	if not await check_event_arguments(roster):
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
	if failed:
		return
	await check_typed_properties(bar, roster)
	if not failed:
		await check_one_change_per_frame(bar)
	if not failed:
		await check_contract_edits(roster)
	if not failed:
		check_contract_rejections(roster)

# A handler such as onPress passes the event its view sent. A contract event
# leaves out what its contract doesn't declare, and names itself when it fails.
func check_event_arguments(roster: ReactNativeRootView) -> bool:
	var button: Control = roster.get_native_node("clear")
	for pressed in [true, false]:
		var event := InputEventMouseButton.new()
		event.button_index = MOUSE_BUTTON_LEFT
		event.pressed = pressed
		event.position = button.get_global_rect().get_center()
		event.global_position = event.position
		get_viewport().push_input(event)
	if not await wait_until(func(): return clears == 1, "an event passed to onPress"):
		return false
	var errors := ContractErrors.new("event, sent by")
	OS.add_logger(errors)
	await js("__godotRosterEvents.onMark(7)")
	await wait_until(func(): return not errors.last.is_empty(), "the error of an event with a wrong argument")
	OS.remove_logger(errors)
	if not errors.last.contains("EnemyRoster's mark event, sent by onMark, failed"):
		fail("a failed event reported: %s" % errors.last)
	return not failed

func listed_properties(root: ReactNativeRootView) -> Dictionary:
	var listed := {}
	for property in root.get_property_list():
		listed[property.name] = property
	return listed

func check_typed_properties(bar: ReactNativeRootView, roster: ReactNativeRootView) -> void:
	var listed := listed_properties(bar)
	for expected in [["display_name", TYPE_STRING], ["health", TYPE_INT], ["max_health", TYPE_INT], ["marked", TYPE_BOOL], ["tint", TYPE_COLOR]]:
		if not listed.has(expected[0]) or listed[expected[0]].type != expected[1]:
			fail("the contract property %s is listed as %s" % [expected[0], listed.get(expected[0])])
			return
	var marked: Dictionary = listed_properties(roster).get("marked", {})
	if listed_properties(roster).get("enemies", {}).get("type") != TYPE_ARRAY or marked.get("type") != TYPE_NIL or not (marked.get("usage", 0) & PROPERTY_USAGE_NIL_IS_VARIANT):
		fail("the roster's array and nullable properties are listed as %s and %s" % [listed_properties(roster).get("enemies"), marked])
		return

	var health: int = bar.get("health")
	bar.set("health", "full")
	if bar.get("health") != health:
		fail("a mistyped write changed the property to %s" % bar.get("health"))
		return

	var stored := ReactNativeRootView.new()
	stored.contract_values = {"tint": Color(1, 0, 0), "health": "wrong"}
	stored.application_key = "EnemyHealthBar"
	var fitted := [stored.get("tint"), stored.get("health"), stored.get("max_health")]
	stored.application_key = "EnemyRoster"
	var roster_signal := stored.has_signal("mark") and stored.get("tint") == null
	stored.application_key = "GameHud"
	var dropped := not stored.has_signal("mark") and stored.get("enemies") == null
	stored.free()
	if fitted != [Color(1, 0, 0), 0, 1]:
		fail("stored values did not keep the fitting value and default the rest: %s" % [fitted])
	elif not roster_signal or not dropped:
		fail("changing the application key did not swap the contract's properties and signals")

func check_one_change_per_frame(bar: ReactNativeRootView) -> void:
	var changes: Array[Dictionary] = []
	# The signal passes the root's own values, which later writes change.
	bar.contract_changed.connect(func(values): changes.append(values.duplicate()))
	bar.set("health", 4)
	bar.set("tint", Color(0, 0, 1))
	if not await wait_until(func(): return changes.size() > 0, "contract_changed"):
		return
	# A write in a later frame emits after anything still left from the first.
	bar.set("max_health", 6)
	if not await wait_until(func(): return changes.back().get("max_health") == 6, "the later write's contract_changed"):
		return
	if changes.size() != 2 or changes[0].get("health") != 4 or changes[0].get("tint") != Color(0, 0, 1) or changes[0].get("max_health") != 5:
		fail("one frame of writes emitted %s" % [changes])
		return
	var keys := changes[0].keys().map(func(key): return String(key))
	keys.sort()
	if keys != ["display_name", "health", "marked", "max_health", "tint"]:
		fail("contract_changed carried other values than the contract's: %s" % [keys])

# A contract edited in the editor applies to the roots that use it.
func check_contract_edits(roster: ReactNativeRootView) -> void:
	var contract: RNComponentContract = load("res://contracts/EnemyRoster.tres")
	var original_types := contract.types.duplicate(true)
	var original_events := contract.events.duplicate(true)

	var types := contract.types.duplicate(true)
	types.RosterEnemy.fields.max_health["default"] = 10
	contract.types = types
	roster.set("enemies", [{"id": "e3", "name": "Imp", "health": 1}])
	var defaulted = roster.get("enemies")[0].get("max_health")

	var events := contract.events.duplicate(true)
	events[0].arguments = [{"name": "amount", "value": {"type": "integer"}}]
	contract.events = events
	var mark_arguments := []
	for signal_info in roster.get_signal_list():
		if signal_info.name == "mark":
			mark_arguments = signal_info.args.map(func(argument): return argument.name)

	contract.types = original_types
	contract.events = original_events
	if defaulted != 10:
		fail("a record field left out did not take its default: %s" % defaulted)
	elif mark_arguments != ["amount"]:
		fail("the mark signal did not follow its contract: %s" % [mark_arguments])

class ContractErrors extends Logger:
	var mutex := Mutex.new()
	var last := ""
	var pattern := ""

	func _init(p_pattern: String) -> void:
		pattern = p_pattern

	func _log_error(_function: String, _file: String, _line: int, code: String, rationale: String, _editor_notify: bool, _error_type: int, _script_backtraces: Array[ScriptBacktrace]) -> void:
		var message := rationale if not rationale.is_empty() else code
		if message.contains(pattern):
			mutex.lock()
			last = message
			mutex.unlock()

	func take() -> String:
		mutex.lock()
		var message := last
		last = ""
		mutex.unlock()
		return message

# An invalid edit drops the contract from the root, and fixing it brings it back.
func check_contract_rejections(roster: ReactNativeRootView) -> void:
	var contract: RNComponentContract = load("res://contracts/EnemyRoster.tres")
	var original_properties := contract.properties.duplicate(true)
	var original_types := contract.types.duplicate(true)
	var loop := {"type": "named", "name": "Loop"}
	var node := {"type": "named", "name": "Node"}
	var tree := {"type": "record", "fields": {"children": {"type": "array", "element": node}}}
	# Each edit adds a property and, when it needs them, types.
	var invalid_edits := [
		[{"name": "maxHealth", "value": {"type": "integer"}, "default": 0}, "'maxHealth' must be a unique snake_case name"],
		[{"name": "application_key", "value": {"type": "integer"}, "default": 0}, "'application_key' must be a unique snake_case name the root doesn't use"],
		[{"name": "reload", "value": {"type": "integer"}, "default": 0}, "'reload' must be a unique snake_case name the root doesn't use"],
		[{"name": "enemies", "value": {"type": "integer"}, "default": 0}, "'enemies' must be a unique snake_case name"],
		[{"name": "key", "value": {"type": "string"}, "default": ""}, "React prop 'key', which React reserves"],
		[{"name": "ref", "value": {"type": "string"}, "default": ""}, "React prop 'ref', which React reserves"],
		[{"name": "root_tag", "value": {"type": "integer"}, "default": 0}, "React prop 'rootTag', which React reserves"],
		[{"name": "on_mark", "value": {"type": "string"}, "default": ""}, "React prop 'onMark'"],
		[{"name": "health", "value": {"type": "integer"}, "default": "full"}, "properties[2].default"],
		[{"name": "boss", "value": {"type": "named", "name": "Unknown"}, "default": {}}, "named type 'Unknown' is not declared"],
		[{"name": "loop", "value": loop, "default": {}}, "named type 'Loop' is not declared or contains itself", {"Loop": loop}],
		[{"name": "tree", "value": node, "default": {}}, "named type 'Node' is not declared or contains itself", {"Node": tree}],
		[{"name": "boss", "value": {"type": "named", "name": "RosterEnemy", "fields": {}}, "default": {}}, "can't set 'fields'"],
		[{"name": "phase", "value": {"type": "record", "fields": {"phaseOne": {"type": "integer"}}}, "default": {"phaseOne": 0}}, "record field 'phaseOne'"],
	]
	for type in ["dynamic", "void", "int64", "Uint8Array"]:
		invalid_edits.append([{"name": "loot", "value": {"type": type}, "default": null}, "Uint8Array or Object"])
	invalid_edits.append([{"name": "loot", "value": {"type": "Object"}, "default": null}, "Uint8Array or Object"])
	var errors := ContractErrors.new("is invalid")
	OS.add_logger(errors)
	var accepted := []
	for invalid in invalid_edits:
		if invalid.size() > 2:
			contract.types = original_types.merged(invalid[2])
		contract.properties = original_properties + [invalid[0]]
		if roster.get("enemies") != null or not errors.take().contains(invalid[1]):
			accepted.append("%s %s" % [invalid[0].name, invalid[0].value])
		contract.properties = original_properties
		contract.types = original_types
	contract.component = "enemyRoster"
	if roster.get("enemies") != null or not errors.take().contains("PascalCase"):
		accepted.append("enemyRoster")
	contract.component = "EnemyRoster"
	OS.remove_logger(errors)
	if not accepted.is_empty():
		fail("the root kept its contract after invalid edits: %s" % [accepted])
	elif roster.get("enemies") == null:
		fail("fixing the contract did not bring it back")
