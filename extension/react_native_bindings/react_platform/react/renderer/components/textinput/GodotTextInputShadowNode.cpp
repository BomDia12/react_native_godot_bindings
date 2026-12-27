#include "GodotTextInputShadowNode.h"

#include "components/rn_text_shaper.h"

#include <algorithm>

namespace facebook::react {

extern const char GodotTextInputComponentName[] = "GodotTextInput";

void GodotTextInputShadowNode::setTextShaper(std::shared_ptr<const RNTextShaper> shaper) {
	ensureUnsealed();
	shaper_ = std::move(shaper);
}

godot::Vector4 themePadding(const GodotTextInputProps &props, const RNThemeMetrics &theme, bool rightToLeft) {
	const auto missing = [&style = props.yogaStyle](std::initializer_list<yoga::Edge> edges) {
		return std::none_of(edges.begin(), edges.end(), [&](yoga::Edge edge) { return style.padding(edge).isDefined(); });
	};
	const Rect2 &margins = props.multiline ? theme.text_edit_margins : theme.line_edit_margins;
	using enum yoga::Edge;
	return godot::Vector4(
			missing({ Left, rightToLeft ? End : Start, Horizontal, All }) ? margins.position.x : 0,
			missing({ Top, Vertical, All }) ? margins.position.y : 0,
			missing({ Right, rightToLeft ? Start : End, Horizontal, All }) ? margins.size.x : 0,
			missing({ Bottom, Vertical, All }) ? margins.size.y : 0);
}

// A TextEdit wraps its text this far before its right edge.
constexpr Float WRAP_MARGIN = 10;

void GodotTextInputShadowNode::shapeText(Float maximumWidth, RNParagraphLayout &layout) const {
	const auto &props = getConcreteProps();
	const TextInputState &state = getStateData();
	// The state holds what the user typed since JavaScript last changed the text.
	std::string text = state.reactTreeAttributedString.getString() == props.text ? state.attributedStringBox.getValue().getString() : props.text;
	if (text.empty()) {
		text = props.placeholder;
	}
	// Gives an empty text, and an empty last line, the height of a line.
	if (text.empty() || text.back() == '\n') {
		text += "\u200B";
	}
	// Godot's editors apply neither.
	TextAttributes attributes = props.textAttributes;
	attributes.lineHeight = std::numeric_limits<Float>::quiet_NaN();
	attributes.textTransform.reset();
	AttributedString string;
	string.appendFragment({ .string = text, .textAttributes = attributes, .parentShadowView = {} });
	const Float width = props.multiline ? std::max<Float>(1, maximumWidth - WRAP_MARGIN) : std::numeric_limits<Float>::infinity();
	shaper_->shape(string, props.paragraphAttributes, Size2(width, std::numeric_limits<Float>::infinity()), getSurfaceId(), layout);
}

Size GodotTextInputShadowNode::measureContent(const LayoutContext &, const LayoutConstraints &layoutConstraints) const {
	const auto &props = getConcreteProps();
	const std::shared_ptr<const RNThemeMetrics> theme = shaper_->get_theme_metrics(getSurfaceId());
	const godot::Vector4 padding = themePadding(props, *theme, layoutConstraints.layoutDirection == LayoutDirection::RightToLeft);
	RNParagraphLayout layout;
	shapeText(layoutConstraints.maximumSize.width - padding.x - padding.z, layout);
	Size2 text = layout.get_size().ceil();
	if (props.multiline) {
		text += Size2(WRAP_MARGIN, theme->text_edit_line_spacing * layout.get_lines().size());
	}
	return layoutConstraints.clamp({ .width = text.x + padding.x + padding.z, .height = text.y + padding.y + padding.w });
}

Float GodotTextInputShadowNode::baseline(const LayoutContext &, Size size) const {
	const godot::Vector4 padding = themePadding(getConcreteProps(), *shaper_->get_theme_metrics(getSurfaceId()), getLayoutMetrics().layoutDirection == LayoutDirection::RightToLeft);
	RNParagraphLayout layout;
	shapeText(size.width, layout);
	return YGNodeLayoutGetBorder(&yogaNode_, YGEdgeTop) + YGNodeLayoutGetPadding(&yogaNode_, YGEdgeTop) + padding.y + layout.get_lines()[0].baseline;
}

} // namespace facebook::react
