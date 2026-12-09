#include "rn_javascript_highlighter.h"

#if defined(TOOLS_ENABLED) && !defined(RN_GDEXTENSION)

#include "editor/settings/editor_settings.h"

void RNJavaScriptSyntaxHighlighter::_update_cache() {
	highlighter->set_text_edit(text_edit);
	highlighter->clear_keyword_colors();
	highlighter->clear_member_keyword_colors();
	highlighter->clear_color_regions();

	highlighter->set_symbol_color(EDITOR_GET("text_editor/theme/highlighting/symbol_color"));
	highlighter->set_number_color(EDITOR_GET("text_editor/theme/highlighting/number_color"));
	highlighter->set_function_color(EDITOR_GET("text_editor/theme/highlighting/function_color"));
	highlighter->set_member_variable_color(EDITOR_GET("text_editor/theme/highlighting/member_variable_color"));

	for (const char *keyword : RN_JAVASCRIPT_CONTROL_FLOW) {
		highlighter->add_keyword_color(keyword, EDITOR_GET("text_editor/theme/highlighting/control_flow_keyword_color"));
	}
	for (const char *keyword : RN_JAVASCRIPT_KEYWORDS) {
		highlighter->add_keyword_color(keyword, EDITOR_GET("text_editor/theme/highlighting/keyword_color"));
	}
	for (const char *type : RN_JAVASCRIPT_TYPES) {
		highlighter->add_keyword_color(type, EDITOR_GET("text_editor/theme/highlighting/base_type_color"));
	}

	const Color string_color = EDITOR_GET("text_editor/theme/highlighting/string_color");
	highlighter->add_color_region("\"", "\"", string_color);
	highlighter->add_color_region("'", "'", string_color);
	highlighter->add_color_region("`", "`", string_color);
	const Color comment_color = EDITOR_GET("text_editor/theme/highlighting/comment_color");
	highlighter->add_color_region("//", "", comment_color, true);
	highlighter->add_color_region("/*", "*/", comment_color);
}

Ref<EditorSyntaxHighlighter> RNJavaScriptSyntaxHighlighter::_create() const {
	Ref<RNJavaScriptSyntaxHighlighter> syntax_highlighter;
	syntax_highlighter.instantiate();
	return syntax_highlighter;
}

#endif
