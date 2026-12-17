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
	CHECK_FALSE(RNValueCodec::to_js(runtime, record, result, error));
	CHECK(error.message.contains("record keys must be strings"));
}

TEST_CASE("[ReactNativeBindings][ValueCodec] Object wrappers decode only where a schema resolves them") {
	RNTestRuntime runtime;
	const RNDecodedValue message = RNValueCodec::from_js(runtime, runtime.evaluate("({valid: 1, target: {$godot: 'Object', handle: '5'}})"), "test");
	CHECK(message.error.code == RNErrorCode::VALIDATION);
	CHECK(message.error.message.contains("schema"));
	CHECK(message.error.path == "value.target");

	for (const char *source : { "({$godot: 'Object', handle: ''})", "({valid: 1, target: {$godot: 'Object', handle: ''}})" }) {
		const RNDecodedValue decoded = RNValueCodec::from_js(runtime, runtime.evaluate(source), "test", "value", RNObjectWrappers::KEPT);
		CHECK(decoded.error.code == RNErrorCode::VALIDATION);
		CHECK(decoded.error.message.contains("handle"));
	}
	const RNDecodedValue valid = RNValueCodec::from_js(runtime, runtime.evaluate("({$godot: 'Object', handle: 'opaque-token'})"), "test", "value", RNObjectWrappers::KEPT);
	REQUIRE(valid.ok());
	CHECK(valid.value == Variant(rn_object_wrapper("opaque-token")));
}

TEST_CASE("[ReactNativeBindings][ValueCodec] dynamic safe integers retain native integer typing without rounding") {
	RNTestRuntime runtime;
	auto decode = [&runtime](const char *p_source) { return RNValueCodec::from_js(runtime, runtime.evaluate(p_source), "test").value; };
	CHECK(decode("7").get_type() == Variant::INT);
	CHECK(decode("7.5").get_type() == Variant::FLOAT);
	const Variant negative_zero = decode("-0");
	CHECK(negative_zero.get_type() == Variant::FLOAT);
	CHECK(std::signbit(double(negative_zero)));
	CHECK(decode("9007199254740992").get_type() == Variant::FLOAT);
}

TEST_CASE("[ReactNativeBindings][ValueCodec] number schemas give GDScript floats for whole JavaScript numbers") {
	RNTestRuntime runtime;
	const RNDecodedValue decoded = RNValueCodec::from_js(runtime, runtime.evaluate("({amount: 3})"), "test");
	REQUIRE(decoded.ok());
	RNRecordFieldSchema amount;
	amount.name = "amount";
	amount.value = std::make_shared<RNValueSchema>(RNValueSchema::value(RNValueType::FLOAT));
	const RNValueSchema schema = RNValueSchema::record({ amount });
	Variant converted;
	RNError error;
	REQUIRE(rn_convert_native_value(decoded.value, schema, RNValueTarget::FROM_JAVASCRIPT, converted, error));
	CHECK(Dictionary(converted)["amount"].get_type() == Variant::FLOAT);
	CHECK(double(Dictionary(converted)["amount"]) == 3.0);
	REQUIRE(rn_convert_native_value(decoded.value, schema, RNValueTarget::WITH_DEFAULTS, converted, error));
	CHECK(Dictionary(converted)["amount"].get_type() == Variant::FLOAT);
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
	REQUIRE(RNValueCodec::to_js(runtime, items, value, error));
	const RNDecodedValue decoded = RNValueCodec::from_js(runtime, value, "test");
	REQUIRE(decoded.ok());
	CHECK(decoded.value == Variant(items));
	Dictionary last = items[3999];
	last["name"] = RID();
	CHECK_FALSE(RNValueCodec::to_js(runtime, items, value, error));
	CHECK(error.path == "value[3999].name");
}

TEST_CASE("[ReactNativeBindings][ValueCodec] values deeper than the nesting limit fail instead of truncating") {
	RNTestRuntime runtime;
	const std::string fits = String("[").repeat(RN_MAX_VALUE_DEPTH).utf8().get_data() + std::string("1") + String("]").repeat(RN_MAX_VALUE_DEPTH).utf8().get_data();
	const RNDecodedValue shallow = RNValueCodec::from_js(runtime, runtime.evaluate(fits.c_str()), "test");
	REQUIRE(shallow.ok());
	Variant innermost = shallow.value;
	for (int i = 0; i < RN_MAX_VALUE_DEPTH; ++i) {
		REQUIRE(innermost.get_type() == Variant::ARRAY);
		innermost = Array(innermost)[0];
	}
	CHECK(innermost == Variant(1));
	const RNDecodedValue deep = RNValueCodec::from_js(runtime, runtime.evaluate(("[" + fits + "]").c_str()), "test");
	CHECK(deep.error.code == RNErrorCode::LIMIT);
	CHECK(deep.error.path == "value" + String("[0]").repeat(RN_MAX_VALUE_DEPTH + 1));

	jsi::Value value;
	RNError error;
	CHECK(RNValueCodec::to_js(runtime, nested_in_arrays(1, RN_MAX_VALUE_DEPTH), value, error));
	CHECK_FALSE(RNValueCodec::to_js(runtime, nested_in_arrays(1, RN_MAX_VALUE_DEPTH + 1), value, error));
	CHECK(error.code == RNErrorCode::LIMIT);
	ERR_PRINT_OFF;
	const Dictionary properties = rn_initial_properties(Dictionary({ { "deep", nested_in_arrays(1, RN_MAX_VALUE_DEPTH + 1) }, { "label", "kept" } }));
	ERR_PRINT_ON;
	CHECK(properties == Dictionary({ { "label", "kept" } }));
}

TEST_CASE("[ReactNativeBindings][ValueCodec] values that contain themselves fail at once, and shared values still cross") {
	RNTestRuntime runtime;
	for (const char *source : { "(() => { const a = []; a.push(a); a.push(a); return a; })()", "(() => { const parent = {}; parent.child = {parent}; return parent; })()" }) {
		const RNDecodedValue cyclic = RNValueCodec::from_js(runtime, runtime.evaluate(source), "test");
		CHECK(cyclic.error.message.contains("contains itself"));
	}
	const RNDecodedValue shared = RNValueCodec::from_js(runtime, runtime.evaluate("(() => { const s = [1]; return [s, s]; })()"), "test");
	REQUIRE(shared.ok());
	CHECK(shared.value == Variant(Array({ Array({ 1 }), Array({ 1 }) })));

	Array twice;
	twice.push_back(twice);
	twice.push_back(twice);
	Dictionary parent;
	Dictionary child;
	child["parent"] = parent;
	parent["child"] = child;
	const RNValueSchema dynamic = RNValueSchema::value(RNValueType::DYNAMIC);
	for (const Variant &cyclic : { Variant(twice), Variant(parent) }) {
		jsi::Value value;
		RNError error;
		CHECK_FALSE(RNValueCodec::to_js(runtime, cyclic, value, error));
		CHECK(error.message.contains("contains itself"));
		Variant converted;
		CHECK_FALSE(rn_convert_native_value(cyclic, dynamic, RNValueTarget::TO_JAVASCRIPT, converted, error));
		CHECK(error.message.contains("contains itself"));
	}
	twice.clear();
	parent.clear();

	const Array inner({ 1 });
	jsi::Value value;
	RNError error;
	CHECK(RNValueCodec::to_js(runtime, Array({ inner, inner }), value, error));
	Variant converted;
	CHECK(rn_convert_native_value(Array({ inner, inner }), dynamic, RNValueTarget::CHECK, converted, error));
}

TEST_CASE("[ReactNativeBindings][ValueCodec] Objects cross only through a schema") {
	RNTestRuntime runtime;
	Ref<RefCounted> object;
	object.instantiate();
	jsi::Value value;
	RNError error;
	CHECK_FALSE(RNValueCodec::to_js(runtime, Array({ object }), value, error));
	CHECK(error.path == "value[0]");
	CHECK(RNValueCodec::to_js(runtime, StringName("name"), value, error));
	CHECK(value.asString(runtime).utf8(runtime) == "name");
}

RNValueSchema parse(const Dictionary &p_definition) {
	RNValueSchema schema;
	RNError error;
	CHECK_MESSAGE(rn_parse_value_schema(p_definition, schema, error), error.describe());
	return schema;
}

TEST_CASE("[ReactNativeBindings][ValueCodec] Object handles round-trip while their Object lives") {
	const RNValueSchema schema = parse(Dictionary({ { "type", "array" }, { "element", Dictionary({ { "type", "Object" }, { "nullable", true } }) } }));
	Object *object = memnew(Object);
	Variant exported;
	RNError error;
	REQUIRE(rn_convert_native_value(Array({ object, Variant() }), schema, RNValueTarget::TO_JAVASCRIPT, exported, error));
	const Dictionary wrapper = Array(exported)[0];
	CHECK(String(wrapper["$godot"]) == "Object");
	CHECK(Array(exported)[1].get_type() == Variant::NIL);

	Variant imported;
	REQUIRE(rn_convert_native_value(Array({ wrapper, Variant() }), schema, RNValueTarget::FROM_JAVASCRIPT, imported, error));
	CHECK(Object::cast_to<Object>(Array(imported)[0]) == object);
	for (const String &other : { String(wrapper["handle"]) + "0", "0" + String(wrapper["handle"]), String("ClimateSensor") }) {
		CHECK_FALSE(rn_convert_native_value(Array({ rn_object_wrapper(other) }), schema, RNValueTarget::FROM_JAVASCRIPT, imported, error));
		CHECK(error.code == RNErrorCode::OBJECT_GONE);
	}
	CHECK_FALSE(rn_convert_native_value(Array({ wrapper["handle"] }), schema, RNValueTarget::FROM_JAVASCRIPT, imported, error));
	CHECK(error.code == RNErrorCode::VALIDATION);
	CHECK_FALSE(rn_convert_native_value(wrapper, RNValueSchema::value(RNValueType::STRING), RNValueTarget::FROM_JAVASCRIPT, imported, error));
	CHECK_FALSE(rn_convert_native_value(wrapper, RNValueSchema::value(RNValueType::DYNAMIC), RNValueTarget::FROM_JAVASCRIPT, imported, error));
	CHECK(error.message.contains("schema"));

	memdelete(object);
	CHECK_FALSE(rn_convert_native_value(Array({ wrapper }), schema, RNValueTarget::FROM_JAVASCRIPT, imported, error));
	CHECK(error.code == RNErrorCode::OBJECT_GONE);
	CHECK(error.path == "value[0]");
}

TEST_CASE("[ReactNativeBindings][ValueCodec] schema conversion wraps int64 values and fills defaults") {
	const RNValueSchema schema = parse(Dictionary({ { "type", "record" }, { "fields", Dictionary({ { "wide", Dictionary({ { "type", "int64" } }) }, { "label", Dictionary({ { "type", "string" }, { "default", "none" } }) } }) } }));
	const Dictionary value({ { "wide", INT64_MAX } });
	Variant converted;
	RNError error;
	REQUIRE(rn_convert_native_value(value, schema, RNValueTarget::WITH_DEFAULTS, converted, error));
	CHECK(converted == Variant(Dictionary({ { "wide", INT64_MAX }, { "label", "none" } })));
	CHECK_FALSE(value.has("label"));
	REQUIRE(rn_convert_native_value(value, schema, RNValueTarget::TO_JAVASCRIPT, converted, error));
	CHECK(Dictionary(converted)["wide"] == Variant(Dictionary({ { "$godot", "int64" }, { "value", "9223372036854775807" } })));
	CHECK_FALSE(rn_convert_native_value(Dictionary({ { "wide", 1.5 } }), schema, RNValueTarget::CHECK, converted, error));
	CHECK(error.path == "value.wide");
}

} // namespace TestRNValueCodec

void rn_force_link_value_codec_tests() {}
