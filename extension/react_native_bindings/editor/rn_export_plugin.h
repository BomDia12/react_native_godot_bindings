#pragma once

#ifdef TOOLS_ENABLED

#include "../godot_compat.h"
#include "../godot_editor_compat.h"

#include "editor/export/editor_export_plugin.h"

// Builds a release bundle into the export: the bundle file, which isn't a
// resource, and its assets, which are imported first. Source maps and build
// listings stay out.
class RNExportPlugin : public EditorExportPlugin {
	GDCLASS(RNExportPlugin, EditorExportPlugin);

	String output_directory;
	String project_root;
	bool failed = false;

	bool _build(String &r_output);
	void _fail(const String &p_message);

#ifndef RN_GDEXTENSION
	void _check_native_templates(bool p_debug);
#endif

protected:
	static void _bind_methods() {}

public:
	void _export_begin(const RNExportFeatures &p_features, bool p_debug, const String &p_path, RNExportFlags p_flags) override;
	void _export_file(const String &p_path, const String &p_type, const RNExportFeatures &p_features) override;
	String RN_OVERRIDE(get_name)() const override { return "ReactNative"; }
	bool has_failed() const { return failed; }
	// Files that only tools read: what a build writes beside the bundle, and
	// the JavaScript project's own configuration, which Godot imports as JSON.
	static bool is_tooling_file(const String &p_path, const String &p_project_root, const String &p_output_directory);
	// A JavaScript source the preset's non-resource filter, p_include_filter, doesn't name.
	static bool is_unlisted_source(const String &p_path, const String &p_include_filter);
};

#endif // TOOLS_ENABLED
