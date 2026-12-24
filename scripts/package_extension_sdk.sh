#!/usr/bin/env bash
# Writes the SDK that native libraries build against into extension/sdk/: React Native's
# headers and the headers they include, the engine header shims, godot-cpp's headers and
# build tools, library.py, and the libreact_native binaries in extension/bin/ and
# extension/bin/asan/ with their ABI ids. Its layout follows the repository's, so library.py
# finds them as the extension build does. Build the extension's targets first with
# scripts/build_extension.sh. A platform limits the SDK to its release libraries.
# Usage: scripts/package_extension_sdk.sh [sdk dir] [platform]
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")
SDK=${1:-$REPO_ROOT/extension/sdk}
PLATFORM=${2:-}
MODULE=extension/react_native_bindings
GODOT_CPP=extension/godot-cpp

cd "$REPO_ROOT"
shopt -s nullglob
if [[ -n $PLATFORM ]]; then
	packaged=(extension/bin/libreact_native."$PLATFORM".*)
else
	packaged=(extension/bin/libreact_native.* extension/bin/asan/libreact_native.*)
fi
shopt -u nullglob
if [[ ${#packaged[@]} -eq 0 ]]; then
	echo "Neither extension/bin nor extension/bin/asan has libreact_native binaries. Run scripts/build_extension.sh." >&2
	exit 1
fi

python3 extension/react_native_sdk.py check "$REPO_ROOT" "${packaged[@]}"

copy() {
	tar --exclude=__pycache__ -cf - "$@" | tar -xf - -C "$SDK"
}

rm -rf "$SDK"
mkdir -p "$SDK"

# extension/react_native_sdk.py lists the headers, which React Native's ABI id hashes.
python3 extension/react_native_sdk.py headers "$REPO_ROOT" | tar --null --dereference -cf - -T - | tar -xf - -C "$SDK"
copy baseline.env "$MODULE/react_native_sources.py"

copy extension/engine_headers.py extension/godot_shims.py extension/godot_cpp_options.py extension/react_native_sdk.py extension/xcframework.py
copy extension/build/include extension/build/abi."${PLATFORM:-}"*
copy "${packaged[@]}"
copy "$GODOT_CPP/gen/include" "$GODOT_CPP"/*.py
tar --exclude=__pycache__ -C "$GODOT_CPP" -cf - tools | tar -xf - -C "$SDK"
cp extension/library.py extension/library_codegen.cjs extension/library_dependency.cjs LICENSE THIRD_PARTY_NOTICES.txt "$SDK"

echo "Wrote the SDK for ${packaged[*]#extension/bin/} to $SDK"
