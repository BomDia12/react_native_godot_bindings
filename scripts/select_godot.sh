# Sourced after a check sets SCRIPT_DIR and REPO_ROOT. Sets GODOT_EDITOR to the
# official editor scripts/fetch_godot_release.sh downloads, unless it names one,
# and lets the check add the libraries in extension/bin to a project and take
# them out of it.
GODOT_EDITOR=$(realpath "${GODOT_EDITOR:-$("$SCRIPT_DIR/fetch_godot_release.sh")}")
export GODOT_EDITOR

install_extension() {
	node "$SCRIPT_DIR/install_extension.cjs" "$1"
}

uninstall_extension() {
	node "$SCRIPT_DIR/install_extension.cjs" "$1" --uninstall
}
