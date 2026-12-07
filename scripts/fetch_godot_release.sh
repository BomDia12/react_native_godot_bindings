#!/usr/bin/env bash
# Downloads the official Godot release's Linux x86_64 editor and export templates into
# artifacts/godot-release/ and prints the editor's path.
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")

# shellcheck source=../baseline.env
source "$REPO_ROOT/baseline.env"

RELEASE_DIR="$REPO_ROOT/artifacts/godot-release"
DOWNLOAD_URL="https://github.com/godotengine/godot/releases/download/$GODOT_RELEASE_VERSION-stable"
EDITOR_NAME="Godot_v$GODOT_RELEASE_VERSION-stable_linux.x86_64"
TEMPLATES_NAME="Godot_v$GODOT_RELEASE_VERSION-stable_export_templates.tpz"
HUD_TEMPLATES_DIR="$REPO_ROOT/artifacts/hud-comparison/templates"
STAMP="$RELEASE_DIR/.sha256"

download() {
	local name=$1 expected_sha256=$2 output=$3
	curl -sSLf --user-agent "godot-release-fetch" -o "$output" "$DOWNLOAD_URL/$name"
	echo "$expected_sha256  $output" | sha256sum --check --status || {
		echo "$name does not match baseline.env's SHA-256" >&2
		exit 1
	}
}

if [[ $(cat "$STAMP" 2>/dev/null) != "$GODOT_RELEASE_EDITOR_SHA256 $GODOT_RELEASE_TEMPLATES_SHA256" ]]; then
	DOWNLOAD_DIR=$(mktemp -d)
	trap 'rm -rf "$DOWNLOAD_DIR"' EXIT
	download "$EDITOR_NAME.zip" "$GODOT_RELEASE_EDITOR_SHA256" "$DOWNLOAD_DIR/editor.zip"
	download "$TEMPLATES_NAME" "$GODOT_RELEASE_TEMPLATES_SHA256" "$DOWNLOAD_DIR/templates.tpz"
	rm -rf "$RELEASE_DIR"
	mkdir -p "$RELEASE_DIR"
	unzip -q "$DOWNLOAD_DIR/editor.zip" "$EDITOR_NAME" -d "$RELEASE_DIR"
	unzip -q "$DOWNLOAD_DIR/templates.tpz" templates/version.txt templates/linux_debug.x86_64 templates/linux_release.x86_64 -d "$RELEASE_DIR"
	chmod +x "$RELEASE_DIR/$EDITOR_NAME" "$RELEASE_DIR"/templates/linux_*.x86_64
	echo "$GODOT_RELEASE_EDITOR_SHA256 $GODOT_RELEASE_TEMPLATES_SHA256" > "$STAMP"
fi

mkdir -p "$HUD_TEMPLATES_DIR"
cp "$RELEASE_DIR/templates/linux_release.x86_64" "$HUD_TEMPLATES_DIR/official_template_release.x86_64"

printf 'GODOT_EDITOR=%s\nTemplates: %s\n' "$RELEASE_DIR/$EDITOR_NAME" "$RELEASE_DIR/templates"
