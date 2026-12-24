#include "godot_compat.h"

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/engine_debugger.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/font_variation.hpp>
#include <godot_cpp/classes/geometry2d.hpp>
#include <godot_cpp/classes/glyph.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/input_map.hpp>
#include <godot_cpp/classes/marshalls.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/classes/resource_saver.hpp>
#include <godot_cpp/classes/script.hpp>
#include <godot_cpp/classes/style_box.hpp>
#include <godot_cpp/classes/text_server.hpp>
#include <godot_cpp/classes/text_server_manager.hpp>
#include <godot_cpp/classes/theme.hpp>
#include <godot_cpp/classes/theme_db.hpp>
#include <godot_cpp/classes/web_socket_peer.hpp>
#include <godot_cpp/classes/x509_certificate.hpp>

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

Variant rn_global_get(const String &p_name) {
	return ProjectSettings::get_singleton()->get_setting_with_override(p_name);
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
	return rn_global_get(p_info.name);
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

int rn_execute(const String &p_path, const PackedStringArray &p_arguments, String &r_output) {
	Array output;
	const int exit_code = OS::get_singleton()->execute(p_path, p_arguments, output, true);
	r_output = output.is_empty() ? String() : String(output[0]);
	return exit_code;
}

Error rn_get_packet(const Ref<WebSocketPeer> &p_peer, PackedByteArray &r_packet) {
	r_packet = p_peer->get_packet();
	return p_peer->get_packet_error();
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
	to_glyphs(text_server->shaped_text_get_glyphs(p_shaped), r_glyphs);
	to_glyphs(text_server->shaped_text_get_ellipsis_glyphs(p_shaped), r_ellipsis);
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

// The themes FontVariation looks in outside the editor: the project's, then the default.
String rn_string(const std::string &p_utf8) {
	if (p_utf8.find('\0') == std::string::npos) {
		return String::utf8(p_utf8.data(), p_utf8.size());
	}
	std::string replaced;
	for (char character : p_utf8) {
		character == '\0' ? replaced += "\uFFFD" : replaced += character;
	}
	return String::utf8(replaced.data(), replaced.size());
}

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
