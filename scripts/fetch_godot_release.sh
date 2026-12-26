#!/usr/bin/env bash
# Downloads the official Godot release's editor for the host, Linux, macOS or Windows (Git
# Bash), and its export templates for the host and Android into artifacts/godot-release/, checks
# them against the SHA-512 sums the release publishes and pinned in baseline.env, copies the
# Linux release template to where the HUD comparison exports with it, and prints the editor's path.
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")

# shellcheck source=../baseline.env
source "$REPO_ROOT/baseline.env"

RELEASE_DIR="$REPO_ROOT/artifacts/godot-release"
DOWNLOAD_URL="https://github.com/godotengine/godot/releases/download/$GODOT_RELEASE_VERSION-stable"
if [[ ${OS:-} == Windows_NT ]]; then
	EDITOR_ARCHIVE="Godot_v$GODOT_RELEASE_VERSION-stable_win64.exe"
	EDITOR_SHA512=$GODOT_RELEASE_WINDOWS_EDITOR_SHA512
	# Starts the editor beside it with its output on the console.
	EDITOR_NAME="Godot_v$GODOT_RELEASE_VERSION-stable_win64_console.exe"
	TEMPLATES=(windows_debug_x86_64.exe windows_release_x86_64.exe)
elif [[ $OSTYPE == darwin* ]]; then
	EDITOR_ARCHIVE="Godot_v$GODOT_RELEASE_VERSION-stable_macos.$(uname -m)"
	EDITOR_SHA512=$GODOT_RELEASE_MACOS_X86_64_EDITOR_SHA512
	if [[ $(uname -m) == arm64 ]]; then
		EDITOR_SHA512=$GODOT_RELEASE_MACOS_ARM64_EDITOR_SHA512
	fi
	EDITOR_NAME=Godot.app/Contents/MacOS/Godot
	TEMPLATES=(macos.zip ios.zip)
else
	EDITOR_ARCHIVE="Godot_v$GODOT_RELEASE_VERSION-stable_linux.x86_64"
	EDITOR_SHA512=$GODOT_RELEASE_EDITOR_SHA512
	EDITOR_NAME=$EDITOR_ARCHIVE
	TEMPLATES=(linux_debug.x86_64 linux_release.x86_64)
fi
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

extract() {
	local archive=$1 output=$2
	shift 2
	if [[ ${OS:-} == Windows_NT ]]; then
		# Git Bash has no unzip, and its own tar can't read zip archives.
		"$SYSTEMROOT/System32/tar.exe" -xf "$(cygpath -w "$archive")" -C "$(cygpath -w "$output")" "$@"
	else
		unzip -q "$archive" "$@" -d "$output"
	fi
}

if [[ $(cat "$STAMP" 2>/dev/null) != "$EDITOR_SHA512 $GODOT_RELEASE_TEMPLATES_SHA512" || ! -f "$RELEASE_DIR/templates/android_release.apk" ]]; then
	DOWNLOAD_DIR=$(mktemp -d)
	trap 'rm -rf "$DOWNLOAD_DIR"' EXIT
	download "$EDITOR_ARCHIVE.zip" "$EDITOR_SHA512" "$DOWNLOAD_DIR/editor.zip"
	download "$TEMPLATES_NAME" "$GODOT_RELEASE_TEMPLATES_SHA512" "$DOWNLOAD_DIR/templates.tpz"
	rm -rf "$RELEASE_DIR"
	mkdir -p "$RELEASE_DIR"
	extract "$DOWNLOAD_DIR/editor.zip" "$RELEASE_DIR"
	extract "$DOWNLOAD_DIR/templates.tpz" "$RELEASE_DIR" templates/version.txt templates/android_{debug,release}.apk "${TEMPLATES[@]/#/templates/}"
	chmod +x "$RELEASE_DIR/$EDITOR_NAME" "${TEMPLATES[@]/#/$RELEASE_DIR/templates/}"
	echo "$EDITOR_SHA512 $GODOT_RELEASE_TEMPLATES_SHA512" > "$STAMP"
fi
if [[ ${OS:-} == Windows_NT ]]; then
	cygpath -m "$RELEASE_DIR/$EDITOR_NAME"
	exit
fi
if [[ $OSTYPE == linux* ]]; then
	install -C -D "$RELEASE_DIR/templates/linux_release.x86_64" "$REPO_ROOT/artifacts/hud-comparison/templates/official_template_release.x86_64"
fi

echo "$RELEASE_DIR/$EDITOR_NAME"
