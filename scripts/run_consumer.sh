#!/usr/bin/env bash
# Creates a consumer project outside the repository the way a developer would, with npx from
# the npm package and addon archive that scripts/package_addon.py and scripts/package_npm.sh
# wrote, then builds it, runs it from a bundle file and from Metro, edits it, and exports it
# with the official templates that scripts/fetch_godot_release.sh downloads.
# GODOT_EDITOR picks the editor, which defaults to the official one the CLI downloads.
# RN_CONSUMER_PROJECT names a directory to only create the project in, for Linux and Android.
# Usage: scripts/run_consumer.sh [release dir]
set -euo pipefail
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")
RELEASE_DIR=$(realpath "${1:-$REPO_ROOT/artifacts/release}")
PACKAGE=$(find "$RELEASE_DIR" -name 'godot-react-native-*.tgz' -print -quit)
if [[ -z $PACKAGE ]]; then
	echo "$RELEASE_DIR has no npm package. Run scripts/package_addon.py and scripts/package_npm.sh." >&2
	exit 1
fi
LOG_DIR="$REPO_ROOT/artifacts/smoke-logs"
PROJECT_DIR=${RN_CONSUMER_PROJECT:-$(mktemp -d)}
TARGETS=(linux ${RN_CONSUMER_PROJECT:+android})
PACKAGE_DIR=$(mktemp -d)
trap 'rm -rf "$PACKAGE_DIR"; [[ -n ${RN_CONSUMER_PROJECT:-} ]] || rm -rf "$PROJECT_DIR"' EXIT
mkdir -p "$LOG_DIR"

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

if ! (cd "$PROJECT_DIR" && npx --yes --package="$PACKAGE" godot-react-native --package "$PACKAGE" --addon "$RELEASE_DIR" --targets "$(IFS=,; echo "${TARGETS[*]}")") > "$LOG_DIR/consumer-init.log" 2>&1; then
	echo "Creating the project failed; see $LOG_DIR/consumer-init.log." >&2
	exit 1
fi
GODOT_BINARY=$(sed -n 's/^Godot editor: //p' "$LOG_DIR/consumer-init.log")
if ! diff <(for target in "${TARGETS[@]}"; do unzip -Z1 "$RELEASE_DIR"/react_native-[0-9]*-"$target".zip; done | sort -u) <(cd "$PROJECT_DIR" && find addons -type f | sort); then
	echo "The project's addon doesn't hold the files of the release's archives." >&2
	exit 1
fi
cp "$SCRIPT_DIR/consumer_check.gd" "$PROJECT_DIR/"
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
mkdir -p "$PACKAGE_DIR/addons/react_native"
cp -r "$PROJECT_DIR/addons/react_native/bin" "$PACKAGE_DIR/addons/react_native/"
set +e
(cd "$PACKAGE_DIR" && timeout 300s "$GODOT_BINARY" --headless --audio-driver Dummy --main-pack game.pck --react-native-no-dev-server --script res://consumer_check.gd) > "$LOG_DIR/consumer-export-run.log" 2>&1
RUN_EXIT=$?
set -e
python3 "$SCRIPT_DIR/check_baseline_log.py" --log "$LOG_DIR/consumer-export-run.log" --exit-code "$RUN_EXIT" --test-id consumer

# Export templates ignore --script, so the exported game starts the check as
# its main loop. Editor runs don't read the .template override.
"$SCRIPT_DIR/fetch_godot_release.sh" > /dev/null
mkdir "$PACKAGE_DIR/templates"
ln -s "$REPO_ROOT"/artifacts/godot-release/templates/{version.txt,linux_*} "$PACKAGE_DIR/templates/"
python3 -m zipfile -c "$PACKAGE_DIR/templates.tpz" "$PACKAGE_DIR/templates"
export XDG_DATA_HOME="$PACKAGE_DIR/data"
if ! (cd "$PROJECT_DIR/react_native" && npx react-native install-godot-templates --file "$PACKAGE_DIR/templates.tpz") > "$LOG_DIR/consumer-templates.log" 2>&1; then
	echo "Installing the export templates failed; see $LOG_DIR/consumer-templates.log." >&2
	exit 1
fi
rm "$PACKAGE_DIR/templates.tpz"
sed -i '/^\[application\]$/a run/main_loop_type.template="ConsumerCheck"' "$PROJECT_DIR/project.godot"
for template in debug release; do
	EXPORT_DIR="$PACKAGE_DIR/export-$template"
	mkdir "$EXPORT_DIR"
	if ! "$GODOT_BINARY" --headless --path "$PROJECT_DIR" "--export-$template" Linux "$EXPORT_DIR/game.x86_64" > "$LOG_DIR/consumer-export-$template.log" 2>&1; then
		echo "The $template export failed; see $LOG_DIR/consumer-export-$template.log." >&2
		exit 1
	fi
	EXPECTED_FILES=$'game.pck\ngame.x86_64\n'"libreact_native.linux.template_$template.x86_64.so"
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

# An export whose bundle doesn't build fails.
echo 'export default (;' >> "$PROJECT_DIR/react_native/index.js"
if "$GODOT_BINARY" --headless --path "$PROJECT_DIR" --export-pack Linux "$PACKAGE_DIR/broken.pck" > "$LOG_DIR/consumer-export-broken.log" 2>&1 \
	|| ! grep -q "The React Native release bundle could not be built" "$LOG_DIR/consumer-export-broken.log"; then
	echo "An export whose bundle failed to build didn't fail for that reason; see $LOG_DIR/consumer-export-broken.log." >&2
	exit 1
fi
