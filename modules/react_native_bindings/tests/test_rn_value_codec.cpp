#include "../interop/rn_dynamic.h"
#include "../interop/rn_value_codec.h"
#include "support/rn_test_runtime.h"
#include "support/rn_upstream_test_macros.h"

#include "core/object/ref_counted.h"

#include <cmath>
#include <limits>

namespace TestRNValueCodec {

// Nests a value in arrays one by one, since a braced Array of one Array is a
// copy of it for some compilers.
Variant nested_in_arrays(const Variant &p_value, int p_depth) {
	Variant value = p_value;
	for (int i = 0; i < p_depth; ++i) {
		Array outer;
		outer.push_back(value);
		value = outer;
	}
	return value;
}

using namespace facebook;

const RNValueSchema DYNAMIC = RNValueSchema::value(RNValueType::DYNAMIC);

TEST_CASE("[ReactNativeBindings][ValueCodec] typed native values preserve lossless shapes") {
	RNError error;
	CHECK(rn_validate_native_value(int64_t(INT64_MAX), RNValueSchema::value(RNValueType::INT64), error, "integer"));
	CHECK(rn_validate_native_value(PackedByteArray({ 1, 2, 3 }), RNValueSchema::value(RNValueType::BYTES), error, "bytes"));
	CHECK(rn_validate_native_value(::Color(0.1, 0.2, 0.3, 0.4), RNValueSchema::value(RNValueType::COLOR), error, "color"));
	CHECK_FALSE(rn_validate_native_value(::Color(2, 0, 0, 1), RNValueSchema::value(RNValueType::COLOR), error, "color"));
	CHECK_FALSE(rn_validate_native_value(::Color(std::numeric_limits<float>::quiet_NaN(), 0, 0, 1), RNValueSchema::value(RNValueType::COLOR), error, "color"));
	CHECK_FALSE(rn_validate_native_value(Vector2(std::numeric_limits<float>::infinity(), 0), RNValueSchema::value(RNValueType::VECTOR2), error, "vector"));
	CHECK_FALSE(rn_validate_native_value(Rect2(0, 0, -1, 2), RNValueSchema::value(RNValueType::RECT2), error, "rect"));
}

TEST_CASE("[ReactNativeBindings][ValueCodec] native records reject non-string keys") {
	RNTestRuntime runtime;
	Dictionary record;
	record[int64_t(1)] = "numeric";
	record["1"] = "string";
	jsi::Value result;
	RNError error;
	CHECK_FALSE(RNValueCodec::to_js(runtime, record, DYNAMIC, result, error));
	CHECK(error.message.contains("record keys must be strings"));
}

TEST_CASE("[ReactNativeBindings][ValueCodec] empty object handles reject the entire conversion") {
	RNTestRuntime runtime;
	for (const char *source : { "({$godot: 'Object', handle: ''})", "({valid: 1, target: {$godot: 'Object', handle: ''}})" }) {
		const RNDecodedValue decoded = RNValueCodec::from_js(runtime, runtime.evaluate(source), DYNAMIC, "test");
		CHECK(decoded.error.code == RNErrorCode::VALIDATION);
		CHECK(decoded.error.message.contains("handle"));
	}
	const RNDecodedValue valid = RNValueCodec::from_js(runtime, runtime.evaluate("({$godot: 'Object', handle: 'opaque-token'})"), DYNAMIC, "test");
	REQUIRE(valid.ok());
	CHECK(String(valid.value) == "opaque-token");
}

TEST_CASE("[ReactNativeBindings][ValueCodec] oversized native strings preserve payload-limit errors") {
	RNTestRuntime runtime;
	jsi::Value result;
	RNError error;
	CHECK_FALSE(RNValueCodec::to_js(runtime, String("x").repeat(16 * 1024 * 1024 + 1), DYNAMIC, result, error));
	CHECK(error.code == RNErrorCode::LIMIT);
	CHECK(error.message.contains("maximum aggregate payload"));
	error = RNError();
	CHECK(RNValueCodec::to_js(runtime, String("valid"), DYNAMIC, result, error));
	CHECK(result.asString(runtime).utf8(runtime) == "valid");
}

TEST_CASE("[ReactNativeBindings][ValueCodec] dynamic safe integers retain native integer typing without rounding") {
	RNTestRuntime runtime;
	auto decode = [&runtime](const char *p_source) { return RNValueCodec::from_js(runtime, runtime.evaluate(p_source), DYNAMIC, "test").value; };
	CHECK(decode("7").get_type() == Variant::INT);
	CHECK(decode("7.5").get_type() == Variant::FLOAT);
	const Variant negative_zero = decode("-0");
	CHECK(negative_zero.get_type() == Variant::FLOAT);
	CHECK(std::signbit(double(negative_zero)));
	CHECK(decode("9007199254740992").get_type() == Variant::FLOAT);
}

TEST_CASE("[ReactNativeBindings][ValueCodec] values that can't cross as plain props are found by path") {
	Ref<RefCounted> object;
	object.instantiate();
	CHECK(rn_dynamic_unsupported_path(Dictionary({ { "player", object } }), "props") == "props.player");
	CHECK(rn_dynamic_unsupported_path(Dictionary({ { "items", Array({ 1, PackedByteArray({ 1, 2 }) }) } }), "props") == "props.items[1]");
	CHECK(rn_dynamic_unsupported_path(Dictionary({ { "id", int64_t(9007199254740993) } }), "props") == "props.id");
	CHECK(rn_dynamic_unsupported_path(Dictionary({ { "scores", Dictionary({ { 1, "first" } }) } }), "props") == "props.scores.1");
	CHECK(rn_dynamic_unsupported_path(Dictionary({ { "id", int64_t(9007199254740991) }, { "tint", Color(1, 0, 0) }, { "position", Vector2(1, 2) }, { "missing", Variant() }, { "tags", Array({ "a", 2.5 }) } }), "props").is_empty());
}

TEST_CASE("[ReactNativeBindings][ValueCodec] initial properties leave out values that can't cross") {
	const Dictionary properties({ { "label", "normal" }, { "data", PackedByteArray({ 1, 2 }) }, { 1, "numbered" } });
	ERR_PRINT_OFF;
	const Dictionary plain = rn_initial_properties(properties);
	ERR_PRINT_ON;
	CHECK(plain == Dictionary({ { "label", "normal" } }));
	CHECK(properties.has("data"));
}

TEST_CASE("[ReactNativeBindings][ValueCodec] large arrays of records round-trip, and errors name their path") {
	RNTestRuntime runtime;
	Array items;
	for (int i = 0; i < 4000; ++i) {
		items.push_back(Dictionary({ { "id", vformat("item-%d", i) }, { "name", vformat("Item %d", i) }, { "quantity", int64_t(i % 7) }, { "equipped", i % 2 == 0 } }));
	}
	jsi::Value value;
	RNError error;
	REQUIRE(RNValueCodec::to_js(runtime, items, DYNAMIC, value, error));
	const RNDecodedValue decoded = RNValueCodec::from_js(runtime, value, DYNAMIC, "test");
	REQUIRE(decoded.ok());
	CHECK(decoded.value == Variant(items));
	Dictionary last = items[3999];
	last["name"] = RID();
	CHECK_FALSE(RNValueCodec::to_js(runtime, items, DYNAMIC, value, error));
	CHECK(error.path == "value[3999]");
}

TEST_CASE("[ReactNativeBindings][ValueCodec] configured limits fail a conversion instead of truncating it") {
	RNTestRuntime runtime;
	const RNConversionLimits defaults = RNConversionLimits::configured();
	RNConversionLimits shallow = defaults;
	shallow.max_depth = 4;
	RNConversionLimits::configure(shallow);
	const RNDecodedValue deep = RNValueCodec::from_js(runtime, runtime.evaluate("[[[[[1]]]]]"), DYNAMIC, "test");
	CHECK(deep.error.code == RNErrorCode::LIMIT);
	CHECK(deep.error.path == "value[0][0][0][0][0]");
	const RNDecodedValue fits = RNValueCodec::from_js(runtime, runtime.evaluate("[[[[1]]]]"), DYNAMIC, "test");
	CHECK(fits.ok());
	CHECK(fits.value == nested_in_arrays(int64_t(1), 4));
	const Variant nested = nested_in_arrays(1, 5);
	ERR_PRINT_OFF;
	const Dictionary properties = rn_initial_properties(Dictionary({ { "deep", nested }, { "label", "kept" } }));
	ERR_PRINT_ON;
	CHECK(properties == Dictionary({ { "label", "kept" } }));
	RNConversionLimits::configure(defaults);
}

} // namespace TestRNValueCodec

void rn_force_link_value_codec_tests() {}
