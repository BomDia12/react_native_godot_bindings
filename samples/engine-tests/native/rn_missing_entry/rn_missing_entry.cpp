#include "react_native_abi.h"

extern "C" RN_LIBRARY_EXPORT const char *rn_library_abi() {
	return RN_ABI_TAG;
}

extern "C" RN_LIBRARY_EXPORT void rn_library_initialize(int p_level) {
}
