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

Size GodotTextInputShadowNode::measureContent(const LayoutContext &layoutContext, const LayoutConstraints &layoutConstraints) const {
	const godot::Vector4 padding = themePadding(getConcreteProps(), *shaper_->get_theme_metrics(getSurfaceId()), layoutConstraints.layoutDirection == LayoutDirection::RightToLeft);
	const Size around{ .width = padding.x + padding.z, .height = padding.y + padding.w };
	LayoutConstraints textConstraints = layoutConstraints;
	textConstraints.minimumSize = { .width = std::max<Float>(0, layoutConstraints.minimumSize.width - around.width), .height = std::max<Float>(0, layoutConstraints.minimumSize.height - around.height) };
	textConstraints.maximumSize = { .width = layoutConstraints.maximumSize.width - around.width, .height = layoutConstraints.maximumSize.height - around.height };
	const Size text = BaseTextInputShadowNode::measureContent(layoutContext, textConstraints);
	return layoutConstraints.clamp({ .width = text.width + around.width, .height = text.height + around.height });
}

} // namespace facebook::react
