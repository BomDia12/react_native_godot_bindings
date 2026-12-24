#pragma once

#ifdef TOOLS_ENABLED

#include "core/variant/variant.h"

// The React project's JavaScript and TypeScript, as Godot's script editor colors it.
inline PackedStringArray rn_javascript_extensions() {
	return { "js", "jsx", "ts", "tsx", "mjs", "cjs" };
}

inline const char *const RN_JAVASCRIPT_CONTROL_FLOW[] = { "break", "case", "catch", "continue", "default", "do", "else", "finally", "for", "if", "return", "switch", "throw", "try", "while", "yield", "await" };
inline const char *const RN_JAVASCRIPT_KEYWORDS[] = { "as", "async", "class", "const", "debugger", "delete", "enum", "export", "extends", "false", "from", "function", "implements", "import", "in", "instanceof", "interface", "let", "new", "null", "of", "readonly", "satisfies", "static", "super", "this", "true", "type", "typeof", "undefined", "var", "void", "keyof", "declare", "namespace", "private", "protected", "public" };
inline const char *const RN_JAVASCRIPT_TYPES[] = { "any", "bigint", "boolean", "never", "number", "object", "string", "symbol", "unknown", "Array", "Map", "Promise", "Record", "Set", "React" };

#endif // TOOLS_ENABLED
