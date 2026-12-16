#pragma once

#include "rn_schema.h"

#include "core/variant/variant.h"

#include <jsi/jsi.h>

struct RNDecodedValue {
	Variant value;
	RNError error;

	bool ok() const { return !error.is_set(); }
};

// Converts a value completely or reports where it failed. The typed wrappers of
// react-native-godot/values carry int64 and the math types; an Object wrapper
// becomes its handle, which a schema resolves.
class RNValueCodec {
public:
	static RNDecodedValue from_js(facebook::jsi::Runtime &p_runtime, const facebook::jsi::Value &p_value, const String &p_operation, const String &p_path = "value");
	static bool to_js(facebook::jsi::Runtime &p_runtime, const Variant &p_value, facebook::jsi::Value &r_value, RNError &r_error, const String &p_operation = String(), const String &p_path = "value");
};
