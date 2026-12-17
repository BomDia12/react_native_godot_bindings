#pragma once

#include "core/config/project_settings.h"
#include "core/io/resource_loader.h"
#include "core/object/object.h"
#include "core/os/keyboard.h"
#include "core/string/string_name.h"
#include "core/templates/list.h"
#include "core/templates/local_vector.h"
#include "core/variant/callable.h"
#include "core/variant/typed_array.h"
#include "core/variant/variant.h"
#include "scene/scene_string_names.h"

#include <algorithm>
#include <vector>

// An engine class overrides Godot's C++ virtuals; an extension class overrides the
// scripting virtuals that wrap them.
#ifdef RN_GDEXTENSION
#define RN_OVERRIDE(m_name) _##m_name
#else
#define RN_OVERRIDE(m_name) m_name
#endif

// Godot's own handler calls an extension's override, which is a scripting
// virtual, so it always runs. An engine override replaces that handler, so it
// calls it itself: RN_BASE_HANDLER for a handler that returns nothing, and
// RN_BASE_RESULT, whose value the extension replaces with m_fallback.
#ifdef RN_GDEXTENSION
#define RN_BASE_HANDLER(m_call)
#define RN_BASE_RESULT(m_call, m_fallback) m_fallback
#else
#define RN_BASE_HANDLER(m_call) m_call
#define RN_BASE_RESULT(m_call, m_fallback) m_call
#endif

// Godot calls a running script's override of a virtual instead of an extension
// class's own. An engine override does the same when RN_SCRIPT_OVERRIDES holds,
// leaving the result to the engine's base method, which calls the script.
#ifdef RN_GDEXTENSION
#define RN_SCRIPT_OVERRIDES(m_virtual) false
#else
#define RN_SCRIPT_OVERRIDES(m_virtual) (get_script_instance() && !get_script_instance()->is_placeholder() && GDVIRTUAL_IS_OVERRIDDEN(m_virtual))
#endif

// Declares an engine class without including its header. godot-cpp declares
// Godot's classes in its namespace, which the extension's shims bring into the
// global one.
#ifdef RN_GDEXTENSION
#define RN_DECLARE(m_kind, m_name) \
	namespace godot { \
	m_kind m_name; \
	} \
	using godot::m_name;
#else
#define RN_DECLARE(m_kind, m_name) m_kind m_name;
#endif

RN_DECLARE(class, Control)
RN_DECLARE(class, Font)
RN_DECLARE(class, FontVariation)
RN_DECLARE(class, InputEvent)
RN_DECLARE(class, Script)
RN_DECLARE(class, StyleBox)
RN_DECLARE(class, TextServer)
RN_DECLARE(class, Theme)
RN_DECLARE(class, WebSocketPeer)
RN_DECLARE(class, X509Certificate)
RN_DECLARE(struct, Glyph)

#ifdef RN_GDEXTENSION

#define SNAME(m_arg) ([]() -> const StringName & { static const StringName sname(m_arg, true); return sname; })()
#define SceneStringName(m_name) SNAME(#m_name)
#define CoreStringName(m_name) SNAME(#m_name)
#define GLOBAL_GET(m_var) ProjectSettings::get_singleton()->get_setting_with_override(m_var)
#define RS RenderingServer
#define RSE RenderingServer
#define TS rn_text_server()
#define GodotProfileZone(m_name)

// Godot sets the primary text server before extensions initialize at SCENE level, and
// it doesn't change while React Native runs.
TextServer *rn_text_server();

#else

#include "rn_api_enum_names.gen.h"

#endif

void rn_capture_text_server();
void rn_release_text_server();
void rn_capture_main_thread();
bool rn_is_main_thread();

Variant rn_global_def(const String &p_name, const Variant &p_default);
Variant rn_global_def(const PropertyInfo &p_info, const Variant &p_default);
void rn_register_singleton(const StringName &p_name, Object *p_object);
void rn_unregister_singleton(const StringName &p_name);
bool rn_class_has_member(const StringName &p_class, const StringName &p_name);
bool rn_has_cmdline_arg(const String &p_argument);
// Returns the exit code, or -1 when the process doesn't start.
int rn_execute(const String &p_path, const PackedStringArray &p_arguments, String &r_output);
Dictionary rn_execute_with_pipe(const String &p_path, const PackedStringArray &p_arguments);
String rn_keycode_string(Key p_keycode);
bool rn_file_exists(const String &p_path);
bool rn_resource_cached(const String &p_path);
bool rn_resource_exists(const String &p_path);
Ref<Resource> rn_load(const String &p_path, const String &p_type_hint = "");
Error rn_save(const Ref<Resource> &p_resource, const String &p_path);
Error rn_load_threaded_request(const String &p_path, const String &p_type_hint, ResourceLoader::CacheMode p_cache_mode = ResourceLoader::CACHE_MODE_REUSE);
ResourceLoader::ThreadLoadStatus rn_load_threaded_get_status(const String &p_path);
Ref<Resource> rn_load_threaded_get(const String &p_path);
Ref<X509Certificate> rn_create_certificate();
Ref<WebSocketPeer> rn_create_web_socket();
Error rn_get_packet(const Ref<WebSocketPeer> &p_peer, PackedByteArray &r_packet);
Error rn_send(const Ref<WebSocketPeer> &p_peer, const PackedByteArray &p_bytes, bool p_text);
String rn_hex_encode(const PackedByteArray &p_bytes);
String rn_base64_encode(const uint8_t *p_bytes, int64_t p_size);
bool rn_base64_decode(const char *p_base64, int64_t p_length, PackedByteArray &r_bytes);
::Vector<::Vector<Point2>> rn_intersect_polygons(const ::Vector<Point2> &p_a, const ::Vector<Point2> &p_b);
void rn_copy_glyphs(RID p_shaped, LocalVector<Glyph> &r_glyphs, LocalVector<Glyph> &r_ellipsis);
bool rn_callp(Object *p_target, const StringName &p_method, const Variant **p_arguments, int p_count, Variant &r_result);
void rn_emit_signalp(Object *p_target, const StringName &p_signal, const Variant **p_arguments, int p_count);
bool rn_debugger_active();
bool rn_method_info(const Object *p_object, const StringName &p_method, MethodInfo &r_info);
bool rn_signal_info(const Object *p_object, const StringName &p_signal, MethodInfo &r_info);
List<PropertyInfo> rn_script_property_list(const Ref<Script> &p_script);
int rn_method_argument_count(const Object *p_object, const StringName &p_method, bool &r_valid);
TypedArray<InputEvent> rn_action_events(const StringName &p_action);
bool rn_is_same(const Variant &p_a, const Variant &p_b);
::Vector<StringName> rn_type_variation_list(const Ref<Theme> &p_theme, const StringName &p_base_type);
Ref<Font> rn_base_font_or_default(const Ref<FontVariation> &p_font);
void rn_add_stylebox_override(Control *p_control, const StringName &p_name, const Ref<StyleBox> &p_style);
void rn_remove_stylebox_override(Control *p_control, const StringName &p_name);

inline bool rn_has_char(const String &p_string, char32_t p_char) {
	const char32_t *characters = p_string.ptr();
	return std::find(characters, characters + p_string.length(), p_char) != characters + p_string.length();
}

#ifdef RN_GDEXTENSION

// godot-cpp's Dictionary has no iterator.
std::vector<KeyValue<Variant, Variant>> rn_entries(const Dictionary &p_dictionary);

// godot-cpp's Array and Dictionary have no id(). Each holds only the engine's
// pointer to the shared data, which is what id() returns.
template <typename T>
const void *rn_container_id(const T &p_container) {
	return *reinterpret_cast<const void *const *>(p_container._native_ptr());
}

// godot-cpp's custom callables report call errors in the extension interface's type.
class RNCallableCustom : public CallableCustom {
public:
	virtual void call_custom(const Variant **p_arguments, int p_count) const = 0;
	void call(const Variant **p_arguments, int p_count, Variant &, GDExtensionCallError &r_error) const override {
		r_error.error = GDEXTENSION_CALL_OK;
		call_custom(p_arguments, p_count);
	}
};

#else

inline Dictionary rn_entries(const Dictionary &p_dictionary) {
	return p_dictionary;
}

template <typename T>
const void *rn_container_id(const T &p_container) {
	return p_container.id();
}

class RNCallableCustom : public CallableCustom {
public:
	virtual void call_custom(const Variant **p_arguments, int p_count) const = 0;
	void call(const Variant **p_arguments, int p_count, Variant &, Callable::CallError &r_error) const override {
		r_error.error = Callable::CallError::CALL_OK;
		call_custom(p_arguments, p_count);
	}
};

#endif
