#pragma once

#include "../mounting/rn_component_view.h"
#include "rn_scroll_control.h"

#include <react/renderer/components/scrollview/ScrollViewState.h>

class RNScrollComponentView : public RNComponentView {
	RNScrollControl *scroll;
	void _emit(const StringName &p_event);

protected:
	Control *get_child_container() override { return scroll->get_content(); }

public:
	explicit RNScrollComponentView(facebook::react::Tag p_tag);
	~RNScrollComponentView() override;
	void update_props(const facebook::react::Props::Shared &p_old, const facebook::react::Props::Shared &p_new) override;
	void update_state(const facebook::react::State::Shared &p_state) override;
	void update_event_emitter(const facebook::react::EventEmitter::Shared &p_emitter) override;
	void handle_command(const std::string &p_name, const folly::dynamic &p_args) override;
	// The mounted state can be older than the latest commit, so a scroll moves
	// only the offset of whichever state is current when the update applies.
	static std::shared_ptr<const facebook::react::ScrollViewState> scrolled_state(const facebook::react::ScrollViewState &p_current, facebook::react::Point p_offset);
	RNScrollControl *get_scroll_control() const { return scroll; }
	Vector<Control *> get_input_controls() const override { return { scroll->get_h_scroll_bar(), scroll->get_v_scroll_bar() }; }
	bool owns_input_control(Control *p_control) const override;
};
