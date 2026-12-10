#!/usr/bin/env bash
# Writes the SDK that native libraries build against into extension/sdk/: React Native's
# headers and the headers they include, the engine header shims, godot-cpp's headers and
# build tools, library.py, and the libreact_native binaries in extension/bin/ and
# extension/bin/asan/ with their ABI ids. Its layout follows the repository's, so library.py
# finds them as the extension build does. Build the extension's targets first with
# scripts/build_extension.sh.
# Usage: scripts/package_extension_sdk.sh [sdk dir]
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")
SDK=${1:-$REPO_ROOT/extension/sdk}
MODULE=modules/react_native_bindings
GODOT_CPP=extension/godot-cpp

cd "$REPO_ROOT"
binaries=(extension/bin/libreact_native.*)
asan_binaries=(extension/bin/asan/libreact_native.*)
if [[ ! -e ${binaries[0]} ]]; then
	echo "extension/bin has no libreact_native binaries. Run scripts/build_extension.sh." >&2
	exit 1
fi

# The ABI ids in extension/build/abi.* cover the headers and build files as they were built.
python3 extension/react_native_sdk.py check "$REPO_ROOT" extension/build/abi.*/react_native_abi.json

copy() {
	tar --exclude=__pycache__ -cf - "$@" | tar -xf - -C "$SDK"
}

rm -rf "$SDK"
mkdir -p "$SDK"

# extension/react_native_sdk.py lists the headers, which React Native's ABI id hashes.
python3 extension/react_native_sdk.py headers "$REPO_ROOT" | tar --null --dereference -cf - -T - | tar -xf - -C "$SDK"
copy baseline.env "$MODULE/react_native_sources.py"

copy extension/engine_headers.py extension/godot_shims.py extension/godot_cpp_options.py extension/react_native_sdk.py
copy extension/build/include extension/build/abi.*
copy "${binaries[@]}"
if [[ -e ${asan_binaries[0]} ]]; then
	copy "${asan_binaries[@]}"
fi
copy "$GODOT_CPP/gen/include" "$GODOT_CPP"/*.py
cp -r "$GODOT_CPP/tools" "$SDK/tools"
cp extension/library.py extension/library_codegen.cjs extension/library_dependency.cjs "$SDK"

echo "Wrote the SDK for ${binaries[*]##*/} to $SDK"
