#pragma once

#include <react/renderer/attributedstring/AttributedStringBox.h>
#include <react/renderer/attributedstring/ParagraphAttributes.h>
#include <react/renderer/core/LayoutConstraints.h>
#include <react/renderer/textlayoutmanager/TextLayoutContext.h>
#include <react/renderer/textlayoutmanager/TextMeasureCache.h>
#include <react/utils/ContextContainer.h>

#include <memory>

class RNParagraphLayout;
class RNTextShaper;

namespace facebook::react {

// Upstream's key ignores which surface the text belongs to, and so the theme
// it is laid out with. The layout is drawn, so colors are part of the key.
struct RNTextLayoutCacheKey {
	PreparedTextCacheKey text;
	uint64_t theme_revision = 0;

	bool operator==(const RNTextLayoutCacheKey &) const = default;
};

} // namespace facebook::react

template <>
struct std::hash<facebook::react::RNTextLayoutCacheKey> {
	size_t operator()(const facebook::react::RNTextLayoutCacheKey &p_key) const {
		return facebook::react::hash_combine(p_key.text, p_key.theme_revision);
	}
};

namespace facebook::react {

// A paragraph shaped for a size, with its measurement, which the paragraph's
// state carries to the main thread to draw.
struct RNPreparedTextLayout {
	std::shared_ptr<const RNParagraphLayout> paragraph;
	TextMeasurement measurement;
	uint64_t theme_revision = 0;
};

class TextLayoutManager {
public:
	using PreparedTextLayout = std::shared_ptr<const RNPreparedTextLayout>;

	explicit TextLayoutManager(const std::shared_ptr<const ContextContainer> &contextContainer);
	virtual ~TextLayoutManager() = default;

	TextLayoutManager(const TextLayoutManager &) = delete;
	TextLayoutManager &operator=(const TextLayoutManager &) = delete;
	TextLayoutManager(TextLayoutManager &&) = delete;
	TextLayoutManager &operator=(TextLayoutManager &&) = delete;

	virtual TextMeasurement measure(const AttributedStringBox &attributedStringBox, const ParagraphAttributes &paragraphAttributes, const TextLayoutContext &layoutContext, const LayoutConstraints &layoutConstraints) const;

	LinesMeasurements measureLines(const AttributedStringBox &attributedStringBox, const ParagraphAttributes &paragraphAttributes, const Size &size) const;

	PreparedTextLayout prepareLayout(const AttributedString &attributedString, const ParagraphAttributes &paragraphAttributes, const TextLayoutContext &layoutContext, const LayoutConstraints &layoutConstraints) const;
	TextMeasurement measurePreparedLayout(const PreparedTextLayout &layout, const TextLayoutContext &layoutContext, const LayoutConstraints &layoutConstraints) const;

protected:
	std::shared_ptr<const ContextContainer> contextContainer_;
	SimpleThreadSafeCache<RNTextLayoutCacheKey, std::shared_ptr<const RNParagraphLayout>, kSimpleThreadSafeCacheSizeCap> paragraphCache_;

private:
	std::shared_ptr<const RNTextShaper> shaper_;
};

} // namespace facebook::react
