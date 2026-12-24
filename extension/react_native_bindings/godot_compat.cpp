#include "godot_compat.h"

#include "core/config/engine.h"
#include "core/crypto/crypto.h"
#include "core/crypto/crypto_core.h"
#include "core/debugger/engine_debugger.h"
#include "core/input/input_event.h"
#include "core/input/input_map.h"
#include "core/io/file_access.h"
#include "core/io/resource_saver.h"
#include "core/math/geometry_2d.h"
#include "core/object/class_db.h"
#include "core/object/script_language.h"
#include "core/os/os.h"
#include "scene/gui/control.h"
#include "scene/resources/font.h"
#include "scene/resources/theme.h"
#include "servers/text/text_server.h"

#include "modules/websocket/websocket_peer.h"

#ifdef RN_GDEXTENSION

#include "core/string/print_string.h"
#include "core/variant/array.h"
#include "scene/theme/theme_db.h"

#include <cstring>
#include <thread>

namespace {
Ref<TextServer> text_server;
std::thread::id main_thread;

PackedVector2Array to_packed(const ::Vector<Vector2> &p_values) {
	PackedVector2Array packed;
	packed.resize(p_values.size());
	memcpy(packed.ptrw(), p_values.ptr(), p_values.size() * sizeof(Vector2));
	return packed;
}

template <typename T, typename P>
::Vector<T> to_vector(const P &p_values) {
	::Vector<T> values;
	values.resize(p_values.size());
	const auto *source = p_values.ptr();
	for (int64_t i = 0; i < values.size(); ++i) {
		values.set(i, T(source[i]));
	}
	return values;
}

template <typename T>
List<T> from_dictionaries(const TypedArray<Dictionary> &p_dictionaries) {
	List<T> result;
	for (int64_t i = 0; i < p_dictionaries.size(); ++i) {
		result.push_back(T::from_dict(p_dictionaries[i]));
	}
	return result;
}

Glyph to_glyph(const Dictionary &p_glyph) {
	Glyph glyph;
	glyph.start = p_glyph["start"];
	glyph.end = p_glyph["end"];
	glyph.count = int(p_glyph["count"]);
	glyph.repeat = int(p_glyph["repeat"]);
	glyph.flags = int(p_glyph["flags"]);
	const Vector2 offset = p_glyph["offset"];
	glyph.x_off = offset.x;
	glyph.y_off = offset.y;
	glyph.advance = p_glyph["advance"];
	glyph.font_rid = p_glyph["font_rid"];
	glyph.font_size = p_glyph["font_size"];
	glyph.index = p_glyph["index"];
	return glyph;
}

void to_glyphs(const TypedArray<Dictionary> &p_glyphs, LocalVector<Glyph> &r_glyphs) {
	r_glyphs.resize(p_glyphs.size());
	for (uint32_t i = 0; i < r_glyphs.size(); ++i) {
		r_glyphs[i] = to_glyph(p_glyphs[i]);
	}
}

// What mbedtls_base64_decode, which the engine's decoder uses, accepts, so
// Marshalls never prints an error for JavaScript's input.
bool is_base64(const char *p_base64, int64_t p_length) {
	int64_t symbols = 0;
	int equals = 0;
	for (int64_t i = 0; i < p_length; ++i) {
		bool spaces = false;
		while (i < p_length && p_base64[i] == ' ') {
			++i;
			spaces = true;
		}
		if (i == p_length) {
			break;
		}
		if (p_base64[i] == '\n' || (p_base64[i] == '\r' && i + 1 < p_length && p_base64[i + 1] == '\n')) {
			continue;
		}
		if (spaces) {
			return false;
		}
		const char character = p_base64[i];
		if (character == '=') {
			if (++equals > 2) {
				return false;
			}
		} else if (equals > 0 || !(is_ascii_alphanumeric_char(character) || character == '+' || character == '/')) {
			return false;
		}
		++symbols;
	}
	return symbols % 4 == 0;
}
} //namespace

TextServer *rn_text_server() {
	return text_server.ptr();
}

void rn_capture_text_server() {
	text_server = TextServerManager::get_singleton()->get_primary_interface();
}

void rn_release_text_server() {
	text_server.unref();
}

void rn_capture_main_thread() {
	main_thread = std::this_thread::get_id();
}

bool rn_is_main_thread() {
	return std::this_thread::get_id() == main_thread;
}

Variant rn_global_def(const String &p_name, const Variant &p_default) {
	return rn_global_def(PropertyInfo(p_default.get_type(), p_name), p_default);
}

Variant rn_global_def(const PropertyInfo &p_info, const Variant &p_default) {
	ProjectSettings *settings = ProjectSettings::get_singleton();
	if (!settings->has_setting(p_info.name)) {
		settings->set_setting(p_info.name, p_default);
	}
	settings->set_initial_value(p_info.name, p_default);
	Dictionary info;
	info["name"] = p_info.name;
	info["type"] = p_info.type;
	info["hint"] = p_info.hint;
	info["hint_string"] = p_info.hint_string;
	settings->add_property_info(info);
	return GLOBAL_GET(p_info.name);
}

void rn_register_singleton(const StringName &p_name, Object *p_object) {
	Engine::get_singleton()->register_singleton(p_name, p_object);
}

void rn_unregister_singleton(const StringName &p_name) {
	Engine::get_singleton()->unregister_singleton(p_name);
}

bool rn_class_has_member(const StringName &p_class, const StringName &p_name) {
	if (ClassDB::class_has_signal(p_class, p_name) || ClassDB::class_has_method(p_class, p_name)) {
		return true;
	}
	const TypedArray<Dictionary> properties = ClassDB::class_get_property_list(p_class);
	for (int64_t i = 0; i < properties.size(); ++i) {
		if (StringName(Dictionary(properties[i])["name"]) == p_name) {
			return true;
		}
	}
	return false;
}

bool rn_has_cmdline_arg(const String &p_argument) {
	return OS::get_singleton()->get_cmdline_args().has(p_argument);
}

int rn_execute(const String &p_path, const PackedStringArray &p_arguments, String &r_output) {
	Array output;
	const int exit_code = OS::get_singleton()->execute(p_path, p_arguments, output, true);
	r_output = output.is_empty() ? String() : String(output[0]);
	return exit_code;
}

Dictionary rn_execute_with_pipe(const String &p_path, const PackedStringArray &p_arguments) {
	return OS::get_singleton()->execute_with_pipe(p_path, p_arguments, false);
}

String rn_keycode_string(Key p_keycode) {
	return OS::get_singleton()->get_keycode_string(p_keycode);
}

bool rn_file_exists(const String &p_path) {
	return FileAccess::file_exists(p_path);
}

bool rn_resource_cached(const String &p_path) {
	return ResourceLoader::get_singleton()->has_cached(p_path);
}

bool rn_resource_exists(const String &p_path) {
	return ResourceLoader::get_singleton()->exists(p_path);
}

Ref<Resource> rn_load(const String &p_path, const String &p_type_hint) {
	return ResourceLoader::get_singleton()->load(p_path, p_type_hint);
}

Error rn_save(const Ref<Resource> &p_resource, const String &p_path) {
	return ResourceSaver::get_singleton()->save(p_resource, p_path);
}

Error rn_load_threaded_request(const String &p_path, const String &p_type_hint, ResourceLoader::CacheMode p_cache_mode) {
	return ResourceLoader::get_singleton()->load_threaded_request(p_path, p_type_hint, false, p_cache_mode);
}

ResourceLoader::ThreadLoadStatus rn_load_threaded_get_status(const String &p_path) {
	return ResourceLoader::get_singleton()->load_threaded_get_status(p_path);
}

Ref<Resource> rn_load_threaded_get(const String &p_path) {
	return ResourceLoader::get_singleton()->load_threaded_get(p_path);
}

Ref<X509Certificate> rn_create_certificate() {
	return Ref<X509Certificate>(memnew(X509Certificate));
}

Ref<WebSocketPeer> rn_create_web_socket() {
	return Ref<WebSocketPeer>(memnew(WebSocketPeer));
}

Error rn_get_packet(const Ref<WebSocketPeer> &p_peer, PackedByteArray &r_packet) {
	r_packet = p_peer->get_packet();
	return p_peer->get_packet_error();
}

Error rn_send(const Ref<WebSocketPeer> &p_peer, const PackedByteArray &p_bytes, bool p_text) {
	return p_peer->send(p_bytes, p_text ? WebSocketPeer::WRITE_MODE_TEXT : WebSocketPeer::WRITE_MODE_BINARY);
}

String rn_hex_encode(const PackedByteArray &p_bytes) {
	return p_bytes.hex_encode();
}

String rn_base64_encode(const uint8_t *p_bytes, int64_t p_size) {
	PackedByteArray bytes;
	bytes.resize(p_size);
	memcpy(bytes.ptrw(), p_bytes, p_size);
	return Marshalls::get_singleton()->raw_to_base64(bytes);
}

bool rn_base64_decode(const char *p_base64, int64_t p_length, PackedByteArray &r_bytes) {
	if (!is_base64(p_base64, p_length)) {
		r_bytes.clear();
		return false;
	}
	r_bytes = Marshalls::get_singleton()->base64_to_raw(String::utf8(p_base64, p_length));
	return true;
}

::Vector<::Vector<Point2>> rn_intersect_polygons(const ::Vector<Point2> &p_a, const ::Vector<Point2> &p_b) {
	const TypedArray<PackedVector2Array> polygons = Geometry2D::get_singleton()->intersect_polygons(to_packed(p_a), to_packed(p_b));
	::Vector<::Vector<Point2>> result;
	for (int64_t i = 0; i < polygons.size(); ++i) {
		result.push_back(to_vector<Point2>(PackedVector2Array(polygons[i])));
	}
	return result;
}

void rn_copy_glyphs(RID p_shaped, LocalVector<Glyph> &r_glyphs, LocalVector<Glyph> &r_ellipsis) {
	to_glyphs(TS->shaped_text_get_glyphs(p_shaped), r_glyphs);
	to_glyphs(TS->shaped_text_get_ellipsis_glyphs(p_shaped), r_ellipsis);
}

bool rn_callp(Object *p_target, const StringName &p_method, const Variant **p_arguments, int p_count, Variant &r_result) {
	GDExtensionCallError error;
	Variant(p_target).callp(p_method, p_arguments, p_count, r_result, error);
	return error.error == GDEXTENSION_CALL_OK;
}

void rn_emit_signalp(Object *p_target, const StringName &p_signal, const Variant **p_arguments, int p_count) {
	const Variant signal = p_signal;
	LocalVector<const Variant *> arguments;
	arguments.push_back(&signal);
	for (int i = 0; i < p_count; ++i) {
		arguments.push_back(p_arguments[i]);
	}
	Variant result;
	GDExtensionCallError error;
	Variant(p_target).callp("emit_signal", arguments.ptr(), int(arguments.size()), result, error);
}

bool rn_debugger_active() {
	return EngineDebugger::get_singleton()->is_active();
}

static bool find_named(const TypedArray<Dictionary> &p_infos, const StringName &p_name, MethodInfo &r_info) {
	for (int64_t i = 0; i < p_infos.size(); ++i) {
		const Dictionary info = p_infos[i];
		if (StringName(info["name"]) == p_name) {
			r_info = MethodInfo::from_dict(info);
			return true;
		}
	}
	return false;
}

// An object's full method and signal lists cross the API as a Dictionary for
// every inherited entry, so the lookups read only the class or script that
// declares the name, in the order the full lists give.
bool rn_method_info(const Object *p_object, const StringName &p_method, MethodInfo &r_info) {
	for (StringName level = p_object->get_class(); !level.is_empty(); level = ClassDB::get_parent_class(level)) {
		if (ClassDB::class_has_method(level, p_method, true)) {
			return find_named(ClassDB::class_get_method_list(level, true), p_method, r_info);
		}
	}
	const Ref<Script> script = p_object->get_script();
	return (script.is_valid() && find_named(script->get_script_method_list(), p_method, r_info)) || find_named(p_object->get_method_list(), p_method, r_info);
}

bool rn_signal_info(const Object *p_object, const StringName &p_signal, MethodInfo &r_info) {
	const Ref<Script> script = p_object->get_script();
	if (script.is_valid() && find_named(script->get_script_signal_list(), p_signal, r_info)) {
		return true;
	}
	const Dictionary native = ClassDB::class_get_signal(p_object->get_class(), p_signal);
	if (!native.is_empty()) {
		r_info = MethodInfo::from_dict(native);
		return true;
	}
	return find_named(p_object->get_signal_list(), p_signal, r_info);
}

List<PropertyInfo> rn_script_property_list(const Ref<Script> &p_script) {
	return from_dictionaries<PropertyInfo>(p_script->get_script_property_list());
}

int rn_method_argument_count(const Object *p_object, const StringName &p_method, bool &r_valid) {
	r_valid = p_object->has_method(p_method);
	return p_object->get_method_argument_count(p_method);
}

TypedArray<InputEvent> rn_action_events(const StringName &p_action) {
	return InputMap::get_singleton()->action_get_events(p_action);
}

bool rn_is_same(const Variant &p_a, const Variant &p_b) {
	return UtilityFunctions::is_same(p_a, p_b);
}

::Vector<StringName> rn_type_variation_list(const Ref<Theme> &p_theme, const StringName &p_base_type) {
	return to_vector<StringName>(p_theme->get_type_variation_list(p_base_type));
}

::Vector<StringName> rn_theme_color_types(const Ref<Theme> &p_theme) {
	return to_vector<StringName>(p_theme->get_color_type_list());
}

::Vector<StringName> rn_theme_color_names(const Ref<Theme> &p_theme, const StringName &p_type) {
	return to_vector<StringName>(p_theme->get_color_list(p_type));
}

// The themes FontVariation looks in outside the editor: the project's, then the default.
Ref<Font> rn_base_font_or_default(const Ref<FontVariation> &p_font) {
	if (p_font->get_base_font().is_valid()) {
		return p_font->get_base_font();
	}
	ThemeDB *themes = ThemeDB::get_singleton();
	for (const Ref<Theme> &theme : { themes->get_project_theme(), themes->get_default_theme() }) {
		for (const StringName &type : { StringName("FontVariation"), StringName("Font") }) {
			if (theme.is_valid() && theme->has_font("font", type)) {
				return theme->get_font("font", type);
			}
		}
	}
	return themes->get_fallback_font();
}

void rn_add_stylebox_override(Control *p_control, const StringName &p_name, const Ref<StyleBox> &p_style) {
	p_control->add_theme_stylebox_override(p_name, p_style);
}

void rn_remove_stylebox_override(Control *p_control, const StringName &p_name) {
	p_control->remove_theme_stylebox_override(p_name);
}

std::vector<KeyValue<Variant, Variant>> rn_entries(const Dictionary &p_dictionary) {
	const Array keys = p_dictionary.keys();
	const Array values = p_dictionary.values();
	std::vector<KeyValue<Variant, Variant>> entries;
	entries.reserve(keys.size());
	for (int64_t i = 0; i < keys.size(); ++i) {
		entries.emplace_back(keys[i], values[i]);
	}
	return entries;
}

#else

#include "core/io/resource.h"
#include "core/os/thread.h"

void rn_capture_text_server() {}
void rn_release_text_server() {}
void rn_capture_main_thread() {}

bool rn_is_main_thread() {
	return Thread::is_main_thread();
}

Variant rn_global_def(const String &p_name, const Variant &p_default) {
	return _GLOBAL_DEF(p_name, p_default);
}

Variant rn_global_def(const PropertyInfo &p_info, const Variant &p_default) {
	return _GLOBAL_DEF(p_info, p_default);
}

void rn_register_singleton(const StringName &p_name, Object *p_object) {
	Engine::get_singleton()->add_singleton(Engine::Singleton(p_name, p_object, p_name));
}

void rn_unregister_singleton(const StringName &p_name) {
	Engine::get_singleton()->remove_singleton(p_name);
}

bool rn_class_has_member(const StringName &p_class, const StringName &p_name) {
	return ClassDB::has_property(p_class, p_name) || ClassDB::has_signal(p_class, p_name) || ClassDB::has_method(p_class, p_name);
}

bool rn_has_cmdline_arg(const String &p_argument) {
	return OS::get_singleton()->get_cmdline_args().find(p_argument) != nullptr;
}

int rn_execute(const String &p_path, const PackedStringArray &p_arguments, String &r_output) {
	List<String> arguments;
	for (const String &argument : p_arguments) {
		arguments.push_back(argument);
	}
	int exit_code = -1;
	return OS::get_singleton()->execute(p_path, arguments, &r_output, &exit_code, true) == OK ? exit_code : -1;
}

Dictionary rn_execute_with_pipe(const String &p_path, const PackedStringArray &p_arguments) {
	List<String> arguments;
	for (const String &argument : p_arguments) {
		arguments.push_back(argument);
	}
	return OS::get_singleton()->execute_with_pipe(p_path, arguments, false);
}

String rn_keycode_string(Key p_keycode) {
	return keycode_get_string(p_keycode);
}

bool rn_file_exists(const String &p_path) {
	return FileAccess::exists(p_path);
}

bool rn_resource_cached(const String &p_path) {
	return ResourceCache::has(p_path);
}

bool rn_resource_exists(const String &p_path) {
	return ResourceLoader::exists(p_path);
}

Ref<Resource> rn_load(const String &p_path, const String &p_type_hint) {
	return ResourceLoader::load(p_path, p_type_hint);
}

Error rn_save(const Ref<Resource> &p_resource, const String &p_path) {
	return ResourceSaver::save(p_resource, p_path);
}

Error rn_load_threaded_request(const String &p_path, const String &p_type_hint, ResourceLoader::CacheMode p_cache_mode) {
	return ResourceLoader::load_threaded_request(p_path, p_type_hint, false, p_cache_mode);
}

ResourceLoader::ThreadLoadStatus rn_load_threaded_get_status(const String &p_path) {
	return ResourceLoader::load_threaded_get_status(p_path);
}

Ref<Resource> rn_load_threaded_get(const String &p_path) {
	return ResourceLoader::load_threaded_get(p_path);
}

Ref<X509Certificate> rn_create_certificate() {
	return Ref<X509Certificate>(X509Certificate::create());
}

Ref<WebSocketPeer> rn_create_web_socket() {
	return Ref<WebSocketPeer>(WebSocketPeer::create());
}

Error rn_get_packet(const Ref<WebSocketPeer> &p_peer, PackedByteArray &r_packet) {
	return p_peer->get_packet_buffer(r_packet);
}

Error rn_send(const Ref<WebSocketPeer> &p_peer, const PackedByteArray &p_bytes, bool p_text) {
	return p_peer->send(p_bytes.ptr(), p_bytes.size(), p_text ? WebSocketPeer::WRITE_MODE_TEXT : WebSocketPeer::WRITE_MODE_BINARY);
}

String rn_hex_encode(const PackedByteArray &p_bytes) {
	return String::hex_encode_buffer(p_bytes.ptr(), p_bytes.size());
}

String rn_base64_encode(const uint8_t *p_bytes, int64_t p_size) {
	return CryptoCore::b64_encode_str(p_bytes, p_size);
}

bool rn_base64_decode(const char *p_base64, int64_t p_length, PackedByteArray &r_bytes) {
	r_bytes.resize((p_length + 3) / 4 * 3);
	size_t decoded = 0;
	if (CryptoCore::b64_decode(r_bytes.ptrw(), r_bytes.size(), &decoded, reinterpret_cast<const uint8_t *>(p_base64), p_length) != OK) {
		r_bytes.clear();
		return false;
	}
	r_bytes.resize(decoded);
	return true;
}

Vector<Vector<Point2>> rn_intersect_polygons(const Vector<Point2> &p_a, const Vector<Point2> &p_b) {
	return Geometry2D::intersect_polygons(p_a, p_b);
}

void rn_copy_glyphs(RID p_shaped, LocalVector<Glyph> &r_glyphs, LocalVector<Glyph> &r_ellipsis) {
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

bool rn_callp(Object *p_target, const StringName &p_method, const Variant **p_arguments, int p_count, Variant &r_result) {
	Callable::CallError error;
	r_result = p_target->callp(p_method, p_arguments, p_count, error);
	return error.error == Callable::CallError::CALL_OK;
}

void rn_emit_signalp(Object *p_target, const StringName &p_signal, const Variant **p_arguments, int p_count) {
	p_target->emit_signalp(p_signal, p_arguments, p_count);
}

bool rn_debugger_active() {
	return EngineDebugger::is_active();
}

static bool find_named(const List<MethodInfo> &p_infos, const StringName &p_name, MethodInfo &r_info) {
	for (const MethodInfo &info : p_infos) {
		if (info.name == p_name) {
			r_info = info;
			return true;
		}
	}
	return false;
}

bool rn_method_info(const Object *p_object, const StringName &p_method, MethodInfo &r_info) {
	List<MethodInfo> methods;
	p_object->get_method_list(&methods);
	return find_named(methods, p_method, r_info);
}

bool rn_signal_info(const Object *p_object, const StringName &p_signal, MethodInfo &r_info) {
	List<MethodInfo> signals;
	p_object->get_signal_list(&signals);
	return find_named(signals, p_signal, r_info);
}

List<PropertyInfo> rn_script_property_list(const Ref<Script> &p_script) {
	List<PropertyInfo> properties;
	p_script->get_script_property_list(&properties);
	return properties;
}

int rn_method_argument_count(const Object *p_object, const StringName &p_method, bool &r_valid) {
	return p_object->get_method_argument_count(p_method, &r_valid);
}

TypedArray<InputEvent> rn_action_events(const StringName &p_action) {
	TypedArray<InputEvent> events;
	for (const Ref<InputEvent> &event : *InputMap::get_singleton()->action_get_events(p_action)) {
		events.push_back(event);
	}
	return events;
}

bool rn_is_same(const Variant &p_a, const Variant &p_b) {
	return p_a.identity_compare(p_b);
}

static Vector<StringName> to_vector(const List<StringName> &p_names) {
	Vector<StringName> result;
	for (const StringName &name : p_names) {
		result.push_back(name);
	}
	return result;
}

Vector<StringName> rn_type_variation_list(const Ref<Theme> &p_theme, const StringName &p_base_type) {
	List<StringName> names;
	p_theme->get_type_variation_list(p_base_type, &names);
	return to_vector(names);
}

Vector<StringName> rn_theme_color_types(const Ref<Theme> &p_theme) {
	List<StringName> types;
	p_theme->get_color_type_list(&types);
	return to_vector(types);
}

Vector<StringName> rn_theme_color_names(const Ref<Theme> &p_theme, const StringName &p_type) {
	List<StringName> names;
	p_theme->get_color_list(p_type, &names);
	return to_vector(names);
}

Ref<Font> rn_base_font_or_default(const Ref<FontVariation> &p_font) {
	return p_font->_get_base_font_or_default();
}

void rn_add_stylebox_override(Control *p_control, const StringName &p_name, const Ref<StyleBox> &p_style) {
	p_control->add_theme_style_override(p_name, p_style);
}

void rn_remove_stylebox_override(Control *p_control, const StringName &p_name) {
	p_control->remove_theme_style_override(p_name);
}

#endif
