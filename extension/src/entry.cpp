#include "register_types.h"

extern "C" GDExtensionBool GDE_EXPORT react_native_library_init(GDExtensionInterfaceGetProcAddress p_get_proc_address, GDExtensionClassLibraryPtr p_library, GDExtensionInitialization *r_initialization) {
	GDExtensionBinding::InitObject init(p_get_proc_address, p_library, r_initialization);
	init.register_initializer(initialize_react_native_bindings_module);
	init.register_terminator(uninitialize_react_native_bindings_module);
	init.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_CORE);
	return init.init();
}
