#include "TextLayoutManager.h"

#include "components/rn_text_shaper.h"

#include <cmath>
#include <limits>

namespace facebook::react {

namespace {

Size2 available_size(const Size &p_size) {
	return Size2(p_size.width, p_size.height);
}

Rect frame_of(const Rect2 &p_rect) {
	return { .origin = { .x = p_rect.position.x, .y = p_rect.position.y }, .size = { .width = p_rect.size.x, .height = p_rect.size.y } };
}

} // namespace

TextLayoutManager::TextLayoutManager(const std::shared_ptr<const ContextContainer> &contextContainer) :
		contextContainer_(contextContainer),
		paragraphCache_(kSimpleThreadSafeCacheSizeCap),
		shaper_(contextContainer->at<std::shared_ptr<const RNTextShaper>>(RNTextShaper::CONTEXT_KEY)) {
}

TextMeasurement TextLayoutManager::measure(const AttributedStringBox &attributedStringBox, const ParagraphAttributes &paragraphAttributes, const TextLayoutContext &textLayoutContext, const LayoutConstraints &layoutConstraints) const {
	return prepareLayout(attributedStringBox.getValue(), paragraphAttributes, textLayoutContext, layoutConstraints)->measurement;
}

TextLayoutManager::PreparedTextLayout TextLayoutManager::prepareLayout(const AttributedString &attributedString, const ParagraphAttributes &paragraphAttributes, const TextLayoutContext &layoutContext, const LayoutConstraints &layoutConstraints) const {
	const SurfaceId surface = layoutContext.surfaceId;
	// Yoga measures a paragraph under several heights; only text that scales
	// to fit is shaped differently for them.
	LayoutConstraints shaping = layoutConstraints;
	shaping.minimumSize.height = 0;
	if (!paragraphAttributes.adjustsFontSizeToFit) {
		shaping.maximumSize.height = std::numeric_limits<Float>::infinity();
	}
	const RNTextLayoutCacheKey key{ .text = { attributedString, paragraphAttributes, shaping, layoutContext.pointScaleFactor }, .theme_revision = shaper_->get_theme_metrics(surface)->revision };
	const std::shared_ptr<const RNParagraphLayout> paragraph = paragraphCache_.get(key, [&]() -> std::shared_ptr<const RNParagraphLayout> {
		const std::shared_ptr<RNParagraphLayout> shaped = std::make_shared<RNParagraphLayout>();
		shaper_->shape(attributedString, paragraphAttributes, available_size(shaping.maximumSize), surface, *shaped);
		// The paragraph is drawn in a box as wide as it measures.
		shaped->align(shaping.clamp({ .width = std::ceil(shaped->get_size().x), .height = 0 }).width);
		return shaped;
	});
	TextMeasurement::Attachments attachments;
	for (const auto &fragment : attributedString.getFragments()) {
		if (fragment.isAttachment()) {
			const std::optional<Rect2> rect = paragraph->get_object_rect(int(attachments.size()));
			attachments.push_back(TextMeasurement::Attachment{ .frame = rect ? frame_of(*rect) : Rect{}, .isClipped = !rect });
		}
	}
	const Size2 shaped = paragraph->get_size().ceil();
	const Size size = layoutConstraints.clamp({ .width = shaped.x, .height = shaped.y });
	return std::make_shared<const RNPreparedTextLayout>(RNPreparedTextLayout{ .paragraph = paragraph, .measurement = { .size = size, .attachments = attachments }, .theme_revision = key.theme_revision });
}

TextMeasurement TextLayoutManager::measurePreparedLayout(const PreparedTextLayout &layout, const TextLayoutContext &, const LayoutConstraints &) const {
	return layout->measurement;
}

LinesMeasurements TextLayoutManager::measureLines(const AttributedStringBox &attributedStringBox, const ParagraphAttributes &paragraphAttributes, const Size &size) const {
	RNParagraphLayout layout;
	shaper_->shape(attributedStringBox.getValue(), paragraphAttributes, available_size(size), RNTextShaper::surface_of(attributedStringBox.getValue()), layout);
	// Line ranges index the shaped text, which differs from the attributed
	// string where a head or middle ellipsis hides part of it.
	String text;
	for (const RNParagraphLayout::Fragment &fragment : layout.get_fragments()) {
		text += fragment.text;
	}
	LinesMeasurements lines;
	for (const RNParagraphLayout::Line &line : layout.get_lines()) {
		const Rect2 bounds = line.bounds;
		const Float ascender = line.baseline - bounds.position.y;
		const int fragment = layout.fragment_at(line.range.x);
		const Ref<Font> font = fragment < 0 ? Ref<Font>() : layout.get_fragments()[fragment].font;
		const int font_size = fragment < 0 ? 16 : layout.get_fragments()[fragment].font_size;
		const Float x_height = font.is_valid() ? font->get_char_size('x', font_size).y : 0;
		const Float cap_height = font.is_valid() ? font->get_char_size('H', font_size).y : 0;
		lines.emplace_back(
				text.substr(line.range.x, line.range.y - line.range.x).utf8().get_data(),
				frame_of(bounds),
				bounds.size.y - ascender, cap_height, ascender, x_height);
	}
	return lines;
}

} // namespace facebook::react
