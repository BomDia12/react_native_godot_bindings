#!/usr/bin/env bash
# Builds the GodotJS release template and the editor that exports to it for
# the HUD comparison's godot-react-ui arm. GodotJS publishes no build for
# Godot 4.7, so the engine is compiled here, from the sources godot-react-ui
# qualifies (its scripts/build-stock-engine.mjs), with the GodotJS fixes in
# godotjs_patches/; V8 and godot-react-ui's native library are downloaded
# prebuilt.
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$(dirname "$SCRIPT_DIR")")

# shellcheck source=../../baseline.env
source "$REPO_ROOT/baseline.env"

GODOTJS_REPOSITORY=https://github.com/godotjs/GodotJS.git
GODOTJS_COMMIT=b1d8b3f4d4688d216657364ddc53db0813444411
GODOTJS_PNPM=pnpm@10.11.0
GODOT_REACT_UI_REPOSITORY=https://github.com/BreakaClub/godot-react-ui.git
GODOT_REACT_UI_TAG=v0.11.0

GODOT_SOURCE_DIR=${GODOT_SOURCE_DIR:-"$REPO_ROOT/godot"}
OUTPUT="$REPO_ROOT/artifacts/hud-comparison"
WORK="$OUTPUT/godotjs"
GODOT="$WORK/godot"
GODOTJS="$GODOT/modules/GodotJS"
PATCHES="$WORK/godot-react-ui/engine/stock/patches/godotjs"
SOURCES_READY="$WORK/sources-ready"
PATCHES_SHA=$(cat "$SCRIPT_DIR"/godotjs_patches/*.patch | sha256sum | cut -d' ' -f1)

if [[ ! -f "$SOURCES_READY" ]]; then
	if [[ ! -e "$GODOT/.git" ]]; then
		git -C "$GODOT_SOURCE_DIR" worktree add --detach "$GODOT" "$GODOT_COMMIT"
	fi
	if [[ ! -d "$WORK/godot-react-ui" ]]; then
		git clone --quiet --depth 1 --branch "$GODOT_REACT_UI_TAG" --filter=blob:none --sparse "$GODOT_REACT_UI_REPOSITORY" "$WORK/godot-react-ui"
		git -C "$WORK/godot-react-ui" sparse-checkout set engine/stock/patches
	fi
	rm -rf "$GODOTJS"
	mkdir -p "$GODOTJS"
	git -C "$GODOTJS" init --quiet
	git -C "$GODOTJS" fetch --quiet --depth 1 "$GODOTJS_REPOSITORY" "$GODOTJS_COMMIT"
	git -C "$GODOTJS" checkout --quiet FETCH_HEAD
	for patch in "$PATCHES"/*.patch "$SCRIPT_DIR"/godotjs_patches/*.patch; do
		git -C "$GODOTJS" apply "$patch"
	done
	(cd "$GODOTJS" && npx --yes "$GODOTJS_PNPM" install --frozen-lockfile && npx --yes "$GODOTJS_PNPM" build)
	echo "$GODOT_COMMIT $GODOTJS_COMMIT $GODOT_REACT_UI_TAG $PATCHES_SHA" >"$SOURCES_READY"
fi

if [[ $(git -C "$GODOT" rev-parse HEAD) != "$GODOT_COMMIT" || $(cut -d' ' -f4 "$SOURCES_READY") != "$PATCHES_SHA" ]]; then
	echo "$WORK does not match GODOT_COMMIT or godotjs_patches/; delete it and run again." >&2
	exit 1
fi

cd "$GODOT"
# build_godot.sh --release's flags, without warnings=extra werror=yes: V8's
# headers warn.
scons platform=linuxbsd target=template_release production=yes skip_js_runtime=yes
# godot-react-ui's EDITOR_FLAGS.
scons platform=linuxbsd target=editor arch=x86_64 module_text_server_fb_enabled=yes skip_js_runtime=yes accesskit=no

mkdir -p "$OUTPUT/templates" "$OUTPUT/editors"
TEMPLATE="$OUTPUT/templates/godotjs_template_release.x86_64"
EDITOR="$OUTPUT/editors/godotjs_editor.x86_64"
cp bin/godot.linuxbsd.template_release.x86_64 "$TEMPLATE"
cp bin/godot.linuxbsd.editor.x86_64 "$EDITOR"
# A self-contained editor keeps its settings beside it, not in the user's.
touch "$OUTPUT/editors/_sc_"
for binary in "$TEMPLATE" "$EDITOR"; do
	sha256sum "$binary" | cut -d' ' -f1 >"$binary.sha256"
	echo "Built $binary"
done
