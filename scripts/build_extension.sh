#!/usr/bin/env bash
# Builds React Native for Godot as a GDExtension into extension/bin/.
# Usage: scripts/build_extension.sh <editor|template_debug|template_release> [--android] [--asan] [scons args]
# JOBS sets how many compiles run at once (8 by default).
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")

# shellcheck source=../baseline.env
source "$REPO_ROOT/baseline.env"

TARGET=${1:?Usage: scripts/build_extension.sh <editor|template_debug|template_release> [--android] [--asan] [scons args]}
shift
case "$TARGET" in
	editor | template_debug | template_release) ;;
	*)
		echo "Unknown target: $TARGET. Use editor, template_debug or template_release." >&2
		exit 1
		;;
esac

BUILD_ARGS=(target="$TARGET")
PLATFORM=linux
ARCH=x86_64
if [[ ${1:-} == --android ]]; then
	PLATFORM=android
	ARCH=arm64
	BUILD_ARGS+=(platform=android arch=arm64 "ndk_version=$ANDROID_NDK_VERSION")
	shift
else
	BUILD_ARGS+=(platform=linux arch=x86_64)
fi
if [[ ${1:-} == --asan ]]; then
	BUILD_ARGS+=(use_asan=yes)
	shift
fi

GODOT_CPP_DIR="$REPO_ROOT/extension/godot-cpp"
if [[ $(git -C "$GODOT_CPP_DIR" rev-parse HEAD 2>/dev/null || true) != "$GODOT_CPP_COMMIT" ]]; then
	echo "godot-cpp checkout does not match GODOT_CPP_COMMIT. Run scripts/bootstrap.sh." >&2
	exit 1
fi

command -v scons >/dev/null
scons -C "$REPO_ROOT/extension" -j"${JOBS:-8}" "${BUILD_ARGS[@]}" "$@"

OUTPUT="$REPO_ROOT/extension/bin/libreact_native.$PLATFORM.$TARGET.$ARCH.so"
if [[ ! -f "$OUTPUT" ]]; then
	echo "The extension build did not produce $OUTPUT" >&2
	exit 1
fi
echo "Built $OUTPUT"
