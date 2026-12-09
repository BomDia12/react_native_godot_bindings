#include "rn_tooling.h"

#ifdef TOOLS_ENABLED

#include "../godot_compat.h"
#include "../godot_editor_compat.h"

#include "core/config/project_settings.h"
#include "editor/editor_interface.h"
#include "editor/settings/editor_settings.h"

String rn_node_path() {
	return EditorInterface::get_singleton()->get_editor_settings()->get_setting("react_native/tooling/node_path");
}

String rn_project_root_path() {
	return ProjectSettings::get_singleton()->globalize_path(GLOBAL_GET("react_native/project/root"));
}

String rn_package_path(const String &p_relative) {
	return rn_project_root_path().path_join("node_modules/react-native-godot").path_join(p_relative);
}

bool rn_has_react_project() {
	return rn_file_exists(rn_package_path("package.json"));
}

bool rn_open_source(const String &p_path, int p_line, int p_column) {
	const String path = ProjectSettings::get_singleton()->localize_path(p_path);
	if (!path.begins_with("res://") || !rn_file_exists(path)) {
		return false;
	}
	return rn_edit_text_file(path, MAX(p_line, 1), MAX(p_column, 1));
}

bool rn_is_command_line_export() {
	for (const char *flag : { "--export-release", "--export-debug", "--export-pack", "--export-patch" }) {
		if (rn_has_cmdline_arg(flag)) {
			return true;
		}
	}
	return false;
}

#endif // TOOLS_ENABLED
