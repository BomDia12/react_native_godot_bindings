#pragma once

#include "../rn_godot.h"
#include "rn_accessibility.h"

#include <godot_cpp/classes/check_button.hpp>
#include <godot_cpp/classes/progress_bar.hpp>

#include <functional>
#include <memory>

class RNSwitchControl : public CheckButton {
	GDCLASS(RNSwitchControl, CheckButton);
	std::function<void(bool)> changed;
	void _changed(bool p_value);

protected:
	static void _bind_methods() {}
	void _notification(int p_what) {
		if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
			rn_hide_inside_grouped_view(this);
		}
	}

public:
	RNSwitchControl();
	void set_changed_callback(std::function<void(bool)> p_changed) { changed = std::move(p_changed); }
};

class RNActivityIndicatorControl : public ProgressBar {
	GDCLASS(RNActivityIndicatorControl, ProgressBar);

protected:
	static void _bind_methods() {}
	void _notification(int p_what) {
		if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
			rn_hide_inside_grouped_view(this);
		}
	}

public:
	RNActivityIndicatorControl();
};
