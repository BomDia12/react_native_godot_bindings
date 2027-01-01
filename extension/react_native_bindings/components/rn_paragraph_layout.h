#pragma once
#include "../rn_godot.h"

#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/glyph.hpp>
#include <godot_cpp/classes/text_server.hpp>

#include <optional>

class RNParagraphLayout {
public:
	enum Decoration {
		DECORATION_UNDERLINE = 1,
		DECORATION_STRIKETHROUGH = 2,
	};

	enum DecorationStyle {
		DECORATION_SOLID,
		DECORATION_DOUBLE,
		DECORATION_DOTTED,
		DECORATION_DASHED,
	};

	enum EllipsisPosition {
		ELLIPSIS_TAIL,
		ELLIPSIS_HEAD,
		ELLIPSIS_MIDDLE,
	};

	struct Fragment {
		String text;
		Ref<Font> font;
		int font_size = 16;
		Color color = Color(1, 1, 1);
		float line_height = 0;
		int decorations = 0;
		Color decoration_color = Color(1, 1, 1);
		DecorationStyle decoration_style = DECORATION_SOLID;
		Color background = Color(0, 0, 0, 0);
		Color shadow_color = Color(0, 0, 0, 0);
		Vector2 shadow_offset;
		float shadow_radius = 0;
		// A view in the text, numbered in text order. Its text is one object
		// replacement character.
		int object = -1;
		Size2 object_size;
	};

	struct Attributes {
		float width = -1;
		int max_lines = 0;
		TextServer::OverrunBehavior overrun = TextServer::OVERRUN_TRIM_ELLIPSIS;
		EllipsisPosition ellipsis = ELLIPSIS_TAIL;
		HorizontalAlignment alignment = HORIZONTAL_ALIGNMENT_LEFT;
		TextServer::Direction direction = TextServer::DIRECTION_AUTO;
	};

	struct Line {
		Vector2i range;
		Rect2 bounds;
		float baseline = 0;
	};

private:
	enum GlyphPass {
		PASS_SHADOW,
		PASS_TEXT,
	};

	// A line in one fragment draws as one shaped text in that fragment's style.
	// Other lines draw, and every line hit-tests, from a copy of its glyphs
	// made on first use.
	struct LineGlyphs {
		int fragment = -1;
		bool shadowed = false;
		bool copied = false;
		LocalVector<Glyph> glyphs;
		LocalVector<Glyph> ellipsis;
	};

	Vector<Fragment> fragments;
	Vector<Vector2i> fragment_ranges;
	RID paragraph;
	Vector<RID> line_rids;
	Vector<Line> lines;
	mutable LocalVector<LineGlyphs> line_glyphs;
	Size2 size;
	// How far the glyphs' ascents and descents reach, which a short line height
	// lets past the lines' bounds.
	float ink_top = 0;
	float ink_bottom = 0;
	HorizontalAlignment alignment = HORIZONTAL_ALIGNMENT_LEFT;
	bool truncated = false;
	// Characters a head or middle ellipsis hides, in the original text. Layout
	// indices after the ellipsis are shifted by the hidden length minus one.
	Vector2i elided = Vector2i(-1, -1);

	void _clear();
	void _shape(const Vector<Fragment> &p_fragments, const Attributes &p_attributes);
	Vector<Vector2i> _break_lines(const String &p_text, float p_width) const;
	void _add_line(const Vector2i &p_range, RID p_line, float p_line_height, float p_ascent, float p_descent, bool p_shadowed);
	void _elide(const Vector<Fragment> &p_fragments, const Attributes &p_attributes);
	int _to_layout(int p_index) const;
	int _to_original(int p_index) const;
	const LineGlyphs &_copied_glyphs(int p_line) const;
	void _draw_glyphs(RID p_canvas_item, int p_line, const Point2 &p_origin, float p_oversampling, GlyphPass p_pass) const;
	void _draw_decoration(RID p_canvas_item, const Fragment &p_fragment, float p_x, float p_y, float p_width, float p_thickness) const;

public:
	RNParagraphLayout() = default;
	RNParagraphLayout(const RNParagraphLayout &) = delete;
	RNParagraphLayout &operator=(const RNParagraphLayout &) = delete;
	~RNParagraphLayout();

	void shape(const Vector<Fragment> &p_fragments, const Attributes &p_attributes);
	// Places the lines in a box p_width wide, as the paragraph's alignment
	// asks. Lines don't wrap again, so p_width shouldn't be narrower than
	// the size.
	void align(float p_width);
	Size2 get_size() const { return size; }
	const Vector<Line> &get_lines() const { return lines; }
	// Whether the text fits a box of this size at p_offset, by its lines' widths and
	// its fonts' ascents and descents, which a glyph's own overhang can pass slightly.
	bool draws_inside(const Point2 &p_offset, const Size2 &p_box) const;
	RID get_line_rid(int p_line) const { return line_rids[p_line]; }
	const Vector<Fragment> &get_fragments() const { return fragments; }
	// The fragment drawn at a character of the shaped text.
	int fragment_at(int p_character) const;
	// More lines than max_lines, or a line wider than the width.
	bool is_truncated() const { return truncated; }
	// An index into the attributed text as an index into the shaped text,
	// which differs after a head or middle ellipsis.
	int to_layout_index(int p_index) const { return _to_layout(p_index); }
	// The caret position nearest to a point.
	int hit_test(const Point2 &p_point) const;
	// The character drawn under a point, or -1 when there is none.
	int character_at(const Point2 &p_point) const;
	Vector<Rect2> get_range_rects(int p_from, int p_to) const;
	// Where a view in the text goes, or nothing when truncation hides it.
	std::optional<Rect2> get_object_rect(int p_object) const;
	// p_oversampling is the one of the viewport that shows the item, or 0 when
	// the item has its own.
	void draw(RID p_canvas_item, const Point2 &p_offset, float p_oversampling) const;
};
