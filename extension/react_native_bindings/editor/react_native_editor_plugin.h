#pragma once

#ifdef TOOLS_ENABLED

#include "../godot_editor_compat.h"
#include "rn_debugger_plugin.h"
#include "rn_editor_panel.h"
#include "rn_export_plugin.h"
#include "rn_javascript_highlighter.h"
#include "rn_root_inspector_plugin.h"

#include <godot_cpp/classes/editor_plugin.hpp>

class ReactNativeEditorPlugin : public EditorPlugin {
	GDCLASS(ReactNativeEditorPlugin, EditorPlugin);

	String monitored_path;
	Ref<RNExportPlugin> export_plugin;
	RNCommandLineEditor command_line_editor;
	Ref<RNDebuggerPlugin> debugger_plugin;
	Ref<RNRootInspectorPlugin> inspector_plugin;
	Ref<RNJavaScriptSyntaxHighlighter> javascript_highlighter;
	RNEditorPanel *panel = nullptr;
	uint64_t last_known_modified_time = 0;
	bool last_known_exists = false;

	void _ignore_node_modules();
	void _generate_contracts_and_quit();
	void _set_plugins_and_quit();
	void _quit(int p_exit_code);
	void _quit_after_docs(int p_exit_code);
	void _update_monitored_path();
	void _check_file_status(bool p_force_refresh = false);
	void _on_filesystem_changed();
	void _open_javascript_files();
	void _resource_saved(const Ref<Resource> &p_resource);

protected:
	static void _bind_methods() {}
	void _notification(int p_what);

public:
	ReactNativeEditorPlugin();
	~ReactNativeEditorPlugin();
};

#endif // TOOLS_ENABLED
