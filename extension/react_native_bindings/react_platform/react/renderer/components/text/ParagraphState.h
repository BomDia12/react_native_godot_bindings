#pragma once

#include <react/renderer/attributedstring/AttributedString.h>
#include <react/renderer/attributedstring/ParagraphAttributes.h>
#include <react/renderer/textlayoutmanager/TextLayoutManager.h>
#include <react/renderer/textlayoutmanager/TextLayoutManagerExtended.h>

#include <type_traits>

namespace facebook::react {

// Upstream's paragraph state for platforms that draw the layout their
// measurement prepared, as Android does. Upstream sets layoutSize by name for
// the paragraphs it doesn't prepare a layout for.
class ParagraphState final {
public:
	AttributedString attributedString;
	ParagraphAttributes paragraphAttributes;
	std::weak_ptr<const TextLayoutManager> layoutManager;
	MeasuredPreparedTextLayout measuredLayout;
	Size layoutSize;
};

// Without this, ParagraphShadowNode would drop the prepared layouts.
static_assert(std::is_constructible_v<ParagraphState, AttributedString, ParagraphAttributes, std::shared_ptr<const TextLayoutManager>, const MeasuredPreparedTextLayout &>);

} // namespace facebook::react
