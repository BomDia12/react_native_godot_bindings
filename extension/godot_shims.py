"""Writes the engine-path headers that let React Native's sources compile against godot-cpp.

Each shim includes rn_godot_names.h and the godot-cpp headers that replace an engine header,
then declares `using godot::<name>;` for every name those headers declare directly in
`namespace godot`, so code keeps naming Godot's types from the global namespace as the engine
build does. Using-declarations rather than a using-directive keep `::Vector` and `::Color`
naming Godot's, apart from React Native's own.

rn_godot_names.h declares the global enums and their values, `Math`, and the engine's enum
holders that godot-cpp keeps in their classes, and a const `String + "literal"`.
"""

import json
import os
import re

ENGINE_HEADER_PATTERN = re.compile(r'^\s*#\s*include\s+"((?:core|editor|main|modules|scene|servers)/[^"]+)"', re.MULTILINE)
GODOT_CPP_INCLUDE_PATTERN = re.compile(r"^\s*#\s*include\s+<(godot_cpp/[^>]+)>", re.MULTILINE)
COMMENT_OR_LITERAL_PATTERN = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', re.DOTALL)
IDENTIFIER_PATTERN = re.compile(r"[A-Za-z_]\w*")
DEFINE_PATTERN = re.compile(r"^\s*#\s*define\s+(\w+)", re.MULTILINE)
KEYWORDS = {"const", "constexpr", "static", "inline", "extern", "final", "unsigned", "signed", "volatile", "struct", "class", "union", "enum"}


def missing_engine_headers(files, engine_headers, include_dirs):
    """Engine headers that the files include but the table doesn't map, each with a file that includes it.

    An include that resolves next to the including file or in one of include_dirs is the module's own.
    """
    missing = {}
    for path in files:
        with open(path, encoding="utf-8") as file:
            for header in ENGINE_HEADER_PATTERN.findall(file.read()):
                local_dirs = [os.path.dirname(path)] + include_dirs
                if header not in engine_headers and not any(os.path.exists(os.path.join(directory, header)) for directory in local_dirs):
                    missing.setdefault(header, path)
    return missing


def derived_engine_headers(headers, godot_cpp_dir):
    """Maps each scene, server or editor header named after a class to that class's godot-cpp header, where godot-cpp has one.

    scene/3d/camera_3d.h, which declares Camera3D, maps to godot_cpp/classes/camera3d.hpp. Core headers aren't
    derived, since core classes such as Mutex share their names with different bound classes.
    """
    derived = {}
    for header in headers:
        if not header.startswith(("scene/", "servers/", "editor/")):
            continue
        name = re.sub(r"_(?=\d)", "", os.path.splitext(os.path.basename(header))[0])
        candidate = "godot_cpp/classes/%s.hpp" % name
        if any(os.path.isfile(os.path.join(godot_cpp_dir, root, candidate)) for root in ("include", os.path.join("gen", "include"))):
            derived[header] = [candidate]
    return derived


def _strip_preprocessor(text):
    """Drops directives, keeping only the first branch of each conditional so braces stay balanced."""
    lines = []
    skipping = []
    for line in re.sub(r"\\\n", " ", text).split("\n"):
        directive = re.match(r"\s*#\s*(\w+)", line)
        if not directive:
            if not any(skipping):
                lines.append(line)
            continue
        name = directive.group(1)
        if name in ("if", "ifdef", "ifndef"):
            skipping.append(False)
        elif name in ("elif", "else") and skipping:
            skipping[-1] = True
        elif name == "endif" and skipping:
            skipping.pop()
    return "\n".join(lines)


def _strip_template_prefix(statement):
    while statement.startswith("template"):
        depth = 0
        for index, character in enumerate(statement):
            if character == "<":
                depth += 1
            elif character == ">":
                depth -= 1
                if depth == 0:
                    statement = statement[index + 1 :].lstrip()
                    break
        else:
            return ""
    return statement


def _strip_leading_macros(statement, macros):
    """Drops macro uses, such as GODOT_GCC_WARNING_PUSH or _FORCE_INLINE_, that start a statement."""
    while True:
        match = re.match(r"\s*(\w+)\s*", statement)
        if not match or match.group(1) not in macros:
            return statement
        statement = statement[match.end() :]
        if statement.startswith("("):
            depth = 0
            for index, character in enumerate(statement):
                depth += {"(": 1, ")": -1}.get(character, 0)
                if depth == 0:
                    statement = statement[index + 1 :]
                    break


def _declared_name(statement, macros):
    """The name a namespace-scope declaration introduces, or None."""
    statement = re.sub(r"\[\[.*?\]\]\s*", "", " ".join(statement.split()))
    statement = _strip_template_prefix(_strip_leading_macros(statement, macros).strip())
    if not statement or statement.startswith(("using namespace", "namespace", "friend", "static_assert")):
        return None
    alias = re.match(r"using\s+(\w+)\s*=", statement)
    if alias:
        return alias.group(1)
    if statement.startswith("using "):
        return None
    if statement.startswith("typedef"):
        pointer = re.search(r"\(\s*\*\s*(\w+)\s*\)", statement)
        return pointer.group(1) if pointer else IDENTIFIER_PATTERN.findall(statement)[-1]
    if re.match(r"(?:class|struct|union)\b", statement):
        record = re.match(r"(?:class|struct|union)\s+(?:\w+\s+)*?(\w+)\s*(?:final\s*)?(?::(?!:).*)?$", statement)
        return record.group(1) if record else None
    enum = re.match(r"enum\s+(?:class\s+|struct\s+)?(\w+)", statement)
    if enum:
        return enum.group(1)
    head = re.split(r"[=({\[]", statement, maxsplit=1)[0]
    if "(" in statement and ("=" not in head or statement.index("(") < statement.index("=")):
        declaration = statement[: statement.index("(")].rstrip()
        function = re.search(r"(?<!::)(?<!~)\b(\w+)$", declaration)
        if not function or function.group(1) == "operator" or declaration.endswith("operator"):
            return None
        return_type = declaration[: function.start()].strip()
        return function.group(1) if return_type and not return_type.endswith("::") else None
    names = [name for name in IDENTIFIER_PATTERN.findall(head) if name not in KEYWORDS]
    if len(names) < 2 or re.search(r"::\s*\w+\s*$", head):
        return None
    return names[-1]


def _enumerators(body):
    return [match.group(1) for match in (re.match(r"\s*(\w+)", item) for item in body.split(",")) if match]


def namespace_names(text, macros):
    """Names declared directly in `namespace godot`: types, aliases, functions, variables and plain enumerators."""
    text = _strip_preprocessor(COMMENT_OR_LITERAL_PATTERN.sub(lambda match: " " if match.group(0)[0] == "/" else '""', text))
    names = []
    scopes = []
    statement = ""
    for character in text:
        in_godot = bool(scopes) and scopes[-1][0] == "godot"
        if character == "{":
            kind = "block"
            if re.fullmatch(r"\s*namespace\s+godot\s*", statement):
                kind = "godot"
            elif in_godot:
                name = _declared_name(statement, macros)
                if name:
                    names.append(name)
                if re.match(r"\s*enum\s+(?!class\b|struct\b)", statement):
                    kind = "enum"
            scopes.append([kind, ""])
            statement = ""
        elif character == "}":
            kind, body = scopes.pop() if scopes else ("block", "")
            if kind == "enum":
                names.extend(_enumerators(body + statement))
            statement = ""
            if scopes:
                scopes[-1][1] += "{}"
        elif character == ";":
            if in_godot:
                name = _declared_name(statement, macros)
                if name:
                    names.append(name)
            statement = ""
        else:
            statement += character
            if scopes and scopes[-1][0] == "enum":
                scopes[-1][1] += character
                statement = ""
    return names


def _godot_cpp_header_path(godot_cpp_dir, header):
    for root in ("include", os.path.join("gen", "include")):
        path = os.path.join(godot_cpp_dir, root, header)
        if os.path.isfile(path):
            return path
    raise FileNotFoundError("godot-cpp has no header %s" % header)


def _macro_names(godot_cpp_dir):
    macros = set()
    for root in ("include", os.path.join("gen", "include")):
        for directory, _, files in os.walk(os.path.join(godot_cpp_dir, root)):
            for name in files:
                with open(os.path.join(directory, name), encoding="utf-8") as file:
                    macros.update(DEFINE_PATTERN.findall(file.read()))
    return macros


class GodotCppHeaders:
    def __init__(self, godot_cpp_dir):
        self.godot_cpp_dir = godot_cpp_dir
        self._macros = _macro_names(godot_cpp_dir)
        self._includes = {}
        self._names = {}

    def _read(self, header):
        if header not in self._includes:
            with open(_godot_cpp_header_path(self.godot_cpp_dir, header), encoding="utf-8") as file:
                text = file.read()
            self._includes[header] = GODOT_CPP_INCLUDE_PATTERN.findall(text)
            self._names[header] = namespace_names(text, self._macros)

    def closure(self, headers):
        seen = []
        pending = list(headers)
        while pending:
            header = pending.pop()
            if header in seen:
                continue
            seen.append(header)
            self._read(header)
            pending.extend(self._includes[header])
        return seen

    def names(self, headers):
        result = set()
        for header in self.closure(headers):
            result.update(self._names[header])
        return sorted(result)


def write_if_changed(path, content):
    if os.path.isfile(path):
        with open(path, encoding="utf-8") as existing:
            if existing.read() == content:
                return
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as output:
        output.write(content)


NAMES_HEADER = "rn_godot_names.h"
NAMES_HEADER_INCLUDES = [
    "godot_cpp/variant/string.hpp",
    "godot_cpp/classes/global_constants.hpp",
    "godot_cpp/core/math.hpp",
    "godot_cpp/classes/accessibility_server.hpp",
    "godot_cpp/classes/display_server.hpp",
]


# godot-cpp's String::operator+(const char *) isn't const, so a const String plus a
# literal is ambiguous between the String and StringName overloads. The engine's is const.
CONST_STRING_CONCATENATION = """
namespace godot {
inline String operator+(const String &p_string, const char *p_suffix) {
	return p_string + String(p_suffix);
}
} // namespace godot
"""


def _global_enum_names(api_file):
    with open(api_file, encoding="utf-8") as file:
        api = json.load(file)
    enums = [enum for enum in api["global_enums"] if "." not in enum["name"]]
    return [enum["name"] for enum in enums] + [value["name"] for enum in enums for value in enum["values"]]


def _using_declarations(names):
    return "".join("using godot::%s;\n" % name for name in names)


def names_header(api_file):
    includes = "".join("#include <%s>\n" % header for header in NAMES_HEADER_INCLUDES)
    return (
        "#pragma once\n\n"
        + includes
        + "\n"
        + _using_declarations(_global_enum_names(api_file))
        + "\nnamespace Math = godot::Math;\n\n"
        + "using AccessibilityServerEnums = godot::AccessibilityServer;\n"
        + "using DisplayServerEnums = godot::DisplayServer;\n"
        + CONST_STRING_CONCATENATION
    )


def shim(godot_cpp_headers, headers):
    """A shim includes its godot-cpp headers and the shims of the engine headers its entry names."""
    engine_includes = [header for header in headers if not header.startswith("godot_cpp/")]
    godot_cpp_includes = [header for header in headers if header.startswith("godot_cpp/")]
    includes = "".join('#include "%s"\n' % header for header in engine_includes)
    includes += "".join("#include <%s>\n" % header for header in godot_cpp_includes)
    return '#pragma once\n\n#include "%s"\n\n%s\n%s' % (NAMES_HEADER, includes, _using_declarations(godot_cpp_headers.names(godot_cpp_includes)))


def _write_entries(output_dir, engine_headers, known_headers, godot_cpp_dir):
    for engine_header, headers in sorted(engine_headers.items()):
        for header in headers:
            if not header.startswith("godot_cpp/") and header not in known_headers:
                raise ValueError("%s names %s, which has no entry of its own" % (engine_header, header))
    godot_cpp_headers = GodotCppHeaders(godot_cpp_dir)
    for engine_header, headers in sorted(engine_headers.items()):
        write_if_changed(os.path.join(output_dir, engine_header), shim(godot_cpp_headers, headers))


def write_shims(output_dir, engine_headers, godot_cpp_dir, api_file):
    write_if_changed(os.path.join(output_dir, NAMES_HEADER), names_header(api_file))
    _write_entries(output_dir, engine_headers, engine_headers, godot_cpp_dir)


def write_library_shims(output_dir, library_headers, engine_headers, godot_cpp_dir):
    """Writes a native library's own entries, which may name React Native's."""
    _write_entries(output_dir, library_headers, {**engine_headers, **library_headers}, godot_cpp_dir)
