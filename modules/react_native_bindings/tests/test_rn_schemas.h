#pragma once

#include "../interop/rn_schema.h"

#include "tests/test_macros.h"

#include <limits>

namespace TestRNSchemas {

TEST_CASE("[ReactNativeBindings][Schema] closed records validate exact native fields") {
	RNRecordFieldSchema value;
	value.name = "value";
	value.value = std::make_shared<RNValueSchema>(RNValueSchema::value(RNValueType::FLOAT));
	RNValueSchema schema = RNValueSchema::record({ value });
	RNError error;
	CHECK(rn_validate_value_schema(schema, error));
	Dictionary valid;
	valid["value"] = 1.5;
	CHECK(rn_validate_native_value(valid, schema, error, "record"));
	Dictionary extra = valid.duplicate();
	extra["unexpected"] = true;
	CHECK_FALSE(rn_validate_native_value(extra, schema, error, "record"));
	CHECK(error.code == RNErrorCode::VALIDATION);
}

TEST_CASE("[ReactNativeBindings][Schema] invalid defaults fail registration validation") {
	RNArgumentSchema argument;
	argument.name = "count";
	argument.value = RNValueSchema::value(RNValueType::INTEGER);
	argument.has_default = true;
	argument.default_value = 1.5;
	RNMethodSchema method;
	method.name = "invalid";
	method.arguments.push_back(argument);
	RNError error;
	CHECK_FALSE(rn_validate_method_schema(method, error));
}

TEST_CASE("[ReactNativeBindings][Schema] integer defaults respect the JavaScript safe-integer range") {
	constexpr int64_t MAX_SAFE_INTEGER = 9007199254740991;
	for (int64_t value : { -MAX_SAFE_INTEGER, MAX_SAFE_INTEGER, -MAX_SAFE_INTEGER - 1, MAX_SAFE_INTEGER + 1, std::numeric_limits<int64_t>::min(), std::numeric_limits<int64_t>::max() }) {
		const Variant native_value(value);
		CHECK(int64_t(native_value) == value);
		const bool safe = value >= -MAX_SAFE_INTEGER && value <= MAX_SAFE_INTEGER;
		RNArgumentSchema argument;
		argument.name = "count";
		argument.value = RNValueSchema::value(RNValueType::INTEGER);
		argument.has_default = true;
		argument.default_value = native_value;
		RNMethodSchema method;
		method.name = "count";
		method.arguments.push_back(argument);
		RNError error;
		CHECK(rn_validate_method_schema(method, error) == safe);
		if (!safe) {
			CHECK(error.code == RNErrorCode::VALIDATION);
			CHECK(error.path == "method.args.count.default");
		}

		RNRecordFieldSchema field;
		field.name = "count";
		field.value = std::make_shared<RNValueSchema>(argument.value);
		field.has_default = true;
		field.default_value = native_value;
		error = RNError();
		CHECK(rn_validate_value_schema(RNValueSchema::record({ field }), error) == safe);
		CHECK(rn_validate_native_value(native_value, RNValueSchema::value(RNValueType::INT64), error, "integer"));
	}
}

TEST_CASE("[ReactNativeBindings][Schema] null defaults honor argument and record-field nullability") {
	for (bool value_nullable : { false, true }) {
		for (bool member_nullable : { false, true }) {
			RNArgumentSchema argument;
			argument.name = "value";
			argument.value = RNValueSchema::value(RNValueType::INTEGER);
			argument.value.nullable = value_nullable;
			argument.nullable = member_nullable;
			argument.has_default = true;
			RNMethodSchema method;
			method.name = "nullable";
			method.arguments.push_back(argument);
			RNError error;
			CHECK(rn_validate_method_schema(method, error) == (value_nullable || member_nullable));

			RNRecordFieldSchema field;
			field.name = "value";
			field.value = std::make_shared<RNValueSchema>(argument.value);
			field.nullable = member_nullable;
			field.has_default = true;
			error = RNError();
			CHECK(rn_validate_value_schema(RNValueSchema::record({ field }), error) == (value_nullable || member_nullable));
		}
	}
}

RNRecordFieldSchema inventory_field(const StringName &p_name, RNValueType p_type, bool p_optional = false) {
	RNRecordFieldSchema field;
	field.name = p_name;
	field.value = std::make_shared<RNValueSchema>(RNValueSchema::value(p_type));
	field.optional = p_optional;
	return field;
}

RNValueSchema inventory_item_schema(bool p_closed = true, bool p_optional_equipped = false) {
	return RNValueSchema::record({ inventory_field("id", RNValueType::STRING), inventory_field("title", RNValueType::STRING),
										 inventory_field("quantity", RNValueType::INTEGER), inventory_field("equipped", RNValueType::BOOL, p_optional_equipped) },
			p_closed);
}

RNValueSchema inventory_schema() {
	RNRecordFieldSchema items;
	items.name = "items";
	items.value = std::make_shared<RNValueSchema>(RNValueSchema::array(inventory_item_schema()));
	return RNValueSchema::record({ items, inventory_field("revision", RNValueType::INTEGER), inventory_field("title", RNValueType::STRING) });
}

Dictionary inventory_item(int p_index) {
	Dictionary item;
	item["id"] = vformat("item-%d", p_index);
	item["title"] = vformat("Item %d", p_index);
	item["quantity"] = 1;
	item["equipped"] = false;
	return item;
}

Dictionary inventory_state() {
	Array items;
	for (int i = 0; i < 100; ++i) {
		items.push_back(inventory_item(i));
	}
	Dictionary state;
	state["items"] = items;
	state["revision"] = 1;
	state["title"] = "Inventory";
	return state;
}

// Checked String constructors turn NUL and invalid code points into U+FFFD.
String raw_string(const Vector<char32_t> &p_characters) {
	String text;
	text.resize_uninitialized(p_characters.size() + 1);
	char32_t *characters = text.ptrw();
	for (int i = 0; i < p_characters.size(); ++i) {
		characters[i] = p_characters[i];
	}
	characters[p_characters.size()] = 0;
	return text;
}

TEST_CASE("[ReactNativeBindings][Schema] native values report the path and field that fail") {
	const RNValueSchema schema = inventory_schema();
	RNError error;
	CHECK(rn_validate_native_value(inventory_state(), schema, error, "value"));

	Dictionary state_name_keys = inventory_state();
	Dictionary item;
	item[StringName("id")] = "potion";
	item[StringName("title")] = "Health potion";
	item[StringName("quantity")] = 3;
	item[StringName("equipped")] = false;
	Array name_key_items = state_name_keys["items"];
	name_key_items[0] = item;
	CHECK(rn_validate_native_value(state_name_keys, schema, error, "value"));

	Dictionary wrong_type = inventory_state();
	Array wrong_items = wrong_type["items"];
	Dictionary wrong_item = wrong_items[3];
	wrong_item["quantity"] = "1";
	CHECK_FALSE(rn_validate_native_value(wrong_type, schema, error, "value"));
	CHECK(error.code == RNErrorCode::VALIDATION);
	CHECK(error.path == "value.items[3].quantity");

	Dictionary unlisted = inventory_state();
	Array unlisted_items = unlisted["items"];
	Dictionary unlisted_item = unlisted_items[0];
	unlisted_item["extra"] = true;
	error = RNError();
	CHECK_FALSE(rn_validate_native_value(unlisted, schema, error, "value"));
	CHECK(error.message == "unlisted field 'extra'");
	CHECK(error.path == "value.items[0]");
	CHECK(rn_validate_native_value(unlisted_item, inventory_item_schema(false), error, "item"));

	Dictionary missing = inventory_item(0);
	missing.erase("title");
	error = RNError();
	CHECK_FALSE(rn_validate_native_value(missing, inventory_item_schema(), error, "item"));
	CHECK(error.message == "missing required field 'title'");
}

TEST_CASE("[ReactNativeBindings][Schema] a closed record's extra key fails even when an optional field is left out") {
	Dictionary item = inventory_item(0);
	item.erase("equipped");
	RNError error;
	CHECK(rn_validate_native_value(item, inventory_item_schema(true, true), error, "item"));
	item["extra"] = true;
	CHECK_FALSE(rn_validate_native_value(item, inventory_item_schema(true, true), error, "item"));
	CHECK(error.message == "unlisted field 'extra'");
}

TEST_CASE("[ReactNativeBindings][Schema] native payloads count every UTF-8 width to the byte") {
	constexpr int64_t LIMIT = 16 * 1024 * 1024;
	// Code points on both sides of each width boundary: 2, 3, 3 and 4 bytes.
	const String widths = U"\u07ff\u0800\uffff\U00010000";
	String text = widths.repeat(LIMIT / 12) + String("a").repeat(LIMIT % 12);
	const RNValueSchema schema = RNValueSchema::value(RNValueType::STRING);
	RNError error;
	CHECK(rn_validate_native_value(text, schema, error, "value"));
	text += "a";
	CHECK_FALSE(rn_validate_native_value(text, schema, error, "value"));
	CHECK(error.code == RNErrorCode::LIMIT);
}

TEST_CASE("[ReactNativeBindings][Schema] native strings can't hold a NUL") {
	Dictionary item = inventory_item(0);
	item["title"] = raw_string({ U'a', 0, U'b' });
	RNError error;
	CHECK_FALSE(rn_validate_native_value(item, inventory_item_schema(), error, "item"));
	CHECK(error.message == "native string contains NUL");
	CHECK(error.path == "item");
}

TEST_CASE("[ReactNativeBindings][Schema] object capabilities can't hold a NUL") {
	Dictionary definition;
	definition["type"] = "Object";
	definition["capability"] = raw_string({ U'E', 0, U'x' });
	RNValueSchema schema;
	RNError error;
	CHECK_FALSE(rn_parse_value_schema(definition, schema, error));
	CHECK(error.message == "capability must be a nonempty string");
	definition["capability"] = "Enemy";
	CHECK(rn_parse_value_schema(definition, schema, error));
}

} // namespace TestRNSchemas
