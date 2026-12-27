#pragma once

#include "GodotTextInputProps.h"

#include <godot_cpp/variant/vector4.hpp>

#include <react/renderer/components/textinput/BaseTextInputShadowNode.h>
#include <react/renderer/components/textinput/TextInputEventEmitter.h>
#include <react/renderer/components/textinput/TextInputState.h>

#include <memory>

class RNTextShaper;
struct RNThemeMetrics;

namespace facebook::react {

extern const char GodotTextInputComponentName[];

// The theme's margins on the left, top, right and bottom sides that the style
// gives no padding, as Android fills in its own theme's.
godot::Vector4 themePadding(const GodotTextInputProps &props, const RNThemeMetrics &theme, bool rightToLeft);

class GodotTextInputShadowNode final : public BaseTextInputShadowNode<GodotTextInputComponentName, GodotTextInputProps, TextInputEventEmitter, TextInputState> {
public:
	using BaseTextInputShadowNode::BaseTextInputShadowNode;

	void setTextShaper(std::shared_ptr<const RNTextShaper> shaper);

protected:
	Size measureContent(const LayoutContext &layoutContext, const LayoutConstraints &layoutConstraints) const override;

private:
	std::shared_ptr<const RNTextShaper> shaper_;
};

} // namespace facebook::react
