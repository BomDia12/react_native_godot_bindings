// Preloaded ahead of the sanitizer runtime when the official Godot editor runs
// an AddressSanitizer build of the extension.
#define _GNU_SOURCE
#include <dlfcn.h>

typedef void *(*DlopenFunction)(const char *, int);

// Godot opens GDExtensions with RTLD_DEEPBIND, which AddressSanitizer refuses:
// a library bound that way would reach libc's allocator before the sanitizer's.
void *dlopen(const char *p_path, int p_flags) {
	static DlopenFunction next_dlopen;
	if (!next_dlopen) {
		next_dlopen = (DlopenFunction)dlsym(RTLD_NEXT, "dlopen");
	}
	return next_dlopen(p_path, p_flags & ~RTLD_DEEPBIND);
}

// The leak check runs after Godot closes its extensions, and can't name the
// functions of a library that is no longer loaded.
int dlclose(void *p_library) {
	return 0;
}
