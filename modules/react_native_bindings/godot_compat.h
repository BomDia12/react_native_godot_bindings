#pragma once

#include "core/config/engine.h"
#include "core/config/project_settings.h"
#include "core/core_string_names.h"
#include "core/crypto/crypto.h"
#include "core/io/file_access.h"
#include "core/io/resource_loader.h"
#include "core/math/geometry_2d.h"
#include "core/object/callable_mp.h"
#include "core/object/class_db.h"
#include "core/object/script_language.h"
#include "core/os/keyboard.h"
#include "core/os/os.h"
#include "core/string/string_name.h"
#include "core/templates/local_vector.h"
#include "core/templates/vector.h"
#include "core/variant/variant.h"
#include "scene/gui/control.h"
#include "scene/resources/font.h"
#include "scene/resources/theme.h"
#include "scene/scene_string_names.h"
#include "servers/rendering/rendering_server.h"
#include "servers/text/text_server.h"

#include "modules/websocket/websocket_peer.h"

#include <algorithm>
#include <vector>

// An engine class overrides Godot's C++ virtuals; an extension class overrides the
// scripting virtuals that wrap them.
#ifdef RN_GDEXTENSION
#define RN_OVERRIDE(m_name) _##m_name
#else
#define RN_OVERRIDE(m_name) m_name
#endif

// Godot calls an extension's input virtual and then its base class's handler. An
// engine override replaces the base class's handler, so it calls it itself.
#ifdef RN_GDEXTENSION
#define RN_BASE_HANDLER(m_call)
#else
#define RN_BASE_HANDLER(m_call) m_call
#endif

inline bool rn_has_char(const String &p_string, char32_t p_char) {
	const char32_t *characters = p_string.ptr();
	return std::find(characters, characters + p_string.length(), p_char) != characters + p_string.length();
}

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
String rn_keycode_string(Key p_keycode);
bool rn_file_exists(const String &p_path);
bool rn_resource_cached(const String &p_path);
Ref<X509Certificate> rn_create_certificate();
Ref<WebSocketPeer> rn_create_web_socket();
Error rn_get_packet(const Ref<WebSocketPeer> &p_peer, PackedByteArray &r_packet);
Error rn_send(const Ref<WebSocketPeer> &p_peer, const PackedByteArray &p_bytes, WebSocketPeer::WriteMode p_mode);
String rn_hex_encode(const PackedByteArray &p_bytes);
String rn_base64_encode(const uint8_t *p_bytes, int64_t p_size);
bool rn_base64_decode(const char *p_base64, int64_t p_length, PackedByteArray &r_bytes);
::Vector<::Vector<Point2>> rn_intersect_polygons(const ::Vector<Point2> &p_a, const ::Vector<Point2> &p_b);
void rn_copy_glyphs(RID p_shaped, LocalVector<Glyph> &r_glyphs, LocalVector<Glyph> &r_ellipsis);
bool rn_callp(Object *p_target, const StringName &p_method, const Variant **p_arguments, int p_count, Variant &r_result);
void rn_emit_signalp(Object *p_target, const StringName &p_signal, const Variant **p_arguments, int p_count);
bool rn_debugger_active();
List<MethodInfo> rn_method_list(const Object *p_object);
List<MethodInfo> rn_signal_list(const Object *p_object);
List<PropertyInfo> rn_script_property_list(const Ref<Script> &p_script);
int rn_method_argument_count(const Object *p_object, const StringName &p_method, bool &r_valid);
TypedArray<InputEvent> rn_action_events(const StringName &p_action);
bool rn_is_same(const Variant &p_a, const Variant &p_b);
::Vector<StringName> rn_type_variation_list(const Ref<Theme> &p_theme, const StringName &p_base_type);
Ref<Font> rn_base_font_or_default(const Ref<FontVariation> &p_font);
// godot-cpp's Dictionary has no iterator.
std::vector<KeyValue<Variant, Variant>> rn_entries(const Dictionary &p_dictionary);

inline Ref<Resource> rn_load(const String &p_path, const String &p_type_hint = "") {
	return ResourceLoader::get_singleton()->load(p_path, p_type_hint);
}

inline Error rn_load_threaded_request(const String &p_path, const String &p_type_hint, ResourceLoader::CacheMode p_cache_mode = ResourceLoader::CACHE_MODE_REUSE) {
	return ResourceLoader::get_singleton()->load_threaded_request(p_path, p_type_hint, false, p_cache_mode);
}

inline ResourceLoader::ThreadLoadStatus rn_load_threaded_get_status(const String &p_path) {
	return ResourceLoader::get_singleton()->load_threaded_get_status(p_path);
}

inline Ref<Resource> rn_load_threaded_get(const String &p_path) {
	return ResourceLoader::get_singleton()->load_threaded_get(p_path);
}

inline bool rn_resource_exists(const String &p_path) {
	return ResourceLoader::get_singleton()->exists(p_path);
}

inline void rn_add_stylebox_override(Control *p_control, const StringName &p_name, const Ref<StyleBox> &p_style) {
	p_control->add_theme_stylebox_override(p_name, p_style);
}

inline void rn_remove_stylebox_override(Control *p_control, const StringName &p_name) {
	p_control->remove_theme_stylebox_override(p_name);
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

#include "rn_api_enum_names.gen.h"

#include "core/crypto/crypto_core.h"
#include "core/debugger/engine_debugger.h"
#include "core/input/input_map.h"
#include "core/io/resource.h"
#include "core/os/thread.h"

inline void rn_capture_text_server() {}
inline void rn_release_text_server() {}
inline void rn_capture_main_thread() {}

inline bool rn_is_main_thread() {
	return Thread::is_main_thread();
}

inline Variant rn_global_def(const String &p_name, const Variant &p_default) {
	return _GLOBAL_DEF(p_name, p_default);
}

inline Variant rn_global_def(const PropertyInfo &p_info, const Variant &p_default) {
	return _GLOBAL_DEF(p_info, p_default);
}

inline void rn_register_singleton(const StringName &p_name, Object *p_object) {
	Engine::get_singleton()->add_singleton(Engine::Singleton(p_name, p_object, p_name));
}

inline void rn_unregister_singleton(const StringName &p_name) {
	Engine::get_singleton()->remove_singleton(p_name);
}

inline bool rn_class_has_member(const StringName &p_class, const StringName &p_name) {
	return ClassDB::has_property(p_class, p_name) || ClassDB::has_signal(p_class, p_name) || ClassDB::has_method(p_class, p_name);
}

inline bool rn_has_cmdline_arg(const String &p_argument) {
	return OS::get_singleton()->get_cmdline_args().find(p_argument) != nullptr;
}

inline String rn_keycode_string(Key p_keycode) {
	return keycode_get_string(p_keycode);
}

inline bool rn_file_exists(const String &p_path) {
	return FileAccess::exists(p_path);
}

inline bool rn_resource_cached(const String &p_path) {
	return ResourceCache::has(p_path);
}

inline Ref<X509Certificate> rn_create_certificate() {
	return Ref<X509Certificate>(X509Certificate::create());
}

inline Ref<WebSocketPeer> rn_create_web_socket() {
	return Ref<WebSocketPeer>(WebSocketPeer::create());
}

inline Error rn_get_packet(const Ref<WebSocketPeer> &p_peer, PackedByteArray &r_packet) {
	return p_peer->get_packet_buffer(r_packet);
}

inline Error rn_send(const Ref<WebSocketPeer> &p_peer, const PackedByteArray &p_bytes, WebSocketPeer::WriteMode p_mode) {
	return p_peer->send(p_bytes.ptr(), p_bytes.size(), p_mode);
}

inline String rn_hex_encode(const PackedByteArray &p_bytes) {
	return String::hex_encode_buffer(p_bytes.ptr(), p_bytes.size());
}

inline String rn_base64_encode(const uint8_t *p_bytes, int64_t p_size) {
	return CryptoCore::b64_encode_str(p_bytes, p_size);
}

inline bool rn_base64_decode(const char *p_base64, int64_t p_length, PackedByteArray &r_bytes) {
	r_bytes.resize((p_length + 3) / 4 * 3);
	size_t decoded = 0;
	if (CryptoCore::b64_decode(r_bytes.ptrw(), r_bytes.size(), &decoded, reinterpret_cast<const uint8_t *>(p_base64), p_length) != OK) {
		r_bytes.clear();
		return false;
	}
	r_bytes.resize(decoded);
	return true;
}

inline Vector<Vector<Point2>> rn_intersect_polygons(const Vector<Point2> &p_a, const Vector<Point2> &p_b) {
	return Geometry2D::intersect_polygons(p_a, p_b);
}

inline void rn_copy_glyphs(RID p_shaped, LocalVector<Glyph> &r_glyphs, LocalVector<Glyph> &r_ellipsis) {
	const Glyph *glyphs = TS->shaped_text_get_glyphs(p_shaped);
	r_glyphs.resize(TS->shaped_text_get_glyph_count(p_shaped));
	for (uint32_t i = 0; i < r_glyphs.size(); ++i) {
		r_glyphs[i] = glyphs[i];
	}
	const Glyph *ellipsis = TS->shaped_text_get_ellipsis_glyphs(p_shaped);
	r_ellipsis.resize(TS->shaped_text_get_ellipsis_glyph_count(p_shaped));
	for (uint32_t i = 0; i < r_ellipsis.size(); ++i) {
		r_ellipsis[i] = ellipsis[i];
	}
}

inline bool rn_callp(Object *p_target, const StringName &p_method, const Variant **p_arguments, int p_count, Variant &r_result) {
	Callable::CallError error;
	r_result = p_target->callp(p_method, p_arguments, p_count, error);
	return error.error == Callable::CallError::CALL_OK;
}

inline void rn_emit_signalp(Object *p_target, const StringName &p_signal, const Variant **p_arguments, int p_count) {
	p_target->emit_signalp(p_signal, p_arguments, p_count);
}

inline bool rn_debugger_active() {
	return EngineDebugger::is_active();
}

inline List<MethodInfo> rn_method_list(const Object *p_object) {
	List<MethodInfo> methods;
	p_object->get_method_list(&methods);
	return methods;
}

inline List<MethodInfo> rn_signal_list(const Object *p_object) {
	List<MethodInfo> signals;
	p_object->get_signal_list(&signals);
	return signals;
}

inline List<PropertyInfo> rn_script_property_list(const Ref<Script> &p_script) {
	List<PropertyInfo> properties;
	p_script->get_script_property_list(&properties);
	return properties;
}

inline int rn_method_argument_count(const Object *p_object, const StringName &p_method, bool &r_valid) {
	return p_object->get_method_argument_count(p_method, &r_valid);
}

inline TypedArray<InputEvent> rn_action_events(const StringName &p_action) {
	TypedArray<InputEvent> events;
	for (const Ref<InputEvent> &event : *InputMap::get_singleton()->action_get_events(p_action)) {
		events.push_back(event);
	}
	return events;
}

inline bool rn_is_same(const Variant &p_a, const Variant &p_b) {
	return p_a.identity_compare(p_b);
}

inline Vector<StringName> rn_type_variation_list(const Ref<Theme> &p_theme, const StringName &p_base_type) {
	List<StringName> names;
	p_theme->get_type_variation_list(p_base_type, &names);
	Vector<StringName> result;
	for (const StringName &name : names) {
		result.push_back(name);
	}
	return result;
}

inline Ref<Font> rn_base_font_or_default(const Ref<FontVariation> &p_font) {
	return p_font->_get_base_font_or_default();
}

inline Dictionary rn_entries(const Dictionary &p_dictionary) {
	return p_dictionary;
}

inline Ref<Resource> rn_load(const String &p_path, const String &p_type_hint = "") {
	return ResourceLoader::load(p_path, p_type_hint);
}

inline Error rn_load_threaded_request(const String &p_path, const String &p_type_hint, ResourceLoader::CacheMode p_cache_mode = ResourceLoader::CACHE_MODE_REUSE) {
	return ResourceLoader::load_threaded_request(p_path, p_type_hint, false, p_cache_mode);
}

inline ResourceLoader::ThreadLoadStatus rn_load_threaded_get_status(const String &p_path) {
	return ResourceLoader::load_threaded_get_status(p_path);
}

inline Ref<Resource> rn_load_threaded_get(const String &p_path) {
	return ResourceLoader::load_threaded_get(p_path);
}

inline bool rn_resource_exists(const String &p_path) {
	return ResourceLoader::exists(p_path);
}

inline void rn_add_stylebox_override(Control *p_control, const StringName &p_name, const Ref<StyleBox> &p_style) {
	p_control->add_theme_style_override(p_name, p_style);
}

inline void rn_remove_stylebox_override(Control *p_control, const StringName &p_name) {
	p_control->remove_theme_style_override(p_name);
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
