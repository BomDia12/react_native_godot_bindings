#include "../components/rn_font.h"
#include "../components/rn_text_shaper.h"
#include "support/rn_test_fonts.h"
#include "support/rn_upstream_test_macros.h"

#include "scene/theme/theme_db.h"

#include <react/renderer/textlayoutmanager/TextLayoutManager.h>

#include <future>

namespace TestRNText {

using namespace facebook::react;

struct Shaper {
	std::shared_ptr<RNThemeMetricsStore> theme = std::make_shared<RNThemeMetricsStore>();
	RNTextShaper shaper;

	explicit Shaper(size_t p_max_fonts = RNTextShaper::DEFAULT_MAX_FONTS) :
			shaper(theme, p_max_fonts) {
		RNThemeMetrics metrics;
		metrics.text_font = ThemeDB::get_singleton()->get_fallback_font();
		metrics.text_font_size = 16;
		theme->publish(metrics);
	}
};

AttributedString attributed(const std::string &p_text, const std::function<void(TextAttributes &)> &p_change = nullptr) {
	AttributedString::Fragment fragment;
	fragment.string = p_text;
	fragment.textAttributes = TextAttributes::defaultTextAttributes();
	fragment.textAttributes.fontSize = 16;
	if (p_change) {
		p_change(fragment.textAttributes);
	}
	AttributedString result;
	result.appendFragment(std::move(fragment));
	return result;
}

const Size2 UNBOUNDED(std::numeric_limits<float>::infinity(), std::numeric_limits<float>::infinity());

TEST_CASE("[ReactNativeBindings][Text][SceneTree] a theme type sets what the style leaves at React's defaults") {
	Shaper shaper;
	RNThemeMetrics metrics;
	metrics.text_font = ThemeDB::get_singleton()->get_fallback_font();
	metrics.text_font_size = 16;
	RNThemeTypeMetrics &title = metrics.types[{ "RichTextLabel", "Title" }];
	title.font = metrics.text_font;
	title.font_size = 40;
	title.color = ::Color(1, 0.5, 0);
	shaper.theme->publish(metrics);

	TextAttributes defaults = TextAttributes::defaultTextAttributes();
	defaults.fontFamily = "godot-theme:Title|";
	int size = 0;
	::Color color;
	shaper.shaper.resolve_font(defaults, -1, size, color);
	CHECK(size == 40);
	CHECK(color.is_equal_approx(::Color(1, 0.5, 0)));

	TextAttributes explicit_style = defaults;
	explicit_style.fontSize = 20;
	explicit_style.foregroundColor = colorFromRGBA(0, 0, 255, 255);
	shaper.shaper.resolve_font(explicit_style, -1, size, color);
	CHECK(size == 20);
	CHECK(color.is_equal_approx(::Color(0, 0, 1)));

	TextAttributes unthemed = TextAttributes::defaultTextAttributes();
	shaper.shaper.resolve_font(unthemed, -1, size, color);
	CHECK(size == 14);
	CHECK(color.is_equal_approx(::Color(0, 0, 0)));
}

TEST_CASE("[ReactNativeBindings][Text][SceneTree] natural, start, end, left and right alignment follow the layout direction") {
	Shaper shaper;
	RNParagraphLayout layout;
	shaper.shaper.shape(attributed("aligned", [](TextAttributes &p_attributes) { p_attributes.layoutDirection = LayoutDirection::RightToLeft; }), ParagraphAttributes(), Size2(300, 100), -1, layout);
	CHECK(layout.get_lines()[0].bounds.get_end().x == doctest::Approx(300));

	shaper.shaper.shape(attributed("aligned", [](TextAttributes &p_attributes) { p_attributes.alignment = TextAlignment::End; }), ParagraphAttributes(), Size2(300, 100), -1, layout);
	CHECK(layout.get_lines()[0].bounds.get_end().x == doctest::Approx(300));

	shaper.shaper.shape(attributed("aligned", [](TextAttributes &p_attributes) {
		p_attributes.layoutDirection = LayoutDirection::RightToLeft;
		p_attributes.alignment = TextAlignment::Left;
	}),
			ParagraphAttributes(), Size2(300, 100), -1, layout);
	// Left and right swap in right-to-left layouts, as upstream does.
	CHECK(layout.get_lines()[0].bounds.get_end().x == doctest::Approx(300));
}

TEST_CASE("[ReactNativeBindings][Text][SceneTree] a prepared layout aligns its lines in the box it measures") {
	Shaper shaper;
	auto context = std::make_shared<ContextContainer>();
	context->insert(RNTextShaper::CONTEXT_KEY, std::shared_ptr<const RNTextShaper>(shaper.theme, &shaper.shaper));
	const TextLayoutManager manager(context);
	LayoutConstraints constraints;
	constraints.minimumSize = { .width = 200, .height = 0 };
	constraints.maximumSize = { .width = 300, .height = std::numeric_limits<Float>::infinity() };
	const TextLayoutContext layout_context{ .pointScaleFactor = 1, .surfaceId = -1 };

	const TextLayoutManager::PreparedTextLayout centered = manager.prepareLayout(attributed("aligned", [](TextAttributes &p_attributes) { p_attributes.alignment = TextAlignment::Center; }), ParagraphAttributes(), layout_context, constraints);
	CHECK(centered->measurement.size.width == doctest::Approx(200));
	const Rect2 centered_line = centered->paragraph->get_lines()[0].bounds;
	CHECK(centered_line.position.x == doctest::Approx(Math::floor((200 - centered_line.size.x) / 2)));

	const TextLayoutManager::PreparedTextLayout right = manager.prepareLayout(attributed("aligned", [](TextAttributes &p_attributes) { p_attributes.alignment = TextAlignment::Right; }), ParagraphAttributes(), layout_context, constraints);
	CHECK(right->paragraph->get_lines()[0].bounds.get_end().x == doctest::Approx(200));
}

TEST_CASE("[ReactNativeBindings][Text][SceneTree] a paragraph measured at several heights is shaped once") {
	Shaper shaper;
	auto context = std::make_shared<ContextContainer>();
	context->insert(RNTextShaper::CONTEXT_KEY, std::shared_ptr<const RNTextShaper>(shaper.theme, &shaper.shaper));
	const TextLayoutManager manager(context);
	LayoutConstraints bounded;
	bounded.maximumSize = { .width = 300, .height = 400 };
	LayoutConstraints unbounded = bounded;
	unbounded.maximumSize.height = std::numeric_limits<Float>::infinity();
	const TextLayoutContext layout_context{ .pointScaleFactor = 1, .surfaceId = -1 };
	const AttributedString text = attributed("measured");

	CHECK(manager.prepareLayout(text, ParagraphAttributes(), layout_context, bounded)->paragraph == manager.prepareLayout(text, ParagraphAttributes(), layout_context, unbounded)->paragraph);
	ParagraphAttributes fitting;
	fitting.adjustsFontSizeToFit = true;
	CHECK(manager.prepareLayout(text, fitting, layout_context, bounded)->paragraph != manager.prepareLayout(text, fitting, layout_context, unbounded)->paragraph);
}

TEST_CASE("[ReactNativeBindings][Text][SceneTree] text transforms keep character indices") {
	Shaper shaper;
	RNParagraphLayout layout;
	shaper.shaper.shape(attributed("hello big world", [](TextAttributes &p_attributes) { p_attributes.textTransform = TextTransform::Capitalize; }), ParagraphAttributes(), UNBOUNDED, -1, layout);
	CHECK(layout.get_fragments()[0].text == "Hello Big World");
	shaper.shaper.shape(attributed("straße", [](TextAttributes &p_attributes) { p_attributes.textTransform = TextTransform::Uppercase; }), ParagraphAttributes(), UNBOUNDED, -1, layout);
	CHECK(layout.get_fragments()[0].text.length() == String::utf8("straße").length());
}

TEST_CASE("[ReactNativeBindings][Text][SceneTree] decorations and shadows take their own colors and styles") {
	Shaper shaper;
	RNParagraphLayout layout;
	const SharedColor red = colorFromComponents({ .red = 1, .green = 0, .blue = 0, .alpha = 1 });
	shaper.shaper.shape(attributed("decorated", [&red](TextAttributes &p_attributes) {
		p_attributes.foregroundColor = red;
		p_attributes.textDecorationLineType = TextDecorationLineType::Underline;
		p_attributes.textDecorationStyle = TextDecorationStyle::Dashed;
	}),
			ParagraphAttributes(), UNBOUNDED, -1, layout);
	const RNParagraphLayout::Fragment &defaulted = layout.get_fragments()[0];
	CHECK(defaulted.decoration_color.is_equal_approx(::Color(1, 0, 0)));
	CHECK(defaulted.decoration_style == RNParagraphLayout::DECORATION_DASHED);
	CHECK(defaulted.shadow_color.a == 0);

	shaper.shaper.shape(attributed("decorated", [](TextAttributes &p_attributes) {
		p_attributes.textDecorationColor = colorFromComponents({ .red = 0, .green = 0, .blue = 1, .alpha = 1 });
		p_attributes.textShadowOffset = Size{ .width = 2, .height = 3 };
		p_attributes.textShadowRadius = 4;
	}),
			ParagraphAttributes(), UNBOUNDED, -1, layout);
	const RNParagraphLayout::Fragment &styled = layout.get_fragments()[0];
	CHECK(styled.decoration_color.is_equal_approx(::Color(0, 0, 1)));
	CHECK(styled.shadow_offset == Vector2(2, 3));
	CHECK(styled.shadow_radius == 4);
	CHECK(styled.shadow_color.a > 0);
}

TEST_CASE("[ReactNativeBindings][Text][SceneTree] adjustsFontSizeToFit picks the largest scale that fits") {
	Shaper shaper;
	ParagraphAttributes paragraph;
	paragraph.adjustsFontSizeToFit = true;
	paragraph.maximumNumberOfLines = 1;
	const AttributedString text = attributed("a sentence that is far too long for its box");
	RNParagraphLayout natural;
	shaper.shaper.shape(text, ParagraphAttributes(), UNBOUNDED, -1, natural);
	const float width = natural.get_size().x / 2;

	RNParagraphLayout fitted;
	shaper.shaper.shape(text, paragraph, Size2(width, 100), -1, fitted);
	CHECK_FALSE(fitted.is_truncated());
	CHECK(fitted.get_size().x <= width);
	const int size = fitted.get_fragments()[0].font_size;
	CHECK(size < 16);
	CHECK(size >= 7);

	paragraph.minimumFontScale = 0.9;
	shaper.shaper.shape(text, paragraph, Size2(width, 100), -1, fitted);
	CHECK(fitted.get_fragments()[0].font_size == 14);
	CHECK(fitted.is_truncated());
}

TEST_CASE("[ReactNativeBindings][Text][SceneTree] weight, style and features apply to fallback fonts") {
	Ref<FontVariation> base;
	base.instantiate();
	base->set_base_font(ThemeDB::get_singleton()->get_fallback_font());
	base->set_fallbacks({ rn_test_font("NotoSansArabic.ttf") });
	RNFontStyle style;
	style.weight = 700;
	style.weight_requested = true;
	style.italic = true;
	style.features = { "tnum" };
	const Ref<FontVariation> styled = rn_font_variation(base, style);
	REQUIRE(styled.is_valid());
	REQUIRE(styled->get_fallbacks().size() == 1);
	const Ref<FontVariation> fallback = styled->get_fallbacks()[0];
	REQUIRE(fallback.is_valid());
	CHECK(int(Dictionary(fallback->get_variation_opentype())[TS->name_to_tag("wght")]) == 700);
	CHECK(fallback->get_variation_transform() != Transform2D());
	CHECK(fallback->get_opentype_features().has(TS->name_to_tag("tnum")));
	CHECK(rn_font_variation(base, RNFontStyle()) == base);
	// A variable font is pinned to the regular weight even with the default style.
	const Ref<Font> variable = rn_test_font("NotoSansHebrew.ttf");
	const Ref<FontVariation> regular = rn_font_variation(variable, RNFontStyle());
	REQUIRE(regular.is_valid());
	CHECK(int(Dictionary(regular->get_variation_opentype())[TS->name_to_tag("wght")]) == 400);

	// An authored FontVariation keeps its own settings, and the style adds to them.
	Ref<FontVariation> authored;
	authored.instantiate();
	authored->set_base_font(variable);
	Dictionary semibold;
	semibold[TS->name_to_tag("wght")] = 600;
	authored->set_variation_opentype(semibold);
	authored->set_variation_embolden(0.5);
	CHECK(rn_font_variation(authored, RNFontStyle()) == authored);
	RNFontStyle italic;
	italic.italic = true;
	const Ref<FontVariation> slanted = rn_font_variation(authored, italic);
	REQUIRE(slanted.is_valid());
	CHECK(int(Dictionary(slanted->get_variation_opentype())[TS->name_to_tag("wght")]) == 600);
	CHECK(slanted->get_variation_embolden() == doctest::Approx(0.5));
	CHECK(slanted->get_variation_transform() != Transform2D());
	CHECK(int(Dictionary(Ref<FontVariation>(rn_font_variation(authored, style))->get_variation_opentype())[TS->name_to_tag("wght")]) == 700);
	// Asking for regular is a request too, unlike asking for nothing.
	RNFontStyle regular_request;
	regular_request.weight_requested = true;
	CHECK(int(Dictionary(Ref<FontVariation>(rn_font_variation(authored, regular_request))->get_variation_opentype())[TS->name_to_tag("wght")]) == 400);

	// A variation with no fallbacks of its own styles its base font's.
	Ref<FontFile> with_fallbacks = rn_test_font("NotoSansHebrew.ttf");
	with_fallbacks->set_fallbacks({ rn_test_font("NotoSansArabic.ttf") });
	authored->set_base_font(with_fallbacks);
	const Ref<FontVariation> bold = rn_font_variation(authored, style);
	REQUIRE(bold->get_fallbacks().size() == 1);
	CHECK(int(Dictionary(Ref<FontVariation>(bold->get_fallbacks()[0])->get_variation_opentype())[TS->name_to_tag("wght")]) == 700);

	// Inside a fallback chain a variation brings only its own fallbacks.
	Ref<FontVariation> nested;
	nested.instantiate();
	nested->set_base_font(with_fallbacks);
	Ref<FontVariation> chain;
	chain.instantiate();
	chain->set_base_font(variable);
	chain->set_fallbacks({ nested });
	const Ref<FontVariation> chained = rn_font_variation(chain, style);
	REQUIRE(chained->get_fallbacks().size() == 1);
	CHECK(Ref<FontVariation>(chained->get_fallbacks()[0])->get_fallbacks().is_empty());

	// Without a base font, the theme's font supplies the fallbacks.
	Ref<FontFile> theme_font = rn_test_font("NotoSansHebrew.ttf");
	theme_font->set_fallbacks({ rn_test_font("NotoSansArabic.ttf") });
	const Ref<Theme> theme = ThemeDB::get_singleton()->get_default_theme();
	theme->set_font("font", "FontVariation", theme_font);
	Ref<FontVariation> unbased;
	unbased.instantiate();
	const Ref<FontVariation> themed = rn_font_variation(unbased, style);
	theme->clear_font("font", "FontVariation");
	REQUIRE(themed->get_fallbacks().size() == 1);
	CHECK(int(Dictionary(Ref<FontVariation>(themed->get_fallbacks()[0])->get_variation_opentype())[TS->name_to_tag("wght")]) == 700);
}

TextAttributes styled(int p_weight, bool p_italic, float p_spacing) {
	TextAttributes attributes = TextAttributes::defaultTextAttributes();
	attributes.fontSize = 16;
	attributes.fontWeight = FontWeight(p_weight);
	attributes.fontStyle = p_italic ? FontStyle::Italic : FontStyle::Normal;
	attributes.letterSpacing = p_spacing;
	return attributes;
}

Ref<Font> resolve(const RNTextShaper &p_shaper, const TextAttributes &p_attributes) {
	int size = 0;
	::Color color;
	return p_shaper.resolve_font(p_attributes, 1, size, color);
}

TEST_CASE("[ReactNativeBindings][Text][SceneTree] fonts are built on the thread that asks for them") {
	Shaper fixture;
	std::future<Ref<Font>> built = std::async(std::launch::async, [&] { return resolve(fixture.shaper, styled(700, true, 3)); });
	REQUIRE(built.wait_for(std::chrono::seconds(1)) == std::future_status::ready);
	const Ref<Font> font = built.get();
	CHECK(font.is_valid());
	CHECK(font != ThemeDB::get_singleton()->get_fallback_font());
	CHECK(fixture.shaper.font_count() == 1);
}

TEST_CASE("[ReactNativeBindings][Text][SceneTree] a retired shaper builds no fonts") {
	Shaper fixture;
	fixture.shaper.retire();
	CHECK(resolve(fixture.shaper, styled(700, false, 0)) == ThemeDB::get_singleton()->get_fallback_font());
	CHECK(fixture.shaper.font_count() == 0);
}

TEST_CASE("[ReactNativeBindings][Text][SceneTree] the font cache keeps its most recently used fonts") {
	Shaper fixture(16);
	Ref<Font> last;
	for (int i = 0; i < 100; ++i) {
		last = resolve(fixture.shaper, styled(100 * (1 + i % 9), i % 2 == 0, i / 18));
	}
	CHECK(fixture.shaper.font_count() == 16);
	CHECK(resolve(fixture.shaper, styled(100 * (1 + 99 % 9), false, 99 / 18)) == last);
	fixture.shaper.trim();
	CHECK(fixture.shaper.font_count() == 0);
}

TEST_CASE("[ReactNativeBindings][Text][SceneTree] spacings that round to one whole pixel share a font") {
	Shaper fixture;
	const Ref<Font> first = resolve(fixture.shaper, styled(400, false, 1.8f));
	CHECK(resolve(fixture.shaper, styled(400, false, 2.2f)) == first);
	CHECK(fixture.shaper.font_count() == 1);
	CHECK(resolve(fixture.shaper, styled(400, false, 2.6f)) != first);
}

} // namespace TestRNText

void rn_force_link_text_tests() {}
