#include "godot_editor_compat.h"

#ifdef TOOLS_ENABLED

#ifdef RN_GDEXTENSION

#include "godot_compat.h"

#include "core/config/engine.h"
#include "core/io/resource_saver.h"
#include "editor/editor_interface.h"
#include "editor/file_system/editor_file_system.h"
#include "editor/rn_javascript_language.h"
#include "editor/script/script_editor_plugin.h"
#include "editor/settings/editor_settings.h"
#include "scene/gui/option_button.h"
#include "scene/gui/popup_menu.h"
#include "scene/main/scene_tree.h"
#include "servers/display/display_server.h"

namespace {

RNJavaScriptLanguage *javascript_language = nullptr;
Ref<RNJavaScriptLoader> javascript_loader;
Ref<RNJavaScriptSaver> javascript_saver;

int javascript_language_index() {
	for (int i = 0; i < Engine::get_singleton()->get_script_language_count(); i++) {
		if (Engine::get_singleton()->get_script_language(i) == javascript_language) {
			return i;
		}
	}
	return -1;
}

int first_enabled_item(const OptionButton *p_items) {
	for (int i = 0; i < p_items->get_item_count(); i++) {
		if (!p_items->is_item_disabled(i)) {
			return i;
		}
	}
	return -1;
}

// A script dialog lists the languages in their order and creates a script in the
// language at the chosen item's index, so the item stays in place, disabled.
void disable_javascript_language(Node *p_node) {
	if (!p_node->is_class("ScriptCreateDialog")) {
		return;
	}
	const int language = javascript_language_index();
	if (language < 0) {
		return;
	}
	for (const Variant &child : p_node->find_children("*", "OptionButton", true, false)) {
		OptionButton *languages = Object::cast_to<OptionButton>(child);
		if (language >= languages->get_item_count() || languages->get_item_text(language) != javascript_language->_get_name()) {
			continue;
		}
		languages->set_item_disabled(language, true);
		if (languages->get_selected() == language) {
			languages->select(first_enabled_item(languages));
		}
	}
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

void rn_disable_javascript_language() {
	SceneTree *tree = Object::cast_to<SceneTree>(Engine::get_singleton()->get_main_loop());
	for (const Variant &dialog : tree->get_root()->find_children("*", "ScriptCreateDialog", true, false)) {
		disable_javascript_language(Object::cast_to<Node>(dialog));
	}
	const Callable disable = callable_mp_static(&disable_javascript_language);
	if (!tree->is_connected("node_added", disable)) {
		tree->connect("node_added", disable);
	}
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

// A minimized window can't draw either, so this is read only once.
RNCommandLineEditor::RNCommandLineEditor() :
		started_without_window(!DisplayServer::get_singleton()->window_can_draw()) {}

bool RNCommandLineEditor::is_active() const {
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

// The extension can't reach the Project Settings dialog, so it picks the item of
// Godot's Project menu that opens it.
void rn_open_project_settings() {
	const Ref<Shortcut> shortcut = EditorInterface::get_singleton()->get_editor_settings()->get_shortcut("editor/project_settings");
	ERR_FAIL_COND(shortcut.is_null());
	for (const Variant &child : EditorInterface::get_singleton()->get_base_control()->find_children("*", "PopupMenu", true, false)) {
		PopupMenu *menu = Object::cast_to<PopupMenu>(child);
		for (int i = 0; i < menu->get_item_count(); i++) {
			if (menu->get_item_shortcut(i) == shortcut) {
				menu->emit_signal(SceneStringName(id_pressed), menu->get_item_id(i));
				return;
			}
		}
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
void rn_disable_javascript_language() {}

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

RNCommandLineEditor::RNCommandLineEditor() {}

bool RNCommandLineEditor::is_active() const {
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
