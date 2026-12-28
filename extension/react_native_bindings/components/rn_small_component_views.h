#pragma once

#include "rn_framed_component_view.h"
#include "rn_small_controls.h"

class RNSwitchComponentView : public RNFramedComponentView {
	RNSwitchControl *toggle;

protected:
	void theme_changed() override;

public:
	explicit RNSwitchComponentView(facebook::react::Tag p_tag);
	bool owns_activation() const override { return true; }
	void update_props(const facebook::react::Props::Shared &p_old, const facebook::react::Props::Shared &p_new) override;
	void update_event_emitter(const facebook::react::EventEmitter::Shared &p_emitter) override;
	void handle_command(const std::string &p_name, const folly::dynamic &p_args) override;
};

class RNActivityIndicatorComponentView : public RNFramedComponentView {
	RNActivityIndicatorControl *indicator;

protected:
	void theme_changed() override;

public:
	explicit RNActivityIndicatorComponentView(facebook::react::Tag p_tag);
	void update_props(const facebook::react::Props::Shared &p_old, const facebook::react::Props::Shared &p_new) override;
};
