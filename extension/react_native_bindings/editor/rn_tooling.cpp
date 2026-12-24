#include "rn_tooling.h"

#ifdef TOOLS_ENABLED

#include "../godot_compat.h"
#include "../godot_editor_compat.h"

#include <godot_cpp/classes/editor_interface.hpp>
#include <godot_cpp/classes/editor_settings.hpp>
#include <godot_cpp/classes/file_access.hpp>

String rn_node_path() {
	return EditorInterface::get_singleton()->get_editor_settings()->get_setting("react_native/tooling/node_path");
}

String rn_project_root_path() {
	return ProjectSettings::get_singleton()->globalize_path(rn_global_get("react_native/project/root"));
}

String rn_package_path(const String &p_relative) {
	return rn_project_root_path().path_join("node_modules/godot-react-native").path_join(p_relative);
}

bool rn_has_react_project() {
	return FileAccess::file_exists(rn_package_path("package.json"));
}

bool rn_open_source(const String &p_path, int p_line, int p_column) {
	const String path = ProjectSettings::get_singleton()->localize_path(p_path);
	if (!path.begins_with("res://") || !FileAccess::file_exists(path)) {
		return false;
	}
	return rn_edit_text_file(path, MAX(p_line, 1), MAX(p_column, 1));
}

#endif // TOOLS_ENABLED
