#include "rn_javascript_language.h"

#ifdef TOOLS_ENABLED

#include "../rn_godot.h"
#include "rn_javascript_syntax.h"

#include <godot_cpp/classes/class_db_singleton.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/classes/resource_uid.hpp>
#include <godot_cpp/classes/script.hpp>
#include <godot_cpp/classes/script_language.hpp>

#include <algorithm>
#include <iterator>

RNJavaScriptLanguage *RNJavaScriptLanguage::singleton = nullptr;

void *RNJavaScriptFile::_placeholder_instance_create(Object *p_for_object) const {
	ERR_PRINT(vformat("%s holds React Native JavaScript, which runs from the bundle and can't be attached to a node.", get_path()));
	return nullptr;
}

TypedArray<Dictionary> RNJavaScriptFile::_get_documentation() const {
	TypedArray<Dictionary> documentation;
	if (!documented_class.is_empty()) {
		Dictionary class_documentation;
		class_documentation["name"] = documented_class;
		documentation.push_back(class_documentation);
	}
	return documentation;
}

ScriptLanguage *RNJavaScriptFile::_get_language() const {
	return RNJavaScriptLanguage::get_singleton();
}

PackedStringArray RNJavaScriptLanguage::_get_reserved_words() const {
	PackedStringArray words;
	for (const char *word : RN_JAVASCRIPT_CONTROL_FLOW) {
		words.push_back(word);
	}
	for (const char *word : RN_JAVASCRIPT_KEYWORDS) {
		words.push_back(word);
	}
	for (const char *word : RN_JAVASCRIPT_TYPES) {
		words.push_back(word);
	}
	return words;
}

bool RNJavaScriptLanguage::_is_control_flow_keyword(const String &p_keyword) const {
	return std::any_of(std::begin(RN_JAVASCRIPT_CONTROL_FLOW), std::end(RN_JAVASCRIPT_CONTROL_FLOW), [&](const char *p_word) { return p_keyword == p_word; });
}

Ref<Script> RNJavaScriptLanguage::_make_template(const String &p_template, const String &p_class_name, const String &p_base_class_name) const {
	Ref<RNJavaScriptFile> file;
	file.instantiate();
	return file;
}

Dictionary RNJavaScriptLanguage::_validate(const String &p_script, const String &p_path, bool p_validate_functions, bool p_validate_errors, bool p_validate_warnings, bool p_validate_safe_lines) const {
	Dictionary result;
	result["valid"] = true;
	return result;
}

Dictionary RNJavaScriptLanguage::_lookup_code(const String &p_code, const String &p_symbol, const String &p_path, Object *p_owner) const {
	Dictionary result;
	result["result"] = ERR_UNAVAILABLE;
	result["type"] = 0;
	return result;
}

PackedStringArray RNJavaScriptLanguage::_get_recognized_extensions() const {
	return rn_javascript_extensions();
}

PackedStringArray RNJavaScriptLoader::_get_recognized_extensions() const {
	return rn_javascript_extensions();
}

bool RNJavaScriptLoader::_handles_type(const StringName &p_type) const {
	return ClassDBSingleton::get_singleton()->is_parent_class(RNJavaScriptFile::get_class_static(), p_type);
}

String RNJavaScriptLoader::_get_resource_type(const String &p_path) const {
	return rn_javascript_extensions().has(p_path.get_extension().to_lower()) ? String(RNJavaScriptFile::get_class_static()) : String();
}

// A loader without UIDs of its own makes Godot write a .uid file beside every
// source of the React project.
int64_t RNJavaScriptLoader::_get_resource_uid(const String &p_path) const {
	return ResourceUID::INVALID_ID;
}

Variant RNJavaScriptLoader::_load(const String &p_path, const String &p_original_path, bool p_use_sub_threads, int32_t p_cache_mode) const {
	if (!FileAccess::file_exists(p_path)) {
		return ERR_FILE_NOT_FOUND;
	}
	Ref<RNJavaScriptFile> file;
	file.instantiate();
	file->_set_source_code(FileAccess::get_file_as_string(p_path));
	return file;
}

Error RNJavaScriptSaver::_save(const Ref<Resource> &p_resource, const String &p_path, uint32_t p_flags) {
	const Ref<RNJavaScriptFile> file = p_resource;
	const Ref<FileAccess> output = FileAccess::open(p_path, FileAccess::WRITE);
	if (output.is_null()) {
		return FileAccess::get_open_error();
	}
	output->store_string(file->_get_source_code());
	return output->get_error() == OK || output->get_error() == ERR_FILE_EOF ? OK : ERR_CANT_CREATE;
}

bool RNJavaScriptSaver::_recognize(const Ref<Resource> &p_resource) const {
	return Object::cast_to<RNJavaScriptFile>(p_resource.ptr()) != nullptr;
}

PackedStringArray RNJavaScriptSaver::_get_recognized_extensions(const Ref<Resource> &p_resource) const {
	return _recognize(p_resource) ? rn_javascript_extensions() : PackedStringArray();
}

#endif
