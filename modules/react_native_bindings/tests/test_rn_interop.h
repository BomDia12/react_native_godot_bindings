#pragma once

#include "../interop/rn_resource_path.h"

#include "tests/test_macros.h"

namespace TestRNInterop {

TEST_CASE("[ReactNativeBindings][Interop] local resource paths are exact and confined") {
	String normalized;
	RNError error;
	CHECK(rn_normalize_local_resource_path("res://assets/./icon%2e%2e.png", normalized, error));
	CHECK(normalized == "res://assets/icon%2e%2e.png");
	for (const String &invalid : { String("/tmp/a"), String("file://a"), String("res://../a"), String("user://"), String("res://a\\b") }) {
		error = RNError();
		CHECK_FALSE(rn_normalize_local_resource_path(invalid, normalized, error));
		CHECK(error.code == RNErrorCode::VALIDATION);
	}
}

} // namespace TestRNInterop
