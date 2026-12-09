#include "register_types.h"

#include "host/rn_native_libraries.h"

static void initialize(ModuleInitializationLevel p_level) {
	initialize_react_native_bindings_module(p_level);
	RNNativeLibraries::initialize(p_level);
}

static void uninitialize(ModuleInitializationLevel p_level) {
	RNNativeLibraries::uninitialize(p_level);
	uninitialize_react_native_bindings_module(p_level);
}

extern "C" GDExtensionBool GDE_EXPORT react_native_library_init(GDExtensionInterfaceGetProcAddress p_get_proc_address, GDExtensionClassLibraryPtr p_library, GDExtensionInitialization *r_initialization) {
	GDExtensionBinding::InitObject init(p_get_proc_address, p_library, r_initialization);
	init.register_initializer(initialize);
	init.register_terminator(uninitialize);
	init.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_CORE);
	return init.init();
}
