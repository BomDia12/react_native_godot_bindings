#pragma once

#include "../godot_compat.h"
#include "../mounting/rn_component_view.h"

#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/sub_viewport.hpp>
#include <godot_cpp/classes/texture_rect.hpp>

#include <functional>

// Shows a viewport GDScript registered under a name. The game keeps owning the
// viewport, which can show the live world, unlike a GodotScene.
class RNViewportViewControl : public TextureRect {
	GDCLASS(RNViewportViewControl, TextureRect);

	String viewport_name;
	ObjectID shown;
	ObjectID followed;
	bool match_size = false;
	bool forward_input = false;
	bool resolved = false;
	std::function<void()> loaded;
	std::function<void(const String &)> failed;

	SubViewport *_viewport() const;
	void _resolve();
	void _follow_viewport(SubViewport *p_viewport);
	void _registration_changed(const String &p_name);
	void _viewport_exiting();
	void _update_viewport_size();
	Transform2D _to_viewport() const;

protected:
	static void _bind_methods() {}
	void _notification(int p_what);

public:
	void _gui_input(const Ref<InputEvent> &p_event) override;
	void set_callbacks(std::function<void()> p_loaded, std::function<void(const String &)> p_failed);
	void set_viewport_name(const String &p_name);
	void set_match_size(bool p_match);
	void set_forward_input(bool p_forward);
};

class RNViewportViewComponentView : public RNComponentView {
	RNViewportViewControl *view;

public:
	bool has_native_minimum() const override { return true; }
	explicit RNViewportViewComponentView(facebook::react::Tag p_tag);
	~RNViewportViewComponentView() override;
	void update_props(const facebook::react::Props::Shared &p_old, const facebook::react::Props::Shared &p_new) override;
	void update_event_emitter(const facebook::react::EventEmitter::Shared &p_emitter) override;
};
