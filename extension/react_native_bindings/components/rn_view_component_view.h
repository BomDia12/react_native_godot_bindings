#pragma once

#include "../mounting/rn_component_view.h"
#include "rn_clip.h"
#include "rn_effect_host.h"
#include "rn_view_control.h"

#include <optional>

class RNViewComponentView : public RNComponentView {
	RNViewControl *view;
	RNEffectHost *effect = nullptr;
	// Clips the children when the painter can't clip them itself.
	RNClipControl *clip = nullptr;
	bool reported_stylebox = false;
	bool reported_drop_shadows = false;
	// The layout the style was last painted for, without the view's position,
	// which painting doesn't read.
	std::optional<facebook::react::LayoutMetrics> painted_layout;
	bool preferred_focus_pending = false;
	// A Godot resource that a prop names by path, which loads in the background.
	template <typename T>
	struct PropResource {
		String path;
		uint64_t request = 0;
		Ref<T> resource;
	};
	PropResource<StyleBox> skin;
	PropResource<ShaderMaterial> shared_material;
	// The view's own copy of the shared material, with its own uniform values.
	Ref<ShaderMaterial> material;
	PropResource<Texture2D> drag_preview;
	template <typename T>
	void _load(PropResource<T> &r_resource, const String &p_path, const char *p_prop, const char *p_type, const std::function<void()> &p_changed);
	void _apply_drag();
	void _apply_material();
	void _apply_shader_parameters();
	void _apply_style();
	void _check_theme_stylebox();
	void _restructure(bool p_effect, bool p_clip);
	RNViewControl *_painter() const;

protected:
	// The control whose children the overflow style clips.
	Control *get_styled_container() const;
	Control *get_child_container() override { return get_styled_container(); }
	Rect2 area_of_children(const Rect2 &p_area) override { return p_area; }
	// _apply_style clips, as its paint decides how.
	void apply_overflow(bool) override {}
	void theme_changed() override;
	// What the view's own control publishes to screen readers.
	virtual RNAccessibility get_accessibility() const;

public:
	explicit RNViewComponentView(facebook::react::Tag p_tag);
	~RNViewComponentView() override;
	void update_props(const facebook::react::Props::Shared &p_old, const facebook::react::Props::Shared &p_new) override;
	void update_layout(const facebook::react::LayoutMetrics &p_metrics) override;
	void update_event_emitter(const facebook::react::EventEmitter::Shared &p_emitter) override;
	void handle_command(const std::string &p_name, const folly::dynamic &p_args) override;
	bool has_focus_references() const override;
	void resolve_focus_references(const std::function<Control *(facebook::react::Tag p_tag)> &p_find_focus_control) override;
};

RNAccessibility rn_view_accessibility(const facebook::react::ViewProps &p_props);
RNStyleBox::Paint rn_view_paint(const facebook::react::ViewProps &p_props, const facebook::react::LayoutMetrics &p_layout, std::shared_ptr<const RNThemeMetrics> p_theme);
bool rn_view_paint_changed(const facebook::react::ViewProps &p_old, const facebook::react::ViewProps &p_new, const facebook::react::LayoutMetrics &p_layout);
