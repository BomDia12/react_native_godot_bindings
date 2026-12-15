#pragma once

#include "../host/rn_display_readings.h"

#include "core/string/ustring.h"

#include <folly/dynamic.h>

#include <functional>
#include <memory>
#include <mutex>
#include <string>

struct RNDisplayMetrics {
	double width = 0;
	double height = 0;
	double scale = 1;
	double font_scale = 1;

	bool operator==(const RNDisplayMetrics &) const = default;
};

struct RNApplicationSnapshot {
	RNDisplayMetrics window;
	RNDisplayMetrics screen;
	std::string color_scheme = "light";
	bool active = true;
	bool focused = true;
	bool is_rtl = false;
	bool swap_left_and_right = true;
	std::string locale;
	double keyboard_height = 0;
	bool screen_reader = false;
};

// Application-wide state that React Native modules read on the JS thread. The
// main thread refreshes it every frame and reports changes as device events.
class RNGodotApplication {
	mutable std::mutex mutex;
	std::shared_ptr<RNDisplayReadings> display_readings;
	RNApplicationSnapshot snapshot;
	std::string scheme_override;
	bool paused = false;
	bool force_rtl = false;
	bool allow_rtl = true;
	bool swap_left_and_right = true;
	bool polled = false;
	std::function<void(const std::string &, folly::dynamic)> emit_event;
	// The display server's facts are fixed for the run. The settings and the
	// locale are read again when they change.
	String settings_prefix = SETTINGS_PREFIX;
	double font_scale = 1;
	bool follow_system_scheme = false;
	std::string project_color_scheme = "light";
	bool headless = true;
	bool virtual_keyboard = false;
	std::string locale_utf8;
	bool locale_rtl = false;

	RNApplicationSnapshot _capture(const RNDisplayReadings::Values &p_display) const;
	void _emit(const std::string &p_name, folly::dynamic p_payload) const;

public:
	static constexpr const char *DIRECTION_PREFERENCES = "user://react_native_direction.cfg";
	static constexpr const char *SETTINGS_PREFIX = "react_native/";

	explicit RNGodotApplication(std::shared_ptr<RNDisplayReadings> p_display_readings);
	void set_event_emitter(std::function<void(const std::string &, folly::dynamic)> p_emit) { emit_event = std::move(p_emit); }
	RNApplicationSnapshot get_snapshot() const;
	void read_settings();
	void read_locale();
	// I18nManager.forceRTL from the previous run, which lays every surface out right to left.
	bool forces_rtl() const { return force_rtl; }
	void poll();
	void set_paused(bool p_paused);
	void set_color_scheme(const std::string &p_scheme);
	bool set_direction_preference(const std::string &p_option, bool p_enabled);

	static folly::dynamic dimensions(const RNApplicationSnapshot &p_snapshot);
};
