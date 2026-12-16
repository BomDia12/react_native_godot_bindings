#pragma once

#ifdef TOOLS_ENABLED

#include "core/string/ustring.h"
#include "core/templates/hash_set.h"
#include "core/variant/variant.h"

#ifdef RN_GDEXTENSION
using RNExportFeatures = PackedStringArray;
using RNExportFlags = uint32_t;
#else
using RNExportFeatures = HashSet<String>;
using RNExportFlags = int;
#endif

// The extension's editor opens the React project's sources as scripts of a
// JavaScript language, and the engine's editor as text files.
void rn_register_javascript_language();
void rn_unregister_javascript_language();
// Lists the language disabled in the dialogs that create scripts, such as Attach Script.
void rn_disable_javascript_language();

// Opens a res:// file in the script editor, at a line and column counted from 1.
bool rn_edit_text_file(const String &p_path, int p_line, int p_column);

// Whether an importer imports p_file.
bool rn_is_importable(const String &p_file);

// Scans the project for changed sources and resources.
void rn_scan_file_system_changes();

// Has the editor's file system read the given files again.
void rn_update_files(const PackedStringArray &p_files);

// Whether the editor runs from the command line, as EditorNode::is_cmdline_mode():
// exporting, or started with no window to draw in. Construct it as the editor
// starts, when EditorNode reads whether its window can draw.
class RNCommandLineEditor {
#ifdef RN_GDEXTENSION
	bool started_without_window = false;
#endif

public:
	RNCommandLineEditor();
	bool is_active() const;
};

// Waits for the editor's documentation thread.
void rn_wait_for_editor_documentation();

// Shows the project settings, React Native's among them.
void rn_open_project_settings();

#endif // TOOLS_ENABLED
