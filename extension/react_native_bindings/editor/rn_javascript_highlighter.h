#pragma once

#ifdef TOOLS_ENABLED

#include "../godot_compat.h"

#include <godot_cpp/classes/editor_syntax_highlighter.hpp>

enum class RNJavaScriptToken {
	TEXT,
	SYMBOL,
	KEYWORD,
	CONTROL_FLOW,
	TYPE,
	STRING,
	COMMENT,
	NUMBER,
	FUNCTION,
	MEMBER,
	MAX,
};

enum class RNJavaScriptLineState {
	CODE,
	BLOCK_COMMENT,
	TEMPLATE_STRING,
};

struct RNJavaScriptSpan {
	int column = 0;
	RNJavaScriptToken token = RNJavaScriptToken::TEXT;
};

// Splits a line into spans that each run up to the next span's column, from the
// state the previous line ended in, and returns the state this line ends in.
RNJavaScriptLineState rn_tokenize_javascript_line(const String &p_line, RNJavaScriptLineState p_start, LocalVector<RNJavaScriptSpan> &r_spans);

// Colors the React project's JavaScript and TypeScript in Godot's script editor
// with the editor theme's colors.
class RNJavaScriptSyntaxHighlighter : public EditorSyntaxHighlighter {
	GDCLASS(RNJavaScriptSyntaxHighlighter, EditorSyntaxHighlighter);

	Color token_colors[int(RNJavaScriptToken::MAX)];
	mutable HashMap<int, RNJavaScriptLineState> line_end_states;

	RNJavaScriptLineState _line_start_state(int p_line) const;

protected:
	static void _bind_methods() {}

public:
	Dictionary _get_line_syntax_highlighting(int32_t p_line) const override;
	void _clear_highlighting_cache() override { line_end_states.clear(); }
	void _update_cache() override;
	String _get_name() const override { return "JavaScript"; }
	PackedStringArray _get_supported_languages() const override;
	Ref<EditorSyntaxHighlighter> _create() const override;
};

#endif // TOOLS_ENABLED
