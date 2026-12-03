#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")

# shellcheck source=../baseline.env
source "$REPO_ROOT/baseline.env"

GODOT_SOURCE_DIR=${GODOT_SOURCE_DIR:-"$REPO_ROOT/godot"}
MODULE_DIR="$REPO_ROOT/modules/react_native_bindings"

PLATFORM=linuxbsd
TARGET=editor
RELEASE=false
MODULE_ENABLED=true
BINARY_SUFFIX=.dev
BUILD_ARGS=(platform=linuxbsd target=editor dev_build=yes tests=yes)
SANITIZER=
# A development editor under AddressSanitizer with UndefinedBehaviorSanitizer,
# or under ThreadSanitizer, built with clang as Godot recommends.
if [[ ${1:-} == --sanitizer ]]; then
	SANITIZER=${2:?Usage: scripts/build_godot.sh --sanitizer <asan|tsan> [scons args]}
	shift 2
	# The pinned clang where it is installed, as in CI, or the host's.
	CLANG_SUFFIX=$(command -v "clang-$CLANG_VERSION" >/dev/null && echo "-$CLANG_VERSION" || true)
	BUILD_ARGS+=(use_llvm=yes linker=lld "CC=clang$CLANG_SUFFIX" "CXX=clang++$CLANG_SUFFIX")
	case "$SANITIZER" in
		asan) BUILD_ARGS+=(use_asan=yes use_ubsan=yes) ;;
		tsan) BUILD_ARGS+=(use_tsan=yes) ;;
		*)
			echo "Unknown sanitizer: $SANITIZER. Use asan or tsan." >&2
			exit 1
			;;
	esac
fi
if [[ ${1:-} == --release ]]; then
	RELEASE=true
	BINARY_SUFFIX=
	TARGET=${2:?Usage: scripts/build_godot.sh --release <editor|template_debug|template_release> [--android] [scons args]}
	shift 2
	if [[ ${1:-} == --android ]]; then
		PLATFORM=android
		shift
	fi
	BUILD_ARGS=(platform="$PLATFORM" target="$TARGET" production=yes)
	# A control build of the same engine without the module, for measuring
	# what the module costs a game that doesn't use it.
	if [[ ${1:-} == --no-module ]]; then
		MODULE_ENABLED=false
		BUILD_ARGS+=(module_react_native_bindings_enabled=no)
		shift
	fi
fi

HERMES_VARIANT=linux-x86_64
if [[ $PLATFORM == android ]]; then
	HERMES_VARIANT=android-arm64
	BUILD_ARGS+=(arch=arm64)
fi
if [[ $TARGET != template_release ]]; then
	HERMES_VARIANT+=-debugger
fi
if [[ -n $SANITIZER ]]; then
	HERMES_VARIANT+=-$SANITIZER
fi
HERMES_BUILD_DIR="$MODULE_DIR/engines/build/$HERMES_VARIANT"

if [[ ! -e "$GODOT_SOURCE_DIR/.git" ]]; then
	echo "Godot checkout is missing. Run scripts/bootstrap.sh." >&2
	exit 1
fi

if [[ $(git -C "$GODOT_SOURCE_DIR" rev-parse HEAD) != "$GODOT_COMMIT" ]]; then
	echo "Godot checkout does not match GODOT_COMMIT" >&2
	exit 1
fi

for module_file in SCsub config.py register_types.cpp register_types.h; do
	if [[ ! -f "$MODULE_DIR/$module_file" ]]; then
		echo "Custom module is incomplete: $MODULE_DIR/$module_file" >&2
		exit 1
	fi
done

for archive in "$HERMES_BUILD_DIR/lib/libhermesvm_a.a" "$HERMES_BUILD_DIR/jsi/libjsi.a"; do
	if [[ $MODULE_ENABLED == true && ! -f "$archive" ]]; then
		echo "Hermes archive is missing: $archive. Run scripts/build_hermes.sh $HERMES_VARIANT." >&2
		exit 1
	fi
done

command -v scons >/dev/null
if [[ -n $SANITIZER ]]; then
	command -v "clang++$CLANG_SUFFIX" >/dev/null
else
	command -v "${CXX:-g++}" >/dev/null
fi

# RN_AUTOLINKING names the autolinking.json of a project whose linked native
# modules the editor includes.
CUSTOM_MODULES="$REPO_ROOT/modules"
AUTOLINKING_ARGS=()
if [[ -n "${RN_AUTOLINKING:-}" ]]; then
	RN_AUTOLINKING=$(realpath "$RN_AUTOLINKING")
	while IFS= read -r module; do
		CUSTOM_MODULES+=",$module"
	done < <(python3 -c 'import json, sys; print("\n".join(json.load(open(sys.argv[1]))["modules"]))' "$RN_AUTOLINKING")
	AUTOLINKING_ARGS=("react_native_autolinking=$RN_AUTOLINKING")
fi

cd "$GODOT_SOURCE_DIR"
if [[ $PLATFORM == android ]]; then
	python3 misc/scripts/install_swappy_android.py
fi
scons \
	"${BUILD_ARGS[@]}" \
	warnings=extra \
	werror=yes \
	custom_modules="$CUSTOM_MODULES" \
	custom_modules_recursive=no \
	"${AUTOLINKING_ARGS[@]}" \
	"$@"

if [[ $MODULE_ENABLED == true ]] && ! grep -q '^#define MODULE_REACT_NATIVE_BINDINGS_ENABLED' "$GODOT_SOURCE_DIR/modules/modules_enabled.gen.h"; then
	echo "Godot disabled the React Native module; check native module dependencies." >&2
	exit 1
fi

if [[ $PLATFORM == android ]]; then
	ANDROID_BUILD_TYPE=release
	if [[ $TARGET != template_release ]]; then
		ANDROID_BUILD_TYPE=debug
	fi
	OUTPUT="$GODOT_SOURCE_DIR/platform/android/java/lib/libs/$ANDROID_BUILD_TYPE/arm64-v8a/libgodot_android.so"
	if [[ ! -f "$OUTPUT" ]]; then
		echo "Godot build did not produce $OUTPUT" >&2
		exit 1
	fi
	READELF=$(find "$ANDROID_HOME/ndk/$ANDROID_NDK_VERSION/toolchains/llvm/prebuilt" -path '*/bin/llvm-readelf' -print -quit)
	if [[ -z "$READELF" ]]; then
		echo "llvm-readelf is missing from Android NDK $ANDROID_NDK_VERSION." >&2
		exit 1
	fi
	DYNAMIC=$("$READELF" -d "$OUTPUT")
	if grep -E 'NEEDED.*\[lib(hermes|jsi|icu)' <<<"$DYNAMIC"; then
		echo "$OUTPUT should link Hermes, JSI and ICU statically." >&2
		exit 1
	fi
	echo "Built $OUTPUT"
	exit 0
fi

# Options such as use_llvm add their own suffix before the module's, and a build
# without the module has no module suffix.
PATTERN="godot.linuxbsd.$TARGET$BINARY_SUFFIX.x86_64*.react_native"
if [[ $MODULE_ENABLED == false ]]; then
	PATTERN="godot.linuxbsd.$TARGET$BINARY_SUFFIX.x86_64"
fi
OUTPUT=$(ls -t "$GODOT_SOURCE_DIR"/bin/$PATTERN 2>/dev/null | head -n 1 || true)
if [[ ! -x "$OUTPUT" ]]; then
	echo "Godot build did not produce a $PATTERN binary" >&2
	exit 1
fi

if [[ $RELEASE == true ]]; then
	DYNAMIC=$(readelf -d "$OUTPUT")
	UNEXPECTED=$(sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p' <<<"$DYNAMIC" |
		grep -vxE 'libc\.so\.6|libm\.so\.6|libdl\.so\.2|libpthread\.so\.0|librt\.so\.1|ld-linux-x86-64\.so\.2' || true)
	if [[ -n $UNEXPECTED ]]; then
		echo "$OUTPUT should need only glibc, but also needs:" >&2
		echo "$UNEXPECTED" >&2
		exit 1
	fi
fi

echo "Built $OUTPUT"
