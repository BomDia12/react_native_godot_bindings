#pragma once

#include "../rn_godot.h"
#include "rn_accessibility.h"
#include "rn_framed_component_view.h"
#include "rn_texture_sources.h"

#include <godot_cpp/classes/progress_bar.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/classes/texture_progress_bar.hpp>

class RNProgressBarControl : public ProgressBar {
	GDCLASS(RNProgressBarControl, ProgressBar);

protected:
	static void _bind_methods() {}
	void _notification(int p_what) {
		if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
			rn_hide_inside_grouped_view(this);
		}
	}
};

class RNTextureProgressBarControl : public TextureProgressBar {
	GDCLASS(RNTextureProgressBarControl, TextureProgressBar);

protected:
	static void _bind_methods() {}
	void _notification(int p_what) {
		if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
			rn_hide_inside_grouped_view(this);
		}
	}
};

class RNProgressBarComponentView : public RNFramedComponentView {
	RNProgressBarControl *bar;

public:
	explicit RNProgressBarComponentView(facebook::react::Tag p_tag);
	void update_props(const facebook::react::Props::Shared &p_old, const facebook::react::Props::Shared &p_new) override;
};

class RNTextureProgressBarComponentView : public RNFramedComponentView {
	RNTextureProgressBarControl *bar;
	RNTextureSources sources;

	void _set_texture(int p_slot, const Ref<Texture2D> &p_texture);

protected:
	void theme_changed() override;

public:
	RNTextureProgressBarComponentView(facebook::react::Tag p_tag, std::shared_ptr<RNImageService> p_images);
	~RNTextureProgressBarComponentView() override;
	void update_props(const facebook::react::Props::Shared &p_old, const facebook::react::Props::Shared &p_new) override;
};
