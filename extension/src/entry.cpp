#include "register_types.h"
#include "rn_native_libraries.h"

#ifdef _WIN32
#include <windows.h>

#include <string>
#endif

static void initialize(ModuleInitializationLevel p_level) {
	initialize_react_native_bindings_module(p_level);
	RNNativeLibraries::initialize(p_level);
}

static void uninitialize(ModuleInitializationLevel p_level) {
	RNNativeLibraries::uninitialize(p_level);
	uninitialize_react_native_bindings_module(p_level);
}

#ifdef _WIN32
// The editor loads a copy named ~<file>, but native libraries import React Native by the
// file's own name, which would load a second one. The copy therefore only starts the original.
static bool is_editor_copy(std::wstring &r_original) {
	HMODULE library;
	GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&is_editor_copy), &library);
	std::wstring path(32768, L'\0');
	path.resize(GetModuleFileNameW(library, path.data(), path.size()));
	const size_t file = path.find_last_of(L'\\') + 1;
	if (path[file] != L'~') {
		return false;
	}
	r_original = path.erase(file, 1);
	return true;
}

static GDExtensionBool start_original(const std::wstring &p_original, GDExtensionInterfaceGetProcAddress p_get_proc_address, GDExtensionClassLibraryPtr p_library, GDExtensionInitialization *r_initialization) {
	HMODULE library = LoadLibraryExW(p_original.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
	const auto start = library ? reinterpret_cast<GDExtensionInitializationFunction>(GetProcAddress(library, "react_native_library_init")) : nullptr;
	return start && start(p_get_proc_address, p_library, r_initialization);
}
#endif

extern "C" GDExtensionBool GDE_EXPORT react_native_library_init(GDExtensionInterfaceGetProcAddress p_get_proc_address, GDExtensionClassLibraryPtr p_library, GDExtensionInitialization *r_initialization) {
#ifdef _WIN32
	std::wstring original;
	if (is_editor_copy(original)) {
		return start_original(original, p_get_proc_address, p_library, r_initialization);
	}
	// Godot unloads the library before it clears its StringNames, which the library's
	// statics still use, so the library stays loaded until the process exits.
	HMODULE library;
	GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&react_native_library_init), &library);
#endif
	GDExtensionBinding::InitObject init(p_get_proc_address, p_library, r_initialization);
	init.register_initializer(initialize);
	init.register_terminator(uninitialize);
	init.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_CORE);
	return init.init();
}
