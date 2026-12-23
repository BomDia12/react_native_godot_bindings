#include "rn_scene_binding.h"

#include "../godot_compat.h"

#include "core/object/class_db.h"
#include "core/os/thread.h"

namespace {
bool invalid(RNError &r_error, const String &p_message, const String &p_path) {
	r_error = RNError::make(RNErrorCode::VALIDATION, p_message, "scene.attach", p_path);
	return false;
}
bool keys_valid(const Dictionary &p_value, const Vector<String> &p_allowed, RNError &r_error, const String &p_path) {
	const Array keys = p_value.keys();
	for (const Variant &key : keys) {
		if ((key.get_type() != Variant::STRING && key.get_type() != Variant::STRING_NAME) || !p_allowed.has(String(key))) {
			return invalid(r_error, "unknown definition key", p_path);
		}
	}
	return true;
}
bool method_valid(Object *p_target, const StringName &p_method, int p_count, RNError &r_error, const String &p_path) {
	bool valid = false;
	const int count = rn_method_argument_count(p_target, p_method, valid);
	return (valid && count == p_count && !String(p_method).begins_with("_")) || invalid(r_error, "declared method is missing, private or has the wrong arity", p_path);
}
bool compatible(const PropertyInfo &p_info, const RNValueSchema &p_schema) {
	if (p_info.type == Variant::NIL && (p_info.usage & PROPERTY_USAGE_NIL_IS_VARIANT)) {
		return true;
	}
	switch (p_schema.type) {
		case RNValueType::NO_VALUE:
		case RNValueType::NULL_VALUE:
			return p_info.type == Variant::NIL;
		case RNValueType::DYNAMIC:
			return p_info.type == Variant::NIL;
		case RNValueType::BOOL:
			return p_info.type == Variant::BOOL;
		case RNValueType::FLOAT:
			return p_info.type == Variant::FLOAT;
		case RNValueType::INTEGER:
		case RNValueType::INT64:
			return p_info.type == Variant::INT;
		case RNValueType::STRING:
			return p_info.type == Variant::STRING || p_info.type == Variant::STRING_NAME;
		case RNValueType::ARRAY:
			return p_info.type == Variant::ARRAY;
		case RNValueType::RECORD:
			return p_info.type == Variant::DICTIONARY;
		case RNValueType::BYTES:
			return p_info.type == Variant::PACKED_BYTE_ARRAY;
		case RNValueType::COLOR:
			return p_info.type == Variant::COLOR;
		case RNValueType::VECTOR2:
			return p_info.type == Variant::VECTOR2;
		case RNValueType::VECTOR3:
			return p_info.type == Variant::VECTOR3;
		case RNValueType::RECT2:
			return p_info.type == Variant::RECT2;
		case RNValueType::TRANSFORM2D:
			return p_info.type == Variant::TRANSFORM2D;
		case RNValueType::OBJECT:
			return p_info.type == Variant::OBJECT;
	}
	return false;
}
bool argument_compatible(const PropertyInfo &p_info, const RNArgumentSchema &p_schema) {
	const bool variant = p_info.type == Variant::NIL && (p_info.usage & PROPERTY_USAGE_NIL_IS_VARIANT);
	if ((p_schema.nullable || p_schema.value.nullable) && p_info.type != Variant::OBJECT && !variant) {
		return false;
	}
	return compatible(p_info, p_schema.value);
}
bool signature_valid(Object *p_target, const StringName &p_method, const Vector<RNArgumentSchema> &p_arguments, const RNValueSchema &p_result, RNError &r_error) {
	MethodInfo method;
	if (!rn_method_info(p_target, p_method, method)) {
		return invalid(r_error, "method signature is missing", "method.signature");
	}
	if (method.arguments.size() != p_arguments.size() || !compatible(method.return_val, p_result)) {
		return invalid(r_error, "method signature does not match its schema", "method.signature");
	}
	int index = 0;
	bool optional_seen = false;
	for (const PropertyInfo &argument : method.arguments) {
		if (!argument_compatible(argument, p_arguments[index])) {
			return invalid(r_error, "argument type does not match its schema", "method.signature");
		}
		const bool optional = p_arguments[index].optional || p_arguments[index].has_default;
		if (optional_seen && !optional) {
			return invalid(r_error, "required arguments must precede optional arguments", "method.signature");
		}
		optional_seen = optional_seen || optional;
		if (p_arguments[index].optional && !p_arguments[index].has_default && index < method.arguments.size() - method.default_arguments.size()) {
			return invalid(r_error, "optional argument requires a script or schema default", "method.signature");
		}
		++index;
	}
	return true;
}
bool is_name(const Variant &p_value) {
	return (p_value.get_type() == Variant::STRING || p_value.get_type() == Variant::STRING_NAME) && !String(p_value).is_empty();
}
bool compile_argument(const Variant &p_value, RNArgumentSchema &r_schema, RNError &r_error) {
	if (p_value.get_type() != Variant::DICTIONARY) {
		return invalid(r_error, "invalid command argument", "commands.arguments");
	}
	const Dictionary argument = p_value;
	if (!keys_valid(argument, { "name", "value", "optional", "default", "nullable" }, r_error, "commands.arguments") || argument.get("name", Variant()).get_type() != Variant::STRING || argument.get("value", Variant()).get_type() != Variant::DICTIONARY) {
		return invalid(r_error, "argument requires name and value schema", "commands.arguments");
	}
	for (const char *flag : { "optional", "nullable" }) {
		if (argument.has(flag) && argument[flag].get_type() != Variant::BOOL) {
			return invalid(r_error, "argument flag must be boolean", "commands.arguments");
		}
	}
	r_schema.name = StringName(argument["name"]);
	r_schema.optional = argument.get("optional", false);
	r_schema.nullable = argument.get("nullable", false);
	r_schema.has_default = argument.has("default");
	if (r_schema.has_default) {
		r_schema.default_value = Variant(argument["default"]).duplicate(true);
	}
	return rn_parse_value_schema(argument["value"], r_schema.value, r_error, "commands.arguments.value");
}
bool compile_command(Object *p_target, const Variant &p_name, const Variant &p_definition, RNSceneCommand &r_command, RNError &r_error) {
	if (!is_name(p_name) || p_definition.get_type() != Variant::DICTIONARY) {
		return invalid(r_error, "invalid command", "commands");
	}
	const Dictionary definition = p_definition;
	if (!keys_valid(definition, { "method", "mode", "arguments", "result" }, r_error, "commands")) {
		return false;
	}
	if (!is_name(definition.get("method", Variant())) || definition.get("arguments", Variant()).get_type() != Variant::ARRAY || definition.get("result", Variant()).get_type() != Variant::DICTIONARY) {
		return invalid(r_error, "command requires method, arguments and result", "commands");
	}
	r_command.method = StringName(definition["method"]);
	r_command.schema.name = StringName(p_name);
	const String mode = definition.get("mode", "");
	if (mode != "sync" && mode != "queued") {
		return invalid(r_error, "command mode must be sync or queued", "commands.mode");
	}
	r_command.schema.mode = mode == "sync" ? RNCallMode::SYNC : RNCallMode::ASYNC;
	const Array arguments = definition["arguments"];
	if (!method_valid(p_target, r_command.method, arguments.size(), r_error, "commands.method")) {
		return false;
	}
	for (const Variant &value : arguments) {
		RNArgumentSchema argument;
		if (!compile_argument(value, argument, r_error)) {
			return false;
		}
		r_command.schema.arguments.push_back(argument);
	}
	return rn_parse_value_schema(definition["result"], r_command.schema.result, r_error, "commands.result") && rn_validate_method_schema(r_command.schema, r_error) && signature_valid(p_target, r_command.method, r_command.schema.arguments, r_command.schema.result, r_error);
}
const RNRecordFieldSchema *payload_field(const RNSceneSignal &p_signal, const StringName &p_name) {
	for (const RNRecordFieldSchema &field : p_signal.payload.fields) {
		if (field.name == p_name) {
			return &field;
		}
	}
	return nullptr;
}
bool compile_signal(Object *p_target, const Variant &p_name, const Variant &p_definition, RNSceneSignal &r_signal, RNError &r_error) {
	if (!is_name(p_name) || p_definition.get_type() != Variant::DICTIONARY || !p_target->has_signal(StringName(p_name))) {
		return invalid(r_error, "declared signal does not exist", "signals");
	}
	const Dictionary definition = p_definition;
	if (!keys_valid(definition, { "event", "arguments", "payload" }, r_error, "signals") || definition.get("event", Variant()).get_type() != Variant::STRING || definition.get("arguments", Variant()).get_type() != Variant::ARRAY || definition.get("payload", Variant()).get_type() != Variant::DICTIONARY) {
		return invalid(r_error, "signal requires event, arguments and payload", "signals");
	}
	r_signal.event = StringName(definition["event"]);
	const Array arguments = definition["arguments"];
	MethodInfo declared;
	const bool arity_valid = rn_signal_info(p_target, StringName(p_name), declared) && declared.arguments.size() == arguments.size();
	if (!arity_valid || r_signal.event.is_empty() || !rn_parse_value_schema(definition["payload"], r_signal.payload, r_error, "signals.payload") || r_signal.payload.type != RNValueType::RECORD) {
		return invalid(r_error, "signal arity and record payload must match", "signals");
	}
	for (const Variant &argument_name : arguments) {
		if (argument_name.get_type() != Variant::STRING || String(argument_name).is_empty() || r_signal.arguments.has(StringName(argument_name))) {
			return invalid(r_error, "signal argument names must be unique strings", "signals");
		}
		if (!payload_field(r_signal, StringName(argument_name))) {
			return invalid(r_error, "signal argument lacks a payload field", "signals");
		}
		r_signal.arguments.push_back(StringName(argument_name));
	}
	for (const RNRecordFieldSchema &field : r_signal.payload.fields) {
		if (!r_signal.arguments.has(field.name) && !field.optional && !field.has_default) {
			return invalid(r_error, "required payload field lacks a signal argument", "signals");
		}
	}
	int index = 0;
	for (const PropertyInfo &argument : declared.arguments) {
		if (!compatible(argument, *payload_field(r_signal, r_signal.arguments[index++])->value)) {
			return invalid(r_error, "signal type does not match payload field", "signals.signature");
		}
	}
	return true;
}
} //namespace

void RNSceneBinding::_bind_methods() {
#define RN_BIND_PROPERTY(m_name, m_type) \
	ClassDB::bind_method(D_METHOD("set_" #m_name, "value"), &RNSceneBinding::set_##m_name); \
	ClassDB::bind_method(D_METHOD("get_" #m_name), &RNSceneBinding::get_##m_name); \
	ADD_PROPERTY(PropertyInfo(m_type, #m_name), "set_" #m_name, "get_" #m_name)
	RN_BIND_PROPERTY(snapshot_method, Variant::STRING_NAME);
	RN_BIND_PROPERTY(snapshot_schema, Variant::DICTIONARY);
	RN_BIND_PROPERTY(commands, Variant::DICTIONARY);
	RN_BIND_PROPERTY(signals, Variant::DICTIONARY);
#undef RN_BIND_PROPERTY
}

bool RNSceneBinding::compile(Object *p_target, RNSceneAttachment &r_attachment, RNError &r_error) const {
	if (!rn_is_main_thread() || !p_target) {
		return invalid(r_error, "a live target is required on the main thread", "binding");
	}
	RNSceneAttachment compiled;
	compiled.target = p_target->get_instance_id();
	compiled.snapshot_method = snapshot_method;
	if (!method_valid(p_target, snapshot_method, 0, r_error, "snapshot_method") || !rn_parse_value_schema(snapshot_schema, compiled.snapshot_schema, r_error, "snapshot_schema") || !signature_valid(p_target, snapshot_method, {}, compiled.snapshot_schema, r_error)) {
		return false;
	}
	for (const Variant &key : commands.keys()) {
		RNSceneCommand command;
		if (!compile_command(p_target, key, commands[key], command, r_error)) {
			return false;
		}
		compiled.commands[command.schema.name] = command;
	}
	for (const Variant &key : signals.keys()) {
		RNSceneSignal signal;
		if (!compile_signal(p_target, key, signals[key], signal, r_error)) {
			return false;
		}
		compiled.signals[StringName(key)] = signal;
	}
	r_attachment = std::move(compiled);
	return true;
}
