#include "godot_editor_compat.h"

#ifdef TOOLS_ENABLED

#ifdef RN_GDEXTENSION

#include "godot_compat.h"

#include "core/config/engine.h"
#include "core/config/project_settings.h"
#include "core/io/resource_saver.h"
#include "editor/editor_interface.h"
#include "editor/file_system/editor_file_system.h"
#include "editor/inspector/editor_inspector.h"
#include "editor/rn_javascript_language.h"
#include "editor/script/script_editor_plugin.h"
#include "servers/display/display_server.h"

namespace {

RNJavaScriptLanguage *javascript_language = nullptr;
Ref<RNJavaScriptLoader> javascript_loader;
Ref<RNJavaScriptSaver> javascript_saver;
bool started_without_window = false;

void save_project_settings(const String &) {
	ProjectSettings::get_singleton()->save();
}

void stop_saving_project_settings() {
	EditorInterface::get_singleton()->get_inspector()->disconnect("property_edited", callable_mp_static(&save_project_settings));
}

} // namespace

void rn_register_javascript_language() {
	if (!Engine::get_singleton()->is_editor_hint()) {
		return;
	}
	ClassDB::register_internal_class<RNJavaScriptLanguage>();
	ClassDB::register_internal_class<RNJavaScriptFile>();
	ClassDB::register_internal_class<RNJavaScriptLoader>();
	ClassDB::register_internal_class<RNJavaScriptSaver>();
	javascript_language = memnew(RNJavaScriptLanguage);
	Engine::get_singleton()->register_script_language(javascript_language);
	javascript_loader.instantiate();
	ResourceLoader::get_singleton()->add_resource_format_loader(javascript_loader);
	javascript_saver.instantiate();
	ResourceSaver::get_singleton()->add_resource_format_saver(javascript_saver);
}

void rn_unregister_javascript_language() {
	if (!javascript_language) {
		return;
	}
	ResourceSaver::get_singleton()->remove_resource_format_saver(javascript_saver);
	javascript_saver.unref();
	ResourceLoader::get_singleton()->remove_resource_format_loader(javascript_loader);
	javascript_loader.unref();
	Engine::get_singleton()->unregister_script_language(javascript_language);
	memdelete(javascript_language);
	javascript_language = nullptr;
}

bool rn_edit_text_file(const String &p_path, int p_line, int p_column) {
	const Ref<Script> script = rn_load(p_path);
	if (script.is_null()) {
		return false;
	}
	EditorInterface::get_singleton()->edit_script(script, p_line, p_column);
	return true;
}

// A new asset has no .import file until it is imported, and only the
// importer's loader recognizes its extension without finding it.
bool rn_is_importable(const String &p_file) {
	ResourceLoader *loader = ResourceLoader::get_singleton();
	return rn_file_exists(p_file + ".import") || (loader->get_recognized_extensions_for_type("").has(p_file.get_extension().to_lower()) && !loader->exists(p_file));
}

void rn_scan_file_system_changes() {
	EditorInterface::get_singleton()->get_resource_filesystem()->scan_sources();
}

// The extension API binds only update_file().
void rn_update_files(const PackedStringArray &p_files) {
	EditorFileSystem *file_system = EditorInterface::get_singleton()->get_resource_filesystem();
	for (const String &file : p_files) {
		file_system->update_file(file);
	}
}

// As EditorNode::is_cmdline_mode(), which reads whether the window can draw once,
// as the editor starts: a minimized window can't draw either.
void rn_capture_editor_window() {
	started_without_window = !DisplayServer::get_singleton()->window_can_draw();
}

bool rn_is_command_line_editor() {
	for (const char *flag : { "--export-release", "--export-debug", "--export-pack", "--export-patch" }) {
		if (rn_has_cmdline_arg(flag)) {
			return true;
		}
	}
	return started_without_window;
}

// Clearing the documentation of a class Godot doesn't have waits for the
// documentation thread and removes nothing.
void rn_wait_for_editor_documentation() {
	Ref<RNJavaScriptFile> file;
	file.instantiate();
	file->set_documented_class("@ReactNativeDocumentationWait");
	EditorInterface::get_singleton()->get_script_editor()->clear_docs_from_script(file);
}

// The extension can't open the Project Settings dialog, so the settings open in
// the inspector, which doesn't save them as the dialog does.
void rn_open_project_settings() {
	EditorInterface::get_singleton()->inspect_object(ProjectSettings::get_singleton());
	EditorInspector *inspector = EditorInterface::get_singleton()->get_inspector();
	const Callable save = callable_mp_static(&save_project_settings);
	if (!inspector->is_connected("property_edited", save)) {
		inspector->connect("property_edited", save);
		inspector->connect("edited_object_changed", callable_mp_static(&stop_saving_project_settings), Object::CONNECT_ONE_SHOT);
	}
}

#else

#include "core/io/resource_importer.h"
#include "editor/doc/editor_help.h"
#include "editor/editor_node.h"
#include "editor/file_system/editor_file_system.h"
#include "editor/script/script_editor_plugin.h"
#include "editor/settings/project_settings_editor.h"

void rn_register_javascript_language() {}
void rn_unregister_javascript_language() {}

bool rn_edit_text_file(const String &p_path, int p_line, int p_column) {
	const Ref<Resource> file = ScriptEditor::get_singleton()->open_file(p_path);
	return file.is_valid() && ScriptEditor::get_singleton()->edit(file, p_line - 1, p_column - 1);
}

bool rn_is_importable(const String &p_file) {
	return ResourceFormatImporter::get_singleton()->get_importer_by_file(p_file).is_valid();
}

void rn_scan_file_system_changes() {
	EditorFileSystem::get_singleton()->scan_changes();
}

void rn_update_files(const PackedStringArray &p_files) {
	EditorFileSystem::get_singleton()->update_files(p_files);
}

void rn_capture_editor_window() {}

bool rn_is_command_line_editor() {
	return EditorNode::is_cmdline_mode();
}

void rn_wait_for_editor_documentation() {
	EditorHelp::get_doc_data();
}

void rn_open_project_settings() {
	EditorNode::get_singleton()->get_project_settings()->popup_project_settings(false);
}

#endif

#endif // TOOLS_ENABLED
