#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")
GODOT_SOURCE_DIR=${GODOT_SOURCE_DIR:-"$REPO_ROOT/godot"}
ARTIFACT_DIR="$REPO_ROOT/artifacts"
ARCHIVE_NAME=godot-react-native-linux-x86_64.zip
PACKAGE_NAME=godot-react-native-linux-x86_64

GODOT_BINARY="$GODOT_SOURCE_DIR/bin/godot.linuxbsd.editor.x86_64.react_native"
if [[ ! -x "$GODOT_BINARY" ]]; then
	echo "Missing release editor: $GODOT_BINARY. Run scripts/build_godot.sh --release editor." >&2
	exit 1
fi

mkdir -p "$ARTIFACT_DIR"
STAGING_ROOT=$(mktemp -d "$ARTIFACT_DIR/.linux-package.XXXXXX")
trap 'rm -rf -- "$STAGING_ROOT"' EXIT
PACKAGE_DIR="$STAGING_ROOT/$PACKAGE_NAME"
mkdir "$PACKAGE_DIR"
cp -p "$GODOT_BINARY" "$PACKAGE_DIR/"
cp "$REPO_ROOT/LICENSE" "$REPO_ROOT/THIRD_PARTY_NOTICES.txt" "$PACKAGE_DIR/"

if ! ldd "$PACKAGE_DIR/$(basename "$GODOT_BINARY")" > "$STAGING_ROOT/ldd.log"; then
	cat "$STAGING_ROOT/ldd.log" >&2
	echo "Could not inspect packaged shared-library dependencies." >&2
	exit 1
fi
cat "$STAGING_ROOT/ldd.log"
if grep -F "not found" "$STAGING_ROOT/ldd.log"; then
	echo "Packaged executable has unresolved shared libraries." >&2
	exit 1
fi

rm -f "$ARTIFACT_DIR/$ARCHIVE_NAME" "$ARTIFACT_DIR/$ARCHIVE_NAME.sha256"
(
	cd "$STAGING_ROOT"
	zip -qr "$ARTIFACT_DIR/$ARCHIVE_NAME" "$PACKAGE_NAME"
)
for notice in LICENSE THIRD_PARTY_NOTICES.txt; do
	if ! unzip -Z1 "$ARTIFACT_DIR/$ARCHIVE_NAME" | grep -qx "$PACKAGE_NAME/$notice"; then
		echo "$ARCHIVE_NAME is missing $notice." >&2
		exit 1
	fi
done
(
	cd "$ARTIFACT_DIR"
	sha256sum "$ARCHIVE_NAME" > "$ARCHIVE_NAME.sha256"
)

echo "Created $ARTIFACT_DIR/$ARCHIVE_NAME"
