#include "rn_native_libraries.h"

#include "react_native_abi.h"

#include "core/config/project_settings.h"
#include "core/error/error_macros.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#include <algorithm>
#include <cstring>

void *RNNativeLibraries::own_library = nullptr;
std::vector<RNNativeLibraries::Library> RNNativeLibraries::libraries;

static const char *NATIVE_LIBRARIES_SETTING = "react_native/native_libraries";

#ifdef _WIN32
static String own_library_path() {
	HMODULE library;
	GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&own_library_path), &library);
	std::vector<wchar_t> path(32768);
	GetModuleFileNameW(library, path.data(), path.size());
	return String(path.data()).replace("\\", "/");
}

static void *open_library(const String &p_path) {
	return LoadLibraryExW(reinterpret_cast<LPCWSTR>(p_path.replace("/", "\\").utf16().get_data()), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
}

static void *open_own_library(const String &p_path) {
	return open_library(p_path);
}

template <typename T>
static T find_symbol(void *p_library, const char *p_name) {
	return reinterpret_cast<T>(GetProcAddress(static_cast<HMODULE>(p_library), p_name));
}

static String loader_error() {
	wchar_t message[512] = {};
	FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, GetLastError(), 0, message, std::size(message), nullptr);
	return String(message).strip_edges();
}
#else
static String own_library_path() {
	Dl_info info;
	dladdr(reinterpret_cast<void *>(&own_library_path), &info);
	return String::utf8(info.dli_fname);
}

static void *open_library(const String &p_path) {
	return dlopen(p_path.utf8().get_data(), RTLD_NOW);
}

// A library defines its own copy of godot-cpp's inline statics, such as the
// construction info memnew leaves for Wrapped's constructor, and binds to it
// first. GCC marks them unique, which merges them across libraries, but clang
// doesn't. Opened globally, React Native's copies come first for the libraries.
static void *open_own_library(const String &p_path) {
	return dlopen(p_path.utf8().get_data(), RTLD_NOW | RTLD_NOLOAD | RTLD_GLOBAL);
}

template <typename T>
static T find_symbol(void *p_library, const char *p_name) {
	return reinterpret_cast<T>(dlsym(p_library, p_name));
}

static String loader_error() {
	return String::utf8(dlerror());
}
#endif

#if defined(_WIN32) || defined(__ANDROID__)
// Windows has no global symbol scope, and Android's loader ignores RTLD_GLOBAL for a
// library that is already open, so each library redirects its copy of godot-cpp's
// construction info, which memnew leaves for Wrapped's constructor, here.
// An explicit instantiation may name the private function that holds it.
void *construct_info();
template <auto p_function>
struct ConstructInfoAccess {
	friend void *construct_info() { return &p_function(); }
};
template struct ConstructInfoAccess<&godot::Wrapped::_get_construct_info>;

extern "C" RN_LIBRARY_EXPORT void *rn_construct_info() {
	return construct_info();
}
#endif

static String abi_id(const char *p_tag) {
	return String::utf8(p_tag).trim_prefix(RN_ABI_TAG_PREFIX);
}

void RNNativeLibraries::open() {
	const PackedStringArray names = ProjectSettings::get_singleton()->get_setting(NATIVE_LIBRARIES_SETTING, PackedStringArray());
	if (names.is_empty()) {
		return;
	}
	const String own_path = own_library_path();
	own_library = open_own_library(own_path);
	if (!own_library) {
		ERR_PRINT(vformat("React Native couldn't open itself for its native libraries, so it loads none of them: %s", loader_error()));
		return;
	}
	// A library is named like React Native's own binary, whose platform, target and
	// architecture it was built for.
	const String suffix = own_path.get_file().trim_prefix("libreact_native");
	for (const String &name : names) {
		const String file = "lib" + name + suffix;
#if defined(__ANDROID__)
		const String path = file;
#elif defined(IOS_ENABLED)
		// Each library is the binary of a framework of its own.
		const String path = own_path.get_base_dir().get_base_dir().path_join(file + ".framework").path_join(file);
#else
		const String path = own_path.get_base_dir().path_join(file);
#endif
		// Never closed: godot-cpp frees the method binds of a library's classes in
		// ClassDB::deinitialize, after the terminators run.
		void *handle = open_library(path);
		if (!handle) {
			ERR_PRINT(vformat("React Native couldn't load the native library %s: %s", name, loader_error()));
			continue;
		}
		const auto abi = find_symbol<const char *(*)()>(handle, "rn_library_abi");
		const auto class_flags = find_symbol<const RNClassFlag *(*)()>(handle, "rn_library_class_flags");
		const Library library = {
			handle,
			class_flags ? class_flags() : nullptr,
			find_symbol<void (*)(ModuleInitializationLevel)>(handle, "rn_library_initialize"),
			find_symbol<void (*)(ModuleInitializationLevel)>(handle, "rn_library_uninitialize"),
		};
		if (!abi || !library.class_flags || !library.initialize || !library.uninitialize) {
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

// GDCLASS keeps whether a class is bound in a static of its inline initialize_class(),
// which clang copies into every library whose classes derive from it. Without its owner's
// value, a library would bind the class a second time.
void RNNativeLibraries::share_class_flags(size_t p_library) {
	for (const RNClassFlag *flag = libraries[p_library].class_flags; flag->name; flag++) {
		const bool *owned = find_symbol<bool *>(own_library, flag->name);
		for (size_t i = 0; !owned && i < p_library; i++) {
			owned = find_symbol<bool *>(libraries[i].handle, flag->name);
		}
		if (owned) {
			*flag->value = *owned;
		}
	}
}

void RNNativeLibraries::initialize(ModuleInitializationLevel p_level) {
	if (p_level == MODULE_INITIALIZATION_LEVEL_CORE) {
		open();
	}
	for (size_t i = 0; i < libraries.size(); i++) {
		share_class_flags(i);
		libraries[i].initialize(p_level);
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
