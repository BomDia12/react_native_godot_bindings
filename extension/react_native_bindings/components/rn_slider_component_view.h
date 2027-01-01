#pragma once

#include "../rn_godot.h"
#include "rn_boxed_component_view.h"
#include "rn_texture_sources.h"

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/slider.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <react/renderer/components/RNCSlider/Props.h>

#include <functional>

// A host, because switching orientation replaces the Godot slider while React
// keeps the same view.
class RNSliderHost : public Control {
	GDCLASS(RNSliderHost, Control);

	std::function<void()> drag_started;
	std::function<void()> drag_ended;
	std::function<void(double)> value_changed;
	std::function<void(bool)> focus_changed;
	Slider *slider = nullptr;
	Rect2 area;

	void _drag_started();
	void _drag_ended(bool p_changed);
	void _value_changed(double p_value);
	void _focus_changed(bool p_focused);

protected:
	static void _bind_methods() {}
	void _notification(int p_what);

public:
	void set_vertical(bool p_vertical);
	// Where the slider lies, inside the border and padding.
	void set_area(const Rect2 &p_area);
	Slider *get_slider() const { return slider; }
	void set_callbacks(std::function<void()> p_started, std::function<void()> p_ended, std::function<void(double)> p_changed, std::function<void(bool)> p_focus_changed);
};

class RNSliderComponentView : public RNBoxedComponentView {
	RNSliderHost *host;
	RNTextureSources sources;
	double lower_limit = 0;
	double upper_limit = 0;
	double range_sum = 0;
	bool inverted = false;
	Ref<Texture2D> thumb_texture;
	Ref<Texture2D> track_texture;
	Ref<Texture2D> minimum_track_texture;
	Ref<Texture2D> maximum_track_texture;
	ObjectID thumb_slider;
	Ref<Texture2D> thumb_source;
	float thumb_built_size = 0;
	std::optional<Color> thumb_built_tint;

	void _apply_thumb(Slider *p_slider, const facebook::react::RNCSliderProps &p_props);
	void _set_texture(int p_slot, const Ref<Texture2D> &p_texture);
	void _apply_appearance();
	double _react_value(double p_slider_value) const;
	double _slider_value(double p_react_value) const;
	double _clamped(double p_react_value) const;

protected:
	void theme_changed() override;

public:
	RNSliderComponentView(facebook::react::Tag p_tag, std::shared_ptr<RNImageService> p_images);
	~RNSliderComponentView() override;
	bool owns_activation() const override { return true; }
	Vector<Control *> get_input_controls() const override { return { host->get_slider() }; }
	bool owns_input_control(Control *p_control) const override { return p_control == host || p_control == host->get_slider(); }
	Control *get_focus_control() const override { return host->get_slider(); }
	void update_props(const facebook::react::Props::Shared &p_old, const facebook::react::Props::Shared &p_new) override;
	void update_layout(const facebook::react::LayoutMetrics &p_metrics) override;
	void update_event_emitter(const facebook::react::EventEmitter::Shared &p_emitter) override;
};
