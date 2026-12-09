#pragma once

#include "modules/register_module_types.h"

#include <vector>

// Native libraries that the extension loads itself, from the names in the
// react_native/native_libraries project setting. They start at SCENE level,
// after React Native's classes, so their classes can derive from them.
class RNNativeLibraries {
	struct Library {
		void (*initialize)(ModuleInitializationLevel p_level);
		void (*uninitialize)(ModuleInitializationLevel p_level);
	};

	static std::vector<Library> libraries;

	static void open();

public:
	static void initialize(ModuleInitializationLevel p_level);
	static void uninitialize(ModuleInitializationLevel p_level);
};
