#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")
# shellcheck source=select_godot.sh
source "$SCRIPT_DIR/select_godot.sh"
mkdir -p "$REPO_ROOT/artifacts/smoke-logs"
trap 'uninstall_extension "$REPO_ROOT/tests/game-ui"; uninstall_extension "$REPO_ROOT/tests/view-text"' EXIT
install_extension "$REPO_ROOT/tests/game-ui"
install_extension "$REPO_ROOT/tests/view-text"
# Runs one smoke scene with a display: Xvfb unless one is ready.
run_display() {
    local PROJECT=$1 SCENE=$2 TEST_ID=$3
    local DISPLAY_LOG="$REPO_ROOT/artifacts/smoke-logs/$TEST_ID-display.log"
    local COMMAND=("$GODOT_EDITOR" --path "$REPO_ROOT/tests/$PROJECT" --rendering-method gl_compatibility --rendering-driver opengl3 --audio-driver Dummy "$SCENE")
    set +e
    if [[ ${COMPONENT_DISPLAY_READY:-0} == 1 ]]; then
        timeout 90s "${COMMAND[@]}" > "$DISPLAY_LOG" 2>&1
    else
        command -v xvfb-run >/dev/null || { echo "Install Xvfb to run the native display gate." >&2; exit 1; }
        LIBGL_ALWAYS_SOFTWARE=1 timeout 90s xvfb-run -a -s '-screen 0 1280x960x24 -nolisten tcp' "${COMMAND[@]}" > "$DISPLAY_LOG" 2>&1
    fi
    local DISPLAY_EXIT=$?
    set -e
    python3 "$SCRIPT_DIR/check_baseline_log.py" --log "$DISPLAY_LOG" --allowlist "$REPO_ROOT/tests/game-ui/smoke/visual/expected-warnings.txt" --exit-code "$DISPLAY_EXIT" --test-id "$TEST_ID"
}

for CASE in component_contracts presentations theme_geometry; do
    run_display game-ui "res://smoke/tests/$CASE/SmokeMain.tscn" "game-${CASE//_/-}"
done
# Synchronous calls answered before each frame draws need frames that draw.
run_display view-text res://smoke/tests/js_thread/JSThread.tscn js-thread
# Events reach JavaScript before each frame draws, which needs frames that draw.
run_display view-text res://smoke/tests/pressable_interaction/SmokeMain.tscn pressable-interaction
# Frames wait for the React work they started before they draw.
run_display view-text res://smoke/tests/frame_wait/SmokeMain.tscn frame-wait
# Controls with their own minimum size take React's layout below and above it.
run_display view-text res://smoke/tests/native_sizing/NativeSizing.tscn native-sizing
# Text in several spans draws glyph by glyph, which only a display run draws.
run_display view-text res://smoke/tests/glyph_offsets/GlyphOffsets.tscn glyph-offsets
# Color glyphs keep their pictures in bold and italic text.
run_display view-text res://smoke/tests/color_glyphs/ColorGlyphs.tscn color-glyphs
# Copied text leaves out the views inside it, which needs a clipboard.
run_display view-text res://smoke/tests/text_layout/TextLayout.tscn text-layout
# Only a display has a safe area.
run_display view-text res://smoke/tests/safe_area/SafeArea.tscn safe-area
# Draw calls, and rows that leave the renderer, need frames that draw.
run_display view-text res://smoke/tests/draw_batches/DrawBatches.tscn draw-batches
# Text looks like a Label's, which takes frames that draw.
run_display view-text res://smoke/tests/reference/Reference.tscn reference
