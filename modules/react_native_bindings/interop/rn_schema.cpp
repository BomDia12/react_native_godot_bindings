#include "rn_schema.h"

#include "../godot_compat.h"
#include "rn_value_path.h"

#include "core/templates/hash_set.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

String type_name(RNValueType p_type) {
	switch (p_type) {
		case RNValueType::NO_VALUE:
			return "void";
		case RNValueType::DYNAMIC:
			return "dynamic";
		case RNValueType::NULL_VALUE:
			return "null";
		case RNValueType::BOOL:
			return "boolean";
		case RNValueType::FLOAT:
			return "number";
		case RNValueType::INTEGER:
			return "integer";
		case RNValueType::STRING:
			return "string";
		case RNValueType::ARRAY:
			return "array";
		case RNValueType::RECORD:
			return "record";
		case RNValueType::BYTES:
			return "Uint8Array";
		case RNValueType::INT64:
			return "int64";
		case RNValueType::COLOR:
			return "Color";
		case RNValueType::VECTOR2:
			return "Vector2";
		case RNValueType::VECTOR3:
			return "Vector3";
		case RNValueType::RECT2:
			return "Rect2";
		case RNValueType::TRANSFORM2D:
			return "Transform2D";
		case RNValueType::OBJECT:
			return "Object";
	}
	return "unknown";
}

bool fail(RNError &r_error, const String &p_message, const String &p_path) {
	r_error = RNError::make(RNErrorCode::VALIDATION, p_message, "schema", p_path);
	return false;
}

} // namespace

RNValueSchema RNValueSchema::value(RNValueType p_type) {
	RNValueSchema schema;
	schema.type = p_type;
	return schema;
}

RNValueSchema RNValueSchema::array(const RNValueSchema &p_element) {
	RNValueSchema schema = value(RNValueType::ARRAY);
	schema.element = std::make_shared<RNValueSchema>(p_element);
	return schema;
}

RNValueSchema RNValueSchema::record(const Vector<RNRecordFieldSchema> &p_fields, bool p_closed) {
	RNValueSchema schema = value(RNValueType::RECORD);
	schema.fields = p_fields;
	schema.closed = p_closed;
	return schema;
}

bool rn_validate_value_schema(const RNValueSchema &p_schema, RNError &r_error, const String &p_path) {
	if (p_schema.type == RNValueType::ARRAY) {
		if (!p_schema.element) {
			return fail(r_error, "array schema is missing its element type", p_path);
		}
		return rn_validate_value_schema(*p_schema.element, r_error, p_path + ".element");
	}
	if (p_schema.type != RNValueType::RECORD) {
		return true;
	}
	HashSet<StringName> names;
	for (const RNRecordFieldSchema &field : p_schema.fields) {
		if (field.name.is_empty()) {
			return fail(r_error, "record field name is empty", p_path);
		}
		if (names.has(field.name)) {
			return fail(r_error, vformat("duplicate record field '%s'", field.name), p_path);
		}
		names.insert(field.name);
		if (!field.value) {
			return fail(r_error, vformat("record field '%s' has no value schema", field.name), p_path);
		}
		if (!rn_validate_value_schema(*field.value, r_error, p_path + "." + String(field.name))) {
			return false;
		}
		if (field.has_default) {
			RNValueSchema value_schema = *field.value;
			value_schema.nullable = value_schema.nullable || field.nullable;
			RNError default_error;
			if (!rn_validate_native_value(field.default_value, value_schema, default_error, p_path + "." + String(field.name) + ".default")) {
				r_error = default_error;
				return false;
			}
		}
	}
	return true;
}

bool rn_validate_method_schema(const RNMethodSchema &p_schema, RNError &r_error, const String &p_path) {
	if (p_schema.name.is_empty()) {
		return fail(r_error, "method name is empty", p_path);
	}
	HashSet<StringName> names;
	for (const RNArgumentSchema &argument : p_schema.arguments) {
		if (argument.name.is_empty() || names.has(argument.name)) {
			return fail(r_error, vformat("invalid or duplicate argument '%s'", argument.name), p_path);
		}
		names.insert(argument.name);
		if (!rn_validate_value_schema(argument.value, r_error, p_path + ".args." + String(argument.name))) {
			return false;
		}
		if (argument.has_default) {
			RNValueSchema value_schema = argument.value;
			value_schema.nullable = value_schema.nullable || argument.nullable;
			if (!rn_validate_native_value(argument.default_value, value_schema, r_error, p_path + ".args." + String(argument.name) + ".default")) {
				return false;
			}
		}
	}
	return rn_validate_value_schema(p_schema.result, r_error, p_path + ".result");
}

namespace {

constexpr int64_t MAX_SAFE_INTEGER = 9007199254740991;

bool string_key(const Variant &p_key) {
	return p_key.get_type() == Variant::STRING || p_key.get_type() == Variant::STRING_NAME;
}

bool finite_components(const Variant &p_value) {
	switch (p_value.get_type()) {
		case Variant::FLOAT:
			return std::isfinite(double(p_value));
		case Variant::COLOR: {
			const Color color = p_value;
			return std::isfinite(color.r) && std::isfinite(color.g) && std::isfinite(color.b) && std::isfinite(color.a);
		}
		case Variant::VECTOR2:
			return Vector2(p_value).is_finite();
		case Variant::VECTOR3:
			return Vector3(p_value).is_finite();
		case Variant::RECT2:
			return Rect2(p_value).position.is_finite() && Rect2(p_value).size.is_finite();
		case Variant::TRANSFORM2D: {
			const Transform2D transform = p_value;
			return transform.columns[0].is_finite() && transform.columns[1].is_finite() && transform.columns[2].is_finite();
		}
		default:
			return true;
	}
}

// The handle JavaScript holds for an Object is its instance ID.
String object_handle(const Object *p_object) {
	return String::num_int64(int64_t(uint64_t(p_object->get_instance_id())));
}

Object *object_from_handle(const String &p_handle) {
	const int64_t id = p_handle.to_int();
	return String::num_int64(id) == p_handle ? ObjectDB::get_instance(ObjectID(uint64_t(id))) : nullptr;
}

struct ValueConverter {
	RNValueTarget target;
	RNError &error;
	std::vector<Variant> containers = {};

	bool fail(const String &p_message, const RNPath &p_path, const char *p_code = RNErrorCode::VALIDATION) {
		error = RNError::make(p_code, p_message, "schema", p_path.text());
		return false;
	}

	bool convert(const Variant &p_value, const RNValueSchema &p_schema, int p_depth, const RNPath &p_path, Variant &r_value) {
		if (p_depth > RN_MAX_VALUE_DEPTH) {
			return fail(vformat("values nest deeper than %d levels", RN_MAX_VALUE_DEPTH), p_path, RNErrorCode::LIMIT);
		}
		r_value = p_value;
		if (p_value.get_type() == Variant::NIL) {
			return p_schema.nullable || p_schema.type == RNValueType::NULL_VALUE || p_schema.type == RNValueType::DYNAMIC || p_schema.type == RNValueType::NO_VALUE || fail("value is null", p_path);
		}
		if (!finite_components(p_value)) {
			return fail("numbers must be finite", p_path);
		}
		switch (p_schema.type) {
			case RNValueType::NO_VALUE:
				return fail("void schema cannot carry a value", p_path);
			case RNValueType::NULL_VALUE:
				return fail("expected null", p_path);
			case RNValueType::DYNAMIC:
				return convert_dynamic(p_value, p_depth, p_path, r_value);
			case RNValueType::BOOL:
				return expect(p_value, Variant::BOOL, "expected boolean", p_path);
			case RNValueType::FLOAT:
				return convert_float(p_value, p_path, r_value);
			case RNValueType::INTEGER:
				return expect(p_value, Variant::INT, "expected integer", p_path) && (safe_integer(p_value) || fail("integer is outside Number.MAX_SAFE_INTEGER", p_path));
			case RNValueType::STRING:
				return expect(p_value, Variant::STRING, "expected string", p_path) && (!rn_has_char(p_value, '\0') || fail("strings cannot contain an embedded NUL", p_path));
			case RNValueType::BYTES:
				return expect(p_value, Variant::PACKED_BYTE_ARRAY, "expected PackedByteArray", p_path);
			case RNValueType::INT64:
				return expect(p_value, Variant::INT, "expected int64", p_path) && wrap_int64(p_value, r_value);
			case RNValueType::COLOR:
				return expect(p_value, Variant::COLOR, "expected Color", p_path) && (in_unit_range(p_value) || fail("Color channels must be in the range 0-1", p_path));
			case RNValueType::VECTOR2:
				return expect(p_value, Variant::VECTOR2, "expected Vector2", p_path);
			case RNValueType::VECTOR3:
				return expect(p_value, Variant::VECTOR3, "expected Vector3", p_path);
			case RNValueType::RECT2:
				return expect(p_value, Variant::RECT2, "expected Rect2", p_path) && (p_schema.allow_negative_size || (Rect2(p_value).size.x >= 0 && Rect2(p_value).size.y >= 0) || fail("Rect2 sizes cannot be negative", p_path));
			case RNValueType::TRANSFORM2D:
				return expect(p_value, Variant::TRANSFORM2D, "expected Transform2D", p_path);
			case RNValueType::ARRAY:
				return convert_array(p_value, *p_schema.element, p_depth, p_path, r_value);
			case RNValueType::RECORD:
				return convert_record(p_value, p_schema, p_depth, p_path, r_value);
			case RNValueType::OBJECT:
				return convert_object(p_value, p_schema, p_path, r_value);
		}
		return fail("unsupported schema type", p_path);
	}

	bool expect(const Variant &p_value, Variant::Type p_type, const char *p_message, const RNPath &p_path) {
		return p_value.get_type() == p_type || fail(p_message, p_path);
	}

	bool convert_float(const Variant &p_value, const RNPath &p_path, Variant &r_value) {
		if (p_value.get_type() != Variant::INT) {
			return expect(p_value, Variant::FLOAT, "expected finite number", p_path);
		}
		if (target != RNValueTarget::CHECK) {
			r_value = double(p_value);
		}
		return true;
	}

	// Godot's JSON refuses containers that hold themselves, and so does the
	// conversion, which would otherwise walk every path through them.
	bool enter(const Variant &p_container, const RNPath &p_path) {
		for (const Variant &entered : containers) {
			if (rn_is_same(entered, p_container)) {
				return fail("a value contains itself", p_path);
			}
		}
		containers.push_back(p_container);
		return true;
	}

	static bool safe_integer(int64_t p_value) {
		return p_value >= -MAX_SAFE_INTEGER && p_value <= MAX_SAFE_INTEGER;
	}

	static bool in_unit_range(const Color &p_color) {
		return p_color.r >= 0 && p_color.r <= 1 && p_color.g >= 0 && p_color.g <= 1 && p_color.b >= 0 && p_color.b <= 1 && p_color.a >= 0 && p_color.a <= 1;
	}

	bool wrap_int64(int64_t p_value, Variant &r_value) {
		if (target == RNValueTarget::TO_JAVASCRIPT) {
			Dictionary wrapper;
			wrapper["$godot"] = "int64";
			wrapper["value"] = String::num_int64(p_value);
			r_value = wrapper;
		}
		return true;
	}

	bool convert_dynamic(const Variant &p_value, int p_depth, const RNPath &p_path, Variant &r_value) {
		static const RNValueSchema dynamic = RNValueSchema::value(RNValueType::DYNAMIC);
		switch (p_value.get_type()) {
			case Variant::BOOL:
			case Variant::INT:
			case Variant::FLOAT:
			case Variant::PACKED_BYTE_ARRAY:
			case Variant::COLOR:
			case Variant::VECTOR2:
			case Variant::VECTOR3:
			case Variant::RECT2:
			case Variant::TRANSFORM2D:
				return true;
			case Variant::STRING:
			case Variant::STRING_NAME:
				return !rn_has_char(p_value, '\0') || fail("strings cannot contain an embedded NUL", p_path);
			case Variant::ARRAY:
				return convert_array(p_value, dynamic, p_depth, p_path, r_value);
			case Variant::DICTIONARY:
				if (rn_is_object_wrapper(p_value)) {
					return fail("Objects need a schema that declares them", p_path);
				}
				return convert_record(p_value, RNValueSchema::record({}, false), p_depth, p_path, r_value);
			default:
				return fail(vformat("%s values need a schema that declares them", Variant::get_type_name(p_value.get_type())), p_path);
		}
	}

	bool convert_array(const Variant &p_value, const RNValueSchema &p_element, int p_depth, const RNPath &p_path, Variant &r_value) {
		if (!expect(p_value, Variant::ARRAY, "expected array", p_path)) {
			return false;
		}
		const Array source = p_value;
		if (!enter(source, p_path)) {
			return false;
		}
		Array result;
		for (int i = 0; i < source.size(); ++i) {
			Variant converted;
			if (!convert(source[i], p_element, p_depth + 1, RNPath(p_path, int64_t(i)), converted)) {
				return false;
			}
			result.push_back(converted);
		}
		containers.pop_back();
		if (target != RNValueTarget::CHECK) {
			r_value = result;
		}
		return true;
	}

	static bool declares(const RNValueSchema &p_schema, const StringName &p_name) {
		for (const RNRecordFieldSchema &field : p_schema.fields) {
			if (field.name == p_name) {
				return true;
			}
		}
		return false;
	}

	bool convert_record(const Variant &p_value, const RNValueSchema &p_schema, int p_depth, const RNPath &p_path, Variant &r_value) {
		if (!expect(p_value, Variant::DICTIONARY, "expected record", p_path)) {
			return false;
		}
		const Dictionary source = p_value;
		if (!enter(source, p_path)) {
			return false;
		}
		Dictionary result;
		for (const RNRecordFieldSchema &field : p_schema.fields) {
			const String name = field.name;
			const RNPath path(p_path, name);
			Variant converted;
			if (source.has(field.name)) {
				const Variant value = source[field.name];
				if ((value.get_type() != Variant::NIL || !field.nullable) && !convert(value, *field.value, p_depth + 1, path, converted)) {
					return false;
				}
			} else if (field.has_default) {
				if (!convert(field.default_value, *field.value, p_depth + 1, path, converted)) {
					return false;
				}
			} else if (field.optional) {
				continue;
			} else {
				return fail(vformat("missing required field '%s'", field.name), p_path);
			}
			result[name] = converted;
		}
		static const RNValueSchema dynamic = RNValueSchema::value(RNValueType::DYNAMIC);
		for (const Variant &key : source.keys()) {
			if (!string_key(key)) {
				return fail("record keys must be strings", p_path);
			}
			const String name = key;
			if (declares(p_schema, name)) {
				continue;
			}
			if (p_schema.closed) {
				return fail(vformat("unlisted field '%s'", name), p_path);
			}
			Variant converted;
			if (!convert(source[key], dynamic, p_depth + 1, RNPath(p_path, name), converted)) {
				return false;
			}
			result[key] = converted;
		}
		containers.pop_back();
		if (target != RNValueTarget::CHECK) {
			r_value = result;
		}
		return true;
	}

	bool convert_object(const Variant &p_value, const RNValueSchema &p_schema, const RNPath &p_path, Variant &r_value) {
		if (target == RNValueTarget::FROM_JAVASCRIPT) {
			if (!rn_is_object_wrapper(p_value)) {
				return fail("expected an Object", p_path);
			}
			Object *object = object_from_handle(Dictionary(p_value)["handle"]);
			if (!object) {
				return fail("the handle's Object no longer exists", p_path, RNErrorCode::OBJECT_GONE);
			}
			r_value = object;
			return true;
		}
		if (!expect(p_value, Variant::OBJECT, "expected Object", p_path)) {
			return false;
		}
		const Object *object = p_value.get_validated_object();
		if (!object) {
			const ObjectID id = p_value;
			if (id.is_valid()) {
				return fail("the Object was freed", p_path, RNErrorCode::OBJECT_GONE);
			}
			r_value = Variant();
			return p_schema.nullable || fail("value is null", p_path);
		}
		if (target == RNValueTarget::TO_JAVASCRIPT) {
			r_value = rn_object_wrapper(object_handle(object));
		}
		return true;
	}
};

} // namespace

Dictionary rn_object_wrapper(const String &p_handle) {
	Dictionary wrapper;
	wrapper["$godot"] = "Object";
	wrapper["handle"] = p_handle;
	return wrapper;
}

bool rn_is_object_wrapper(const Variant &p_value) {
	if (p_value.get_type() != Variant::DICTIONARY) {
		return false;
	}
	const Dictionary wrapper = p_value;
	return wrapper.size() == 2 && wrapper.get("$godot", Variant()) == Variant("Object") && wrapper.get("handle", Variant()).get_type() == Variant::STRING;
}

bool rn_convert_native_value(const Variant &p_value, const RNValueSchema &p_schema, RNValueTarget p_target, Variant &r_value, RNError &r_error, const String &p_path) {
	return ValueConverter{ p_target, r_error }.convert(p_value, p_schema, 0, RNPath(p_path), r_value);
}

bool rn_validate_native_value(const Variant &p_value, const RNValueSchema &p_schema, RNError &r_error, const String &p_path) {
	Variant ignored;
	return rn_convert_native_value(p_value, p_schema, RNValueTarget::CHECK, ignored, r_error, p_path);
}

namespace {

bool check_options(const Dictionary &p_definition, RNValueType p_type, bool p_field, RNError &r_error, const String &p_path) {
	for (const Variant &key : p_definition.keys()) {
		if (!string_key(key)) {
			return fail(r_error, "schema keys must be strings", p_path);
		}
		const String option = key;
		const bool allowed = option == "type" || option == "nullable" ||
				(p_type == RNValueType::ARRAY && option == "element") ||
				(p_type == RNValueType::RECORD && (option == "fields" || option == "closed")) ||
				(p_type == RNValueType::RECT2 && option == "allow_negative_size") ||
				(p_field && (option == "optional" || option == "default"));
		if (!allowed) {
			return fail(r_error, "unknown or misplaced schema option", p_path + "." + option);
		}
		if ((option == "nullable" || option == "closed" || option == "optional" || option == "allow_negative_size") && p_definition[key].get_type() != Variant::BOOL) {
			return fail(r_error, "schema flag must be boolean", p_path + "." + option);
		}
	}
	return true;
}

bool parse_schema(const Dictionary &p_definition, RNValueSchema &r_schema, RNError &r_error, const String &p_path, int p_depth, bool p_field = false) {
	if (p_depth > RN_MAX_VALUE_DEPTH) {
		return fail(r_error, vformat("schemas nest deeper than %d levels", RN_MAX_VALUE_DEPTH), p_path);
	}
	if (p_definition.get("type", Variant()).get_type() != Variant::STRING) {
		return fail(r_error, "type must be a string", p_path);
	}
	const String name = p_definition["type"];
	bool found = false;
	for (int type = int(RNValueType::NO_VALUE); type <= int(RNValueType::OBJECT); ++type) {
		if (type_name(RNValueType(type)) == name) {
			r_schema = RNValueSchema::value(RNValueType(type));
			found = true;
			break;
		}
	}
	if (!found) {
		return fail(r_error, "unknown schema type", p_path + ".type");
	}
	if (!check_options(p_definition, r_schema.type, p_field, r_error, p_path)) {
		return false;
	}
	r_schema.nullable = p_definition.get("nullable", false);
	r_schema.allow_negative_size = p_definition.get("allow_negative_size", false);
	if (r_schema.type == RNValueType::ARRAY) {
		if (p_definition.get("element", Variant()).get_type() != Variant::DICTIONARY) {
			return fail(r_error, "array requires an element schema", p_path);
		}
		r_schema.element = std::make_shared<RNValueSchema>();
		if (!parse_schema(p_definition["element"], *r_schema.element, r_error, p_path + ".element", p_depth + 1)) {
			return false;
		}
	}
	if (r_schema.type == RNValueType::RECORD) {
		if (p_definition.get("fields", Variant()).get_type() != Variant::DICTIONARY) {
			return fail(r_error, "record requires fields", p_path);
		}
		const Dictionary fields = p_definition["fields"];
		r_schema.closed = p_definition.get("closed", true);
		for (const Variant &field_name : fields.keys()) {
			if (!string_key(field_name) || String(field_name).is_empty() || fields[field_name].get_type() != Variant::DICTIONARY) {
				return fail(r_error, "invalid record field", p_path);
			}
			const Dictionary definition = fields[field_name];
			RNRecordFieldSchema field;
			field.name = StringName(field_name);
			field.value = std::make_shared<RNValueSchema>();
			if (!parse_schema(definition, *field.value, r_error, p_path + "." + String(field.name), p_depth + 1, true)) {
				return false;
			}
			field.optional = definition.get("optional", false);
			field.nullable = field.value->nullable;
			field.has_default = definition.has("default");
			if (field.has_default) {
				field.default_value = Variant(definition["default"]).duplicate(true);
			}
			r_schema.fields.push_back(field);
		}
	}
	return rn_validate_value_schema(r_schema, r_error, p_path);
}

} // namespace

bool rn_parse_value_schema(const Dictionary &p_definition, RNValueSchema &r_schema, RNError &r_error, const String &p_path) {
	RNValueSchema compiled;
	if (!parse_schema(p_definition, compiled, r_error, p_path, 0)) {
		return false;
	}
	r_schema = std::move(compiled);
	return true;
}
