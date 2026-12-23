#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")

# shellcheck source=../baseline.env
source "$REPO_ROOT/baseline.env"

VARIANT=${1:-linux-x86_64-debugger}
MODULE_DIR="$REPO_ROOT/modules/react_native_bindings"
HERMES_SOURCE_DIR="$MODULE_DIR/engines/hermes"
HERMES_BUILD_DIR="$MODULE_DIR/engines/build/$VARIANT"
HOST_COMPILERS="$MODULE_DIR/engines/build/linux-x86_64-debugger/ImportHostCompilers.cmake"
JSI_DIR="$MODULE_DIR/thirdparty/react-native/packages/react-native/ReactCommon/jsi"
ICU_SOURCE_DIR="$MODULE_DIR/thirdparty/icu"
ICU_PREFIX="$MODULE_DIR/engines/build/icu-linux-x86_64"
ICU_BUILD_DIR="$MODULE_DIR/engines/build/icu-linux-x86_64-build"

if [[ ! -d "$HERMES_SOURCE_DIR/.git" && ! -f "$HERMES_SOURCE_DIR/.git" ]]; then
	echo "Hermes submodule is missing. Run scripts/bootstrap.sh." >&2
	exit 1
fi

if [[ $(git -C "$HERMES_SOURCE_DIR" rev-parse HEAD) != "$HERMES_COMMIT" ]]; then
	echo "Hermes checkout does not match HERMES_COMMIT" >&2
	exit 1
fi

icu_version() {
	sed -n 's/^#define U_ICU_VERSION "\(.*\)"$/\1/p' "$1/unicode/uvernum.h" 2>/dev/null
}

build_icu() {
	if [[ -f "$ICU_PREFIX/lib/libicuuc.a" && $(icu_version "$ICU_PREFIX/include") == "$ICU_VERSION" ]]; then
		return
	fi
	if [[ $(icu_version "$ICU_SOURCE_DIR/source/common") != "$ICU_VERSION" ]]; then
		echo "ICU source does not match ICU_VERSION. Run scripts/bootstrap.sh." >&2
		exit 1
	fi
	rm -rf "$ICU_PREFIX" "$ICU_BUILD_DIR"
	mkdir -p "$ICU_BUILD_DIR"
	(
		cd "$ICU_BUILD_DIR"
		CFLAGS="-O2 -fPIC" CXXFLAGS="-O2 -fPIC" "$ICU_SOURCE_DIR/source/runConfigureICU" Linux \
			--prefix="$ICU_PREFIX" --enable-static --disable-shared --with-data-packaging=static \
			--disable-tests --disable-samples --disable-extras --disable-icuio --disable-layoutex
		make -j"$(nproc)"
		make install
	)
}

# A -asan suffix builds Hermes under AddressSanitizer and UndefinedBehaviorSanitizer, with clang,
# because GCC's and clang's sanitizer runtimes don't mix.
SANITIZER=
BASE_VARIANT=$VARIANT
case "$VARIANT" in
	*-asan) SANITIZER=asan BASE_VARIANT=${VARIANT%-asan} ;;
esac
SANITIZER_ARGS=()
if [[ $SANITIZER == asan ]]; then
	SANITIZER_ARGS=(-DHERMES_ENABLE_ADDRESS_SANITIZER=ON -DHERMES_ENABLE_UNDEFINED_BEHAVIOR_SANITIZER=ON)
fi
if [[ -n $SANITIZER ]]; then
	if [[ $BASE_VARIANT != linux-x86_64-debugger ]]; then
		echo "Sanitizer variants build on linux-x86_64-debugger." >&2
		exit 1
	fi
	# The pinned clang where it is installed, as in CI, or the host's.
	CLANG_SUFFIX=$(command -v "clang-$CLANG_VERSION" >/dev/null && echo "-$CLANG_VERSION" || true)
	export CC=clang$CLANG_SUFFIX CXX=clang++$CLANG_SUFFIX
fi

case "$BASE_VARIANT" in
	linux-x86_64-debugger | linux-x86_64)
		build_icu
		PLATFORM_ARGS=(-DHERMES_USE_STATIC_ICU=ON -DICU_ROOT="$ICU_PREFIX")
		;;
	android-arm64-debugger | android-arm64 | android-x86_64-debugger | android-x86_64)
		if [[ ! -f "$HOST_COMPILERS" ]]; then
			echo "Build linux-x86_64-debugger first: Android imports its host compilers." >&2
			exit 1
		fi
		ANDROID_ABI=x86_64
		if [[ $BASE_VARIANT == android-arm64* ]]; then
			ANDROID_ABI=arm64-v8a
		fi
		PLATFORM_ARGS=(
			-DCMAKE_TOOLCHAIN_FILE="$ANDROID_HOME/ndk/$ANDROID_NDK_VERSION/build/cmake/android.toolchain.cmake"
			-DANDROID_ABI="$ANDROID_ABI"
			-DANDROID_PLATFORM="android-$ANDROID_PLATFORM_API"
			-DANDROID_STL=c++_shared
			-DHERMES_UNICODE_LITE=ON
			-DIMPORT_HOST_COMPILERS="$HOST_COMPILERS"
		)
		;;
	windows-x86_64-debugger | windows-x86_64)
		if [[ ! -f "$HOST_COMPILERS" ]]; then
			echo "Build linux-x86_64-debugger first: Windows imports its host compilers." >&2
			exit 1
		fi
		LLVM_MINGW=$("$SCRIPT_DIR/fetch_llvm_mingw.sh")
		PLATFORM_ARGS=(
			-DCMAKE_SYSTEM_NAME=Windows
			-DCMAKE_SYSTEM_PROCESSOR=AMD64
			-DCMAKE_C_COMPILER="$LLVM_MINGW/bin/x86_64-w64-mingw32-clang"
			-DCMAKE_CXX_COMPILER="$LLVM_MINGW/bin/x86_64-w64-mingw32-clang++"
			-DCMAKE_RC_COMPILER="$LLVM_MINGW/bin/x86_64-w64-mingw32-windres"
			# What Hermes's build sets, and what the standard headers include, only for MSVC.
			# MinGW names Windows.h in lowercase.
			-DCMAKE_CXX_FLAGS="-D_WINDOWS -D_CRT_RAND_S -D_USE_MATH_DEFINES -include exception -include type_traits -I$HERMES_SOURCE_DIR/external/llvh/lib/Support -I$REPO_ROOT/modules/react_native_bindings/react_platform/windows"
			# Boost's Windows stacks throw, but Hermes compiles without exceptions.
			-DHERMES_ALLOW_BOOST_CONTEXT=0
			-DHERMES_UNICODE_LITE=ON
			-DIMPORT_HOST_COMPILERS="$HOST_COMPILERS"
		)
		;;
	web-wasm32-debugger | web-wasm32)
		if [[ ! -f "$HOST_COMPILERS" ]]; then
			echo "Build linux-x86_64-debugger first: the web imports its host compilers." >&2
			exit 1
		fi
		EMCC=$(command -v emcc) || { echo "Emscripten $EMSCRIPTEN_VERSION is not on PATH. Source its emsdk_env.sh." >&2; exit 1; }
		# The flags of react_native_sources.py's web_environment().
		WEB_FLAGS="-pthread -fwasm-exceptions -sSUPPORT_LONGJMP=wasm -fvisibility=hidden"
		PLATFORM_ARGS=(
			-DCMAKE_TOOLCHAIN_FILE="$(dirname "$(realpath "$EMCC")")/cmake/Modules/Platform/Emscripten.cmake"
			-DCMAKE_C_FLAGS="$WEB_FLAGS"
			-DCMAKE_CXX_FLAGS="$WEB_FLAGS -fvisibility-inlines-hidden -D_LIBCPP_DISABLE_VISIBILITY_ANNOTATIONS -D_LIBCXXABI_DISABLE_VISIBILITY_ANNOTATIONS"
			-DHAVE_SYS_IOCTL_H=0
			-DHERMES_ALLOW_BOOST_CONTEXT=0
			-DIMPORT_HOST_COMPILERS="$HOST_COMPILERS"
		)
		;;
	*)
		echo "Unknown Hermes variant: $VARIANT. Use linux-x86_64, windows-x86_64, web-wasm32, android-arm64 or android-x86_64, each also with -debugger, or linux-x86_64-debugger-asan." >&2
		exit 1
		;;
esac

DEBUGGER=OFF
if [[ $BASE_VARIANT == *-debugger ]]; then
	DEBUGGER=ON
fi

cmake \
	-S "$HERMES_SOURCE_DIR" \
	-B "$HERMES_BUILD_DIR" \
	-G Ninja \
	-DCMAKE_BUILD_TYPE=Release \
	-DBUILD_SHARED_LIBS=OFF \
	-DHERMES_BUILD_SHARED_JSI=OFF \
	-DCMAKE_POSITION_INDEPENDENT_CODE=ON \
	-DHERMESVM_GCKIND=HADES \
	-DHERMES_ENABLE_DEBUGGER="$DEBUGGER" \
	-DJSI_DIR="$JSI_DIR" \
	-DHERMES_ENABLE_TEST_SUITE=OFF \
	"${PLATFORM_ARGS[@]}" \
	"${SANITIZER_ARGS[@]}"

cmake --build "$HERMES_BUILD_DIR" --target hermesvm_a jsi

for archive in "$HERMES_BUILD_DIR/lib/libhermesvm_a.a" "$HERMES_BUILD_DIR/jsi/libjsi.a"; do
	if [[ ! -f "$archive" ]]; then
		echo "Hermes build did not produce $archive" >&2
		exit 1
	fi
done
