#pragma once

#include "rn_boxed_component_view.h"
#include "rn_text_control.h"

#include <react/renderer/attributedstring/AttributedString.h>
#include <react/renderer/attributedstring/ParagraphAttributes.h>

class RNTextShaper;

class RNParagraphComponentView : public RNBoxedComponentView {
	RNTextControl *text;
	std::shared_ptr<const RNTextShaper> shaper;
	facebook::react::AttributedString attributed;
	facebook::react::ParagraphAttributes paragraph_attributes;
	// The paragraph's own attributes the drawn fragments were built from.
	facebook::react::TextAttributes drawn_base;
	void _paint_text_box();
	// Draws p_prepared when given, and otherwise shapes the text for its box.
	void _set_content(std::shared_ptr<const RNParagraphLayout> p_prepared = nullptr);
	void _follow_text_colors();

protected:
	bool needs_box() const override { return !props->boxShadow.empty() || props->outlineWidth > 0; }
	void apply_overflow(bool p_clips) override;
	void theme_changed() override;

public:
	RNParagraphComponentView(facebook::react::Tag p_tag, std::shared_ptr<const RNTextShaper> p_shaper);
	void update_props(const facebook::react::Props::Shared &p_old, const facebook::react::Props::Shared &p_new) override;
	void update_state(const facebook::react::State::Shared &p_state) override;
	void synchronously_update_props(const facebook::react::ComponentDescriptor &p_descriptor, const facebook::react::PropsParserContext &p_context, const folly::dynamic &p_props) override;
	void update_layout(const facebook::react::LayoutMetrics &p_metrics) override;
	RNTextControl *get_text_control() const { return text; }
	RNTouchTarget touch_target_at(const Point2 &p_local) const override;
	bool owns_activation() const override { return text->is_selectable(); }
};
