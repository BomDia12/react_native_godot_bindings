#include "rn_godot_application.h"

#include "../godot_compat.h"
#include "../rn_godot.h"

#include <godot_cpp/classes/config_file.hpp>
#include <godot_cpp/classes/display_server.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/text_server.hpp>
#include <godot_cpp/classes/text_server_manager.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/classes/translation_server.hpp>
#include <godot_cpp/classes/window.hpp>

#include <cmath>

namespace {

folly::dynamic metrics(const RNDisplayMetrics &p_metrics) {
	return folly::dynamic::object("width", p_metrics.width)("height", p_metrics.height)("scale", p_metrics.scale)("fontScale", p_metrics.font_scale);
}

double finite_scale(double p_scale) {
	return std::isfinite(p_scale) && p_scale > 0 ? p_scale : 1;
}

} // namespace

// Direction preferences apply from the next start, as React Native documents.
RNGodotApplication::RNGodotApplication(std::shared_ptr<RNDisplayReadings> p_display_readings) :
		display_readings(std::move(p_display_readings)) {
	ProjectSettings *settings = ProjectSettings::get_singleton();
	Ref<ConfigFile> direction;
	direction.instantiate();
	direction->load(DIRECTION_PREFERENCES);
	force_rtl = direction->get_value("direction", "force_rtl", settings->get_setting("react_native/i18n/force_rtl", false));
	allow_rtl = direction->get_value("direction", "allow_rtl", settings->get_setting("react_native/i18n/allow_rtl", true));
	swap_left_and_right = direction->get_value("direction", "swap_rtl", settings->get_setting("react_native/i18n/swap_rtl", true));
	DisplayServer *display = DisplayServer::get_singleton();
	headless = !display || display->get_name() == "headless";
	virtual_keyboard = display && display->has_feature(DisplayServer::FEATURE_VIRTUAL_KEYBOARD);
	read_settings();
	read_locale();
}

void RNGodotApplication::read_settings() {
	ProjectSettings *settings = ProjectSettings::get_singleton();
	font_scale = settings->get_setting("react_native/text/font_scale", 1.0);
	follow_system_scheme = settings->get_setting("react_native/appearance/follow_system", false);
	project_color_scheme = String(settings->get_setting("react_native/appearance/color_scheme", "light")).utf8().get_data();
}

void RNGodotApplication::read_locale() {
	const String locale = TranslationServer::get_singleton()->get_locale();
	locale_utf8 = locale.utf8().get_data();
	locale_rtl = TextServerManager::get_singleton()->get_primary_interface()->is_locale_right_to_left(locale);
}

folly::dynamic RNGodotApplication::dimensions(const RNApplicationSnapshot &p_snapshot) {
	return folly::dynamic::object("window", metrics(p_snapshot.window))("screen", metrics(p_snapshot.screen));
}

RNApplicationSnapshot RNGodotApplication::_capture(const RNDisplayReadings::Values &p_display) const {
	std::string color_scheme;
	bool active;
	{
		std::lock_guard lock(mutex);
		color_scheme = scheme_override;
		active = !paused;
	}
	RNApplicationSnapshot captured;
	SceneTree *tree = SceneTree::get_singleton();
	Window *window = tree ? tree->get_root() : nullptr;
	ProjectSettings *settings = ProjectSettings::get_singleton();
	const Size2 size = window ? window->get_visible_rect().size : Size2(settings->get_setting("display/window/size/viewport_width", 1152), settings->get_setting("display/window/size/viewport_height", 648));
	const double scale = finite_scale(window ? window->get_final_transform().get_scale().x : 1);
	captured.window = { size.x, size.y, scale, font_scale };
	captured.screen = captured.window;
	DisplayServer *display = DisplayServer::get_singleton();
	if (!headless) {
		const double screen_scale = finite_scale(display->screen_get_scale());
		const Size2 screen = p_display.screen_size / screen_scale;
		captured.screen = { screen.x, screen.y, screen_scale, font_scale };
	}
	if (!color_scheme.empty()) {
		captured.color_scheme = color_scheme;
	} else if (follow_system_scheme && p_display.dark_mode.has_value()) {
		captured.color_scheme = *p_display.dark_mode ? "dark" : "light";
	} else {
		captured.color_scheme = project_color_scheme;
	}
	captured.active = active;
	captured.focused = headless || display->window_is_focused();
	captured.swap_left_and_right = swap_left_and_right;
	captured.locale = locale_utf8;
	captured.is_rtl = force_rtl || (allow_rtl && locale_rtl);
	captured.screen_reader = display && display->accessibility_screen_reader_active() == 1;
	captured.keyboard_height = virtual_keyboard ? display->virtual_keyboard_get_height() / scale : 0;
	return captured;
}

void RNGodotApplication::_emit(const std::string &p_name, folly::dynamic p_payload) const {
	if (emit_event) {
		emit_event(p_name, std::move(p_payload));
	}
}

RNApplicationSnapshot RNGodotApplication::get_snapshot() const {
	std::lock_guard lock(mutex);
	return snapshot;
}

// The host reads the settings again on Godot's settings_changed signal, which
// Godot defers. Until it comes, the change is in Godot's list of changed
// settings, so a change from a timer or a tween shows in the next frame too.
void RNGodotApplication::poll() {
	if (ProjectSettings::get_singleton()->check_changed_settings_in_group(settings_prefix)) {
		read_settings();
	}
	const RNApplicationSnapshot current = _capture(display_readings->get(Time::get_singleton()->get_ticks_usec()));
	RNApplicationSnapshot previous;
	bool first;
	{
		std::lock_guard lock(mutex);
		previous = snapshot;
		snapshot = current;
		first = !polled;
		polled = true;
	}
	if (first) {
		return;
	}
	if (current.window != previous.window || current.screen != previous.screen) {
		_emit("didUpdateDimensions", dimensions(current));
	}
	if (current.color_scheme != previous.color_scheme) {
		_emit("appearanceChanged", folly::dynamic::object("colorScheme", current.color_scheme));
	}
	if (current.active != previous.active) {
		_emit("appStateDidChange", folly::dynamic::object("app_state", current.active ? "active" : "background"));
	}
	if (current.focused != previous.focused) {
		_emit("appStateFocusChange", current.focused);
	}
	if (current.screen_reader != previous.screen_reader) {
		_emit("screenReaderChanged", current.screen_reader);
	}
	if (current.keyboard_height != previous.keyboard_height) {
		const folly::dynamic coordinates = folly::dynamic::object("screenX", 0)("screenY", std::max(0.0, current.window.height - current.keyboard_height))("width", current.window.width)("height", current.keyboard_height);
		_emit(current.keyboard_height > 0 ? "keyboardDidShow" : "keyboardDidHide", folly::dynamic::object("endCoordinates", coordinates)("duration", 0)("easing", "keyboard"));
	}
}

void RNGodotApplication::set_paused(bool p_paused) {
	std::lock_guard lock(mutex);
	paused = p_paused;
}

void RNGodotApplication::set_color_scheme(const std::string &p_scheme) {
	std::lock_guard lock(mutex);
	scheme_override = p_scheme == "light" || p_scheme == "dark" ? p_scheme : std::string();
}

bool RNGodotApplication::set_direction_preference(const std::string &p_option, bool p_enabled) {
	Ref<ConfigFile> preferences;
	preferences.instantiate();
	const Error loaded = preferences->load(DIRECTION_PREFERENCES);
	if (loaded != OK && loaded != ERR_FILE_NOT_FOUND) {
		return false;
	}
	preferences->set_value("direction", rn_string(p_option), p_enabled);
	return preferences->save(DIRECTION_PREFERENCES) == OK;
}
