#pragma once

#include "core/os/os.h"
#include "scene/resources/font.h"

// The game test project's fonts, which scripts/run_cpp_tests.sh points at, since
// CI has no system fonts for Arabic or Hebrew.
inline Ref<FontFile> rn_test_font(const String &p_file) {
	const String path = OS::get_singleton()->get_environment("RN_TEST_FONTS").path_join(p_file);
	Ref<FontFile> font;
	font.instantiate();
	return font->load_dynamic_font(path) == OK ? font : Ref<FontFile>();
}
