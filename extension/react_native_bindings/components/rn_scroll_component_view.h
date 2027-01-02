#pragma once

#include "rn_scroll_control.h"
#include "rn_view_component_view.h"

#include <godot_cpp/classes/h_scroll_bar.hpp>
#include <godot_cpp/classes/v_scroll_bar.hpp>

// A View, which paints the box and clips to it, around the ScrollContainer that
// scrolls the children.
class RNScrollComponentView : public RNViewComponentView {
	RNScrollControl *scroll;
	bool opened = false;
	real_t content_width = 0;
	void _update_extent();
	void _follow_content();
	void _emit(const StringName &p_event);
	RNScrollComponentView *_outermost_list();

protected:
	Control *get_child_container() override { return scroll->get_content(); }
	Rect2 area_of_children(const Rect2 &p_area) override;

public:
	explicit RNScrollComponentView(facebook::react::Tag p_tag);
	~RNScrollComponentView() override;
	void update_props(const facebook::react::Props::Shared &p_old, const facebook::react::Props::Shared &p_new) override;
	void update_state(const facebook::react::State::Shared &p_state) override;
	void update_layout(const facebook::react::LayoutMetrics &p_metrics) override;
	Node *get_native_node() const override { return scroll; }
	bool observes_mounting() const override { return true; }
	void mounting_will_start() override { scroll->prepare_anchor(); }
	void mounting_did_finish() override;
	void update_event_emitter(const facebook::react::EventEmitter::Shared &p_emitter) override;
	void handle_command(const std::string &p_name, const folly::dynamic &p_args) override;
	Vector<Control *> get_input_controls() const override { return { scroll, scroll->get_h_scroll_bar(), scroll->get_v_scroll_bar() }; }
	bool owns_input_control(Control *p_control) const override;
};
