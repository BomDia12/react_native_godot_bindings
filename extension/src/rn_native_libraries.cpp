#include "rn_native_libraries.h"

#include "react_native_abi.h"

#include "core/config/project_settings.h"
#include "core/error/error_macros.h"

#include <dlfcn.h>

#include <algorithm>
#include <cstring>

std::vector<RNNativeLibraries::Library> RNNativeLibraries::libraries;

static const char *NATIVE_LIBRARIES_SETTING = "react_native/native_libraries";

static String own_library_path() {
	Dl_info info;
	dladdr(reinterpret_cast<void *>(&own_library_path), &info);
	return String::utf8(info.dli_fname);
}

template <typename T>
static T find_symbol(void *p_handle, const char *p_name) {
	return reinterpret_cast<T>(dlsym(p_handle, p_name));
}

static String abi_id(const char *p_tag) {
	return String::utf8(p_tag).trim_prefix(RN_ABI_TAG_PREFIX);
}

void RNNativeLibraries::open() {
	const PackedStringArray names = ProjectSettings::get_singleton()->get_setting(NATIVE_LIBRARIES_SETTING, PackedStringArray());
	if (names.is_empty()) {
		return;
	}
	const String own_path = own_library_path();
	// A library defines its own copy of godot-cpp's inline statics, such as the
	// construction info memnew leaves for Wrapped's constructor, and binds to it
	// first. GCC marks them unique, which merges them across libraries, but clang
	// doesn't. Opened globally, React Native's copies come first for the libraries.
	if (!dlopen(own_path.utf8().get_data(), RTLD_NOW | RTLD_NOLOAD | RTLD_GLOBAL)) {
		ERR_PRINT(vformat("React Native couldn't make its symbols global for its native libraries, so it loads none of them: %s", String::utf8(dlerror())));
		return;
	}
	// A library is named like React Native's own binary, whose platform, target and
	// architecture it was built for.
	const String suffix = own_path.get_file().trim_prefix("libreact_native");
	for (const String &name : names) {
		const String file = "lib" + name + suffix;
#ifdef __ANDROID__
		const String path = file;
#else
		const String path = own_path.get_base_dir().path_join(file);
#endif
		// Never closed: godot-cpp frees the method binds of a library's classes in
		// ClassDB::deinitialize, after the terminators run.
		void *handle = dlopen(path.utf8().get_data(), RTLD_NOW);
		if (!handle) {
			ERR_PRINT(vformat("React Native couldn't load the native library %s: %s", name, String::utf8(dlerror())));
			continue;
		}
		const auto abi = find_symbol<const char *(*)()>(handle, "rn_library_abi");
		const Library library = {
			find_symbol<void (*)(ModuleInitializationLevel)>(handle, "rn_library_initialize"),
			find_symbol<void (*)(ModuleInitializationLevel)>(handle, "rn_library_uninitialize"),
		};
		if (!abi || !library.initialize || !library.uninitialize) {
			ERR_PRINT(vformat("React Native skipped the native library %s: it has no React Native library entry points. Build it with ReactNativeLibrary.", name));
			continue;
		}
		if (std::strcmp(abi(), RN_ABI_TAG) != 0) {
			ERR_PRINT(vformat("React Native skipped the native library %s: it was built for React Native ABI %s, but this build's ABI is %s. Rebuild it against this release's SDK.", name, abi_id(abi()), RN_ABI_ID));
			continue;
		}
		libraries.push_back(library);
	}
}

void RNNativeLibraries::initialize(ModuleInitializationLevel p_level) {
	if (p_level == MODULE_INITIALIZATION_LEVEL_CORE) {
		open();
	}
	for (const Library &library : libraries) {
		library.initialize(p_level);
	}
}

void RNNativeLibraries::uninitialize(ModuleInitializationLevel p_level) {
	std::for_each(libraries.rbegin(), libraries.rend(), [p_level](const Library &p_library) {
		p_library.uninitialize(p_level);
	});
	if (p_level == MODULE_INITIALIZATION_LEVEL_CORE) {
		libraries.clear();
	}
}
