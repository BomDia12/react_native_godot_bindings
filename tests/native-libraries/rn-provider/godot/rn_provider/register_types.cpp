#include "register_types.h"

#include "rn_provider_node.h"

#include "core/object/class_db.h"
#include "core/string/print_string.h"

void initialize_rn_provider_module(ModuleInitializationLevel p_level) {
	print_line(vformat("rn_provider initialized at level %d", static_cast<int>(p_level)));
	if (p_level == MODULE_INITIALIZATION_LEVEL_SCENE) {
		ClassDB::register_class<RNProviderNode>();
	}
}

void uninitialize_rn_provider_module(ModuleInitializationLevel p_level) {
	print_line(vformat("rn_provider uninitialized at level %d", static_cast<int>(p_level)));
}
