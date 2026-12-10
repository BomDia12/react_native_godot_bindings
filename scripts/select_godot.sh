# Sourced with a check's arguments after it sets SCRIPT_DIR and REPO_ROOT.
# Sets GODOT_BINARY to the dev editor with the module built in, unless the
# check set GODOT_BINARY first, or, given --extension <bin dir>, to the official
# editor (GODOT_EDITOR, or the one fetch_godot_release.sh downloads) with React
# Native's GDExtension from that directory, which install_extension and
# uninstall_extension add to a project and take out of it. GODOT_BINARY stays
# empty when no dev editor is built.
EXTENSION_BIN=
if [[ ${1:-} == --extension ]]; then
	EXTENSION_BIN=$(realpath "${2:?--extension needs the directory that holds the libreact_native binaries}")
	GODOT_BINARY=$(realpath "${GODOT_EDITOR:-$("$SCRIPT_DIR/fetch_godot_release.sh")}")
	export GODOT_EDITOR=$GODOT_BINARY
elif [[ $# -gt 0 ]]; then
	echo "Unknown arguments: $*. The only option is --extension <bin dir>." >&2
	exit 1
elif [[ -z ${GODOT_BINARY:-} ]]; then
	GODOT_SOURCE_DIR=${GODOT_SOURCE_DIR:-"$REPO_ROOT/godot"}
	GODOT_BINARY=$(find "$GODOT_SOURCE_DIR/bin" -maxdepth 1 -type f -name 'godot.linuxbsd.editor.dev.*.react_native' -perm -u+x -print -quit 2>/dev/null || true)
fi

install_extension() {
	if [[ -n $EXTENSION_BIN ]]; then
		python3 "$SCRIPT_DIR/install_extension.py" "$1" --bin "$EXTENSION_BIN" > /dev/null
	fi
}

uninstall_extension() {
	if [[ -n $EXTENSION_BIN ]]; then
		python3 "$SCRIPT_DIR/install_extension.py" "$1" --uninstall > /dev/null
	fi
}
