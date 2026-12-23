#pragma once

#include "react_native_abi.h"

#include "modules/register_module_types.h"

#include <vector>

// Native libraries that the extension loads itself, from the names in the
// react_native/native_libraries project setting. Each level reaches them after
// React Native, so their classes can derive from React Native's.
class RNNativeLibraries {
	struct Library {
		void *handle;
		const RNClassFlag *class_flags;
		void (*initialize)(ModuleInitializationLevel p_level);
		void (*uninitialize)(ModuleInitializationLevel p_level);
	};

	static void *own_library;
	static std::vector<Library> libraries;

	static void open();
	static void share_class_flags(size_t p_library);

public:
	static void initialize(ModuleInitializationLevel p_level);
	static void uninitialize(ModuleInitializationLevel p_level);
};
