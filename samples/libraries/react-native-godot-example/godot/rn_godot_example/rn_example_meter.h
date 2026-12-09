#pragma once

#include "react_native_bindings/components/rn_accessibility.h"

#include "scene/gui/progress_bar.h"

#include <functional>

class RNExampleMeterControl : public ProgressBar {
	GDCLASS(RNExampleMeterControl, ProgressBar);
	std::function<void(double)> value_changed;

protected:
	static void _bind_methods() {}
	void _notification(int p_what) {
		if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
			rn_hide_inside_grouped_view(this);
		}
	}
	void _value_changed(double p_value) override {
		if (value_changed) {
			value_changed(p_value);
		}
	}

public:
	void set_value_changed_callback(std::function<void(double)> p_callback) { value_changed = std::move(p_callback); }
};
