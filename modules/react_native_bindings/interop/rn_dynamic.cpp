#include "rn_dynamic.h"

#include "rn_error.h"
#include "rn_value_codec.h"

#include "core/math/color.h"
#include "core/math/vector2.h"
#include "core/math/vector3.h"
#include "core/variant/array.h"
#include "core/variant/dictionary.h"

namespace {

bool is_string_key(const Variant &p_key) {
	return p_key.get_type() == Variant::STRING || p_key.get_type() == Variant::STRING_NAME;
}

// The first place where p_value nests deeper or holds more entries than the
// react_native/interop limits allow, or an empty string.
String limit_path(const Variant &p_value, const String &p_path, const RNConversionLimits &p_limits, uint32_t p_depth = 0) {
	if (p_depth > p_limits.max_depth) {
		return p_path;
	}
	if (p_value.get_type() == Variant::ARRAY) {
		const Array array = p_value;
		if (uint32_t(array.size()) > p_limits.max_container_entries) {
			return p_path;
		}
		for (int i = 0; i < array.size(); ++i) {
			const String path = limit_path(array[i], vformat("%s[%d]", p_path, i), p_limits, p_depth + 1);
			if (!path.is_empty()) {
				return path;
			}
		}
	} else if (p_value.get_type() == Variant::DICTIONARY) {
		const Dictionary dictionary = p_value;
		if (uint32_t(dictionary.size()) > p_limits.max_container_entries) {
			return p_path;
		}
		for (const Variant &key : dictionary.keys()) {
			const String path = limit_path(dictionary[key], p_path + "." + String(key), p_limits, p_depth + 1);
			if (!path.is_empty()) {
				return path;
			}
		}
	}
	return String();
}

} // namespace

Variant rn_variant_from_dynamic(const folly::dynamic &p_value) {
	switch (p_value.type()) {
		case folly::dynamic::BOOL:
			return p_value.getBool();
		case folly::dynamic::INT64:
			return p_value.getInt();
		case folly::dynamic::DOUBLE:
			return p_value.getDouble();
		case folly::dynamic::STRING:
			return String::utf8(p_value.getString().c_str());
		case folly::dynamic::ARRAY: {
			Array array;
			for (const folly::dynamic &item : p_value) {
				array.push_back(rn_variant_from_dynamic(item));
			}
			return array;
		}
		case folly::dynamic::OBJECT: {
			Dictionary dictionary;
			for (const auto &[key, value] : p_value.items()) {
				dictionary[String::utf8(key.asString().c_str())] = rn_variant_from_dynamic(value);
			}
			return dictionary;
		}
		default:
			return Variant();
	}
}

Variant rn_typed_variant_from_dynamic(const folly::dynamic &p_value) {
	if (p_value.isArray()) {
		Array array;
		for (const folly::dynamic &item : p_value) {
			array.push_back(rn_typed_variant_from_dynamic(item));
		}
		return array;
	}
	if (!p_value.isObject()) {
		return rn_variant_from_dynamic(p_value);
	}
	const auto wrapper = p_value.find("$godot");
	if (wrapper == p_value.items().end() || !wrapper->second.isString()) {
		Dictionary dictionary;
		for (const auto &[key, value] : p_value.items()) {
			dictionary[String::utf8(key.asString().c_str())] = rn_typed_variant_from_dynamic(value);
		}
		return dictionary;
	}
	const auto number = [&p_value](const char *p_key, double p_default = 0) {
		const folly::dynamic *found = p_value.get_ptr(p_key);
		return found && found->isNumber() ? found->asDouble() : p_default;
	};
	const std::string type = wrapper->second.getString();
	if (type == "Color") {
		return Color(number("r"), number("g"), number("b"), number("a", 1));
	}
	if (type == "Vector2") {
		return Vector2(number("x"), number("y"));
	}
	if (type == "Vector3") {
		return Vector3(number("x"), number("y"), number("z"));
	}
	return rn_variant_from_dynamic(p_value);
}

folly::dynamic rn_dynamic_from_variant(const Variant &p_value) {
	switch (p_value.get_type()) {
		case Variant::BOOL:
			return bool(p_value);
		case Variant::INT:
			return int64_t(p_value);
		case Variant::FLOAT:
			return double(p_value);
		case Variant::STRING:
		case Variant::STRING_NAME:
			return String(p_value).utf8().get_data();
		case Variant::ARRAY: {
			folly::dynamic array = folly::dynamic::array();
			for (const Variant &item : Array(p_value)) {
				array.push_back(rn_dynamic_from_variant(item));
			}
			return array;
		}
		case Variant::DICTIONARY: {
			folly::dynamic object = folly::dynamic::object();
			const Dictionary dictionary = p_value;
			for (const Variant &key : dictionary.keys()) {
				object[String(key).utf8().get_data()] = rn_dynamic_from_variant(dictionary[key]);
			}
			return object;
		}
		// The same wrappers that react-native-godot/values builds and the value codec reads.
		case Variant::COLOR: {
			const Color color = p_value;
			return folly::dynamic::object("$godot", "Color")("r", color.r)("g", color.g)("b", color.b)("a", color.a);
		}
		case Variant::VECTOR2: {
			const Vector2 vector = p_value;
			return folly::dynamic::object("$godot", "Vector2")("x", vector.x)("y", vector.y);
		}
		case Variant::VECTOR3: {
			const Vector3 vector = p_value;
			return folly::dynamic::object("$godot", "Vector3")("x", vector.x)("y", vector.y)("z", vector.z);
		}
		case Variant::RECT2: {
			const Rect2 rect = p_value;
			return folly::dynamic::object("$godot", "Rect2")("x", rect.position.x)("y", rect.position.y)("width", rect.size.x)("height", rect.size.y);
		}
		case Variant::TRANSFORM2D: {
			const Transform2D transform = p_value;
			return folly::dynamic::object("$godot", "Transform2D")("xx", transform.columns[0].x)("xy", transform.columns[0].y)("yx", transform.columns[1].x)("yy", transform.columns[1].y)("ox", transform.columns[2].x)("oy", transform.columns[2].y);
		}
		default:
			return nullptr;
	}
}

String rn_dynamic_unsupported_path(const Variant &p_value, const String &p_path) {
	constexpr int64_t MAX_SAFE_INTEGER = 9007199254740991;
	switch (p_value.get_type()) {
		case Variant::NIL:
			return String();
		case Variant::INT: {
			const int64_t value = p_value;
			return value > MAX_SAFE_INTEGER || value < -MAX_SAFE_INTEGER ? p_path : String();
		}
		case Variant::ARRAY: {
			const Array array = p_value;
			for (int i = 0; i < array.size(); ++i) {
				const String path = rn_dynamic_unsupported_path(array[i], vformat("%s[%d]", p_path, i));
				if (!path.is_empty()) {
					return path;
				}
			}
			return String();
		}
		case Variant::DICTIONARY: {
			const Dictionary dictionary = p_value;
			for (const Variant &key : dictionary.keys()) {
				if (!is_string_key(key)) {
					return p_path + "." + String(key);
				}
				const String path = rn_dynamic_unsupported_path(dictionary[key], p_path + "." + String(key));
				if (!path.is_empty()) {
					return path;
				}
			}
			return String();
		}
		default:
			return rn_dynamic_from_variant(p_value).isNull() ? p_path : String();
	}
}

Dictionary rn_initial_properties(const Dictionary &p_properties) {
	Dictionary properties = p_properties.duplicate();
	const RNConversionLimits limits = RNConversionLimits::configured();
	for (const Variant &key : p_properties.keys()) {
		const String over_limit = is_string_key(key) ? limit_path(p_properties[key], key, limits) : String();
		if (!over_limit.is_empty()) {
			ERR_PRINT(vformat("%s: the initial property %s exceeds the react_native/interop limits, so the surface starts without %s.", RNErrorCode::LIMIT, over_limit, key));
			properties.erase(key);
			continue;
		}
		const String path = is_string_key(key) ? rn_dynamic_unsupported_path(p_properties[key], key) : String(key);
		if (!path.is_empty()) {
			ERR_PRINT(vformat("The initial property %s can't be passed to React Native, so the surface starts without %s.", path, key));
			properties.erase(key);
		}
	}
	return properties;
}
