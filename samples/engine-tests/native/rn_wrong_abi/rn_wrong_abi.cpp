#include "core/error/error_macros.h"

#include "modules/register_module_types.h"

void initialize_rn_wrong_abi_module(ModuleInitializationLevel p_level) {
	ERR_PRINT("rn_wrong_abi was initialized, though its ABI id isn't React Native's.");
}

void uninitialize_rn_wrong_abi_module(ModuleInitializationLevel p_level) {
}
