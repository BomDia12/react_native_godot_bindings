#include "react_native_editor_plugin.h"

#ifdef TOOLS_ENABLED

#include "../godot_compat.h"
#include "../godot_editor_compat.h"
#include "../host/rn_service_settings.h"
#include "../singletons/react_native_file_singleton.h"
#include "rn_contract_codegen.h"
#include "rn_javascript_syntax.h"
#include "rn_tooling.h"

#include "core/config/project_settings.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/object/callable_mp.h"
#include "core/os/os.h"
#include "editor/editor_interface.h"
#include "editor/file_system/editor_file_system.h"
#include "editor/script/script_editor_plugin.h"
#include "editor/settings/editor_settings.h"
#include "scene/main/scene_tree.h"

namespace {

const char *NODE_PATH_SETTING = "react_native/tooling/node_path";

EditorFileSystem *editor_file_system() {
	return EditorInterface::get_singleton()->get_resource_filesystem();
}

} // namespace

ReactNativeEditorPlugin::ReactNativeEditorPlugin() {
	const Ref<EditorSettings> settings = EditorInterface::get_singleton()->get_editor_settings();
	if (!settings->has_setting(NODE_PATH_SETTING)) {
		settings->set_setting(NODE_PATH_SETTING, "node");
	}
	settings->set_initial_value(NODE_PATH_SETTING, "node", false);
	_ignore_node_modules();
	_update_monitored_path();
	_open_javascript_files();
	export_plugin.instantiate();
	add_export_plugin(export_plugin);
	debugger_plugin.instantiate();
	add_debugger_plugin(debugger_plugin);
	inspector_plugin.instantiate();
	add_inspector_plugin(inspector_plugin);
	javascript_highlighter.instantiate();
	if (!rn_is_tooling_run()) {
		panel = memnew(RNEditorPanel);
		add_control_to_bottom_panel(panel, "React Native");
	}
}

// Godot's script editor opens files whose extensions this per-user setting lists.
void ReactNativeEditorPlugin::_open_javascript_files() {
	const Ref<EditorSettings> settings = EditorInterface::get_singleton()->get_editor_settings();
	PackedStringArray extensions = String(settings->get_setting("docks/filesystem/textfile_extensions")).split(",", false);
	for (const String &extension : rn_javascript_extensions()) {
		if (!extensions.has(extension)) {
			extensions.push_back(extension);
		}
	}
	settings->set_setting("docks/filesystem/textfile_extensions", String(",").join(extensions));
}

void ReactNativeEditorPlugin::_resource_saved(const Ref<Resource> &p_resource) {
	if (Object::cast_to<RNComponentContract>(p_resource.ptr())) {
		RNError error;
		if (!rn_generate_contracts(error)) {
			ERR_PRINT(vformat("Generating React Native contracts failed: %s", error.describe()));
		}
	}
}

ReactNativeEditorPlugin::~ReactNativeEditorPlugin() {
	EditorFileSystem *fs = editor_file_system();
	if (fs && fs->is_connected(SNAME("filesystem_changed"), callable_mp(this, &ReactNativeEditorPlugin::_on_filesystem_changed))) {
		fs->disconnect(SNAME("filesystem_changed"), callable_mp(this, &ReactNativeEditorPlugin::_on_filesystem_changed));
	}
}

void ReactNativeEditorPlugin::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			EditorFileSystem *fs = editor_file_system();
			if (fs && !fs->is_connected(SNAME("filesystem_changed"), callable_mp(this, &ReactNativeEditorPlugin::_on_filesystem_changed))) {
				fs->connect(SNAME("filesystem_changed"), callable_mp(this, &ReactNativeEditorPlugin::_on_filesystem_changed));
			}
			_check_file_status(true);
			EditorInterface::get_singleton()->get_script_editor()->register_syntax_highlighter(javascript_highlighter);
			rn_disable_javascript_language();
			connect(SNAME("resource_saved"), callable_mp(this, &ReactNativeEditorPlugin::_resource_saved));
			if (rn_is_generating_contracts()) {
				_generate_contracts_and_quit();
			} else if (rn_is_tooling_run()) {
				_set_plugins_and_quit();
			}
		} break;
		case NOTIFICATION_EXIT_TREE: {
			// Godot's command-line export exits successfully after export plugin errors.
			if (export_plugin->has_failed() && command_line_editor.is_active()) {
				get_tree()->quit(EXIT_FAILURE);
			}
			EditorInterface::get_singleton()->get_script_editor()->unregister_syntax_highlighter(javascript_highlighter);
			disconnect(SNAME("resource_saved"), callable_mp(this, &ReactNativeEditorPlugin::_resource_saved));
			EditorFileSystem *fs = editor_file_system();
			if (fs && fs->is_connected(SNAME("filesystem_changed"), callable_mp(this, &ReactNativeEditorPlugin::_on_filesystem_changed))) {
				fs->disconnect(SNAME("filesystem_changed"), callable_mp(this, &ReactNativeEditorPlugin::_on_filesystem_changed));
			}
		} break;
	}
}

void ReactNativeEditorPlugin::_check_file_status(bool p_force_refresh) {
	_update_monitored_path();

	bool exists = !monitored_path.is_empty() && rn_file_exists(monitored_path);
	uint64_t modified_time = exists ? FileAccess::get_modified_time(monitored_path) : 0;

	if (p_force_refresh || exists != last_known_exists || modified_time != last_known_modified_time) {
		last_known_exists = exists;
		last_known_modified_time = modified_time;

		ReactNativeFileSingleton *singleton = ReactNativeFileSingleton::get_singleton();
		if (singleton) {
			singleton->force_refresh();
		}
	}
}

// `godot --headless --editor --react-native-generate-contracts` generates the
// TypeScript for the project's contracts, as CLI builds and CI need.
void ReactNativeEditorPlugin::_generate_contracts_and_quit() {
	// Quitting during the first scan aborts it with a warning.
	if (editor_file_system()->is_scanning()) {
		get_tree()->connect(SNAME("process_frame"), callable_mp(this, &ReactNativeEditorPlugin::_generate_contracts_and_quit), CONNECT_ONE_SHOT);
		return;
	}
	RNError error;
	const bool generated = rn_generate_contracts(error);
	if (!generated) {
		ERR_PRINT(vformat("Generating React Native contracts failed: %s", error.describe()));
	}
	_quit(generated ? 0 : 1);
}

// `godot --headless --editor --react-native-enable-plugins=a,b
// --react-native-disable-plugins=c` toggles addons as Project Settings does,
// running their _enable_plugin and _disable_plugin, for the CLI's autolinking.
void ReactNativeEditorPlugin::_set_plugins_and_quit() {
	// The first scan initializes the enabled plugins, which ignores changes until it ends.
	if (editor_file_system()->is_scanning()) {
		get_tree()->connect(SNAME("process_frame"), callable_mp(this, &ReactNativeEditorPlugin::_set_plugins_and_quit), CONNECT_ONE_SHOT);
		return;
	}
	EditorInterface *editor = EditorInterface::get_singleton();
	for (const String &plugin : rn_tooling_values("react-native-disable-plugins")) {
		editor->set_plugin_enabled(plugin, false);
	}
	bool enabled = true;
	for (const String &plugin : rn_tooling_values("react-native-enable-plugins")) {
		editor->set_plugin_enabled(plugin, true);
		if (!editor->is_plugin_enabled(plugin)) {
			ERR_PRINT(vformat("Enabling the Godot plugin '%s' failed.", plugin));
			enabled = false;
		}
	}
	// The editor saves plugin and autoload changes on a timer that quitting skips.
	ProjectSettings::get_singleton()->save();
	_quit(enabled ? 0 : 1);
}

// The editor's documentation thread defers work that needs the editor, so it has
// to finish, and its deferred calls run, before the editor quits.
void ReactNativeEditorPlugin::_quit(int p_exit_code) {
	rn_wait_for_editor_documentation();
	get_tree()->connect(SNAME("process_frame"), callable_mp(this, &ReactNativeEditorPlugin::_quit_after_docs).bind(p_exit_code), CONNECT_ONE_SHOT);
}

// A stale documentation cache makes the first thread start a second one.
void ReactNativeEditorPlugin::_quit_after_docs(int p_exit_code) {
	rn_wait_for_editor_documentation();
	get_tree()->quit(p_exit_code);
}

void ReactNativeEditorPlugin::_update_monitored_path() {
	ReactNativeFileSingleton *singleton = ReactNativeFileSingleton::get_singleton();
	monitored_path = singleton ? singleton->get_monitored_file() : String();
}

// Godot would otherwise import, and export, the thousands of files that npm
// installs, while the React sources beside them stay visible to the editor.
void ReactNativeEditorPlugin::_ignore_node_modules() {
	const String node_modules = String(GLOBAL_GET("react_native/project/root")).path_join("node_modules");
	const String marker = node_modules.path_join(".gdignore");
	if (DirAccess::dir_exists_absolute(node_modules) && !rn_file_exists(marker)) {
		FileAccess::open(marker, FileAccess::WRITE);
	}
}

void ReactNativeEditorPlugin::_on_filesystem_changed() {
	_ignore_node_modules();
	_check_file_status();
}

#endif // TOOLS_ENABLED
