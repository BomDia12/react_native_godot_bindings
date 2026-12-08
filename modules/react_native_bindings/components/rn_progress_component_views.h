#pragma once

#include "../mounting/rn_component_view.h"
#include "rn_texture_sources.h"

#include "scene/gui/progress_bar.h"
#include "scene/gui/texture_progress_bar.h"

class RNProgressBarComponentView : public RNComponentView {
	ProgressBar *bar;

public:
	bool has_native_minimum() const override { return true; }
	explicit RNProgressBarComponentView(facebook::react::Tag p_tag);
	void update_props(const facebook::react::Props::Shared &p_old, const facebook::react::Props::Shared &p_new) override;
};

class RNTextureProgressBarComponentView : public RNComponentView {
	TextureProgressBar *bar;
	RNTextureSources sources;

	void _set_texture(int p_slot, const Ref<Texture2D> &p_texture);

public:
	bool has_native_minimum() const override { return true; }
	RNTextureProgressBarComponentView(facebook::react::Tag p_tag, std::shared_ptr<RNImageService> p_images);
	~RNTextureProgressBarComponentView() override;
	void update_props(const facebook::react::Props::Shared &p_old, const facebook::react::Props::Shared &p_new) override;
};
