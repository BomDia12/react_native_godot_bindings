#pragma once

#include "rn_godot.h"

#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/resource_loader.hpp>

#include <algorithm>
#include <string>
#include <vector>

#define SNAME(m_arg) ([]() -> const StringName & { static const StringName sname(m_arg, true); return sname; })()

// Godot sets the primary text server before extensions initialize at SCENE level, and
// it doesn't change while React Native runs.
TextServer *rn_text_server();

void rn_capture_text_server();
void rn_release_text_server();
void rn_capture_main_thread();
bool rn_is_main_thread();

Variant rn_global_get(const String &p_name);
Variant rn_global_def(const String &p_name, const Variant &p_default);
Variant rn_global_def(const PropertyInfo &p_info, const Variant &p_default);
bool rn_class_has_member(const StringName &p_class, const StringName &p_name);
// Returns the exit code, or -1 when the process doesn't start.
int rn_execute(const String &p_path, const PackedStringArray &p_arguments, String &r_output);
Error rn_get_packet(const Ref<WebSocketPeer> &p_peer, PackedByteArray &r_packet);
String rn_base64_encode(const uint8_t *p_bytes, int64_t p_size);
bool rn_base64_decode(const char *p_base64, int64_t p_length, PackedByteArray &r_bytes);
::Vector<::Vector<Point2>> rn_intersect_polygons(const ::Vector<Point2> &p_a, const ::Vector<Point2> &p_b);
void rn_copy_glyphs(RID p_shaped, LocalVector<Glyph> &r_glyphs, LocalVector<Glyph> &r_ellipsis);
bool rn_callp(Object *p_target, const StringName &p_method, const Variant **p_arguments, int p_count, Variant &r_result);
void rn_emit_signalp(Object *p_target, const StringName &p_signal, const Variant **p_arguments, int p_count);
bool rn_method_info(const Object *p_object, const StringName &p_method, MethodInfo &r_info);
bool rn_signal_info(const Object *p_object, const StringName &p_signal, MethodInfo &r_info);
List<PropertyInfo> rn_script_property_list(const Ref<Script> &p_script);
int rn_method_argument_count(const Object *p_object, const StringName &p_method, bool &r_valid);
Ref<Font> rn_base_font_or_default(const Ref<FontVariation> &p_font);

// Godot strings can't hold NUL characters, and decoding stops at one. Each becomes
// U+FFFD, as in String.chr(0), which keeps the rest of a text that is only shown.
String rn_string(const std::string &p_utf8);

inline bool rn_has_char(const String &p_string, char32_t p_char) {
	const char32_t *characters = p_string.ptr();
	return std::find(characters, characters + p_string.length(), p_char) != characters + p_string.length();
}

// godot-cpp's Dictionary has no iterator.
std::vector<KeyValue<Variant, Variant>> rn_entries(const Dictionary &p_dictionary);

// godot-cpp's custom callables report call errors in the extension interface's type.
class RNCallableCustom : public CallableCustom {
public:
	virtual void call_custom(const Variant **p_arguments, int p_count) const = 0;
	void call(const Variant **p_arguments, int p_count, Variant &, GDExtensionCallError &r_error) const override {
		r_error.error = GDEXTENSION_CALL_OK;
		call_custom(p_arguments, p_count);
	}
};
