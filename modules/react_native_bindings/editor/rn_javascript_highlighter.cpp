#include "rn_javascript_highlighter.h"

#ifdef TOOLS_ENABLED

#include "rn_javascript_syntax.h"

#include "editor/editor_interface.h"
#include "editor/settings/editor_settings.h"
#include "scene/gui/text_edit.h"

#include <algorithm>
#include <iterator>

namespace {

template <size_t N>
bool is_one_of(const String &p_word, const char *const (&p_words)[N]) {
	return std::any_of(std::begin(p_words), std::end(p_words), [&](const char *p_candidate) { return p_word == p_candidate; });
}

bool is_identifier_start(char32_t p_char) {
	return is_unicode_identifier_start(p_char) || p_char == '$';
}

bool is_identifier_continue(char32_t p_char) {
	return is_unicode_identifier_continue(p_char) || p_char == '$';
}

class LineTokenizer {
	const String &line;
	LocalVector<RNJavaScriptSpan> &spans;
	int position = 0;

	char32_t at(int p_position) const {
		return p_position >= 0 && p_position < line.length() ? line[p_position] : 0;
	}

	bool at_end() const {
		return position >= line.length();
	}

	bool starts_with(char32_t p_first, char32_t p_second) const {
		return at(position) == p_first && at(position + 1) == p_second;
	}

	void mark(RNJavaScriptToken p_token) {
		if (spans.is_empty() || spans[spans.size() - 1].token != p_token) {
			spans.push_back({ position, p_token });
		}
	}

	bool skip_block_comment() {
		const int end = line.find("*/", position);
		position = end == -1 ? line.length() : end + 2;
		return end != -1;
	}

	bool skip_string(char32_t p_quote) {
		while (!at_end()) {
			const char32_t character = line[position];
			position += character == '\\' ? 2 : 1;
			if (character == p_quote) {
				return true;
			}
		}
		return false;
	}

	void skip_number() {
		const bool hexadecimal = starts_with('0', 'x') || starts_with('0', 'X');
		position++;
		while (true) {
			const char32_t character = at(position);
			const bool exponent_sign = !hexadecimal && (character == '+' || character == '-') && (at(position - 1) == 'e' || at(position - 1) == 'E');
			const bool fraction = character == '.' && is_digit(at(position + 1));
			if (!is_ascii_alphanumeric_char(character) && character != '_' && !exponent_sign && !fraction) {
				return;
			}
			position++;
		}
	}

	char32_t next_non_space(int p_from) const {
		while (is_whitespace(at(p_from))) {
			p_from++;
		}
		return at(p_from);
	}

	RNJavaScriptToken word_token(const String &p_word, int p_end) const {
		const bool is_member = at(position - 1) == '.' && at(position - 2) != '.';
		if (!is_member) {
			if (is_one_of(p_word, RN_JAVASCRIPT_CONTROL_FLOW)) {
				return RNJavaScriptToken::CONTROL_FLOW;
			}
			if (is_one_of(p_word, RN_JAVASCRIPT_KEYWORDS)) {
				return RNJavaScriptToken::KEYWORD;
			}
			if (is_one_of(p_word, RN_JAVASCRIPT_TYPES)) {
				return RNJavaScriptToken::TYPE;
			}
		}
		if (next_non_space(p_end) == '(') {
			return RNJavaScriptToken::FUNCTION;
		}
		return is_member ? RNJavaScriptToken::MEMBER : RNJavaScriptToken::TEXT;
	}

	void read_word() {
		int end = position;
		while (end < line.length() && is_identifier_continue(line[end])) {
			end++;
		}
		mark(word_token(line.substr(position, end - position), end));
		position = end;
	}

public:
	LineTokenizer(const String &p_line, LocalVector<RNJavaScriptSpan> &r_spans) :
			line(p_line), spans(r_spans) {}

	RNJavaScriptLineState tokenize(RNJavaScriptLineState p_start) {
		if (p_start == RNJavaScriptLineState::BLOCK_COMMENT) {
			mark(RNJavaScriptToken::COMMENT);
			if (!skip_block_comment()) {
				return RNJavaScriptLineState::BLOCK_COMMENT;
			}
		} else if (p_start == RNJavaScriptLineState::TEMPLATE_STRING) {
			mark(RNJavaScriptToken::STRING);
			if (!skip_string('`')) {
				return RNJavaScriptLineState::TEMPLATE_STRING;
			}
		}

		while (!at_end()) {
			const char32_t character = line[position];
			if (is_whitespace(character)) {
				position++;
			} else if (starts_with('/', '/')) {
				mark(RNJavaScriptToken::COMMENT);
				break;
			} else if (starts_with('/', '*')) {
				mark(RNJavaScriptToken::COMMENT);
				position += 2;
				if (!skip_block_comment()) {
					return RNJavaScriptLineState::BLOCK_COMMENT;
				}
			} else if (character == '"' || character == '\'' || character == '`') {
				mark(RNJavaScriptToken::STRING);
				position++;
				if (!skip_string(character) && character == '`') {
					return RNJavaScriptLineState::TEMPLATE_STRING;
				}
			} else if (is_digit(character) || (character == '.' && is_digit(at(position + 1)))) {
				mark(RNJavaScriptToken::NUMBER);
				skip_number();
			} else if (is_identifier_start(character)) {
				read_word();
			} else {
				mark(RNJavaScriptToken::SYMBOL);
				position++;
			}
		}
		return RNJavaScriptLineState::CODE;
	}
};

} // namespace

RNJavaScriptLineState rn_tokenize_javascript_line(const String &p_line, RNJavaScriptLineState p_start, LocalVector<RNJavaScriptSpan> &r_spans) {
	r_spans.clear();
	return LineTokenizer(p_line, r_spans).tokenize(p_start);
}

// Like Godot's CodeHighlighter, this trusts the states it cached for earlier
// lines: the script editor highlights again from the first line an edit changed.
RNJavaScriptLineState RNJavaScriptSyntaxHighlighter::_line_start_state(int p_line) const {
	int line = p_line;
	while (line > 0 && !line_end_states.has(line - 1)) {
		line--;
	}
	RNJavaScriptLineState state = line > 0 ? line_end_states[line - 1] : RNJavaScriptLineState::CODE;
	LocalVector<RNJavaScriptSpan> spans;
	for (; line < p_line; line++) {
		state = rn_tokenize_javascript_line(get_text_edit()->get_line_with_ime(line), state, spans);
		line_end_states[line] = state;
	}
	return state;
}

Dictionary RNJavaScriptSyntaxHighlighter::_highlight_line(int p_line) const {
	LocalVector<RNJavaScriptSpan> spans;
	line_end_states[p_line] = rn_tokenize_javascript_line(get_text_edit()->get_line_with_ime(p_line), _line_start_state(p_line), spans);
	Dictionary color_map;
	for (const RNJavaScriptSpan &span : spans) {
		Dictionary highlight;
		highlight["color"] = token_colors[int(span.token)];
		color_map[span.column] = highlight;
	}
	return color_map;
}

void RNJavaScriptSyntaxHighlighter::_update_cache() {
	const Ref<EditorSettings> settings = EditorInterface::get_singleton()->get_editor_settings();
	const auto set_color = [&](RNJavaScriptToken p_token, const String &p_setting) {
		token_colors[int(p_token)] = settings->get_setting("text_editor/theme/highlighting/" + p_setting);
	};
	token_colors[int(RNJavaScriptToken::TEXT)] = get_text_edit()->get_theme_color(SceneStringName(font_color));
	set_color(RNJavaScriptToken::SYMBOL, "symbol_color");
	set_color(RNJavaScriptToken::KEYWORD, "keyword_color");
	set_color(RNJavaScriptToken::CONTROL_FLOW, "control_flow_keyword_color");
	set_color(RNJavaScriptToken::TYPE, "base_type_color");
	set_color(RNJavaScriptToken::STRING, "string_color");
	set_color(RNJavaScriptToken::COMMENT, "comment_color");
	set_color(RNJavaScriptToken::NUMBER, "number_color");
	set_color(RNJavaScriptToken::FUNCTION, "function_color");
	set_color(RNJavaScriptToken::MEMBER, "member_variable_color");
}

// The engine's editor matches a highlighter to a text file by its extension,
// and the extension's editor to a script by its language's name.
PackedStringArray RNJavaScriptSyntaxHighlighter::_get_supported_languages() const {
	PackedStringArray languages = rn_javascript_extensions();
	languages.push_back("JavaScript");
	return languages;
}

Ref<EditorSyntaxHighlighter> RNJavaScriptSyntaxHighlighter::_create() const {
	Ref<RNJavaScriptSyntaxHighlighter> syntax_highlighter;
	syntax_highlighter.instantiate();
	return syntax_highlighter;
}

#endif // TOOLS_ENABLED
