#pragma once

#ifdef TOOLS_ENABLED
#include "../rn_godot.h"

#include <godot_cpp/classes/resource_format_loader.hpp>
#include <godot_cpp/classes/resource_format_saver.hpp>
#include <godot_cpp/classes/script_extension.hpp>
#include <godot_cpp/classes/script_language_extension.hpp>
#include <godot_cpp/classes/script_language_extension_profiling_info.hpp>

// A JavaScript or TypeScript source of the React project, which the editor
// opens and colors as a script. React Native runs it from its bundle, so it
// can't be attached to a node.
class RNJavaScriptFile : public ScriptExtension {
	GDCLASS(RNJavaScriptFile, ScriptExtension);

	String source;
	String documented_class;

protected:
	static void _bind_methods() {}

public:
	void set_documented_class(const String &p_class) { documented_class = p_class; }

	bool _editor_can_reload_from_file() override { return true; }
	bool _can_instantiate() const override { return false; }
	Ref<Script> _get_base_script() const override { return Ref<Script>(); }
	StringName _get_global_name() const override { return StringName(); }
	bool _inherits_script(const Ref<Script> &p_script) const override { return false; }
	StringName _get_instance_base_type() const override { return StringName(); }
	void *_instance_create(Object *p_for_object) const override { return nullptr; }
	void *_placeholder_instance_create(Object *p_for_object) const override;
	bool _has_source_code() const override { return true; }
	String _get_source_code() const override { return source; }
	void _set_source_code(const String &p_code) override { source = p_code; }
	Error _reload(bool p_keep_state) override { return OK; }
	StringName _get_doc_class_name() const override { return StringName(); }
	TypedArray<Dictionary> _get_documentation() const override;
	bool _has_method(const StringName &p_method) const override { return false; }
	bool _has_static_method(const StringName &p_method) const override { return false; }
	Dictionary _get_method_info(const StringName &p_method) const override { return Dictionary(); }
	bool _is_tool() const override { return false; }
	bool _is_valid() const override { return true; }
	ScriptLanguage *_get_language() const override;
	bool _has_script_signal(const StringName &p_signal) const override { return false; }
	TypedArray<Dictionary> _get_script_signal_list() const override { return TypedArray<Dictionary>(); }
	bool _has_property_default_value(const StringName &p_property) const override { return false; }
	Variant _get_property_default_value(const StringName &p_property) const override { return Variant(); }
	void _update_exports() override {}
	TypedArray<Dictionary> _get_script_method_list() const override { return TypedArray<Dictionary>(); }
	TypedArray<Dictionary> _get_script_property_list() const override { return TypedArray<Dictionary>(); }
	int32_t _get_member_line(const StringName &p_member) const override { return -1; }
	Dictionary _get_constants() const override { return Dictionary(); }
	TypedArray<StringName> _get_members() const override { return TypedArray<StringName>(); }
	bool _is_placeholder_fallback_enabled() const override { return false; }
	Variant _get_rpc_config() const override { return Variant(); }
};

// Lets the editor open the React project's sources at a line.
class RNJavaScriptLanguage : public ScriptLanguageExtension {
	GDCLASS(RNJavaScriptLanguage, ScriptLanguageExtension);

	static RNJavaScriptLanguage *singleton;

protected:
	static void _bind_methods() {}

public:
	static RNJavaScriptLanguage *get_singleton() { return singleton; }

	String _get_name() const override { return "JavaScript"; }
	void _init() override {}
	String _get_type() const override { return RNJavaScriptFile::get_class_static(); }
	String _get_extension() const override { return "js"; }
	void _finish() override {}
	PackedStringArray _get_reserved_words() const override;
	bool _is_control_flow_keyword(const String &p_keyword) const override;
	PackedStringArray _get_comment_delimiters() const override { return { "//", "/* */" }; }
	PackedStringArray _get_string_delimiters() const override { return { "\" \"", "' '", "` `" }; }
	Ref<Script> _make_template(const String &p_template, const String &p_class_name, const String &p_base_class_name) const override;
	TypedArray<Dictionary> _get_built_in_templates(const StringName &p_object) const override { return TypedArray<Dictionary>(); }
	bool _is_using_templates() override { return false; }
	Dictionary _validate(const String &p_script, const String &p_path, bool p_validate_functions, bool p_validate_errors, bool p_validate_warnings, bool p_validate_safe_lines) const override;
	String _validate_path(const String &p_path) const override { return String(); }
	bool _supports_builtin_mode() const override { return false; }
	bool _supports_documentation() const override { return false; }
	bool _can_inherit_from_file() const override { return false; }
	int32_t _find_function(const String &p_function, const String &p_code) const override { return -1; }
	String _make_function(const String &p_class_name, const String &p_function_name, const PackedStringArray &p_function_args) const override { return String(); }
	bool _can_make_function() const override { return false; }
	Error _open_in_external_editor(const Ref<Script> &p_script, int32_t p_line, int32_t p_column) override { return ERR_UNAVAILABLE; }
	bool _overrides_external_editor() override { return false; }
	Dictionary _complete_code(const String &p_code, const String &p_path, Object *p_owner) const override { return Dictionary(); }
	Dictionary _lookup_code(const String &p_code, const String &p_symbol, const String &p_path, Object *p_owner) const override;
	String _auto_indent_code(const String &p_code, int32_t p_from_line, int32_t p_to_line) const override { return p_code; }
	void _add_global_constant(const StringName &p_name, const Variant &p_value) override {}
	void _add_named_global_constant(const StringName &p_name, const Variant &p_value) override {}
	void _remove_named_global_constant(const StringName &p_name) override {}
	void _thread_enter() override {}
	void _thread_exit() override {}
	String _debug_get_error() const override { return String(); }
	int32_t _debug_get_stack_level_count() const override { return 0; }
	int32_t _debug_get_stack_level_line(int32_t p_level) const override { return -1; }
	String _debug_get_stack_level_function(int32_t p_level) const override { return String(); }
	String _debug_get_stack_level_source(int32_t p_level) const override { return String(); }
	Dictionary _debug_get_stack_level_locals(int32_t p_level, int32_t p_max_subitems, int32_t p_max_depth) override { return Dictionary(); }
	Dictionary _debug_get_stack_level_members(int32_t p_level, int32_t p_max_subitems, int32_t p_max_depth) override { return Dictionary(); }
	void *_debug_get_stack_level_instance(int32_t p_level) override { return nullptr; }
	Dictionary _debug_get_globals(int32_t p_max_subitems, int32_t p_max_depth) override { return Dictionary(); }
	String _debug_parse_stack_level_expression(int32_t p_level, const String &p_expression, int32_t p_max_subitems, int32_t p_max_depth) override { return String(); }
	TypedArray<Dictionary> _debug_get_current_stack_info() override { return TypedArray<Dictionary>(); }
	void _reload_all_scripts() override {}
	void _reload_scripts(const Array &p_scripts, bool p_soft_reload) override {}
	void _reload_tool_script(const Ref<Script> &p_script, bool p_soft_reload) override {}
	PackedStringArray _get_recognized_extensions() const override;
	TypedArray<Dictionary> _get_public_functions() const override { return TypedArray<Dictionary>(); }
	Dictionary _get_public_constants() const override { return Dictionary(); }
	TypedArray<Dictionary> _get_public_annotations() const override { return TypedArray<Dictionary>(); }
	void _profiling_start() override {}
	void _profiling_stop() override {}
	void _profiling_set_save_native_calls(bool p_enable) override {}
	int32_t _profiling_get_accumulated_data(ScriptLanguageExtensionProfilingInfo *p_info_array, int32_t p_info_max) override { return 0; }
	int32_t _profiling_get_frame_data(ScriptLanguageExtensionProfilingInfo *p_info_array, int32_t p_info_max) override { return 0; }
	void _frame() override {}
	bool _handles_global_class_type(const String &p_type) const override { return false; }
	Dictionary _get_global_class_name(const String &p_path) const override { return Dictionary(); }

	RNJavaScriptLanguage() { singleton = this; }
	~RNJavaScriptLanguage() { singleton = nullptr; }
};

class RNJavaScriptLoader : public ResourceFormatLoader {
	GDCLASS(RNJavaScriptLoader, ResourceFormatLoader);

protected:
	static void _bind_methods() {}

public:
	PackedStringArray _get_recognized_extensions() const override;
	bool _handles_type(const StringName &p_type) const override;
	String _get_resource_type(const String &p_path) const override;
	int64_t _get_resource_uid(const String &p_path) const override;
	Variant _load(const String &p_path, const String &p_original_path, bool p_use_sub_threads, int32_t p_cache_mode) const override;
};

class RNJavaScriptSaver : public ResourceFormatSaver {
	GDCLASS(RNJavaScriptSaver, ResourceFormatSaver);

protected:
	static void _bind_methods() {}

public:
	Error _save(const Ref<Resource> &p_resource, const String &p_path, uint32_t p_flags) override;
	bool _recognize(const Ref<Resource> &p_resource) const override;
	PackedStringArray _get_recognized_extensions(const Ref<Resource> &p_resource) const override;
};

#endif
