extends RefCounted

static func value(type: String) -> Dictionary:
	return {"type": type}

static func record(fields: Dictionary) -> Dictionary:
	return {"type": "record", "fields": fields}

static func array(element: Dictionary) -> Dictionary:
	return {"type": "array", "element": element}

static func command(method: String, arguments: Array, result: Dictionary, mode: String = "sync") -> Dictionary:
	return {"method": method, "mode": mode, "arguments": arguments, "result": result}

static func argument(name: String, schema: Dictionary) -> Dictionary:
	return {"name": name, "value": schema}
