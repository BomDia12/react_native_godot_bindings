#include "rn_value_codec.h"

#include "../godot_compat.h"
#include "rn_value_path.h"

#include <jsi/jsi.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

namespace {

using namespace facebook;

constexpr double MAX_SAFE_INTEGER = 9007199254740991.0;

struct MathWrapper {
	Variant::Type type;
	const char *name;
	std::vector<const char *> fields;
};

const MathWrapper MATH_WRAPPERS[] = {
	{ Variant::COLOR, "Color", { "r", "g", "b", "a" } },
	{ Variant::VECTOR2, "Vector2", { "x", "y" } },
	{ Variant::VECTOR3, "Vector3", { "x", "y", "z" } },
	{ Variant::RECT2, "Rect2", { "x", "y", "width", "height" } },
	{ Variant::TRANSFORM2D, "Transform2D", { "xx", "xy", "yx", "yy", "ox", "oy" } },
};

const MathWrapper *math_wrapper(Variant::Type p_type) {
	for (const MathWrapper &wrapper : MATH_WRAPPERS) {
		if (wrapper.type == p_type) {
			return &wrapper;
		}
	}
	return nullptr;
}

std::vector<double> components(const Variant &p_value) {
	switch (p_value.get_type()) {
		case Variant::COLOR: {
			const Color value = p_value;
			return { value.r, value.g, value.b, value.a };
		}
		case Variant::VECTOR2: {
			const Vector2 value = p_value;
			return { value.x, value.y };
		}
		case Variant::VECTOR3: {
			const Vector3 value = p_value;
			return { value.x, value.y, value.z };
		}
		case Variant::RECT2: {
			const Rect2 value = p_value;
			return { value.position.x, value.position.y, value.size.x, value.size.y };
		}
		case Variant::TRANSFORM2D: {
			const Transform2D value = p_value;
			return { value.columns[0].x, value.columns[0].y, value.columns[1].x, value.columns[1].y, value.columns[2].x, value.columns[2].y };
		}
		default:
			return {};
	}
}

Variant from_components(Variant::Type p_type, const std::vector<double> &p_values) {
	const double *v = p_values.data();
	switch (p_type) {
		case Variant::COLOR:
			return Color(v[0], v[1], v[2], v[3]);
		case Variant::VECTOR2:
			return Vector2(v[0], v[1]);
		case Variant::VECTOR3:
			return Vector3(v[0], v[1], v[2]);
		case Variant::RECT2:
			return Rect2(v[0], v[1], v[2], v[3]);
		case Variant::TRANSFORM2D:
			return Transform2D(Vector2(v[0], v[1]), Vector2(v[2], v[3]), Vector2(v[4], v[5]));
		default:
			return Variant();
	}
}

String from_utf8(const std::string &p_value) {
	return String::utf8(p_value.data(), int(p_value.size()));
}

std::string to_utf8(const String &p_value) {
	const CharString utf8 = p_value.utf8();
	return std::string(utf8.get_data(), utf8.length());
}

bool parse_int64(const String &p_text, int64_t &r_value) {
	if (p_text.is_empty() || p_text == "-0" || (p_text.length() > 1 && p_text[0] == '0') || (p_text.length() > 2 && p_text[0] == '-' && p_text[1] == '0')) {
		return false;
	}
	const bool negative = p_text[0] == '-';
	const int start = negative ? 1 : 0;
	if (start == p_text.length()) {
		return false;
	}
	uint64_t magnitude = 0;
	const uint64_t limit = uint64_t(std::numeric_limits<int64_t>::max()) + (negative ? 1 : 0);
	for (int i = start; i < p_text.length(); ++i) {
		const char32_t character = p_text[i];
		if (character < '0' || character > '9') {
			return false;
		}
		const uint64_t digit = uint64_t(character - '0');
		if (magnitude > (limit - digit) / 10) {
			return false;
		}
		magnitude = magnitude * 10 + digit;
	}
	r_value = negative ? int64_t(0 - magnitude) : int64_t(magnitude);
	return true;
}

bool is_plain_object(jsi::Runtime &p_runtime, const jsi::Object &p_object) {
	jsi::Object object_constructor = p_runtime.global().getPropertyAsObject(p_runtime, "Object");
	jsi::Value prototype = object_constructor.getPropertyAsFunction(p_runtime, "getPrototypeOf").call(p_runtime, p_object);
	if (prototype.isNull()) {
		return true;
	}
	jsi::Value base = object_constructor.getProperty(p_runtime, "prototype");
	return prototype.isObject() && base.isObject() && jsi::Object::strictEquals(p_runtime, prototype.getObject(p_runtime), base.getObject(p_runtime));
}

struct Converter {
	jsi::Runtime &runtime;
	const String &operation;
	RNError &error;
	RNObjectWrappers objects = RNObjectWrappers::REJECTED;
	std::vector<jsi::Value> js_containers = {};
	std::vector<Variant> containers = {};

	bool fail(const String &p_message, const RNPath &p_path, const char *p_code = RNErrorCode::VALIDATION) {
		error = RNError::make(p_code, p_message, operation, p_path.text());
		return false;
	}

	bool within_depth(int p_depth, const RNPath &p_path) {
		return p_depth <= RN_MAX_VALUE_DEPTH || fail(vformat("values nest deeper than %d levels", RN_MAX_VALUE_DEPTH), p_path, RNErrorCode::LIMIT);
	}

	// JSON.stringify refuses containers that hold themselves, and so does the
	// conversion, which would otherwise walk every path through them.
	bool enter(const jsi::Object &p_container, const RNPath &p_path) {
		jsi::Value container(runtime, p_container);
		for (const jsi::Value &entered : js_containers) {
			if (jsi::Value::strictEquals(runtime, entered, container)) {
				return fail("a value contains itself", p_path);
			}
		}
		js_containers.push_back(std::move(container));
		return true;
	}

	bool enter(const Variant &p_container, const RNPath &p_path) {
		for (const Variant &entered : containers) {
			if (UtilityFunctions::is_same(entered, p_container)) {
				return fail("a value contains itself", p_path);
			}
		}
		containers.push_back(p_container);
		return true;
	}

	bool read_string(const jsi::Value &p_value, String &r_value, const RNPath &p_path) {
		if (!p_value.isString()) {
			return fail("expected string", p_path);
		}
		const std::string utf8 = p_value.getString(runtime).utf8(runtime);
		if (utf8.find('\0') != std::string::npos) {
			return fail("strings cannot contain an embedded NUL", p_path);
		}
		r_value = from_utf8(utf8);
		return true;
	}

	bool decode(const jsi::Value &p_value, int p_depth, const RNPath &p_path, Variant &r_value) {
		if (!within_depth(p_depth, p_path)) {
			return false;
		}
		if (p_value.isNull()) {
			r_value = Variant();
			return true;
		}
		if (p_value.isBool()) {
			r_value = p_value.getBool();
			return true;
		}
		if (p_value.isNumber()) {
			const double number = p_value.getNumber();
			if (!std::isfinite(number)) {
				return fail("number must be finite", p_path);
			}
			const bool integral = std::trunc(number) == number && std::abs(number) <= MAX_SAFE_INTEGER && !(number == 0 && std::signbit(number));
			r_value = integral ? Variant(int64_t(number)) : Variant(number);
			return true;
		}
		if (p_value.isString()) {
			String value;
			if (!read_string(p_value, value, p_path)) {
				return false;
			}
			r_value = value;
			return true;
		}
		if (p_value.isObject()) {
			return decode_object(p_value.getObject(runtime), p_depth, p_path, r_value);
		}
		if (p_value.isUndefined()) {
			return fail("undefined is not a value", p_path);
		}
		if (p_value.isBigInt()) {
			return fail("BigInt is unsupported; use the int64 wrapper", p_path);
		}
		return fail("symbols cannot be data", p_path);
	}

	bool decode_object(const jsi::Object &p_object, int p_depth, const RNPath &p_path, Variant &r_value) {
		if (p_object.isFunction(runtime)) {
			return fail("functions use dedicated callback members and cannot be data", p_path);
		}
		if (p_object.isHostObject(runtime)) {
			return fail("HostObjects cannot be data", p_path);
		}
		if (p_object.isUint8Array(runtime)) {
			return decode_bytes(p_object.asUint8Array(runtime), p_path, r_value);
		}
		if (p_object.isTypedArray(runtime)) {
			return fail("only Uint8Array is supported", p_path);
		}
		if (p_object.isArray(runtime)) {
			return decode_array(p_object.asArray(runtime), p_depth, p_path, r_value);
		}
		if (!is_plain_object(runtime, p_object)) {
			return fail("expected a plain record", p_path);
		}
		if (p_object.hasProperty(runtime, "$godot")) {
			String name;
			return read_string(p_object.getProperty(runtime, "$godot"), name, RNPath(p_path, String("$godot"))) && decode_wrapper(p_object, name, p_path, r_value);
		}
		return decode_record(p_object, p_depth, p_path, r_value);
	}

	bool decode_bytes(jsi::Uint8Array p_typed, const RNPath &p_path, Variant &r_value) {
		jsi::ArrayBuffer buffer = p_typed.buffer(runtime);
		if (buffer.detached(runtime)) {
			return fail("Uint8Array buffer is detached", p_path);
		}
		const size_t length = p_typed.byteLength(runtime);
		PackedByteArray bytes;
		bytes.resize(int64_t(length));
		if (length > 0) {
			std::memcpy(bytes.ptrw(), buffer.data(runtime) + p_typed.byteOffset(runtime), length);
		}
		r_value = bytes;
		return true;
	}

	bool decode_array(const jsi::Array &p_source, int p_depth, const RNPath &p_path, Variant &r_value) {
		if (!enter(p_source, p_path)) {
			return false;
		}
		const size_t count = p_source.size(runtime);
		Array result;
		result.resize(int(count));
		for (size_t i = 0; i < count; ++i) {
			const RNPath path(p_path, int64_t(i));
			const jsi::Value value = p_source.getValueAtIndex(runtime, i);
			if (value.isUndefined()) {
				return fail("array entries cannot be absent or undefined", path);
			}
			Variant decoded;
			if (!decode(value, p_depth + 1, path, decoded)) {
				return false;
			}
			result[int(i)] = decoded;
		}
		js_containers.pop_back();
		r_value = result;
		return true;
	}

	bool decode_record(const jsi::Object &p_object, int p_depth, const RNPath &p_path, Variant &r_value) {
		if (!enter(p_object, p_path)) {
			return false;
		}
		jsi::Array names = p_object.getPropertyNames(runtime);
		Dictionary result;
		for (size_t i = 0; i < names.size(runtime); ++i) {
			String key;
			if (!read_string(names.getValueAtIndex(runtime, i), key, p_path)) {
				return false;
			}
			Variant decoded;
			if (!decode(p_object.getProperty(runtime, to_utf8(key).c_str()), p_depth + 1, RNPath(p_path, key), decoded)) {
				return false;
			}
			result[key] = decoded;
		}
		js_containers.pop_back();
		r_value = result;
		return true;
	}

	bool decode_wrapper(const jsi::Object &p_object, const String &p_name, const RNPath &p_path, Variant &r_value) {
		if (p_name == "int64" || p_name == "Object") {
			const char *field = p_name == "int64" ? "value" : "handle";
			const String field_name = field;
			const RNPath path(p_path, field_name);
			String text;
			if (!read_string(p_object.getProperty(runtime, field), text, path)) {
				return false;
			}
			int64_t number = 0;
			if (p_name == "int64" && !parse_int64(text, number)) {
				return fail("int64 value must be a canonical signed decimal in range", path);
			}
			if (p_name == "int64") {
				r_value = number;
				return true;
			}
			if (objects == RNObjectWrappers::REJECTED) {
				return fail("Objects need a schema that declares them", p_path);
			}
			if (text.is_empty()) {
				return fail("handle must not be empty", path);
			}
			r_value = rn_object_wrapper(text);
			return true;
		}
		for (const MathWrapper &wrapper : MATH_WRAPPERS) {
			if (p_name != wrapper.name) {
				continue;
			}
			std::vector<double> values;
			for (const char *field : wrapper.fields) {
				const jsi::Value value = p_object.getProperty(runtime, field);
				if (!value.isNumber() || !std::isfinite(value.getNumber())) {
					return fail(vformat("'%s' must be a finite number", field), RNPath(p_path, String(field)));
				}
				values.push_back(value.getNumber());
			}
			r_value = from_components(wrapper.type, values);
			return true;
		}
		return fail(vformat("unknown Godot wrapper '%s'", p_name), p_path);
	}

	jsi::Object wrapper(const char *p_name) {
		jsi::Object result(runtime);
		result.setProperty(runtime, "$godot", jsi::String::createFromAscii(runtime, p_name));
		return result;
	}

	bool encode_string(const String &p_value, const RNPath &p_path, jsi::Value &r_value) {
		const std::string utf8 = to_utf8(p_value);
		if (utf8.find('\0') != std::string::npos) {
			return fail("strings cannot contain an embedded NUL", p_path);
		}
		r_value = jsi::String::createFromUtf8(runtime, utf8);
		return true;
	}

	bool encode(const Variant &p_value, int p_depth, const RNPath &p_path, jsi::Value &r_value) {
		if (!within_depth(p_depth, p_path)) {
			return false;
		}
		switch (p_value.get_type()) {
			case Variant::NIL:
				r_value = jsi::Value::null();
				return true;
			case Variant::BOOL:
				r_value = jsi::Value(bool(p_value));
				return true;
			case Variant::INT: {
				const int64_t value = p_value;
				if (std::abs(double(value)) <= MAX_SAFE_INTEGER) {
					r_value = jsi::Value(double(value));
					return true;
				}
				jsi::Object result = wrapper("int64");
				result.setProperty(runtime, "value", jsi::String::createFromAscii(runtime, String::num_int64(value).ascii().get_data()));
				r_value = jsi::Value(runtime, result);
				return true;
			}
			case Variant::FLOAT:
				if (!std::isfinite(double(p_value))) {
					return fail("number must be finite", p_path);
				}
				r_value = jsi::Value(double(p_value));
				return true;
			case Variant::STRING:
			case Variant::STRING_NAME:
				return encode_string(p_value, p_path, r_value);
			case Variant::ARRAY:
				return encode_array(p_value, p_depth, p_path, r_value);
			case Variant::DICTIONARY:
				return encode_record(p_value, p_depth, p_path, r_value);
			case Variant::PACKED_BYTE_ARRAY: {
				const PackedByteArray bytes = p_value;
				jsi::Uint8Array result(runtime, bytes.size());
				if (!bytes.is_empty()) {
					std::memcpy(result.buffer(runtime).data(runtime) + result.byteOffset(runtime), bytes.ptr(), bytes.size());
				}
				r_value = jsi::Value(runtime, result);
				return true;
			}
			default:
				return encode_math(p_value, p_path, r_value);
		}
	}

	bool encode_array(const Array &p_source, int p_depth, const RNPath &p_path, jsi::Value &r_value) {
		if (!enter(p_source, p_path)) {
			return false;
		}
		jsi::Array result(runtime, p_source.size());
		for (int i = 0; i < p_source.size(); ++i) {
			jsi::Value value;
			if (!encode(p_source[i], p_depth + 1, RNPath(p_path, int64_t(i)), value)) {
				return false;
			}
			result.setValueAtIndex(runtime, i, std::move(value));
		}
		containers.pop_back();
		r_value = jsi::Value(runtime, result);
		return true;
	}

	bool encode_record(const Dictionary &p_source, int p_depth, const RNPath &p_path, jsi::Value &r_value) {
		if (!enter(p_source, p_path)) {
			return false;
		}
		jsi::Object result(runtime);
		for (const Variant &key : p_source.keys()) {
			if (key.get_type() != Variant::STRING && key.get_type() != Variant::STRING_NAME) {
				return fail("record keys must be strings", p_path);
			}
			const String name = key;
			if (rn_has_char(name, '\0')) {
				return fail("record keys cannot contain an embedded NUL", p_path);
			}
			jsi::Value value;
			if (!encode(p_source[key], p_depth + 1, RNPath(p_path, name), value)) {
				return false;
			}
			result.setProperty(runtime, to_utf8(name).c_str(), std::move(value));
		}
		containers.pop_back();
		r_value = jsi::Value(runtime, result);
		return true;
	}

	bool encode_math(const Variant &p_value, const RNPath &p_path, jsi::Value &r_value) {
		const MathWrapper *math = math_wrapper(p_value.get_type());
		if (!math) {
			return fail(vformat("%s values can't cross to JavaScript", Variant::get_type_name(p_value.get_type())), p_path);
		}
		const std::vector<double> values = components(p_value);
		jsi::Object result = wrapper(math->name);
		for (size_t i = 0; i < values.size(); ++i) {
			if (!std::isfinite(values[i])) {
				return fail(vformat("%s components must be finite", math->name), p_path);
			}
			result.setProperty(runtime, math->fields[i], values[i]);
		}
		r_value = jsi::Value(runtime, result);
		return true;
	}
};

} // namespace

RNDecodedValue RNValueCodec::from_js(jsi::Runtime &p_runtime, const jsi::Value &p_value, const String &p_operation, const String &p_path, RNObjectWrappers p_objects) {
	RNDecodedValue result;
	Converter{ p_runtime, p_operation, result.error, p_objects }.decode(p_value, 0, RNPath(p_path), result.value);
	return result;
}

bool RNValueCodec::to_js(jsi::Runtime &p_runtime, const Variant &p_value, jsi::Value &r_value, RNError &r_error, const String &p_operation, const String &p_path) {
	return Converter{ p_runtime, p_operation, r_error }.encode(p_value, 0, RNPath(p_path), r_value);
}
