// Godot opens GDExtensions with RTLD_DEEPBIND, which AddressSanitizer refuses:
// a library bound that way would reach libc's allocator before the sanitizer's.
// Preloaded ahead of the sanitizer runtime, this dlopen drops the flag and opens
// the library through the next dlopen, the sanitizer's.
#define _GNU_SOURCE
#include <dlfcn.h>

typedef void *(*DlopenFunction)(const char *, int);

void *dlopen(const char *p_path, int p_flags) {
	static DlopenFunction next_dlopen;
	if (!next_dlopen) {
		next_dlopen = (DlopenFunction)dlsym(RTLD_NEXT, "dlopen");
	}
	return next_dlopen(p_path, p_flags & ~RTLD_DEEPBIND);
}
