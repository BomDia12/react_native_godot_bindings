#!/usr/bin/env bash
# Creates a consumer project outside the repository the way a developer would, with npx from
# the npm package and addon archive that scripts/package_addon.py and scripts/package_npm.sh
# wrote, then builds it, runs it from a bundle file and from Metro, edits it, and exports it
# with the official templates that scripts/fetch_godot_release.sh downloads.
# Runs on Linux, macOS and Windows (Git Bash), so it keeps to Bash 3.2 and to what GNU's and
# BSD's tools share.
# --published downloads the addon from the release that the package names, as its users do,
# and a preview's package too. The release directory then only says what to expect.
# GODOT_EDITOR picks the editor, which defaults to the official one the CLI downloads.
# RN_CONSUMER_PROJECT names a directory to only create the project in, for the host and Android,
# or iOS on macOS.
# Usage: scripts/run_consumer.sh [--published] [release dir]
set -euo pipefail

PYTHON=python3
case "$OSTYPE" in
	msys | cygwin)
		PYTHON=python
		HOST=windows PRESET="Windows Desktop" GAME=game.exe TEMPLATES='windows_*'
		;;
	darwin*) HOST=macos PRESET=macOS GAME=game.app TEMPLATES=macos.zip ;;
	linux*) HOST=linux PRESET=Linux GAME=game.x86_64 TEMPLATES='linux_*' ;;
	*)
		echo "Godot has no editor for this system: $OSTYPE." >&2
		exit 1
		;;
esac

# Windows programs take C:/ paths, and Metro needs them without shortened names.
native_path() {
	if [[ $HOST == windows ]]; then cygpath -m -l "$1"; else echo "$1"; fi
}

PUBLISHED=false
if [[ ${1:-} == --published ]]; then
	PUBLISHED=true
	shift
fi
SCRIPT_DIR=$(native_path "$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)")
REPO_ROOT=$(dirname "$SCRIPT_DIR")
RELEASE_DIR=$(native_path "$(CDPATH= cd -- "${1:-$REPO_ROOT/artifacts/release}" && pwd)")
PACKAGE=$(find "$RELEASE_DIR" -name 'godot-react-native-*.tgz' | head -n 1)
if [[ -z $PACKAGE ]]; then
	echo "$RELEASE_DIR has no npm package. Run scripts/package_addon.py and scripts/package_npm.sh." >&2
	exit 1
fi

# The files of an export, by their path in its directory.
expected_export() {
	case "$HOST" in
		linux) printf '%s\n' game.pck game.x86_64 "libreact_native.linux.template_$1.x86_64.so" ;;
		windows) printf '%s\n' game.exe game.pck libc++.dll "libreact_native.windows.template_$1.x86_64.dll" libunwind.dll libwinpthread-1.dll ;;
		macos) echo "game.app/Contents/Frameworks/libreact_native.macos.template_$1.universal.dylib" ;;
	esac
}

# An app bundle also holds Godot's own files, so on macOS only the libraries count.
exported_files() {
	if [[ $HOST == macos ]]; then
		(cd "$1" && find game.app/Contents/Frameworks -type f | LC_ALL=C sort)
	else
		(cd "$1" && find . -type f | sed 's|^\./||' | LC_ALL=C sort)
	fi
}

exported_game() {
	if [[ $HOST == macos ]]; then
		find "$1/game.app/Contents/MacOS" -type f
	else
		echo "$1/$GAME"
	fi
}

LOG_DIR="$REPO_ROOT/artifacts/smoke-logs"
PROJECT_DIR=$(native_path "${RN_CONSUMER_PROJECT:-$(mktemp -d)}")
MOBILE=android
if [[ $HOST == macos ]]; then
	MOBILE=ios
fi
TARGETS=("$HOST" ${RN_CONSUMER_PROJECT:+$MOBILE})
PACKAGE_DIR=$(native_path "$(mktemp -d)")
trap 'rm -rf "$PACKAGE_DIR" || true; [[ -n ${RN_CONSUMER_PROJECT:-} ]] || rm -rf "$PROJECT_DIR" || true' EXIT
mkdir -p "$LOG_DIR"
NO_WARNINGS="$PACKAGE_DIR/no-warnings.txt"
touch "$NO_WARNINGS"

# macOS has no timeout command. Runs a command in this directory with its output in a log.
run_logged() {
	"$PYTHON" "$SCRIPT_DIR/run_logged.py" "$@"
}

check_log() {
	local log=$1 allowlist=$2 run_exit=$3
	"$PYTHON" "$SCRIPT_DIR/check_baseline_log.py" --log "$log" --allowlist "$allowlist" --exit-code "$run_exit" --test-id consumer
}

check() {
	local log="$LOG_DIR/$1.log" allowlist=$2 run_exit=0
	shift 2
	(cd "$PROJECT_DIR/react_native" && run_logged "$log" npx react-native run-godot "$@" -- --headless --audio-driver Dummy --script res://consumer_check.gd) || run_exit=$?
	check_log "$log" "$allowlist" "$run_exit"
}

# Without Metro running, a project that uses the developer server loads the
# bundle file that the previous check built.
check_fallback() {
	local log="$LOG_DIR/consumer-fallback.log" run_exit=0
	run_logged "$log" "$GODOT_BINARY" --path "$PROJECT_DIR" --headless --audio-driver Dummy --script res://consumer_check.gd || run_exit=$?
	check_log "$log" "$SCRIPT_DIR/consumer_expected_warnings.txt" "$run_exit"
}

# Adds a line below a section of project.godot.
add_setting() {
	awk -v section="[$1]" -v setting="$2" '{ print } $0 == section { print setting }' "$PROJECT_DIR/project.godot" > "$PACKAGE_DIR/project.godot"
	cp "$PACKAGE_DIR/project.godot" "$PROJECT_DIR/project.godot"
}

INIT_OPTIONS=(--targets "$(IFS=,; echo "${TARGETS[*]}")")
if [[ $PUBLISHED == false ]]; then
	INIT_OPTIONS+=(--package "$PACKAGE" --addon "$RELEASE_DIR")
elif [[ $(basename "$PACKAGE") != *.g*.tgz ]]; then
	# A release reaches npm after this check.
	INIT_OPTIONS+=(--package "$PACKAGE")
fi
if ! (cd "$PROJECT_DIR" && npx --yes --package="$PACKAGE" godot-react-native "${INIT_OPTIONS[@]}") > "$LOG_DIR/consumer-init.log" 2>&1; then
	echo "Creating the project failed; see $LOG_DIR/consumer-init.log." >&2
	exit 1
fi
GODOT_BINARY=$(sed -n 's/^Godot editor: //p' "$LOG_DIR/consumer-init.log")
for target in "${TARGETS[@]}"; do
	"$PYTHON" -c 'import sys, zipfile; sys.stdout.buffer.write("".join(name + "\n" for name in zipfile.ZipFile(sys.argv[1]).namelist()).encode())' "$RELEASE_DIR"/react_native-[0-9]*-"$target".zip
done | LC_ALL=C sort -u > "$PACKAGE_DIR/released-files.txt"
(cd "$PROJECT_DIR" && find addons -type f | LC_ALL=C sort) > "$PACKAGE_DIR/installed-files.txt"
if ! diff "$PACKAGE_DIR/released-files.txt" "$PACKAGE_DIR/installed-files.txt"; then
	echo "The project's addon doesn't hold the files of the release's archives." >&2
	exit 1
fi
cp "$SCRIPT_DIR/consumer_check.gd" "$PROJECT_DIR/"
# Autolinking copies and enables a script library's addon, whose autoload
# registers the module that consumer_check.gd calls from JavaScript.
(cd "$PROJECT_DIR/react_native" && npm install --silent --install-links "$REPO_ROOT/samples/libraries/godot-react-native-script-example" && npx react-native autolink-godot) > "$LOG_DIR/consumer-autolink.log" 2>&1
cat >> "$PROJECT_DIR/react_native/index.js" <<'JS'
import {getGodotModule} from 'godot-react-native/modules';
import 'godot-react-native-script-example';

global.__consumerScore = () => getGodotModule('Scoreboard').call('add', 1);
JS
# A startup segment's component has to mount however the project runs: from a
# bundle file, from Metro, and from an exported pack.
cat > "$PROJECT_DIR/react_native/consumer_segment.js" <<'JS'
import React from 'react';
import {AppRegistry, Text} from 'react-native';

AppRegistry.registerComponent('ConsumerSegment', () => () => <Text>Consumer segment</Text>);
JS
add_setting react_native 'bundle/segments=PackedStringArray("consumer_segment")'
# A component contract makes the build generate its props type, registry and
# component, which the template must type-check with.
mkdir -p "$PROJECT_DIR/react_native/contracts"
cp "$SCRIPT_DIR/consumer_contract.tres" "$PROJECT_DIR/react_native/contracts/Scoreboard.tres"
(cd "$PROJECT_DIR/react_native" && npx react-native build-godot > "$LOG_DIR/consumer-build.log" 2>&1)
(cd "$PROJECT_DIR/react_native" && npx react-native run-godot --editor --no-packager -- --headless --quit) > "$LOG_DIR/consumer-editor.log" 2>&1
# Contract generation, plugin toggling and importing run the editor, which must quit cleanly.
if grep -qE "ERROR:|A Thread object is being destroyed" "$LOG_DIR"/consumer-{autolink,build,editor}.log; then
	echo "The editor runs reported errors; see $LOG_DIR/consumer-autolink.log, consumer-build.log and consumer-editor.log." >&2
	exit 1
fi
if [[ ! -f "$PROJECT_DIR/react_native/components/Scoreboard.tsx" ]]; then
	echo "The build did not generate the contract's component." >&2
	exit 1
fi
(cd "$PROJECT_DIR/react_native" && npx tsc --noEmit)
if [[ -n ${RN_CONSUMER_PROJECT:-} ]]; then
	exit 0
fi
check consumer-file "$NO_WARNINGS" --no-packager
check_fallback
RN_CONSUMER_EXPECT_METRO=1 check consumer-metro "$REPO_ROOT/tests/view-text/smoke/tests/dev_server/expected-warnings.txt"

# An export builds the release bundle into a pack that runs without the
# JavaScript project.
if [[ $HOST == macos ]]; then
	printf '\n[rendering]\n\ntextures/vram_compression/import_etc2_astc=true\n' >> "$PROJECT_DIR/project.godot"
fi
cp "$SCRIPT_DIR/consumer_export_presets.cfg" "$PROJECT_DIR/export_presets.cfg"
"$GODOT_BINARY" --headless --path "$PROJECT_DIR" --export-pack "$PRESET" "$PACKAGE_DIR/game.pck" > "$LOG_DIR/consumer-export.log" 2>&1
if grep -q "BUG: File queued for import" "$LOG_DIR/consumer-export.log"; then
	echo "The consumer export reported problems; see $LOG_DIR/consumer-export.log." >&2
	exit 1
fi
# A pack holds no native libraries, and the editor looks for the extension's
# below the directory it runs the pack from.
mkdir -p "$PACKAGE_DIR/addons/react_native"
cp -R "$PROJECT_DIR/addons/react_native/bin" "$PACKAGE_DIR/addons/react_native/"
RUN_EXIT=0
(cd "$PACKAGE_DIR" && run_logged "$LOG_DIR/consumer-export-run.log" "$GODOT_BINARY" --headless --audio-driver Dummy --main-pack game.pck --react-native-no-dev-server --script res://consumer_check.gd) || RUN_EXIT=$?
check_log "$LOG_DIR/consumer-export-run.log" "$NO_WARNINGS" "$RUN_EXIT"

# Export templates ignore --script, so the exported game starts the check as
# its main loop. Editor runs don't read the .template override.
"$SCRIPT_DIR/fetch_godot_release.sh" > /dev/null
"$PYTHON" - "$REPO_ROOT/artifacts/godot-release/templates" "$TEMPLATES" "$PACKAGE_DIR/templates.tpz" <<'PY'
import sys
import zipfile
from pathlib import Path

templates, pattern, archive = sys.argv[1:]
with zipfile.ZipFile(archive, "w") as output:
    for file in [Path(templates, "version.txt"), *Path(templates).glob(pattern)]:
        output.write(file, f"templates/{file.name}")
PY
# The templates install into Godot's data folder, which stays out of the developer's own.
DATA_DIR="$PACKAGE_DIR/data"
mkdir -p "$DATA_DIR"
case "$HOST" in
	linux) export XDG_DATA_HOME="$DATA_DIR" ;;
	windows)
		mkdir "$DATA_DIR/npm"
		export APPDATA="$DATA_DIR"
		;;
	macos)
		export XDG_CACHE_HOME="${XDG_CACHE_HOME:-$HOME/.cache}"
		export HOME="$DATA_DIR"
		;;
esac
if ! (cd "$PROJECT_DIR/react_native" && npx react-native install-godot-templates --file "$PACKAGE_DIR/templates.tpz") > "$LOG_DIR/consumer-templates.log" 2>&1; then
	echo "Installing the export templates failed; see $LOG_DIR/consumer-templates.log." >&2
	exit 1
fi
rm "$PACKAGE_DIR/templates.tpz"
add_setting application 'run/main_loop_type.template="ConsumerCheck"'
for template in debug release; do
	EXPORT_DIR="$PACKAGE_DIR/export-$template"
	mkdir "$EXPORT_DIR"
	if ! "$GODOT_BINARY" --headless --path "$PROJECT_DIR" "--export-$template" "$PRESET" "$EXPORT_DIR/$GAME" > "$LOG_DIR/consumer-export-$template.log" 2>&1; then
		echo "The $template export failed; see $LOG_DIR/consumer-export-$template.log." >&2
		exit 1
	fi
	EXPECTED_FILES=$(expected_export "$template")
	if [[ $(exported_files "$EXPORT_DIR") != "$EXPECTED_FILES" ]]; then
		echo "The $template export should hold exactly ${EXPECTED_FILES//$'\n'/, }; see $LOG_DIR/consumer-export-$template.log." >&2
		exit 1
	fi
	RUN_EXIT=0
	(cd "$EXPORT_DIR" && run_logged "$LOG_DIR/consumer-export-$template-run.log" "$(exported_game "$EXPORT_DIR")" --headless --audio-driver Dummy) || RUN_EXIT=$?
	# Only debug exports look for Metro, which isn't running.
	ALLOWLIST=$NO_WARNINGS
	if [[ $template == debug ]]; then
		ALLOWLIST="$SCRIPT_DIR/consumer_expected_warnings.txt"
	fi
	check_log "$LOG_DIR/consumer-export-$template-run.log" "$ALLOWLIST" "$RUN_EXIT"
done

# An export whose bundle doesn't build fails.
echo 'export default (;' >> "$PROJECT_DIR/react_native/index.js"
if "$GODOT_BINARY" --headless --path "$PROJECT_DIR" --export-pack "$PRESET" "$PACKAGE_DIR/broken.pck" > "$LOG_DIR/consumer-export-broken.log" 2>&1 \
	|| ! grep -q "The React Native release bundle could not be built" "$LOG_DIR/consumer-export-broken.log"; then
	echo "An export whose bundle failed to build didn't fail for that reason; see $LOG_DIR/consumer-export-broken.log." >&2
	exit 1
fi
