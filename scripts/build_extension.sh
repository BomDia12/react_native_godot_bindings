#!/usr/bin/env bash
# Builds React Native for Godot as a GDExtension into extension/bin/, or extension/bin/asan/ with --asan.
# Usage: scripts/build_extension.sh <editor|template_debug|template_release> [--android-arm64|--android-x86_64|--ios-arm64|--ios-simulator|--macos|--windows] [--asan] [scons args]
# JOBS sets how many compiles run at once (8 by default).
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")

# shellcheck source=../baseline.env
source "$REPO_ROOT/baseline.env"

TARGET=${1:?Usage: scripts/build_extension.sh <editor|template_debug|template_release> [--android-arm64|--android-x86_64|--ios-arm64|--ios-simulator|--macos|--windows] [--asan] [scons args]}
shift
case "$TARGET" in
	editor | template_debug | template_release) ;;
	*)
		echo "Unknown target: $TARGET. Use editor, template_debug or template_release." >&2
		exit 1
		;;
esac

PLATFORM=linux
ARCH=x86_64
LIBRARY_SUFFIX=so
ASAN=false
SCONS_ARGS=()
for arg in "$@"; do
	case "$arg" in
		--android-arm64 | --android-x86_64) PLATFORM=android ARCH=${arg#--android-} ;;
		--ios-arm64) PLATFORM=ios ARCH=arm64 ;;
		--ios-simulator) PLATFORM=ios SCONS_ARGS+=(ios_simulator=yes) ;;
		--macos) PLATFORM=macos ARCH=universal LIBRARY_SUFFIX=dylib ;;
		--windows) PLATFORM=windows LIBRARY_SUFFIX=dll ;;
		--asan) ASAN=true ;;
		*) SCONS_ARGS+=("$arg") ;;
	esac
done

BUILD_ARGS=(target="$TARGET" platform="$PLATFORM" arch="$ARCH")
# Link-time optimization, as the engine's production builds have. The Windows
# library isn't tested with it.
if [[ $ASAN == false && $PLATFORM != windows ]]; then
	BUILD_ARGS+=(lto=auto)
fi
OUTPUT_DIR="$REPO_ROOT/extension/bin"
if [[ $PLATFORM == android ]]; then
	BUILD_ARGS+=("ndk_version=$ANDROID_NDK_VERSION")
fi
if [[ $PLATFORM == windows ]]; then
	LLVM_MINGW=$("$SCRIPT_DIR/fetch_llvm_mingw.sh")
	BUILD_ARGS+=(use_mingw=yes use_llvm=yes "mingw_prefix=$LLVM_MINGW")
fi
if [[ $ASAN == true ]]; then
	if [[ $PLATFORM != linux || $TARGET == template_release ]]; then
		echo "--asan builds the Linux editor or template_debug only, the targets with a sanitizer Hermes variant (linux-x86_64-debugger-asan)." >&2
		exit 1
	fi
	# The pinned clang where it is installed, as in CI, or the host's, as scripts/build_hermes.sh picks it.
	CLANG_SUFFIX=$(command -v "clang-$CLANG_VERSION" >/dev/null && echo "-$CLANG_VERSION" || true)
	export CC=clang$CLANG_SUFFIX CXX=clang++$CLANG_SUFFIX
	if ! command -v "$CXX" >/dev/null; then
		echo "--asan needs clang, which built Hermes's -asan variant: $CXX is not installed." >&2
		exit 1
	fi
	BUILD_ARGS+=(--asan)
	OUTPUT_DIR+=/asan
fi

GODOT_CPP_DIR="$REPO_ROOT/extension/godot-cpp"
if [[ $(git -C "$GODOT_CPP_DIR" rev-parse HEAD 2>/dev/null || true) != "$GODOT_CPP_COMMIT" ]]; then
	echo "godot-cpp checkout does not match GODOT_CPP_COMMIT. Run scripts/bootstrap.sh." >&2
	exit 1
fi

if ! command -v scons >/dev/null; then
	echo "SCons is not installed. Install SCons $SCONS_VERSION, for example with pip install -r requirements-ci.txt." >&2
	exit 1
fi
scons -C "$REPO_ROOT/extension" -j"${JOBS:-8}" "${BUILD_ARGS[@]}" "${SCONS_ARGS[@]}"

OUTPUT="$OUTPUT_DIR/libreact_native.$PLATFORM.$TARGET.$ARCH.$LIBRARY_SUFFIX"
if [[ $PLATFORM == ios ]]; then
	OUTPUT="$OUTPUT_DIR/libreact_native.ios.$TARGET.xcframework"
fi
if [[ ! -e "$OUTPUT" ]]; then
	echo "The extension build did not produce $OUTPUT" >&2
	exit 1
fi
if [[ $PLATFORM == windows ]]; then
	cp "$LLVM_MINGW"/x86_64-w64-mingw32/bin/{libc++,libunwind,libwinpthread-1}.dll "$OUTPUT_DIR"
fi
if [[ $PLATFORM == macos ]]; then
	codesign --force --sign - "$OUTPUT"
fi
echo "Built $OUTPUT"
