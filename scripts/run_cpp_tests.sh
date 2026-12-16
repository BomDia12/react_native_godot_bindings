#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")
GODOT_SOURCE_DIR=${GODOT_SOURCE_DIR:-"$REPO_ROOT/godot"}

mapfile -t GODOT_BINARIES < <(find "$GODOT_SOURCE_DIR/bin" -maxdepth 1 -type f -name 'godot.linuxbsd.editor.*.react_native' -perm -u+x -print | sort)
DEV_BINARIES=()
for binary in "${GODOT_BINARIES[@]}"; do
	if [[ $binary == *.editor.dev.* ]]; then
		DEV_BINARIES+=("$binary")
	fi
done

if [[ ${#DEV_BINARIES[@]} -eq 1 ]]; then
	GODOT_BINARY=${DEV_BINARIES[0]}
elif [[ ${#GODOT_BINARIES[@]} -eq 1 ]]; then
	GODOT_BINARY=${GODOT_BINARIES[0]}
else
	echo "Expected one Godot dev editor executable, found ${#DEV_BINARIES[@]} among ${#GODOT_BINARIES[@]} editor binaries" >&2
	exit 1
fi

LOG=$(mktemp)
# Godot's test harness creates editor project data in the working directory.
WORK_DIR=$(mktemp -d)
trap 'rm -rf "$LOG" "$WORK_DIR"' EXIT
GODOT_BINARY=$(realpath "$GODOT_BINARY")
export RN_TEST_FONTS="$REPO_ROOT/samples/game-ui/assets"
cd "$WORK_DIR"
set +e
"$GODOT_BINARY" --headless --test --test-case='[ReactNativeBindings]*' "$@" 2>&1 | tee "$LOG"
TEST_EXIT=${PIPESTATUS[0]}
set -e

# Godot reports what tests leave behind only after they pass, at exit.
LEAKS=$(grep -E 'ObjectDB instances? (were|was) leaked at exit|RID allocations of type .* were leaked at exit|resources still in use at exit' "$LOG" || true)
if [[ -n $LEAKS ]]; then
	echo "The module unit tests leaked at exit:" >&2
	echo "$LEAKS" >&2
	exit 1
fi
# Sanitizer reports in Godot and vendored code don't fail the run, as in
# Godot's CI; reports that involve the module's own code do.
python3 "$SCRIPT_DIR/check_sanitizer_log.py" "$LOG"
exit "$TEST_EXIT"
