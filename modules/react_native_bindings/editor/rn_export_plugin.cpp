#include "rn_export_plugin.h"

#ifdef TOOLS_ENABLED

#include "../godot_compat.h"
#include "../godot_editor_compat.h"
#include "../interop/rn_error.h"
#include "rn_contract_codegen.h"
#include "rn_javascript_syntax.h"
#include "rn_tooling.h"

#include "core/config/project_settings.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/json.h"
#include "core/os/os.h"
#include "editor/editor_interface.h"
#include "editor/file_system/editor_file_system.h"

namespace {

void collect_files(const String &p_directory, PackedStringArray &r_files) {
	for (const String &file : DirAccess::get_files_at(p_directory)) {
		r_files.push_back(p_directory.path_join(file));
	}
	for (const String &directory : DirAccess::get_directories_at(p_directory)) {
		collect_files(p_directory.path_join(directory), r_files);
	}
}

} // namespace

bool RNExportPlugin::is_tooling_file(const String &p_path, const String &p_project_root, const String &p_output_directory) {
	const String file = p_path.get_file();
	if (p_project_root.path_join(file) == p_path && (file == "package.json" || file == "package-lock.json" || file == "tsconfig.json")) {
		return true;
	}
	if (!p_path.begins_with(p_output_directory.path_join(""))) {
		return false;
	}
	return p_path.ends_with(".map") || p_path.ends_with(".dependencies.json") || p_path.ends_with("assets-manifest.json");
}

bool RNExportPlugin::_build(String &r_output) {
	RNError error;
	if (!rn_generate_contracts(error)) {
		r_output = error.describe();
		return false;
	}
	const PackedStringArray arguments = { rn_package_path("scripts/build.cjs"), "--project-root", rn_project_root_path() };
	return rn_execute(rn_node_path(), arguments, r_output) == 0;
}

void RNExportPlugin::_fail(const String &p_message) {
	failed = true;
	ERR_PRINT(p_message);
	if (get_export_platform().is_valid()) {
		get_export_platform()->add_message(EditorExportPlatform::EXPORT_MESSAGE_ERROR, "React Native", p_message);
	}
}

void RNExportPlugin::_export_begin(const RNExportFeatures &p_features, bool p_debug, const String &p_path, RNExportFlags p_flags) {
	failed = false;
	const String bundle = GLOBAL_GET("react_native/bundle/path");
	output_directory = bundle.get_base_dir();
	project_root = GLOBAL_GET("react_native/project/root");
	if (!rn_has_react_project()) {
		return;
	}
	String output;
	if (!_build(output)) {
		_fail(vformat("The React Native release bundle could not be built:\n%s", output));
		return;
	}
	// Export collects its files after this returns, so new assets must be
	// imported now to be included.
	PackedStringArray files;
	collect_files(output_directory, files);
	rn_update_files(files);
	PackedStringArray assets;
	for (const String &file : files) {
		if (rn_is_importable(file) && file != bundle && !is_tooling_file(file, project_root, output_directory)) {
			assets.push_back(file);
		}
	}
	EditorInterface::get_singleton()->get_resource_filesystem()->reimport_files(assets);
	add_file(bundle, FileAccess::get_file_as_bytes(bundle), false);
	for (const String &entry : PackedStringArray(GLOBAL_GET("react_native/bundle/segments"))) {
		const String segment = output_directory.path_join(entry.get_file() + ".segment.js");
		if (!rn_file_exists(segment)) {
			_fail(vformat("The React Native segment %s was not built.", segment));
			continue;
		}
		add_file(segment, FileAccess::get_file_as_bytes(segment), false);
	}
#ifndef RN_GDEXTENSION
	_check_native_templates(p_debug);
#endif
}

#ifndef RN_GDEXTENSION
// Export templates hold the engine a game runs on, so a library's native
// module reaches exported games only through templates built with it. The
// extension's libraries are plugins that ship beside the official templates.
void RNExportPlugin::_check_native_templates(bool p_debug) {
	const String manifest = project_root.path_join("node_modules/.cache/godot-react-native/autolinking/autolinking.json");
	const Dictionary linked = rn_file_exists(manifest) ? Dictionary(JSON::parse_string(FileAccess::get_file_as_string(manifest))) : Dictionary();
	const bool native = !Array(linked.get("modules", Array())).is_empty();
	const Ref<EditorExportPreset> preset = get_export_preset();
	if (native && preset.is_valid() && String(preset->get(p_debug ? "custom_template/debug" : "custom_template/release")).is_empty() && get_export_platform().is_valid()) {
		get_export_platform()->add_message(EditorExportPlatform::EXPORT_MESSAGE_WARNING, "React Native", "The project links native Godot modules, which the default export templates lack. Use export templates built with RN_AUTOLINKING, as the reference's Native libraries section describes.");
	}
}
#endif

// Matches filters as Godot's export does, with and without the res:// prefix.
bool RNExportPlugin::is_unlisted_source(const String &p_path, const String &p_include_filter) {
	if (!rn_javascript_extensions().has(p_path.get_extension().to_lower())) {
		return false;
	}
	for (const String &filter : p_include_filter.split(",", false)) {
		const String pattern = filter.strip_edges();
		if (!pattern.is_empty() && (p_path.matchn(pattern) || p_path.trim_prefix("res://").matchn(pattern))) {
			return false;
		}
	}
	return true;
}

// The extension's editor loads the React project's sources as scripts, which
// export would then include. Only the sources the preset's non-resource filter
// names reach the module's export, and _export_begin adds the bundle files.
void RNExportPlugin::_export_file(const String &p_path, const String &p_type, const RNExportFeatures &p_features) {
	const Ref<EditorExportPreset> preset = get_export_preset();
	const String include_filter = preset.is_valid() ? preset->get_include_filter() : String();
	if (is_tooling_file(p_path, project_root, output_directory) || is_unlisted_source(p_path, include_filter)) {
		skip();
	}
}

#endif // TOOLS_ENABLED
