extends Node

# A scene binding's target whose value and schema each case sets, so the smoke
# can send any value either way and read the error that rejects it.

signal measured(value: Variant)

class SchemaErrors extends Logger:
	var mutex := Mutex.new()
	var messages := PackedStringArray()

	func _log_error(_function: String, _file: String, _line: int, code: String, rationale: String, _editor_notify: bool, _error_type: int, _script_backtraces: Array[ScriptBacktrace]) -> void:
		if (code + rationale).contains("[schema]"):
			mutex.lock()
			messages.append(rationale if code.is_empty() else code)
			mutex.unlock()

	func take() -> String:
		mutex.lock()
		var result := "\n".join(messages)
		messages.clear()
		mutex.unlock()
		return result

const MAX_DEPTH := 100
const MAX_SAFE_INTEGER := 9007199254740991
const ITEM := {"type": "record", "fields": {
	"id": {"type": "string"},
	"quantity": {"type": "integer"},
	"note": {"type": "string", "optional": true},
}}
const ITEMS := {"type": "array", "element": ITEM}
const DYNAMIC := {"type": "dynamic"}
const OBJECT := {"type": "Object", "nullable": true}

var errors := SchemaErrors.new()
var root: ReactNativeRootView
var value: Variant
var taken: Variant

func _init() -> void:
	OS.add_logger(errors)

func _exit_tree() -> void:
	OS.remove_logger(errors)

func read() -> Variant:
	return value

func take(argument: Variant) -> void:
	taken = argument

func js(code: String) -> Variant:
	return await ReactNativeHost.evaluate(code)

func attach(schema: Dictionary) -> Dictionary:
	var binding := RNSceneBinding.new()
	binding.snapshot_method = &"read"
	binding.snapshot_schema = schema
	binding.commands = {"take": {"method": "take", "mode": "sync", "arguments": [{"name": "value", "value": schema}], "result": {"type": "void"}}}
	binding.signals = {"measured": {"event": "measured", "arguments": ["value"], "payload": {"type": "record", "fields": {"value": schema}}}}
	return root.attach_scene_binding(self, binding)

func nested_in_arrays(inner: Variant, depth: int) -> Variant:
	for i in depth:
		inner = [inner]
	return inner

func nested_schema(depth: int) -> Dictionary:
	var schema := {"type": "string"}
	for i in depth:
		schema = {"type": "array", "element": schema}
	return schema

func field(definition: Dictionary) -> Dictionary:
	return {"type": "record", "fields": {"count": definition}}

# Returns what failed, or an empty string.
func check() -> String:
	var failure := check_schemas()
	if failure.is_empty():
		await js("""(() => {
			const scene = globalThis.__scene = nativeModuleProxy.GodotSceneCxx;
			const state = globalThis.__sceneValues = {events: []};
			scene.onChanged(event => {
				if (event.event === 'measured') {
					state.events.push(event.payload.value);
				}
			});
			scene.listen(%d);
			state.read = () => scene.read(%d, scene.getBinding(%d).binding).payload;
			state.take = value => {
				try {
					scene.call(%d, scene.getBinding(%d).binding, 'take', [value]);
					return 'taken';
				} catch (error) {
					return error.code + ': ' + error.message;
				}
			};
		})()""".replace("%d", str(root.get_root_tag())))
		failure = check_rejected_by_godot()
	if failure.is_empty():
		failure = await check_sent_by_godot()
	if failure.is_empty():
		failure = await check_rejected_by_javascript()
	if failure.is_empty():
		failure = await check_sent_by_javascript()
	root.detach_scene_binding()
	return failure

func check_schemas() -> String:
	var cyclic := {"type": "array"}
	cyclic.element = cyclic
	var rejected := [
		[{"type": "unknown"}, "schema.type"],
		[{"type": "array"}, "schema"],
		[{"type": "record"}, "schema"],
		[{"type": "number", "element": {"type": "number"}}, "schema.element"],
		[{"type": "Object", "capability": "Enemy"}, "schema.capability"],
		[cyclic, "schema" + ".element".repeat(MAX_DEPTH + 1)],
		[nested_schema(MAX_DEPTH + 1), "schema" + ".element".repeat(MAX_DEPTH + 1)],
		[field({"type": "integer", "default": "wrong"}), "schema.count.default"],
		[field({"type": "integer", "default": 1.5}), "schema.count.default"],
		[field({"type": "integer", "default": MAX_SAFE_INTEGER + 1}), "schema.count.default"],
		[field({"type": "integer", "default": -MAX_SAFE_INTEGER - 1}), "schema.count.default"],
		[field({"type": "integer", "default": null}), "schema.count.default"],
	]
	for case in rejected:
		var error := attach(case[0])
		if error.get("code") != "E_VALIDATION" or not String(error.path).ends_with(case[1].trim_prefix("schema")):
			cyclic.erase("element")
			return "the schema %s failed with %s, not at %s" % [str(case[0]).left(200), error, case[1]]
	cyclic.erase("element")
	for schema in [
		OBJECT,
		nested_schema(MAX_DEPTH - 1),
		field({"type": "integer", "default": MAX_SAFE_INTEGER}),
		field({"type": "integer", "default": null, "nullable": true}),
	]:
		var error := attach(schema)
		if not error.is_empty():
			return "the schema %s was rejected: %s" % [str(schema).left(200), error]
	return ""

# A signal whose payload doesn't fit its schema is reported with the path to
# the part that doesn't.
func check_rejected_by_godot() -> String:
	var many := range(4000).map(func(i): return {"id": "item-%d" % i, "quantity": i % 7})
	many[3999].quantity = "many"
	var cyclic := []
	cyclic.append(cyclic)
	var freed := Object.new()
	var cases := [
		[ITEMS, [{"id": "potion", "quantity": 1}, {"id": "key", "quantity": "1"}], "value[1].quantity: expected integer"],
		[ITEMS, many, "value[3999].quantity: expected integer"],
		[ITEMS, [{"id": "potion", "quantity": 1, "extra": true}], "value[0]: unlisted field 'extra'"],
		[ITEMS, [{"quantity": 1}], "value[0]: missing required field 'id'"],
		[ITEM, {"id": "potion", "quantity": 9007199254740992}, "value.quantity: integer is outside Number.MAX_SAFE_INTEGER"],
		[DYNAMIC, {1: "numeric", "1": "string"}, "value: record keys must be strings"],
		[DYNAMIC, {"items": [self]}, "value.items[0]: Object values need a schema that declares them"],
		[DYNAMIC, [RID()], "value[0]: RID values need a schema that declares them"],
		[DYNAMIC, cyclic, "value[0]: a value contains itself"],
		[DYNAMIC, nested_in_arrays(1, MAX_DEPTH + 1), "[0]: values nest deeper than %d levels" % MAX_DEPTH],
		[{"type": "Color"}, Color(2, 0, 0), "value: Color channels must be in the range 0-1"],
		[{"type": "Color"}, Color(NAN, 0, 0), "value: numbers must be finite"],
		[{"type": "Vector2"}, Vector2(INF, 0), "value: numbers must be finite"],
		[{"type": "Rect2"}, Rect2(0, 0, -1, 2), "value: Rect2 sizes cannot be negative"],
		[{"type": "int64"}, 1.5, "value: expected int64"],
		[{"type": "Object"}, null, "value: value is null"],
		[OBJECT, freed, "value: the Object was freed"],
	]
	freed.free()
	var failure := ""
	for case in cases:
		var error := attach(case[0])
		if not error.is_empty():
			failure = "the schema %s was rejected: %s" % [case[0], error]
			break
		errors.take()
		measured.emit(case[1])
		var reported := errors.take()
		if not reported.contains(case[2]):
			failure = "a value for %s reported '%s' instead of '%s'" % [case[0], reported.left(300), case[2]]
			break
	cyclic.clear()
	return failure

func check_sent_by_godot() -> String:
	var shared := [1]
	var counted := {"type": "record", "fields": {
		"counts": {"type": "array", "element": {"type": "int64"}},
		"detail": {"type": "record", "fields": {"label": {"type": "string", "default": "none"}}},
	}}
	var many := range(4000).map(func(i): return {"id": "item-%d" % i, "quantity": i % 7})
	for case in [
		[ITEMS, many, JSON.stringify(many)],
		[ITEM, {&"id": "potion", &"quantity": 3}, '{"id":"potion","quantity":3}'],
		[DYNAMIC, [shared, shared], "[[1],[1]]"],
		[counted, {"counts": [9223372036854775807], "detail": {}}, '{"counts":[{"$godot":"int64","value":"9223372036854775807"}],"detail":{"label":"none"}}'],
		[{"type": "array", "element": OBJECT}, [self, null], '[{"$godot":"Object","handle":"%d"},null]' % get_instance_id()],
	]:
		var error := attach(case[0])
		if not error.is_empty():
			return "the schema %s was rejected: %s" % [case[0], error]
		value = case[1]
		var received: String = await js("JSON.stringify(__sceneValues.read())")
		if received != case[2]:
			return "JavaScript read %s as %s" % [str(case[1]).left(200), received.left(200)]
	# What JavaScript received is a copy, which later changes to the value don't reach.
	attach(ITEMS)
	value = [{"id": "potion", "quantity": 3}]
	await js("__sceneValues.events.length = 0")
	measured.emit(value)
	value[0].quantity = 2
	value.append({"id": "key", "quantity": 1})
	var event: String = await js("JSON.stringify(__sceneValues.events)")
	if event != '[[{"id":"potion","quantity":3}]]':
		return "JavaScript received a signal's value as %s" % event
	return ""

func check_rejected_by_javascript() -> String:
	var freed := Object.new()
	var handle := freed.get_instance_id()
	freed.free()
	var deep := "(() => { let value = 1; for (let i = 0; i <= %d; i++) value = [value]; return value; })()" % MAX_DEPTH
	for case in [
		[OBJECT, "{$godot: 'Object', handle: '%d'}" % handle, "E_OBJECT_GONE: the handle's Object no longer exists"],
		[OBJECT, "{$godot: 'Object', handle: '0%d'}" % get_instance_id(), "E_OBJECT_GONE: the handle's Object no longer exists"],
		[OBJECT, "'%d'" % get_instance_id(), "E_VALIDATION: expected an Object"],
		[OBJECT, "{$godot: 'Object', handle: ''}", "handle"],
		[DYNAMIC, "{$godot: 'int64', value: '1.5'}", "E_VALIDATION: int64 value must be a canonical signed decimal in range"],
		[{"type": "string"}, "{$godot: 'Object', handle: '%d'}" % get_instance_id(), "E_VALIDATION: expected string"],
		[DYNAMIC, "{$godot: 'Object', handle: '%d'}" % get_instance_id(), "E_VALIDATION: Objects need a schema that declares them"],
		[DYNAMIC, "(() => { const list = []; list.push(list); return list; })()", "contains itself"],
		[DYNAMIC, deep, "E_LIMIT"],
		[ITEM, "{id: 'potion', quantity: 1, extra: true}", "E_VALIDATION: unlisted field 'extra'"],
	]:
		attach(case[0])
		taken = "untouched"
		var answer: String = await js("__sceneValues.take(%s)" % case[1])
		if not answer.contains(case[2]) or taken is not String or taken != "untouched":
			return "JavaScript sent %s for %s and got '%s', and Godot took %s" % [case[1], case[0], answer, taken]
	return ""

func check_sent_by_javascript() -> String:
	for case in [
		[{"type": "number"}, "3", TYPE_FLOAT, 3.0],
		[DYNAMIC, "7", TYPE_INT, 7],
		[DYNAMIC, "7.5", TYPE_FLOAT, 7.5],
		[DYNAMIC, "9007199254740992", TYPE_FLOAT, 9007199254740992.0],
		[DYNAMIC, "-0", TYPE_FLOAT, 0.0],
		[{"type": "int64"}, "{$godot: 'int64', value: '9223372036854775807'}", TYPE_INT, 9223372036854775807],
		[OBJECT, "{$godot: 'Object', handle: '%d'}" % get_instance_id(), TYPE_OBJECT, self],
		[DYNAMIC, "(() => { const shared = [1]; return [shared, shared]; })()", TYPE_ARRAY, [[1], [1]]],
	]:
		attach(case[0])
		var answer: String = await js("__sceneValues.take(%s)" % case[1])
		if answer != "taken" or typeof(taken) != case[2] or taken != case[3]:
			return "JavaScript sent %s and got '%s', and Godot took %s of type %s" % [case[1], answer, taken, type_string(typeof(taken))]
	return ""
