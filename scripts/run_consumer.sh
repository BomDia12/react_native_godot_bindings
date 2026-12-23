#!/usr/bin/env bash
# Creates a consumer project the way a developer would, from the published
# godot-react-native package when scripts/package_npm.sh has built it and from
# the source tree otherwise, then runs it from a bundle file and from Metro.
# GODOT_EDITOR picks the editor, which defaults to the development editor.
# RN_CONSUMER_TEMPLATES names a templates .tpz that the project is also
# exported and run with. With --extension <bin dir>, the project runs on the
# official editor with React Native's GDExtension and is also exported and run
# with the official templates that fetch_godot_release.sh downloads.
# RN_CONSUMER_PROJECT names a directory to only create the project in.
set -euo pipefail
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")
# shellcheck source=select_godot.sh
source "$SCRIPT_DIR/select_godot.sh" "$@"
if [[ -z $EXTENSION_BIN && -n ${GODOT_EDITOR:-} ]]; then
	GODOT_BINARY=$(realpath "$GODOT_EDITOR")
fi
if [[ ! -x "$GODOT_BINARY" ]]; then
	echo "Build the pinned dev editor or set GODOT_EDITOR before running the consumer check." >&2
	exit 1
fi
if [[ -n "${RN_CONSUMER_TEMPLATES:-}" ]]; then
	RN_CONSUMER_TEMPLATES=$(realpath "$RN_CONSUMER_TEMPLATES")
fi
LOG_DIR="$REPO_ROOT/artifacts/smoke-logs"
PUBLISHED_PACKAGE="$REPO_ROOT/artifacts/godot-react-native.tgz"
PROJECT_DIR=${RN_CONSUMER_PROJECT:-$(mktemp -d)}
PACKAGE_DIR=$(mktemp -d)
trap 'rm -rf "$PACKAGE_DIR"; [[ -n ${RN_CONSUMER_PROJECT:-} ]] || rm -rf "$PROJECT_DIR"' EXIT
mkdir -p "$LOG_DIR"
export GODOT_EDITOR=$GODOT_BINARY

check() {
	local test_id=$1 allowlist=$2
	shift 2
	set +e
	(cd "$PROJECT_DIR/react_native" && timeout 300s npx react-native run-godot "$@" -- --headless --audio-driver Dummy --script res://consumer_check.gd) > "$LOG_DIR/$test_id.log" 2>&1
	local run_exit=$?
	set -e
	python3 "$SCRIPT_DIR/check_baseline_log.py" --log "$LOG_DIR/$test_id.log" --allowlist "$allowlist" --exit-code "$run_exit" --test-id consumer
}

# Without Metro running, a project that uses the developer server loads the
# bundle file that the previous check built.
check_fallback() {
	set +e
	timeout 300s "$GODOT_BINARY" --path "$PROJECT_DIR" --headless --audio-driver Dummy --script res://consumer_check.gd > "$LOG_DIR/consumer-fallback.log" 2>&1
	local run_exit=$?
	set -e
	python3 "$SCRIPT_DIR/check_baseline_log.py" --log "$LOG_DIR/consumer-fallback.log" --allowlist "$SCRIPT_DIR/consumer_expected_warnings.txt" --exit-code "$run_exit" --test-id consumer
}

if [[ -f "$PUBLISHED_PACKAGE" ]]; then
	tar -xzf "$PUBLISHED_PACKAGE" -C "$PACKAGE_DIR"
	PACKAGE_ROOT="$PACKAGE_DIR/package"
else
	PACKAGE_ROOT="$REPO_ROOT/packages/godot-react-native"
fi
node "$PACKAGE_ROOT/cli/init.cjs" --path "$PROJECT_DIR" > "$LOG_DIR/consumer-init.log" 2>&1
if [[ -f "$PUBLISHED_PACKAGE" && ! -f "$PROJECT_DIR/react_native/node_modules/godot-react-native/godot-platform.json" ]]; then
	echo "The consumer project's godot-react-native has no godot-platform.json." >&2
	exit 1
fi
cp "$SCRIPT_DIR/consumer_check.gd" "$PROJECT_DIR/"
install_extension "$PROJECT_DIR"
# Autolinking copies and enables a script library's addon, whose autoload
# registers the module that consumer_check.gd calls from JavaScript.
(cd "$PROJECT_DIR/react_native" && npm install --silent "$REPO_ROOT/samples/libraries/godot-react-native-script-example" && npx react-native autolink-godot) > "$LOG_DIR/consumer-autolink.log" 2>&1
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
sed -i '/^\[react_native\]$/a bundle/segments=PackedStringArray("consumer_segment")' "$PROJECT_DIR/project.godot"
# A component contract makes the build generate its props type, registry and
# component, which the template must type-check with.
mkdir -p "$PROJECT_DIR/react_native/contracts"
cp "$SCRIPT_DIR/consumer_contract.tres" "$PROJECT_DIR/react_native/contracts/Scoreboard.tres"
(cd "$PROJECT_DIR/react_native" && npx react-native build-godot > "$LOG_DIR/consumer-build.log" 2>&1)
# Contract generation and plugin toggling run the editor, which must quit cleanly.
if grep -qE "ERROR:|A Thread object is being destroyed" "$LOG_DIR/consumer-autolink.log" "$LOG_DIR/consumer-build.log"; then
	echo "The editor tooling runs reported errors; see $LOG_DIR/consumer-autolink.log and $LOG_DIR/consumer-build.log." >&2
	exit 1
fi
if [[ ! -f "$PROJECT_DIR/react_native/components/Scoreboard.tsx" ]]; then
	echo "The build did not generate the contract's component." >&2
	exit 1
fi
(cd "$PROJECT_DIR/react_native" && npx tsc --noEmit)
"$GODOT_BINARY" --headless --editor --import --path "$PROJECT_DIR" > "$LOG_DIR/consumer-import.log" 2>&1
if [[ -n ${RN_CONSUMER_PROJECT:-} ]]; then
	exit 0
fi
check consumer-file /dev/null --no-packager
check_fallback
RN_CONSUMER_EXPECT_METRO=1 check consumer-metro "$REPO_ROOT/tests/view-text/smoke/tests/dev_server/expected-warnings.txt"

# An export builds the release bundle into a pack that runs without the
# JavaScript project.
cp "$SCRIPT_DIR/consumer_export_presets.cfg" "$PROJECT_DIR/export_presets.cfg"
"$GODOT_BINARY" --headless --path "$PROJECT_DIR" --export-pack Linux "$PACKAGE_DIR/game.pck" > "$LOG_DIR/consumer-export.log" 2>&1
if grep -q "BUG: File queued for import" "$LOG_DIR/consumer-export.log"; then
	echo "The consumer export reported problems; see $LOG_DIR/consumer-export.log." >&2
	exit 1
fi
# A pack holds no native libraries, and the editor looks for the extension's
# below the directory it runs the pack from.
if [[ -n $EXTENSION_BIN ]]; then
	mkdir -p "$PACKAGE_DIR/addons/react_native"
	cp -r "$PROJECT_DIR/addons/react_native/bin" "$PACKAGE_DIR/addons/react_native/"
fi
set +e
(cd "$PACKAGE_DIR" && timeout 300s "$GODOT_BINARY" --headless --audio-driver Dummy --main-pack game.pck --react-native-no-dev-server --script res://consumer_check.gd) > "$LOG_DIR/consumer-export-run.log" 2>&1
RUN_EXIT=$?
set -e
python3 "$SCRIPT_DIR/check_baseline_log.py" --log "$LOG_DIR/consumer-export-run.log" --exit-code "$RUN_EXIT" --test-id consumer

# Export templates ignore --script, so the exported game starts the check as
# its main loop. Editor runs don't read the .template override.
if [[ -n "${RN_CONSUMER_TEMPLATES:-}" || -n $EXTENSION_BIN ]]; then
	export XDG_DATA_HOME="$PACKAGE_DIR/data"
	if [[ -n $EXTENSION_BIN ]]; then
		mkdir -p "$XDG_DATA_HOME/godot/export_templates"
		OFFICIAL_TEMPLATES="$REPO_ROOT/artifacts/godot-release/templates"
		ln -s "$OFFICIAL_TEMPLATES" "$XDG_DATA_HOME/godot/export_templates/$(cat "$OFFICIAL_TEMPLATES/version.txt")"
	elif ! (cd "$PROJECT_DIR/react_native" && npx react-native install-godot-templates --file "$RN_CONSUMER_TEMPLATES") > "$LOG_DIR/consumer-templates.log" 2>&1; then
		echo "Installing the export templates failed; see $LOG_DIR/consumer-templates.log." >&2
		exit 1
	fi
	sed -i '/^\[application\]$/a run/main_loop_type.template="ConsumerCheck"' "$PROJECT_DIR/project.godot"
	for template in debug release; do
		EXPORT_DIR="$PACKAGE_DIR/export-$template"
		mkdir "$EXPORT_DIR"
		if ! "$GODOT_BINARY" --headless --path "$PROJECT_DIR" "--export-$template" Linux "$EXPORT_DIR/game.x86_64" > "$LOG_DIR/consumer-export-$template.log" 2>&1; then
			echo "The $template export failed; see $LOG_DIR/consumer-export-$template.log." >&2
			exit 1
		fi
		EXPECTED_FILES=$'game.pck\ngame.x86_64'
		if [[ -n $EXTENSION_BIN ]]; then
			EXPECTED_FILES+=$'\n'"libreact_native.linux.template_$template.x86_64.so"
		fi
		if [[ $(ls "$EXPORT_DIR") != "$EXPECTED_FILES" ]]; then
			echo "The $template export should hold exactly ${EXPECTED_FILES//$'\n'/, }; see $LOG_DIR/consumer-export-$template.log." >&2
			exit 1
		fi
		set +e
		(cd "$EXPORT_DIR" && timeout 300s ./game.x86_64 --headless --audio-driver Dummy) > "$LOG_DIR/consumer-export-$template-run.log" 2>&1
		RUN_EXIT=$?
		set -e
		# Only debug exports look for Metro, which isn't running.
		ALLOWLIST=/dev/null
		if [[ $template == debug ]]; then
			ALLOWLIST="$SCRIPT_DIR/consumer_expected_warnings.txt"
		fi
		python3 "$SCRIPT_DIR/check_baseline_log.py" --log "$LOG_DIR/consumer-export-$template-run.log" --allowlist "$ALLOWLIST" --exit-code "$RUN_EXIT" --test-id consumer
	done
fi

# An export whose bundle doesn't build fails.
echo 'export default (;' >> "$PROJECT_DIR/react_native/index.js"
if "$GODOT_BINARY" --headless --path "$PROJECT_DIR" --export-pack Linux "$PACKAGE_DIR/broken.pck" > "$LOG_DIR/consumer-export-broken.log" 2>&1 \
	|| ! grep -q "The React Native release bundle could not be built" "$LOG_DIR/consumer-export-broken.log"; then
	echo "An export whose bundle failed to build didn't fail for that reason; see $LOG_DIR/consumer-export-broken.log." >&2
	exit 1
fi
