#pragma once

#include "rn_error.h"

#include "core/string/string_name.h"
#include "core/templates/vector.h"
#include "core/variant/variant.h"

#include <memory>

// How deeply values and schemas nest. A cyclic value fails at this depth.
constexpr int RN_MAX_VALUE_DEPTH = 100;

enum class RNValueType {
	NO_VALUE,
	DYNAMIC,
	NULL_VALUE,
	BOOL,
	FLOAT,
	INTEGER,
	STRING,
	ARRAY,
	RECORD,
	BYTES,
	INT64,
	COLOR,
	VECTOR2,
	VECTOR3,
	RECT2,
	TRANSFORM2D,
	OBJECT,
};

struct RNValueSchema;

struct RNRecordFieldSchema {
	StringName name;
	std::shared_ptr<RNValueSchema> value;
	bool optional = false;
	bool nullable = false;
	bool has_default = false;
	Variant default_value;
};

struct RNValueSchema {
	RNValueType type = RNValueType::DYNAMIC;
	std::shared_ptr<RNValueSchema> element;
	Vector<RNRecordFieldSchema> fields;
	bool closed = true;
	bool nullable = false;
	bool allow_negative_size = false;

	static RNValueSchema value(RNValueType p_type);
	static RNValueSchema array(const RNValueSchema &p_element);
	static RNValueSchema record(const Vector<RNRecordFieldSchema> &p_fields, bool p_closed = true);
};

struct RNArgumentSchema {
	StringName name;
	RNValueSchema value;
	bool optional = false;
	bool nullable = false;
	bool has_default = false;
	Variant default_value;
};

enum class RNCallMode {
	SYNC,
	ASYNC,
};

struct RNMethodSchema {
	StringName name;
	Vector<RNArgumentSchema> arguments;
	RNValueSchema result = RNValueSchema::value(RNValueType::NO_VALUE);
	RNCallMode mode = RNCallMode::SYNC;
};

bool rn_validate_value_schema(const RNValueSchema &p_schema, RNError &r_error, const String &p_path = "schema");
bool rn_parse_value_schema(const Dictionary &p_definition, RNValueSchema &r_schema, RNError &r_error, const String &p_path = "schema");
bool rn_validate_method_schema(const RNMethodSchema &p_schema, RNError &r_error, const String &p_path = "method");

// What a value matching its schema becomes. Every target but CHECK builds a deep
// copy with the defaults of missing record fields filled in.
enum class RNValueTarget {
	CHECK,
	WITH_DEFAULTS,
	// Objects become {$godot: 'Object', handle} and int64 values {$godot: 'int64', value}.
	TO_JAVASCRIPT,
	// Object wrappers from JavaScript become their Objects.
	FROM_JAVASCRIPT,
};

// How an Object crosses to and from JavaScript: {$godot: 'Object', handle},
// where the handle is its instance ID.
Dictionary rn_object_wrapper(const String &p_handle);
bool rn_is_object_wrapper(const Variant &p_value);

bool rn_convert_native_value(const Variant &p_value, const RNValueSchema &p_schema, RNValueTarget p_target, Variant &r_value, RNError &r_error, const String &p_path = "value");
bool rn_validate_native_value(const Variant &p_value, const RNValueSchema &p_schema, RNError &r_error, const String &p_path);
