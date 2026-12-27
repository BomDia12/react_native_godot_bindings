#include "rn_display_readings.h"

#include "../rn_godot.h"

#include <godot_cpp/classes/display_server.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/os.hpp>

RNDisplayReadings::Values RNDisplayReadings::read_display_server() {
	Values values;
	DisplayServer *display = DisplayServer::get_singleton();
	if (!display) {
		return values;
	}
	values.can_draw = display->window_can_draw();
	values.refresh_rate = display->screen_get_refresh_rate();
	if (display->get_name() != "headless") {
		values.screen_size = display->screen_get_size();
		values.screen_scale = display->screen_get_scale();
	}
	if (display->is_dark_mode_supported()) {
		values.dark_mode = display->is_dark_mode();
	}
	if (OS::get_singleton()->has_feature("mobile")) {
		values.safe_area = display->get_display_safe_area();
	}
	return values;
}

bool RNDisplayReadings::invalidated_by(int p_notification) {
	switch (p_notification) {
		case Node::NOTIFICATION_WM_POSITION_CHANGED:
		case Node::NOTIFICATION_WM_DPI_CHANGE:
		case Node::NOTIFICATION_WM_WINDOW_FOCUS_IN:
		case Node::NOTIFICATION_WM_WINDOW_FOCUS_OUT:
		case Node::NOTIFICATION_APPLICATION_FOCUS_IN:
		case Node::NOTIFICATION_APPLICATION_FOCUS_OUT:
		case Node::NOTIFICATION_APPLICATION_PAUSED:
		case Node::NOTIFICATION_APPLICATION_RESUMED:
			return true;
		default:
			return false;
	}
}

RNDisplayReadings::RNDisplayReadings(std::function<Values()> p_read) :
		read(std::move(p_read)) {}

const RNDisplayReadings::Values &RNDisplayReadings::get(uint64_t p_now_usec) {
	if (stale || p_now_usec >= read_usec + REFRESH_USEC) {
		values = read();
		read_usec = p_now_usec;
		++read_count;
		stale = false;
	}
	return values;
}
