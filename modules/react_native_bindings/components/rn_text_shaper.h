#pragma once

#include "rn_paragraph_layout.h"
#include "rn_theme_metrics.h"

#include <react/renderer/attributedstring/AttributedString.h>
#include <react/renderer/attributedstring/ParagraphAttributes.h>

#include <atomic>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <tuple>

struct RNRuntimeTelemetry;

// Converts React attributed strings into RNParagraphLayout input on any thread.
// Fonts are built on the thread that first needs them, so layout never waits on
// the main thread, and the most recently used ones are kept.
class RNTextShaper {
	// The theme font's ObjectID comes first, as the style applies to it. The
	// spacing is the whole pixels a font variation applies.
	using FontKey = std::tuple<uint64_t, std::string, int, bool, int, int>;
	struct CachedFont {
		FontKey key;
		Ref<Font> font;
	};

	std::shared_ptr<const RNThemeMetricsStore> theme;
	size_t max_fonts;
	mutable std::mutex mutex;
	// Most recently used first.
	mutable std::list<CachedFont> recent;
	mutable std::map<FontKey, std::list<CachedFont>::iterator> fonts;
	std::atomic<bool> retired = false;
	std::shared_ptr<RNRuntimeTelemetry> telemetry;

	Ref<Font> _cached(const FontKey &p_key) const;
	Ref<Font> _remember(const FontKey &p_key, const Ref<Font> &p_font) const;

	Ref<Font> _font(const facebook::react::TextAttributes &p_attributes, const RNThemeMetrics &p_metrics) const;
	void _shape(const facebook::react::AttributedString &p_string, const facebook::react::ParagraphAttributes &p_paragraph, float p_width, float p_scale, facebook::react::SurfaceId p_surface, RNParagraphLayout &r_layout) const;

public:
	static constexpr const char *CONTEXT_KEY = "GodotTextShaper";
	// Set before any other thread uses the shaper.
	void set_telemetry(std::shared_ptr<RNRuntimeTelemetry> p_telemetry) { telemetry = std::move(p_telemetry); }

	static constexpr size_t DEFAULT_MAX_FONTS = 256;

	explicit RNTextShaper(std::shared_ptr<const RNThemeMetricsStore> p_theme, size_t p_max_fonts = DEFAULT_MAX_FONTS);
	// A runtime that is going away builds no new fonts; text falls back to
	// the theme font.
	void retire() { retired = true; }

	// p_available may be infinite in either direction. adjustsFontSizeToFit
	// shrinks the text to the largest scale that fits it. The text takes the
	// theme of p_surface.
	void shape(const facebook::react::AttributedString &p_string, const facebook::react::ParagraphAttributes &p_paragraph, const Size2 &p_available, facebook::react::SurfaceId p_surface, RNParagraphLayout &r_layout) const;
	std::shared_ptr<const RNThemeMetrics> get_theme_metrics(facebook::react::SurfaceId p_surface) const { return theme->get(p_surface); }
	// The surface of a paragraph's text. Placeholders and empty strings have
	// none, so measurements take the surface from their layout context.
	static facebook::react::SurfaceId surface_of(const facebook::react::AttributedString &p_string);
	size_t font_count() const;
	// Drops the cached fonts, for memory pressure. Text keeps the fonts it uses.
	void trim() const;
	Ref<Font> resolve_font(const facebook::react::TextAttributes &p_attributes, facebook::react::SurfaceId p_surface, int &r_size, Color &r_color) const;
};
