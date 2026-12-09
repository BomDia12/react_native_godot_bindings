#!/usr/bin/env bash
# Writes the SDK that native libraries build against into extension/sdk/: React Native's
# headers and the headers they include, the engine header shims, godot-cpp's headers and
# build tools, library.py, and the libreact_native binaries in extension/bin/ with their
# ABI ids. Its layout follows the repository's, so library.py finds them as the extension
# build does. Build the extension's targets first with scripts/build_extension.sh.
# Usage: scripts/package_extension_sdk.sh [sdk dir]
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")
SDK=${1:-$REPO_ROOT/extension/sdk}
MODULE=modules/react_native_bindings
THIRDPARTY=$MODULE/thirdparty
GODOT_CPP=extension/godot-cpp

cd "$REPO_ROOT"
binaries=(extension/bin/libreact_native.*)
if [[ ! -e ${binaries[0]} ]]; then
	echo "extension/bin has no libreact_native binaries. Run scripts/build_extension.sh." >&2
	exit 1
fi

copy() {
	tar --exclude=__pycache__ -cf - "$@" | tar -xf - -C "$SDK"
}

# Thirdparty folders may be links to a shared checkout, which the SDK copies.
copy_headers() {
	find -L "$@" -type f \( -name '*.h' -o -name '*.hpp' -o -name '*.ipp' -o -name '*.inc' -o -name '*.def' \) -print0 |
		tar --null --dereference -cf - -T - | tar -xf - -C "$SDK"
}

rm -rf "$SDK"
mkdir -p "$SDK"

find "$MODULE" \( -path "$MODULE/engines" -o -path "$MODULE/thirdparty" -o -path "$MODULE/tests" \) -prune -o -type f -name '*.h' ! -name '*.gen.h' -print0 |
	tar --null -cf - -T - | tar -xf - -C "$SDK"
copy_headers \
	"$THIRDPARTY/react-native/packages/react-native/ReactCommon" \
	"$THIRDPARTY/react-native/packages/react-native/ReactCxxPlatform" \
	"$THIRDPARTY/folly" \
	"$THIRDPARTY/configured" \
	"$THIRDPARTY/fmt/include" \
	"$THIRDPARTY/fast_float/include" \
	"$THIRDPARTY/boost" \
	"$THIRDPARTY/nlohmann_json/include" \
	"$MODULE/engines/hermes/API" \
	"$MODULE/engines/hermes/public" \
	"$MODULE/engines/hermes/include"
copy baseline.env "$MODULE/react_native_sources.py"

copy extension/engine_headers.py extension/godot_shims.py extension/godot_cpp_options.py
copy extension/build/include extension/build/abi.*
copy "${binaries[@]}"
copy "$GODOT_CPP/include" "$GODOT_CPP/gen/include" "$GODOT_CPP"/*.py
cp -r "$GODOT_CPP/tools" "$SDK/tools"
cp extension/library.py extension/library_codegen.cjs "$SDK"

echo "Wrote the SDK for ${binaries[*]##*/} to $SDK"
