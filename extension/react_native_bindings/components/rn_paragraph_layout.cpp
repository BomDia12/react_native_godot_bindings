#include "rn_paragraph_layout.h"

#include "../godot_compat.h"
#include "rn_font.h"
#include "rn_paint_atlas.h"

#include <functional>

namespace {

constexpr float UNBOUNDED_WIDTH = 1.0e7f;
constexpr char32_t ELLIPSIS = 0x2026;

BitField<TextServer::TextOverrunFlag> overrun_flags(TextServer::OverrunBehavior p_behavior) {
	switch (p_behavior) {
		case TextServer::OVERRUN_NO_TRIMMING:
			return TextServer::OVERRUN_NO_TRIM;
		case TextServer::OVERRUN_TRIM_CHAR:
			return TextServer::OVERRUN_TRIM;
		case TextServer::OVERRUN_TRIM_WORD:
			return TextServer::OVERRUN_TRIM | TextServer::OVERRUN_TRIM_WORD_ONLY;
		case TextServer::OVERRUN_TRIM_WORD_ELLIPSIS:
			return TextServer::OVERRUN_TRIM | TextServer::OVERRUN_TRIM_WORD_ONLY | TextServer::OVERRUN_ADD_ELLIPSIS;
		default:
			return TextServer::OVERRUN_TRIM | TextServer::OVERRUN_ADD_ELLIPSIS;
	}
}

// Trims the last line that fits, with an ellipsis when lines were cut off.
void trim(RID p_line, const RNParagraphLayout::Attributes &p_attributes, bool p_lines_cut) {
	// TextServer trims a line in the direction it inferred but draws it in
	// the declared one, which reads AUTO as left to right.
	if (rn_text_server()->shaped_text_get_inferred_direction(p_line) == TextServer::DIRECTION_RTL) {
		rn_text_server()->shaped_text_set_direction(p_line, TextServer::DIRECTION_RTL);
	}
	BitField<TextServer::TextOverrunFlag> flags = overrun_flags(p_attributes.overrun);
	if (p_lines_cut && p_attributes.overrun != TextServer::OVERRUN_NO_TRIMMING) {
		flags.set_flag(TextServer::OVERRUN_ENFORCE_ELLIPSIS);
	}
	rn_text_server()->shaped_text_overrun_trim_to_width(p_line, p_attributes.width > 0 ? p_attributes.width : rn_text_server()->shaped_text_get_width(p_line), flags);
}

// The pieces of p_fragments between p_from and p_to, in characters of their joined text.
void slice(const Vector<RNParagraphLayout::Fragment> &p_fragments, int p_from, int p_to, Vector<RNParagraphLayout::Fragment> &r_result) {
	int offset = 0;
	for (const RNParagraphLayout::Fragment &fragment : p_fragments) {
		const int length = fragment.text.length();
		const int start = MAX(p_from, offset);
		const int end = MIN(p_to, offset + length);
		if (end > start) {
			RNParagraphLayout::Fragment piece = fragment;
			piece.text = fragment.text.substr(start - offset, end - start);
			r_result.push_back(piece);
		}
		offset += length;
	}
}

bool has_objects(const Vector<RNParagraphLayout::Fragment> &p_fragments) {
	for (const RNParagraphLayout::Fragment &fragment : p_fragments) {
		if (fragment.object >= 0) {
			return true;
		}
	}
	return false;
}

const RNParagraphLayout::Fragment &fragment_containing(const Vector<RNParagraphLayout::Fragment> &p_fragments, int p_character) {
	int offset = 0;
	for (const RNParagraphLayout::Fragment &fragment : p_fragments) {
		offset += fragment.text.length();
		if (p_character < offset) {
			return fragment;
		}
	}
	return p_fragments[p_fragments.size() - 1];
}

} // namespace

RNParagraphLayout::~RNParagraphLayout() {
	_clear();
}

void RNParagraphLayout::_clear() {
	for (const RID &line : line_rids) {
		rn_text_server()->free_rid(line);
	}
	if (paragraph.is_valid()) {
		rn_text_server()->free_rid(paragraph);
	}
	paragraph = RID();
	line_rids.clear();
	lines.clear();
	line_glyphs.clear();
	fragments.clear();
	fragment_ranges.clear();
	size = Size2();
	ink_top = 0;
	ink_bottom = 0;
	truncated = false;
	elided = Vector2i(-1, -1);
}

int RNParagraphLayout::fragment_at(int p_character) const {
	for (int i = 0; i < fragment_ranges.size(); ++i) {
		if (p_character >= fragment_ranges[i].x && p_character < fragment_ranges[i].y) {
			return i;
		}
	}
	return fragments.size() - 1;
}

void RNParagraphLayout::shape(const Vector<Fragment> &p_fragments, const Attributes &p_attributes) {
	Attributes attributes = p_attributes;
	bool elides = p_attributes.max_lines == 1 && p_attributes.ellipsis != ELLIPSIS_TAIL && p_attributes.width > 0;
	// TextServer takes the ellipsis's size from the line's last glyph, and a
	// view's glyph has none.
	if (has_objects(p_fragments)) {
		attributes.overrun = TextServer::OVERRUN_NO_TRIMMING;
		if (!elides && p_attributes.max_lines > 0 && p_attributes.overrun == TextServer::OVERRUN_TRIM_ELLIPSIS) {
			attributes.ellipsis = ELLIPSIS_TAIL;
			elides = true;
		}
	}
	if (elides) {
		_elide(p_fragments, attributes);
	} else {
		_shape(p_fragments, attributes);
	}
}

// Keeps the longest prefix, suffix, or both that fits with the ellipsis, cut
// at grapheme boundaries. Head and middle ellipses apply to one line.
void RNParagraphLayout::_elide(const Vector<Fragment> &p_fragments, const Attributes &p_attributes) {
	const bool tail = p_attributes.ellipsis == ELLIPSIS_TAIL;
	Attributes untrimmed = p_attributes;
	untrimmed.ellipsis = ELLIPSIS_TAIL;
	untrimmed.overrun = TextServer::OVERRUN_NO_TRIMMING;
	_shape(p_fragments, untrimmed);
	if (!truncated || fragments.is_empty()) {
		return;
	}
	String text;
	for (const Fragment &fragment : p_fragments) {
		text += fragment.text;
	}
	const int length = text.length();
	Vector<int> boundaries = { 0 };
	for (int end : rn_text_server()->string_get_character_breaks(text)) {
		boundaries.push_back(end);
	}
	auto boundary_at_or_below = [&boundaries](int p_index) {
		int result = 0;
		for (int boundary : boundaries) {
			if (boundary <= p_index) {
				result = boundary;
			}
		}
		return result;
	};
	auto boundary_at_or_above = [&boundaries, length](int p_index) {
		for (int boundary : boundaries) {
			if (boundary >= p_index) {
				return boundary;
			}
		}
		return length;
	};
	auto cut = [&](int p_kept) {
		if (tail) {
			return Vector2i(boundary_at_or_below(p_kept), length);
		}
		const int prefix = p_attributes.ellipsis == ELLIPSIS_HEAD ? 0 : boundary_at_or_below((p_kept + 1) / 2);
		const int suffix = boundary_at_or_above(length - (p_kept - prefix));
		return Vector2i(prefix, MAX(prefix, suffix));
	};
	auto candidate = [&](const Vector2i &p_cut) {
		Vector<Fragment> result;
		slice(p_fragments, 0, p_cut.x, result);
		Fragment ellipsis = fragment_containing(p_fragments, MIN(p_cut.x, length - 1));
		ellipsis.text = String::chr(ELLIPSIS);
		ellipsis.object = -1;
		result.push_back(ellipsis);
		slice(p_fragments, p_cut.y, length, result);
		return result;
	};
	auto fits = [&](const Vector2i &p_cut) {
		if (tail) {
			_shape(candidate(p_cut), untrimmed);
			return !truncated;
		}
		Attributes unbounded = untrimmed;
		unbounded.width = -1;
		_shape(candidate(p_cut), unbounded);
		return lines.size() == 1 && size.x <= p_attributes.width;
	};
	int low = 0;
	int high = length - 1;
	while (low < high) {
		const int middle = (low + high + 1) / 2;
		if (fits(cut(middle))) {
			low = middle;
		} else {
			high = middle - 1;
		}
	}
	const Vector2i kept = cut(low);
	_shape(candidate(kept), untrimmed);
	truncated = true;
	elided = kept;
}

int RNParagraphLayout::_to_layout(int p_index) const {
	if (elided.x < 0 || p_index < elided.x) {
		return p_index;
	}
	return p_index < elided.y ? elided.x : p_index - elided.y + elided.x + 1;
}

int RNParagraphLayout::_to_original(int p_index) const {
	if (elided.x < 0 || p_index <= elided.x) {
		return p_index;
	}
	return p_index - elided.x - 1 + elided.y;
}

void RNParagraphLayout::_add_line(const Vector2i &p_range, RID p_line, float p_line_height, float p_ascent, float p_descent, bool p_shadowed) {
	line_rids.push_back(p_line);
	LineGlyphs glyphs;
	const int first = fragment_at(p_range.x);
	if (p_range.y <= fragment_ranges[first].y) {
		glyphs.fragment = first;
	}
	glyphs.shadowed = p_shadowed;
	line_glyphs.push_back(glyphs);
	const float height = p_line_height > 0 ? p_line_height : p_ascent + p_descent;
	Line record;
	record.range = p_range;
	record.bounds = Rect2(0, size.y, rn_text_server()->shaped_text_get_width(p_line), height);
	record.baseline = size.y + p_ascent + (height - p_ascent - p_descent) / 2;
	lines.push_back(record);
	ink_top = MIN(ink_top, record.baseline - p_ascent);
	ink_bottom = MAX(ink_bottom, record.baseline + p_descent);
	size = Size2(MAX(size.x, record.bounds.size.x), size.y + height);
}

// The characters that TextServer ends a line at.
static bool breaks_line(char32_t p_character) {
	return (p_character >= 0x0a && p_character <= 0x0d) || p_character == 0x85 || p_character == 0x2028 || p_character == 0x2029;
}

// Where the text of a paragraph ends, before its line break.
static int trim_line_break(const String &p_text, int p_start, int p_end) {
	if (p_end - p_start >= 2 && p_text[p_end - 2] == '\r' && p_text[p_end - 1] == '\n') {
		return p_end - 2;
	}
	return breaks_line(p_text[p_end - 1]) ? p_end - 1 : p_end;
}

// Wraps each paragraph by itself, as Label does. TextServer trims the spaces
// around every break it finds, which would drop a paragraph's own leading
// spaces and empty paragraphs.
Vector<Vector2i> RNParagraphLayout::_break_lines(const String &p_text, float p_width) const {
	Vector<Vector2i> result;
	// This also finds the word breaks, which TextServer can't do for a part alone.
	const PackedInt32Array paragraphs = rn_text_server()->shaped_text_get_line_breaks(paragraph, UNBOUNDED_WIDTH, 0, TextServer::BREAK_MANDATORY);
	for (int i = 0; i < paragraphs.size(); i += 2) {
		const int start = paragraphs[i];
		const int end = trim_line_break(p_text, start, paragraphs[i + 1]);
		if (start == end) {
			result.push_back(Vector2i(start, end));
			continue;
		}
		const bool whole = end - start == p_text.length();
		const RID part = whole ? paragraph : rn_text_server()->shaped_text_substr(paragraph, start, end - start);
		const PackedInt32Array breaks = rn_text_server()->shaped_text_get_line_breaks(part, p_width, 0, TextServer::BREAK_MANDATORY | TextServer::BREAK_WORD_BOUND | TextServer::BREAK_ADAPTIVE | TextServer::BREAK_TRIM_START_EDGE_SPACES | TextServer::BREAK_TRIM_END_EDGE_SPACES);
		for (int j = 0; j < breaks.size(); j += 2) {
			result.push_back(Vector2i(breaks[j], breaks[j + 1]));
		}
		if (!whole) {
			rn_text_server()->free_rid(part);
		}
	}
	if (breaks_line(p_text[p_text.length() - 1])) {
		result.push_back(Vector2i(p_text.length(), p_text.length()));
	}
	return result;
}

void RNParagraphLayout::_shape(const Vector<Fragment> &p_fragments, const Attributes &p_attributes) {
	_clear();
	fragments = p_fragments;
	paragraph = rn_text_server()->create_shaped_text(p_attributes.direction);
	String text;
	for (const Fragment &fragment : fragments) {
		rn_keep_color_glyphs(fragment.font, fragment.text);
		const bool shaped = fragment.object >= 0
				? rn_text_server()->shaped_text_add_object(paragraph, fragment.object, fragment.object_size, InlineAlignment(INLINE_ALIGNMENT_BOTTOM_TO | INLINE_ALIGNMENT_TO_BASELINE))
				: fragment.font.is_valid() && !fragment.text.is_empty() && rn_text_server()->shaped_text_add_string(paragraph, fragment.text, fragment.font->get_rids(), fragment.font_size, fragment.font->get_opentype_features());
		const int start = text.length();
		if (shaped) {
			text += fragment.text;
		}
		fragment_ranges.push_back(Vector2i(start, text.length()));
	}
	if (text.is_empty()) {
		return;
	}

	const bool wraps = p_attributes.width > 0;
	const Vector<Vector2i> ranges = _break_lines(text, wraps ? p_attributes.width : UNBOUNDED_WIDTH);
	// The empty line that a newline at the end starts isn't worth an ellipsis.
	const bool limited = p_attributes.max_lines > 0 && ranges.size() > p_attributes.max_lines && ranges[p_attributes.max_lines].x < text.length();
	const int line_count = p_attributes.max_lines > 0 ? MIN(ranges.size(), p_attributes.max_lines) : ranges.size();
	truncated = limited;
	for (int i = 0; i < line_count; ++i) {
		const Vector2i range = ranges[i];
		if (range.x == range.y) {
			// An empty line is as tall as the newline that ends it or, at the
			// end of the text, the one before it.
			const Fragment &fragment = fragments[fragment_at(MIN(range.x, text.length() - 1))];
			_add_line(range, rn_text_server()->create_shaped_text(), fragment.line_height, fragment.font->get_ascent(fragment.font_size), fragment.font->get_descent(fragment.font_size), false);
			continue;
		}
		const RID line = rn_text_server()->shaped_text_substr(paragraph, range.x, range.y - range.x);
		const bool last = i == line_count - 1;
		const bool ends_paragraph = range.y == text.length() || breaks_line(text[range.y]);
		if (wraps && p_attributes.alignment == HORIZONTAL_ALIGNMENT_FILL && !last && !ends_paragraph) {
			rn_text_server()->shaped_text_fit_to_width(line, p_attributes.width, TextServer::JUSTIFICATION_WORD_BOUND | TextServer::JUSTIFICATION_KASHIDA);
		}
		const bool overflows = wraps && rn_text_server()->shaped_text_get_width(line) > p_attributes.width;
		truncated = truncated || (last && overflows);
		if (last && (limited || overflows)) {
			trim(line, p_attributes, limited);
		}
		float line_height = 0;
		bool shadowed = false;
		for (int j = 0; j < fragments.size(); ++j) {
			if (fragment_ranges[j].x < range.y && fragment_ranges[j].y > range.x) {
				line_height = MAX(line_height, fragments[j].line_height);
				shadowed = shadowed || fragments[j].shadow_color.a > 0;
			}
		}
		_add_line(range, line, line_height, rn_text_server()->shaped_text_get_ascent(line), rn_text_server()->shaped_text_get_descent(line), shadowed);
	}

	alignment = p_attributes.alignment;
	align(wraps ? p_attributes.width : size.x);
}

void RNParagraphLayout::align(float p_width) {
	for (Line &line : lines) {
		const float free_space = p_width - line.bounds.size.x;
		if (alignment == HORIZONTAL_ALIGNMENT_CENTER) {
			line.bounds.position.x = Math::floor(free_space / 2);
		} else if (alignment == HORIZONTAL_ALIGNMENT_RIGHT) {
			line.bounds.position.x = free_space;
		} else {
			line.bounds.position.x = 0;
		}
	}
}

bool RNParagraphLayout::draws_inside(const Point2 &p_offset, const Size2 &p_box) const {
	for (const Fragment &fragment : fragments) {
		if (fragment.shadow_color.a > 0 || fragment.decorations != 0 || fragment.object >= 0) {
			return false;
		}
	}
	Rect2 ink(p_offset + Point2(0, ink_top), Size2(0, MAX(size.y, ink_bottom) - ink_top));
	for (const Line &line : lines) {
		ink = ink.merge(Rect2(p_offset + line.bounds.position, line.bounds.size));
	}
	return Rect2(Point2(), p_box).grow(0.01f).encloses(ink);
}

int RNParagraphLayout::hit_test(const Point2 &p_point) const {
	if (lines.is_empty()) {
		return 0;
	}
	int index = 0;
	while (index + 1 < lines.size() && p_point.y >= lines[index].bounds.get_end().y) {
		++index;
	}
	const Line &line = lines[index];
	if (line.range.x == line.range.y) {
		return _to_original(line.range.x);
	}
	return _to_original(rn_text_server()->shaped_text_hit_test_position(line_rids[index], p_point.x - line.bounds.position.x));
}

int RNParagraphLayout::character_at(const Point2 &p_point) const {
	for (int i = 0; i < lines.size(); ++i) {
		const Line &line = lines[i];
		if (line.bounds.has_point(p_point) && line.range.x < line.range.y) {
			const int glyph = rn_text_server()->shaped_text_hit_test_grapheme(line_rids[i], p_point.x - line.bounds.position.x);
			return glyph < 0 ? -1 : _to_original(_copied_glyphs(i).glyphs[glyph].start);
		}
	}
	return -1;
}

Vector<Rect2> RNParagraphLayout::get_range_rects(int p_from, int p_to) const {
	const int from = _to_layout(p_from);
	const int to = elided.x >= 0 && p_to > elided.x && p_to <= elided.y ? elided.x + 1 : _to_layout(p_to);
	Vector<Rect2> result;
	for (int i = 0; i < lines.size(); ++i) {
		const Line &line = lines[i];
		const int start = MAX(from, line.range.x);
		const int end = MIN(to, line.range.y);
		if (end <= start) {
			continue;
		}
		for (const Vector2 &segment : rn_text_server()->shaped_text_get_selection(line_rids[i], start, end)) {
			result.push_back(Rect2(line.bounds.position.x + segment.x, line.bounds.position.y, segment.y - segment.x, line.bounds.size.y));
		}
	}
	return result;
}

// TextServer's own object rectangles don't move with justification, and its
// selection ranges skip objects.
std::optional<Rect2> RNParagraphLayout::get_object_rect(int p_object) const {
	for (int i = 0; i < fragments.size(); ++i) {
		if (fragments[i].object != p_object) {
			continue;
		}
		const int character = fragment_ranges[i].x;
		for (int j = 0; j < lines.size(); ++j) {
			if (character < lines[j].range.x || character >= lines[j].range.y) {
				continue;
			}
			LocalVector<Glyph> glyphs;
			LocalVector<Glyph> ellipsis;
			rn_copy_glyphs(line_rids[j], glyphs, ellipsis);
			real_t x = lines[j].bounds.position.x;
			for (const Glyph &glyph : glyphs) {
				if (glyph.start == character) {
					const Size2 object_size = fragments[i].object_size;
					return Rect2(Point2(x, lines[j].baseline - object_size.y), object_size);
				}
				x += glyph.advance * glyph.repeat;
			}
		}
	}
	return std::nullopt;
}

const RNParagraphLayout::LineGlyphs &RNParagraphLayout::_copied_glyphs(int p_line) const {
	LineGlyphs &copy = line_glyphs[p_line];
	if (!copy.copied) {
		rn_copy_glyphs(line_rids[p_line], copy.glyphs, copy.ellipsis);
		copy.copied = true;
	}
	return copy;
}

// Both ways of drawing a line follow TextServer::shaped_text_draw() and
// shaped_text_draw_outline(), so a line looks the same whichever it takes.
void RNParagraphLayout::_draw_glyphs(RID p_canvas_item, int p_line, const Point2 &p_origin, float p_oversampling, GlyphPass p_pass) const {
	const RID line = line_rids[p_line];
	const LineGlyphs &copy = _copied_glyphs(p_line);
	const bool from_atlas = !copy.glyphs.is_empty() && RNPaintAtlas::find_strike(copy.glyphs[0].font_rid, copy.glyphs[0].font_size, p_oversampling);
	if (copy.fragment >= 0 && !from_atlas) {
		const Fragment &fragment = fragments[copy.fragment];
		switch (p_pass) {
			case PASS_SHADOW: {
				if (fragment.shadow_radius > 0) {
					rn_text_server()->shaped_text_draw_outline(line, p_canvas_item, p_origin + fragment.shadow_offset, -1, -1, int(Math::ceil(fragment.shadow_radius)), fragment.shadow_color);
				}
				rn_text_server()->shaped_text_draw(line, p_canvas_item, p_origin + fragment.shadow_offset, -1, -1, fragment.shadow_color);
			} break;
			case PASS_TEXT: {
				rn_text_server()->shaped_text_draw(line, p_canvas_item, p_origin, -1, -1, fragment.color);
			} break;
		}
		return;
	}

	const bool rtl = rn_text_server()->shaped_text_get_inferred_direction(line) == TextServer::DIRECTION_RTL;
	const bool hex_codes = rn_text_server()->shaped_text_get_preserve_control(line) || rn_text_server()->shaped_text_get_preserve_invalid(line);
	const int trim = rn_text_server()->shaped_text_get_trim_pos(line);
	const int ellipsis_position = rn_text_server()->shaped_text_get_ellipsis_pos(line);
	const Fragment *ellipsis_fragment = fragments.is_empty() ? nullptr : &fragments[fragments.size() - 1];
	Vector2 offset = p_origin;
	RID strike_font;
	int strike_size = 0;
	RNPaintAtlas::Strike *strike = nullptr;

	auto draw_glyph = [&](const Glyph &p_glyph, const Fragment &p_fragment) {
		Vector2 position = offset + Vector2(p_glyph.x_off, p_glyph.y_off);
		Color color = p_fragment.color;
		float blur = 0;
		if (p_pass != PASS_TEXT) {
			if (p_fragment.shadow_color.a <= 0) {
				return;
			}
			blur = p_fragment.shadow_radius;
			position += p_fragment.shadow_offset;
			color = p_fragment.shadow_color;
		}
		if (p_glyph.font_rid.is_valid()) {
			if (p_glyph.font_rid != strike_font || p_glyph.font_size != strike_size) {
				strike_font = p_glyph.font_rid;
				strike_size = p_glyph.font_size;
				strike = RNPaintAtlas::find_strike(strike_font, strike_size, p_oversampling);
			}
			if (!strike || !RNPaintAtlas::draw_glyph(strike, p_canvas_item, position, p_glyph.index, color, blur)) {
				if (blur > 0) {
					rn_text_server()->font_draw_glyph_outline(p_glyph.font_rid, p_canvas_item, p_glyph.font_size, int(Math::ceil(blur)), position, p_glyph.index, color);
				}
				rn_text_server()->font_draw_glyph(p_glyph.font_rid, p_canvas_item, p_glyph.font_size, position, p_glyph.index, color);
			}
		} else if (hex_codes && !(p_glyph.flags & TextServer::GRAPHEME_IS_VIRTUAL) && !(p_glyph.flags & TextServer::GRAPHEME_IS_EMBEDDED_OBJECT)) {
			rn_text_server()->draw_hex_code_box(p_canvas_item, p_glyph.font_size, position, p_glyph.index, color);
		}
	};
	auto draw_ellipsis = [&]() {
		const uint32_t count = copy.ellipsis.size();
		for (uint32_t i = 0; i < count && ellipsis_fragment; ++i) {
			const Glyph &glyph = copy.ellipsis[rtl ? count - 1 - i : i];
			for (int repeat = 0; repeat < glyph.repeat; ++repeat) {
				draw_glyph(glyph, *ellipsis_fragment);
				offset.x += glyph.advance;
			}
		}
	};

	if (rtl && ellipsis_position >= 0) {
		draw_ellipsis();
	}
	for (uint32_t i = 0; i < copy.glyphs.size(); ++i) {
		if (trim >= 0 && (rtl ? int(i) < trim : int(i) >= trim)) {
			continue;
		}
		const Glyph &glyph = copy.glyphs[i];
		const Fragment &fragment = fragments[fragment_at(glyph.start)];
		ellipsis_fragment = &fragment;
		for (int repeat = 0; repeat < glyph.repeat; ++repeat) {
			draw_glyph(glyph, fragment);
			offset.x += glyph.advance;
		}
	}
	if (!rtl && ellipsis_position >= 0) {
		draw_ellipsis();
	}
}

void RNParagraphLayout::_draw_decoration(RID p_canvas_item, const Fragment &p_fragment, float p_x, float p_y, float p_width, float p_thickness) const {
	const Color color = p_fragment.decoration_color;
	switch (p_fragment.decoration_style) {
		case DECORATION_DOUBLE: {
			RNPaintAtlas::draw_fill(p_canvas_item, Rect2(p_x, p_y - p_thickness, p_width, p_thickness), color);
			RNPaintAtlas::draw_fill(p_canvas_item, Rect2(p_x, p_y + p_thickness, p_width, p_thickness), color);
		} break;
		case DECORATION_DOTTED:
		case DECORATION_DASHED: {
			const float segment = p_fragment.decoration_style == DECORATION_DOTTED ? p_thickness : p_thickness * 3;
			for (float x = 0; x < p_width; x += segment * 2) {
				RNPaintAtlas::draw_fill(p_canvas_item, Rect2(p_x + x, p_y - p_thickness / 2, MIN(segment, p_width - x), p_thickness), color);
			}
		} break;
		default: {
			RNPaintAtlas::draw_fill(p_canvas_item, Rect2(p_x, p_y - p_thickness / 2, p_width, p_thickness), color);
		} break;
	}
}

// Each line draws backgrounds, then shadows, decorations and glyphs, so
// decorations sit over shadows and under glyphs.
void RNParagraphLayout::draw(RID p_canvas_item, const Point2 &p_offset, float p_oversampling) const {
	for (int i = 0; i < lines.size(); ++i) {
		const Line &line = lines[i];
		const RID line_rid = line_rids[i];
		const float ascent = rn_text_server()->shaped_text_get_ascent(line_rid);
		const float descent = rn_text_server()->shaped_text_get_descent(line_rid);
		const float underline = rn_text_server()->shaped_text_get_underline_position(line_rid);
		const float thickness = MAX(1.0, rn_text_server()->shaped_text_get_underline_thickness(line_rid));
		const Point2 origin = p_offset + Point2(line.bounds.position.x, line.baseline);
		auto for_each_segment = [&](const std::function<void(const Fragment &, float, float)> &p_callback) {
			for (int j = 0; j < fragments.size(); ++j) {
				const int start = MAX(fragment_ranges[j].x, line.range.x);
				const int end = MIN(fragment_ranges[j].y, line.range.y);
				if (end <= start) {
					continue;
				}
				for (const Vector2 &segment : rn_text_server()->shaped_text_get_selection(line_rid, start, end)) {
					p_callback(fragments[j], p_offset.x + line.bounds.position.x + segment.x, segment.y - segment.x);
				}
			}
		};
		for_each_segment([&](const Fragment &p_fragment, float p_x, float p_width) {
			if (p_fragment.background.a > 0) {
				RNPaintAtlas::draw_fill(p_canvas_item, Rect2(p_x, p_offset.y + line.bounds.position.y, p_width, line.bounds.size.y), p_fragment.background);
			}
		});
		if (line_glyphs[i].shadowed) {
			_draw_glyphs(p_canvas_item, i, origin, p_oversampling, PASS_SHADOW);
		}
		for_each_segment([&](const Fragment &p_fragment, float p_x, float p_width) {
			if (p_fragment.decorations & DECORATION_UNDERLINE) {
				_draw_decoration(p_canvas_item, p_fragment, p_x, origin.y + underline, p_width, thickness);
			}
			if (p_fragment.decorations & DECORATION_STRIKETHROUGH) {
				_draw_decoration(p_canvas_item, p_fragment, p_x, origin.y + (descent - ascent) / 2, p_width, thickness);
			}
		});
		_draw_glyphs(p_canvas_item, i, origin, p_oversampling, PASS_TEXT);
	}
}
