#include <cxxabi.h>

// Emscripten's exceptions have destructors that return the object, which a WebAssembly call
// through another function type can't replace. Folly only passes one to the exceptions that
// make_exception_ptr_with makes, which nothing here uses, so theirs isn't destroyed.
namespace __cxxabiv1 {
static __cxa_exception *__cxa_init_primary_exception(void *p_object, std::type_info *p_type, void (*)(void *)) {
	return __cxa_init_primary_exception(p_object, p_type, static_cast<void *(*)(void *)>(nullptr));
}
} // namespace __cxxabiv1

#include "thirdparty/folly/folly/lang/Exception.cpp"
