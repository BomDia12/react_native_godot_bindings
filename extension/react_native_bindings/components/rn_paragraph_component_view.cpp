#include "rn_paragraph_component_view.h"

#include "../godot_compat.h"
#include "rn_text_shaper.h"
#include "rn_view_component_view.h"

#include <react/renderer/components/text/ParagraphProps.h>
#include <react/renderer/components/text/ParagraphState.h>
#include <react/renderer/components/text/TextProps.h>
#include <react/renderer/components/view/accessibilityPropsConversions.h>
#include <react/renderer/core/ConcreteState.h>

using namespace facebook::react;

RNParagraphComponentView::RNParagraphComponentView(Tag p_tag, std::shared_ptr<const RNTextShaper> p_shaper) :
		RNBoxedComponentView(p_tag, memnew(RNTextControl)), text(Object::cast_to<RNTextControl>(get_control())), shaper(std::move(p_shaper)) {
	bound_draw_reach();
}

void RNParagraphComponentView::apply_overflow(bool p_clips) {
	text->set_overflow_hidden(p_clips);
	if (!p_clips) {
		raise_draw_reach(INFINITY);
	}
}

// Text draws its own background and borders, which batch with it. Only
// shadows and outlines need a control behind it.
void RNParagraphComponentView::_paint_text_box() {
	if (props) {
		text->set_paint(has_box() ? RNStyleBox::Paint() : rn_view_paint(*props, layout_metrics, theme));
	}
}

void RNParagraphComponentView::update_layout(const LayoutMetrics &p_metrics) {
	const EdgeInsets &insets = p_metrics.contentInsets;
	text->set_content_insets(insets.left, insets.top, insets.right, insets.bottom);
	RNBoxedComponentView::update_layout(p_metrics);
	_paint_text_box();
}

void RNParagraphComponentView::_set_content(std::shared_ptr<const RNParagraphLayout> p_prepared) {
	const auto &paragraph = static_cast<const ParagraphProps &>(*props);
	text->set_content(rn_string(attributed.getString()), [shaper = shaper, attributed = attributed, attributes = paragraph_attributes](const Size2 &p_size, RNParagraphLayout &r_layout) { shaper->shape(attributed, attributes, p_size, RNTextShaper::surface_of(attributed), r_layout); }, paragraph.isSelectable, std::move(p_prepared));
}

// The drawn text comes from the state's attributed string, which only a Fabric
// commit replaces. The native animation driver updates props directly, so the
// colors fragments inherit from the paragraph follow its props here.
void RNParagraphComponentView::_follow_text_colors() {
	TextAttributes next = TextAttributes::defaultTextAttributes();
	next.apply(static_cast<const ParagraphProps &>(*props).textAttributes);
	SharedColor TextAttributes::*const colors[] = { &TextAttributes::foregroundColor, &TextAttributes::backgroundColor, &TextAttributes::textDecorationColor, &TextAttributes::textShadowColor };
	bool changed = false;
	for (SharedColor TextAttributes::*color : colors) {
		changed = changed || drawn_base.*color != next.*color;
	}
	if (!changed || attributed.isEmpty()) {
		return;
	}
	AttributedString recolored;
	for (AttributedString::Fragment fragment : attributed.getFragments()) {
		// Raw text directly in the paragraph has its colors. A nested span with
		// no color of its own inherits one, but fragments don't record from which
		// ancestor, so a span whose nearest colored ancestor matches the paragraph
		// is treated as inheriting from it.
		const bool direct = fragment.parentShadowView.tag == get_tag();
		const auto *span = direct || fragment.isAttachment() ? nullptr : dynamic_cast<const TextProps *>(fragment.parentShadowView.props.get());
		for (SharedColor TextAttributes::*color : colors) {
			if (direct || (span && !(span->textAttributes.*color) && fragment.textAttributes.*color == drawn_base.*color)) {
				fragment.textAttributes.*color = next.*color;
			}
		}
		recolored.appendFragment(std::move(fragment));
	}
	attributed = recolored;
	drawn_base = next;
	_set_content();
}

void RNParagraphComponentView::synchronously_update_props(const ComponentDescriptor &p_descriptor, const PropsParserContext &p_context, const folly::dynamic &p_props) {
	RNComponentView::synchronously_update_props(p_descriptor, p_context, p_props);
	_follow_text_colors();
}

void RNParagraphComponentView::update_props(const Props::Shared &p_old, const Props::Shared &p_new) {
	RNBoxedComponentView::update_props(p_old, p_new);
	const auto &paragraph = static_cast<const ParagraphProps &>(*p_new);
	text->set_mouse_filter(paragraph.pointerEvents == PointerEventsMode::None || paragraph.pointerEvents == PointerEventsMode::BoxNone ? Control::MOUSE_FILTER_IGNORE : Control::MOUSE_FILTER_PASS);
	_paint_text_box();
	const std::string role = paragraph.role.value_or(Role::None) != Role::None ? toString(*paragraph.role) : paragraph.accessibilityRole;
	if (role == "link") {
		text->set_accessibility_role(AccessibilityServer::ROLE_LINK);
	} else if (role == "header" || role == "heading") {
		text->set_accessibility_role(AccessibilityServer::ROLE_STATIC_TEXT, "heading");
	} else {
		text->set_accessibility_role(AccessibilityServer::ROLE_STATIC_TEXT);
	}
}

void RNParagraphComponentView::update_state(const State::Shared &p_state) {
	RNComponentView::update_state(p_state);
	const auto &data = std::static_pointer_cast<const ConcreteState<ParagraphState>>(p_state)->getData();
	attributed = data.attributedString;
	drawn_base = attributed.getBaseTextAttributes();
	paragraph_attributes = data.paragraphAttributes;
	const TextLayoutManager::PreparedTextLayout &prepared = data.measuredLayout.preparedTextLayout;
	// Text laid out just before a theme change has the previous theme's colors.
	const bool current = prepared && (!theme || prepared->theme_revision == theme->revision);
	_set_content(current ? prepared->paragraph : nullptr);
}

void RNParagraphComponentView::theme_changed() {
	RNBoxedComponentView::theme_changed();
	_paint_text_box();
	if (!attributed.isEmpty()) {
		_set_content();
	}
}

RNTouchTarget RNParagraphComponentView::touch_target_at(const Point2 &p_local) const {
	const int character = text->get_layout().character_at(text->to_content(p_local));
	if (character < 0) {
		return RNComponentView::touch_target_at(p_local);
	}
	int offset = 0;
	for (const AttributedString::Fragment &fragment : attributed.getFragments()) {
		offset += rn_string(fragment.string).length();
		if (character < offset) {
			auto emitter = std::dynamic_pointer_cast<const TouchEventEmitter>(fragment.parentShadowView.eventEmitter);
			return emitter ? RNTouchTarget{ fragment.parentShadowView.tag, emitter } : RNComponentView::touch_target_at(p_local);
		}
	}
	return RNComponentView::touch_target_at(p_local);
}
