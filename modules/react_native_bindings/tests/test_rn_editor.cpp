#ifdef TOOLS_ENABLED

#include "../editor/rn_export_plugin.h"
#include "../editor/rn_javascript_highlighter.h"
#include "../editor/rn_source_map.h"
#include "../editor/rn_typescript_watcher.h"
#include "support/rn_upstream_test_macros.h"

#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/os/os.h"
#include "editor/settings/editor_settings.h"
#include "scene/gui/code_edit.h"

namespace TestRNEditor {

using Token = RNJavaScriptToken;
using LineState = RNJavaScriptLineState;

LocalVector<RNJavaScriptSpan> tokenize(const String &p_line, LineState p_start, LineState p_end) {
	LocalVector<RNJavaScriptSpan> spans;
	CHECK(rn_tokenize_javascript_line(p_line, p_start, spans) == p_end);
	return spans;
}

void check_spans(const LocalVector<RNJavaScriptSpan> &p_spans, std::initializer_list<RNJavaScriptSpan> p_expected) {
	REQUIRE(p_spans.size() == p_expected.size());
	int i = 0;
	for (const RNJavaScriptSpan &expected : p_expected) {
		CHECK(p_spans[i].column == expected.column);
		CHECK(p_spans[i].token == expected.token);
		i++;
	}
}

TEST_CASE("[ReactNativeBindings][Editor] the JavaScript highlighter tells each token kind apart") {
	const String line = "if (x) return new Map(a.b, f(), 'q', 1.5e-3); // done";
	check_spans(tokenize(line, LineState::CODE, LineState::CODE),
			{
					{ 0, Token::CONTROL_FLOW },
					{ 3, Token::SYMBOL },
					{ 4, Token::TEXT },
					{ 5, Token::SYMBOL },
					{ 7, Token::CONTROL_FLOW },
					{ 14, Token::KEYWORD },
					{ 18, Token::TYPE },
					{ 21, Token::SYMBOL },
					{ 22, Token::TEXT },
					{ 23, Token::SYMBOL },
					{ 24, Token::MEMBER },
					{ 25, Token::SYMBOL },
					{ 27, Token::FUNCTION },
					{ 28, Token::SYMBOL },
					{ 32, Token::STRING },
					{ 35, Token::SYMBOL },
					{ 37, Token::NUMBER },
					{ 43, Token::SYMBOL },
					{ 46, Token::COMMENT },
			});
}

TEST_CASE("[ReactNativeBindings][Editor] the JavaScript highlighter colors member calls and spreads apart from keywords") {
	check_spans(tokenize("props.default.delete()", LineState::CODE, LineState::CODE),
			{
					{ 0, Token::TEXT },
					{ 5, Token::SYMBOL },
					{ 6, Token::MEMBER },
					{ 13, Token::SYMBOL },
					{ 14, Token::FUNCTION },
					{ 20, Token::SYMBOL },
			});
	check_spans(tokenize("{...rest}", LineState::CODE, LineState::CODE),
			{
					{ 0, Token::SYMBOL },
					{ 4, Token::TEXT },
					{ 8, Token::SYMBOL },
			});
}

TEST_CASE("[ReactNativeBindings][Editor] the JavaScript highlighter carries block comments across lines") {
	check_spans(tokenize("x /* starts", LineState::CODE, LineState::BLOCK_COMMENT), { { 0, Token::TEXT }, { 2, Token::COMMENT } });
	check_spans(tokenize("still 'inside'", LineState::BLOCK_COMMENT, LineState::BLOCK_COMMENT), { { 0, Token::COMMENT } });
	check_spans(tokenize("ends */ y", LineState::BLOCK_COMMENT, LineState::CODE), { { 0, Token::COMMENT }, { 8, Token::TEXT } });
}

TEST_CASE("[ReactNativeBindings][Editor] the JavaScript highlighter carries template strings across lines") {
	check_spans(tokenize("const s = `one", LineState::CODE, LineState::TEMPLATE_STRING),
			{
					{ 0, Token::KEYWORD },
					{ 6, Token::TEXT },
					{ 8, Token::SYMBOL },
					{ 10, Token::STRING },
			});
	check_spans(tokenize("two // \\`", LineState::TEMPLATE_STRING, LineState::TEMPLATE_STRING), { { 0, Token::STRING } });
	check_spans(tokenize("three\\``;", LineState::TEMPLATE_STRING, LineState::CODE), { { 0, Token::STRING }, { 8, Token::SYMBOL } });
	check_spans(tokenize("'unclosed", LineState::CODE, LineState::CODE), { { 0, Token::STRING } });
}

TEST_CASE("[ReactNativeBindings][Editor] source maps resolve bundle positions to sources and names") {
	RNSourceMap map;
	REQUIRE(map.parse(R"({"version":3,"sources":["App.tsx","util.ts"],"names":["render","add"],"mappings":"AAAAA;AACA,UCEEC"})"));
	RNSourcePosition position;
	REQUIRE(map.lookup(1, 1, position));
	CHECK(position.source == "App.tsx");
	CHECK(position.line == 1);
	CHECK(position.column == 1);
	CHECK(position.name == "render");
	REQUIRE(map.lookup(2, 5, position));
	CHECK(position.source == "App.tsx");
	CHECK(position.line == 2);
	CHECK(position.name.is_empty());
	REQUIRE(map.lookup(2, 20, position));
	CHECK(position.source == "util.ts");
	CHECK(position.line == 4);
	CHECK(position.column == 3);
	CHECK(position.name == "add");
	CHECK_FALSE(map.lookup(9, 1, position));
}

// hermesc -emit-binary -O -output-source-map wrote this map for a script whose
// functions start on lines 1, 5 and 9 and return or throw on lines 2, 6 and 10.
// Bytecode frames give their offset as a 0-based column of line 1.
TEST_CASE("[ReactNativeBindings][Editor] bytecode offsets resolve through hermesc's source map") {
	RNSourceMap map;
	REQUIRE(map.parse(R"({"version":3,"sources":["three.js"],"mappings":"AAAA,AAAA,KAAA,KAAA,SAAA,KAAA,MAAA,KAAA,MAAA,KAAA,MAYA,QAAK,KAAG,EAZR,GAAA,GACS,IAAP,EAGF,EACS,OADT,GACc,QAAL,IAAP,EAGF,EACY,MAAiB,OAD7B,GACmC,SAAjB,IAAD,OAAA,IAAA,IAAf;","x_hermes_function_offsets":{"0":[0,67,79,105]}})"));
	RNSourcePosition position;
	for (const Vector2i &offset_line : { Vector2i(73, 2), Vector2i(81, 6), Vector2i(113, 10) }) {
		REQUIRE(map.lookup(1, offset_line.x + 1, position));
		CHECK(position.source == "three.js");
		CHECK(position.line == offset_line.y);
	}
}

TEST_CASE("[ReactNativeBindings][Editor] bytecode files are told apart from JavaScript by their magic number") {
	const String bytecode = OS::get_singleton()->get_cache_path().path_join("rn_test_bundle.hbc");
	const String javascript = OS::get_singleton()->get_cache_path().path_join("rn_test_bundle.js");
	Ref<FileAccess> file = FileAccess::open(bytecode, FileAccess::WRITE);
	const uint8_t magic[] = { 0xc6, 0x1f, 0xbc, 0x03, 0xc1, 0x03, 0x19, 0x1f, 0x60, 0x00 };
	file->store_buffer(magic, sizeof(magic));
	file.unref();
	FileAccess::open(javascript, FileAccess::WRITE)->store_string("__d(function(){});");
	CHECK(rn_is_hermes_bytecode(bytecode));
	CHECK_FALSE(rn_is_hermes_bytecode(javascript));
	CHECK_FALSE(rn_is_hermes_bytecode(bytecode + ".missing"));
	DirAccess::remove_absolute(bytecode);
	DirAccess::remove_absolute(javascript);
}

TEST_CASE("[ReactNativeBindings][Editor] indexed source maps look positions up in their sections") {
	RNSourceMap map;
	REQUIRE(map.parse(R"({"version":3,"sections":[
		{"offset":{"line":0,"column":0},"map":{"version":3,"sources":["a.js"],"names":[],"mappings":"AAAA"}},
		{"offset":{"line":10,"column":4},"map":{"version":3,"sources":["b.js"],"names":[],"mappings":"AAEA"}}]})"));
	RNSourcePosition position;
	REQUIRE(map.lookup(1, 1, position));
	CHECK(position.source == "a.js");
	REQUIRE(map.lookup(11, 5, position));
	CHECK(position.source == "b.js");
	CHECK(position.line == 3);
}

TEST_CASE("[ReactNativeBindings][Editor] TypeScript diagnostics parse into problems") {
	RNProblem problem;
	REQUIRE(rn_parse_typescript_problem("components/App.tsx(3,7): error TS2322: Type 'string' is not assignable to type 'number'.", problem));
	CHECK(problem.file == "components/App.tsx");
	CHECK(problem.line == 3);
	CHECK(problem.column == 7);
	CHECK(problem.message == "error TS2322: Type 'string' is not assignable to type 'number'.");
	CHECK_FALSE(rn_parse_typescript_problem("10:12:01 AM - Starting compilation in watch mode...", problem));
	CHECK(rn_is_typescript_summary("10:12:02 AM - Found 1 error. Watching for file changes."));
	CHECK_FALSE(rn_is_typescript_summary("10:12:01 AM - Starting compilation in watch mode..."));
}

TEST_CASE("[ReactNativeBindings][Editor] exports leave out build listings and JavaScript project configuration") {
	const String root = "res://react_native/";
	const String output = "res://react_native/dist";
	CHECK(RNExportPlugin::is_tooling_file("res://react_native/dist/index.bundle.js.map", root, output));
	CHECK(RNExportPlugin::is_tooling_file("res://react_native/dist/index.bundle.js.dependencies.json", root, output));
	CHECK(RNExportPlugin::is_tooling_file("res://react_native/dist/index.bundle.js.assets-manifest.json", root, output));
	CHECK(RNExportPlugin::is_tooling_file("res://react_native/package.json", root, output));
	CHECK(RNExportPlugin::is_tooling_file("res://package-lock.json", "res://", "res://dist"));
	CHECK_FALSE(RNExportPlugin::is_tooling_file("res://react_native/dist/assets/abc/1.png", root, output));
	CHECK_FALSE(RNExportPlugin::is_tooling_file("res://react_native/contracts/Bar.tres", root, output));
	CHECK_FALSE(RNExportPlugin::is_tooling_file("res://data/package.json", root, output));
}

TEST_CASE("[ReactNativeBindings][Editor] exports keep the JavaScript sources the non-resource filter names") {
	CHECK(RNExportPlugin::is_unlisted_source("res://react_native/App.tsx", ""));
	CHECK(RNExportPlugin::is_unlisted_source("res://react_native/dist/shop.segment.js", "*.json, *.txt"));
	CHECK_FALSE(RNExportPlugin::is_unlisted_source("res://react_native/dist/shop.segment.js", "*.txt, *.segment.js"));
	CHECK_FALSE(RNExportPlugin::is_unlisted_source("res://react_native/dist/shop.segment.js", "react_native/dist/shop.segment.js"));
	CHECK_FALSE(RNExportPlugin::is_unlisted_source("res://data/notes.txt", ""));
}

TEST_CASE("[ReactNativeBindings][Editor] the JavaScript highlighter colors a line from the lines above it") {
	CodeEdit *code_edit = memnew(CodeEdit);
	code_edit->set_text("/* a\nb\n*/ if");
	Ref<RNJavaScriptSyntaxHighlighter> highlighter;
	highlighter.instantiate();
	code_edit->set_syntax_highlighter(highlighter);
	const Color comment = EDITOR_GET("text_editor/theme/highlighting/comment_color");
	const Color symbol = EDITOR_GET("text_editor/theme/highlighting/symbol_color");
	const Color control_flow = EDITOR_GET("text_editor/theme/highlighting/control_flow_keyword_color");
	const auto color_at = [&](int p_line, int p_column) {
		return Color(Dictionary(highlighter->get_line_syntax_highlighting(p_line)[p_column])["color"]);
	};

	CHECK(color_at(2, 0) == comment);
	CHECK(color_at(2, 3) == control_flow);

	code_edit->set_line(0, "a");
	for (int line = 0; line < 2; line++) {
		highlighter->get_line_syntax_highlighting(line);
	}
	CHECK(color_at(2, 0) == symbol);

	code_edit->set_line(0, "/* a");
	highlighter->clear_highlighting_cache();
	CHECK(color_at(2, 0) == comment);

	memdelete(code_edit);
}

} // namespace TestRNEditor

#endif // TOOLS_ENABLED

void rn_force_link_editor_tests() {}
