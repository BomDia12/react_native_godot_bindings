#!/usr/bin/env bash
# Downloads the official Godot release's Linux x86_64 editor and its Linux and Android
# export templates into artifacts/godot-release/, checks them against the SHA-512 sums the
# release publishes and pinned in baseline.env, copies the Linux release template to where the
# HUD comparison exports with it, and prints the editor's path.
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")

# shellcheck source=../baseline.env
source "$REPO_ROOT/baseline.env"

RELEASE_DIR="$REPO_ROOT/artifacts/godot-release"
DOWNLOAD_URL="https://github.com/godotengine/godot/releases/download/$GODOT_RELEASE_VERSION-stable"
EDITOR_NAME="Godot_v$GODOT_RELEASE_VERSION-stable_linux.x86_64"
TEMPLATES_NAME="Godot_v$GODOT_RELEASE_VERSION-stable_export_templates.tpz"
STAMP="$RELEASE_DIR/.sha512"

download() {
	local name=$1 expected_sha512=$2 output=$3
	curl -sSLf --user-agent "godot-release-fetch" -o "$output" "$DOWNLOAD_URL/$name"
	echo "$expected_sha512  $output" | sha512sum --check --status || {
		echo "$name does not match baseline.env's SHA-512" >&2
		exit 1
	}
}

if [[ $(cat "$STAMP" 2>/dev/null) != "$GODOT_RELEASE_EDITOR_SHA512 $GODOT_RELEASE_TEMPLATES_SHA512" || ! -f "$RELEASE_DIR/templates/android_release.apk" ]]; then
	DOWNLOAD_DIR=$(mktemp -d)
	trap 'rm -rf "$DOWNLOAD_DIR"' EXIT
	download "$EDITOR_NAME.zip" "$GODOT_RELEASE_EDITOR_SHA512" "$DOWNLOAD_DIR/editor.zip"
	download "$TEMPLATES_NAME" "$GODOT_RELEASE_TEMPLATES_SHA512" "$DOWNLOAD_DIR/templates.tpz"
	rm -rf "$RELEASE_DIR"
	mkdir -p "$RELEASE_DIR"
	unzip -q "$DOWNLOAD_DIR/editor.zip" "$EDITOR_NAME" -d "$RELEASE_DIR"
	unzip -q "$DOWNLOAD_DIR/templates.tpz" templates/version.txt templates/linux_debug.x86_64 templates/linux_release.x86_64 templates/android_debug.apk templates/android_release.apk -d "$RELEASE_DIR"
	chmod +x "$RELEASE_DIR/$EDITOR_NAME" "$RELEASE_DIR"/templates/linux_*.x86_64
	echo "$GODOT_RELEASE_EDITOR_SHA512 $GODOT_RELEASE_TEMPLATES_SHA512" > "$STAMP"
fi
install -C -D "$RELEASE_DIR/templates/linux_release.x86_64" "$REPO_ROOT/artifacts/hud-comparison/templates/official_template_release.x86_64"

echo "$RELEASE_DIR/$EDITOR_NAME"
