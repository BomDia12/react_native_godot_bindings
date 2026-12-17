#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")
GODOT_SOURCE_DIR=${GODOT_SOURCE_DIR:-"$REPO_ROOT/godot"}
ARTIFACT_DIR="$REPO_ROOT/artifacts"
ARCHIVE_NAME=react-native-godot-templates.tpz

# Godot's export template manager looks for templates under GODOT_VERSION_FULL_CONFIG.
VERSION=$(python3 -I -c '
import os, runpy, sys
version = runpy.run_path(sys.argv[1])
patch = ".%d" % version["patch"] if version["patch"] else ""
status = os.environ.get("GODOT_VERSION_STATUS", version["status"])
print("%d.%d%s.%s%s.react_native" % (version["major"], version["minor"], patch, status, version["module_config"]))
' "$GODOT_SOURCE_DIR/version.py")

mkdir -p "$ARTIFACT_DIR"
STAGING_ROOT=$(mktemp -d "$ARTIFACT_DIR/.templates-package.XXXXXX")
trap 'rm -rf -- "$STAGING_ROOT"' EXIT
mkdir "$STAGING_ROOT/templates"
for template in debug release; do
	BINARY="$GODOT_SOURCE_DIR/bin/godot.linuxbsd.template_$template.x86_64.react_native"
	if [[ ! -x "$BINARY" ]]; then
		echo "Missing export template: $BINARY. Run scripts/build_godot.sh --release template_$template." >&2
		exit 1
	fi
	cp -p "$BINARY" "$STAGING_ROOT/templates/linux_$template.x86_64"
done
echo "$VERSION" > "$STAGING_ROOT/templates/version.txt"
cp "$REPO_ROOT/LICENSE" "$REPO_ROOT/THIRD_PARTY_NOTICES.txt" "$STAGING_ROOT/templates/"

rm -f "$ARTIFACT_DIR/$ARCHIVE_NAME" "$ARTIFACT_DIR/$ARCHIVE_NAME.sha256"
(
	cd "$STAGING_ROOT"
	zip -qr "$ARTIFACT_DIR/$ARCHIVE_NAME" templates
)
for notice in LICENSE THIRD_PARTY_NOTICES.txt; do
	if ! unzip -Z1 "$ARTIFACT_DIR/$ARCHIVE_NAME" | grep -qx "templates/$notice"; then
		echo "$ARCHIVE_NAME is missing $notice." >&2
		exit 1
	fi
done
(
	cd "$ARTIFACT_DIR"
	sha256sum "$ARCHIVE_NAME" > "$ARCHIVE_NAME.sha256"
)

echo "Created $ARTIFACT_DIR/$ARCHIVE_NAME for $VERSION"
