extends RefCounted

# The scene bindings of the game's state. They are the only module-dependent
# part of the game, so the state scripts also run without the module.
const Schema = preload("res://game/schemas.gd")

static func enemy() -> RNSceneBinding:
	var state := Schema.record({"id": Schema.value("string"), "name": Schema.value("string"),
		"health": Schema.value("integer"), "maxHealth": Schema.value("integer"),
		"lastDamage": Schema.value("integer"), "revision": Schema.value("integer")})
	return binding("EnemyStatus", state, {
		"damage": Schema.command("apply_damage", [Schema.argument("amount", Schema.value("integer"))], state),
		"heal": Schema.command("heal", [Schema.argument("amount", Schema.value("integer"))], state)})

static func inventory_state() -> Dictionary:
	var item := Schema.record({"id": Schema.value("string"), "title": Schema.value("string"),
		"quantity": Schema.value("integer"), "equipped": Schema.value("boolean")})
	return Schema.record({"items": Schema.array(item), "revision": Schema.value("integer"), "title": Schema.value("string")})

static func inventory() -> RNSceneBinding:
	var state := inventory_state()
	return binding("Inventory", state, {
		"use": Schema.command("use_item", [Schema.argument("id", Schema.value("string"))], state),
		"equip": Schema.command("equip", [Schema.argument("id", Schema.value("string"))], state),
		"rename": Schema.command("rename", [Schema.argument("title", Schema.value("string"))], state),
		"setQuantity": Schema.command("set_quantity", [Schema.argument("id", Schema.value("string")), Schema.argument("quantity", Schema.value("integer"))], state),
		"networkUpdate": Schema.command("network_update", [Schema.argument("update", Schema.record({"item": Schema.value("string"), "quantity": Schema.value("integer")}))], state, "queued"),
		"importItems": Schema.command("import_items", [Schema.argument("definitions", Schema.array(Schema.record({"id": Schema.value("string"), "title": Schema.value("string"), "quantity": Schema.value("integer")})))], state, "queued")})

static func binding(capability: String, snapshot_schema: Dictionary, commands: Dictionary) -> RNSceneBinding:
	var resource := RNSceneBinding.new()
	resource.capability = capability
	resource.snapshot_method = &"snapshot"
	resource.snapshot_schema = snapshot_schema
	resource.commands = commands
	resource.signals = {"changed": {"event": "changed", "arguments": ["state"],
		"payload": Schema.record({"state": snapshot_schema})}}
	return resource
