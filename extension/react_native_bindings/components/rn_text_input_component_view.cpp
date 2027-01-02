#include "rn_text_input_component_view.h"

#include "../godot_compat.h"
#include "rn_text_shaper.h"

#include <react/renderer/components/textinput/GodotTextInputShadowNode.h>
#include <react/renderer/components/textinput/TextInputEventEmitter.h>

using namespace facebook::react;

namespace {

std::optional<::Color> optional_color(const SharedColor &p_color, const RNThemeMetrics *p_theme) {
	return p_color ? std::optional<::Color>(rn_godot_color(p_color, p_theme)) : std::nullopt;
}

String submit_behavior(SubmitBehavior p_behavior) {
	switch (p_behavior) {
		case SubmitBehavior::Submit:
			return "submit";
		case SubmitBehavior::BlurAndSubmit:
			return "blurAndSubmit";
		case SubmitBehavior::Newline:
			return "newline";
		default:
			return String();
	}
}

LineEdit::VirtualKeyboardType keyboard_type(const GodotTextInputProps &p_props) {
	static const std::unordered_map<std::string, LineEdit::VirtualKeyboardType> types = {
		{ "number-pad", LineEdit::KEYBOARD_TYPE_NUMBER },
		{ "ascii-capable-number-pad", LineEdit::KEYBOARD_TYPE_NUMBER },
		{ "numeric", LineEdit::KEYBOARD_TYPE_NUMBER_DECIMAL },
		{ "decimal-pad", LineEdit::KEYBOARD_TYPE_NUMBER_DECIMAL },
		{ "phone-pad", LineEdit::KEYBOARD_TYPE_PHONE },
		{ "email-address", LineEdit::KEYBOARD_TYPE_EMAIL_ADDRESS },
		{ "url", LineEdit::KEYBOARD_TYPE_URL },
	};
	const auto type = types.find(p_props.keyboardType);
	return type != types.end() ? type->second : p_props.secureTextEntry ? LineEdit::KEYBOARD_TYPE_PASSWORD
																		: LineEdit::KEYBOARD_TYPE_DEFAULT;
}

// LineEdit swaps left and right in right-to-left layouts, as React Native does.
HorizontalAlignment line_alignment(TextAlignment p_alignment) {
	switch (p_alignment) {
		case TextAlignment::Center:
			return HORIZONTAL_ALIGNMENT_CENTER;
		case TextAlignment::Right:
		case TextAlignment::End:
			return HORIZONTAL_ALIGNMENT_RIGHT;
		default:
			return HORIZONTAL_ALIGNMENT_LEFT;
	}
}

} // namespace

RNTextInputComponentView::RNTextInputComponentView(Tag p_tag, SurfaceId p_surface, std::shared_ptr<const RNTextShaper> p_shaper) :
		RNBoxedComponentView(p_tag, memnew(RNTextInputControl)), input(Object::cast_to<RNTextInputControl>(get_control())), surface(p_surface), shaper(std::move(p_shaper)) {
	input->set_text_callback([this]() { _publish_text(); });
}

void RNTextInputComponentView::update_props(const Props::Shared &p_old, const Props::Shared &p_new) {
	RNBoxedComponentView::update_props(p_old, p_new);
	const auto &next = static_cast<const GodotTextInputProps &>(*p_new);
	_configure();

	const auto previous = std::static_pointer_cast<const GodotTextInputProps>(p_old);
	const bool fresh_text = !previous || previous->text != next.text;
	const bool fresh_selection = next.selection && (!previous || previous->selection != next.selection);
	if (fresh_text || fresh_selection) {
		input->reconcile(next.mostRecentEventCount, fresh_text ? Variant(rn_string(next.text)) : Variant(), fresh_selection ? next.selection->start : -1, fresh_selection ? next.selection->end : -1);
	}
}

// Fonts and colors that props leave out come from the surface's theme.
void RNTextInputComponentView::theme_changed() {
	RNBoxedComponentView::theme_changed();
	_configure();
}

void RNTextInputComponentView::_configure() {
	const auto &next = static_cast<const GodotTextInputProps &>(*props);
	RNTextInputConfig config;
	config.font = shaper->resolve_font(next.textAttributes, surface, config.font_size);
	if (const SharedColor &color = next.textAttributes.foregroundColor; (*color).given) {
		config.font_color = rn_godot_color(color, theme.get());
	}
	config.selection_color = optional_color(next.selectionColor, theme.get());
	config.cursor_color = next.caretHidden ? ::Color(0, 0, 0, 0) : optional_color(next.cursorColor, theme.get());
	config.placeholder_color = optional_color(next.placeholderTextColor, theme.get());
	config.editable = next.editable && !next.readOnly;
	config.placeholder = rn_string(next.placeholder);
	config.secure = next.secureTextEntry;
	config.keyboard_type = keyboard_type(next);
	config.shows_keyboard = next.showSoftInputOnFocus;
	config.selects_on_focus = next.selectTextOnFocus;
	config.context_menu = !next.contextMenuHidden;
	config.submit_behavior = submit_behavior(next.submitBehavior);
	config.multiline = next.multiline;
	config.max_length = next.maxLength == std::numeric_limits<int>::max() ? 0 : next.maxLength;
	config.auto_focus = next.autoFocus;
	config.targetable = next.pointerEvents != PointerEventsMode::None && next.pointerEvents != PointerEventsMode::BoxNone;
	config.alignment = line_alignment(next.textAttributes.alignment.value_or(TextAlignment::Natural));
	// A background or border of its own replaces the theme's box.
	config.themed_box = !next.backgroundColor && next.backgroundImage.empty() && layout_metrics.borderWidth == EdgeInsets{};
	input->configure(config);
	_apply_insets();
}

void RNTextInputComponentView::_apply_insets() {
	const EdgeInsets &own = layout_metrics.contentInsets;
	const bool right_to_left = layout_metrics.layoutDirection == LayoutDirection::RightToLeft;
	input->set_insets(Vector4(own.left, own.top, own.right, own.bottom) + themePadding(static_cast<const GodotTextInputProps &>(*props), *shaper->get_theme_metrics(surface), right_to_left));
}

void RNTextInputComponentView::_publish_text() {
	const auto concrete = std::static_pointer_cast<const ConcreteState<TextInputState>>(state);
	if (!concrete) {
		return;
	}
	AttributedString text;
	text.appendFragment({ .string = input->get_text().utf8().get_data(), .textAttributes = {}, .parentShadowView = {} });
	concrete->updateState([text](const TextInputState &p_current) -> std::shared_ptr<const TextInputState> {
		if (p_current.attributedStringBox.getValue().getString() == text.getString()) {
			return nullptr;
		}
		auto next = std::make_shared<TextInputState>(p_current);
		next->attributedStringBox = AttributedStringBox{ text };
		return next;
	});
}

void RNTextInputComponentView::_emit(const StringName &p_event, const Dictionary &p_payload) {
	auto emitter = std::static_pointer_cast<const TextInputEventEmitter>(event_emitter);
	if (!emitter) {
		return;
	}
	TextInputEventEmitter::Metrics metrics{};
	metrics.text = String(p_payload.get("text", String())).utf8().get_data();
	metrics.eventCount = p_payload.get("eventCount", 0);
	metrics.target = tag;
	const Dictionary selection = p_payload.get("selection", Dictionary());
	metrics.selectionRange = { .location = int(selection.get("start", 0)), .length = int(selection.get("end", 0)) - int(selection.get("start", 0)) };
	const Size2 content = p_payload.get("contentSize", Size2());
	metrics.contentSize = { .width = content.x, .height = content.y };
	if (p_event == StringName("topContentSizeChange")) {
		emitter->onContentSizeChange(metrics);
	} else if (p_event == StringName("topChange")) {
		emitter->onChange(metrics);
	} else if (p_event == StringName("topSelectionChange")) {
		emitter->onSelectionChange(metrics);
	} else if (p_event == StringName("topSubmitEditing")) {
		emitter->onSubmitEditing(metrics);
	} else if (p_event == StringName("topEndEditing")) {
		emitter->onEndEditing(metrics);
	} else if (p_event == StringName("topFocus")) {
		emitter->onFocus(metrics);
	} else if (p_event == StringName("topBlur")) {
		emitter->onBlur(metrics);
	} else if (p_event == StringName("topKeyPress")) {
		emitter->onKeyPress({ .text = String(p_payload.get("key", String())).utf8().get_data(), .eventCount = metrics.eventCount });
	}
}

RNTextInputComponentView::~RNTextInputComponentView() {
	if (has_control()) {
		input->set_event_callback(nullptr);
		input->set_text_callback(nullptr);
	}
}

void RNTextInputComponentView::update_layout(const LayoutMetrics &p_metrics) {
	RNBoxedComponentView::update_layout(p_metrics);
	input->set_right_to_left(p_metrics.layoutDirection == LayoutDirection::RightToLeft);
	if (props) {
		_configure();
	}
}

void RNTextInputComponentView::update_event_emitter(const EventEmitter::Shared &p_emitter) {
	RNBoxedComponentView::update_event_emitter(p_emitter);
	input->set_event_callback([this](const StringName &p_event, const Dictionary &p_payload) { _emit(p_event, p_payload); });
}

void RNTextInputComponentView::handle_command(const std::string &p_name, const folly::dynamic &p_args) {
	if (p_name == "focus") {
		input->focus();
	} else if (p_name == "blur") {
		input->blur();
	} else if (p_name == "setTextAndSelection" && p_args.size() == 4) {
		input->reconcile(int(p_args[0].asInt()), p_args[1].isString() ? Variant(rn_string(p_args[1].getString())) : Variant(), int(p_args[2].asInt()), int(p_args[3].asInt()));
	}
}
