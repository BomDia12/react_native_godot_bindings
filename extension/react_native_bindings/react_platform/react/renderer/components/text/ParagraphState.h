#pragma once

#include <react/renderer/attributedstring/AttributedString.h>
#include <react/renderer/attributedstring/ParagraphAttributes.h>
#include <react/renderer/textlayoutmanager/TextLayoutManager.h>
#include <react/renderer/textlayoutmanager/TextLayoutManagerExtended.h>

namespace facebook::react {

// Upstream's paragraph state for platforms that draw the layout their
// measurement prepared, as Android does.
class ParagraphState final {
public:
	AttributedString attributedString;
	ParagraphAttributes paragraphAttributes;
	std::weak_ptr<const TextLayoutManager> layoutManager;
	MeasuredPreparedTextLayout measuredLayout;

	ParagraphState(AttributedString p_attributed_string, ParagraphAttributes p_paragraph_attributes, std::weak_ptr<const TextLayoutManager> p_layout_manager, MeasuredPreparedTextLayout p_measured_layout = {}) :
			attributedString(std::move(p_attributed_string)), paragraphAttributes(std::move(p_paragraph_attributes)), layoutManager(std::move(p_layout_manager)), measuredLayout(std::move(p_measured_layout)) {}
	ParagraphState() = default;
};

} // namespace facebook::react
